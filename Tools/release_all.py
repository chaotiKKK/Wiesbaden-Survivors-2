"""One command for a complete release: build, package, rehearse, publish, verify.

The individual release steps already exist.  This tool runs them in the order
that keeps a broken release off GitHub, and it makes the network steps safe to
repeat:

    1. preflight   version, config, clean tree, tag on origin
    2. build       Tools/release_build.py --step all
    3. package     Windows archives, then the Android APK
    4. simulate    Tools/update_cycle_sim.py proves the in-game updater
    5. publish     create a draft when missing, upload every asset
    6. verify      size, SHA-256, checksum files, release text and APK signature;
                   the guarded publish_release() verifies the draft again before
                   making it public and checks the public release and
                   releases/latest

Uploads are retried on network errors only (DNS, reset, timeout, 5xx).  An
authentication error, a missing release or a rejected asset stops at once.
The upload is idempotent: an asset that already has the local size and hash is
skipped, so a run that died halfway continues where it stopped.  An asset that
exists with different bytes is replaced only with ``--replace``.

Usage:

    py -3 Tools/release_all.py
    py -3 Tools/release_all.py --version 1.2.0
    py -3 Tools/release_all.py --version 1.1.9 --verify-only
    py -3 Tools/release_all.py --skip-build --skip-package --skip-sim
    py -3 Tools/release_all.py --stop-after-sim

``--verify-only`` makes no changes: it reads the published release through the
API, compares every asset with the published ``SHA256SUMS.txt`` and the two
sidecar files, compares the GitHub release text with
``Docs/Release/v<version>/NOTIZEN.md`` when that file exists, verifies the APK
v2 signature, checks the anonymous public QR/latest download URL and its
public ``SHA256SUMS.txt`` when this release is ``releases/latest``, and prints
``RELEASE_ALL_OK`` only when all of them agree.

The release tag must exist on origin and point at HEAD.  The tool creates the
GitHub release as a draft, uploads and verifies every asset, and only then
makes it public; it never commits, tags or pushes.  Notes come from
``Docs/Release/v<version>/NOTIZEN.md`` when present, otherwise GitHub generates
them.
"""
from __future__ import annotations

import argparse
import configparser
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
from dataclasses import dataclass
from pathlib import Path
from typing import Callable, Dict, Iterable, List, Optional, Sequence, Tuple

ROOT = Path(__file__).resolve().parent.parent
TOOLS = ROOT / "Tools"
PRODUCT = "WiesbadenSurvivors2"
DEFAULT_ANDROID_ROOT = os.environ.get("WS2_ANDROID_ROOT", "D:/WS2-Android")
DEFAULT_ZEN_CACHE = os.environ.get("WS2_ZEN_CACHE", "D:/WS2-Android-Zen")
VERSION_PATTERN = re.compile(r"^[0-9]+\.[0-9]+\.[0-9]+(?:-[0-9A-Za-z.-]+)?$")
CHECKSUM_LINE = re.compile(r"^([0-9a-fA-F]{64})\s+\*?(.+?)\s*$")
GITHUB_REMOTE = re.compile(r"github\.com[:/](?P<owner>[^/]+)/(?P<repo>[^/]+?)(?:\.git)?$")

# Only these errors are worth another attempt.  Everything else (bad token,
# missing release, rejected asset) must stop before it burns an hour.
PERMANENT_ERRORS = (
    "http 401", "http 403", "http 404", "http 422",
    "bad credentials", "authentication failed", "not logged in",
    "release not found", "validation failed", "already exists",
)
TRANSIENT_ERRORS = (
    "getaddrinfo", "no such host", "name resolution", "server misbehaving",
    "connection reset", "connection refused", "connection aborted",
    "connection timed out", "timed out", "timeout", "i/o timeout",
    "tls handshake", "unexpected eof", "broken pipe", "network is unreachable",
    "stream error", "http 502", "http 503", "http 504",
    "502 bad gateway", "503 service unavailable", "504 gateway",
    "dial tcp", "proxyconnect", "temporary failure",
)


class ReleaseError(RuntimeError):
    """A release step failed and must not be retried blindly."""


@dataclass(frozen=True)
class RetryPolicy:
    attempts: int = 6
    first_delay: float = 15.0
    max_delay: float = 120.0

    def delay_for(self, attempt: int) -> float:
        return min(self.first_delay * (2 ** (attempt - 1)), self.max_delay)


@dataclass(frozen=True)
class Asset:
    """One published file: its release name, local path, hash and size."""

    name: str
    path: Path
    sha256: str
    size: int


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with Path(path).open("rb") as stream:
        for block in iter(lambda: stream.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def is_transient_network_error(text: str) -> bool:
    lowered = (text or "").lower()
    if any(marker in lowered for marker in PERMANENT_ERRORS):
        return False
    return any(marker in lowered for marker in TRANSIENT_ERRORS)


def network_asset_names(version: str) -> Dict[str, str]:
    """The eight published names: seven versioned files plus the QR alias.

    The stable alias ``WiesbadenSurvivors2-Android-arm64.apk`` is the target of
    the Windows QR code and share link
    (``releases/latest/download/<alias>``). It must have the same bytes as the
    versioned APK.
    """
    return {
        "windows_zip": f"{PRODUCT}-{version}-Windows-x64.zip",
        "windows_sha": f"{PRODUCT}-{version}-Windows-x64.sha256",
        "android_apk": f"{PRODUCT}-{version}-Android-arm64.apk",
        "android_sha": f"{PRODUCT}-{version}-Android-arm64.sha256",
        "debug_symbols": f"{PRODUCT}-{version}-debug-symbols.zip",
        "engine_extras": f"{PRODUCT}-{version}-engine-extras.zip",
        "sums": "SHA256SUMS.txt",
        "android_alias": f"{PRODUCT}-Android-arm64.apk",
    }


def sidecar_text(name: str, digest: str) -> str:
    return "%s *%s\n" % (digest.lower(), name)


def sums_text(windows: Tuple[str, str], android: Tuple[str, str]) -> str:
    """Two lines in the format the download check and the release use."""
    lines = ["%s  %s" % (digest.lower(), name) for name, digest in (windows, android)]
    return "\n".join(lines) + "\n"


def parse_checksums(text: str) -> Dict[str, str]:
    """Read ``<hash>  <name>`` or ``<hash> *<name>`` lines; reject duplicates."""
    entries: Dict[str, str] = {}
    for number, line in enumerate(text.splitlines(), 1):
        if not line.strip():
            continue
        match = CHECKSUM_LINE.match(line)
        if not match:
            raise ReleaseError("malformed checksum line %d: %r" % (number, line))
        digest, name = match.groups()
        digest = digest.lower()
        if name in entries and entries[name] != digest:
            raise ReleaseError("conflicting checksums for %s" % name)
        entries[name] = digest
    return entries


def version_key(value: str) -> Optional[Tuple[int, int, int]]:
    """The numeric core of a version, so ``1.2.0-beta`` still has a key."""
    match = re.match(r"^([0-9]+)\.([0-9]+)\.([0-9]+)", value)
    return tuple(int(part) for part in match.groups()) if match else None  # type: ignore[return-value]


def previous_version(version: str, tags: Iterable[str]) -> Optional[str]:
    """Newest stable release tag below ``version`` (prereleases are skipped)."""
    current = version_key(version)
    candidates = []
    for tag in tags:
        value = tag[1:] if tag.lower().startswith("v") else tag
        stable = re.fullmatch(r"([0-9]+)\.([0-9]+)\.([0-9]+)", value)
        if not stable:
            continue
        key = tuple(int(part) for part in stable.groups())
        if current and key < current:
            candidates.append((key, value))
    return max(candidates)[1] if candidates else None


def parse_github_slug(remote_url: str) -> Optional[str]:
    match = GITHUB_REMOTE.search(remote_url.strip())
    if not match:
        return None
    return "%s/%s" % (match.group("owner"), match.group("repo"))


def run(command: Sequence[str], *, cwd: Path = ROOT,
        timeout: Optional[float] = None) -> subprocess.CompletedProcess:
    return subprocess.run(
        [str(part) for part in command], cwd=str(cwd), timeout=timeout,
        capture_output=True, text=True, encoding="utf-8", errors="replace",
        env={**os.environ, "GH_PROMPT_DISABLED": "1"},
    )


def combined_output(result: subprocess.CompletedProcess) -> str:
    return "%s%s" % (result.stdout or "", result.stderr or "")


def run_with_retry(command: Sequence[str], *, label: str, policy: RetryPolicy,
                   timeout: Optional[float] = None,
                   runner: Optional[Callable[[Sequence[str]], subprocess.CompletedProcess]] = None,
                   sleep: Callable[[float], None] = time.sleep,
                   echo: Callable[[str], None] = print) -> subprocess.CompletedProcess:
    """Run one network command; retry only a transient network failure."""
    # An injected runner controls its own lifetime; the default one gets the
    # timeout, so a stalled upload cannot hang the whole release night.
    execute = runner or (lambda item: run(item, timeout=timeout))
    for attempt in range(1, policy.attempts + 1):
        try:
            result = execute(command)
            output = combined_output(result)
        except subprocess.TimeoutExpired as error:
            result = subprocess.CompletedProcess(command, 124,
                                                 stdout=error.stdout or "",
                                                 stderr="timeout after %ss" % timeout)
            output = combined_output(result)
        except OSError as error:
            raise ReleaseError("%s cannot start: %s" % (label, error)) from error
        if result.returncode == 0:
            return result
        if attempt >= policy.attempts or not is_transient_network_error(output):
            raise ReleaseError("%s failed (attempt %d/%d): %s"
                               % (label, attempt, policy.attempts,
                                  (output.strip().splitlines() or ["no output"])[-1]))
        delay = policy.delay_for(attempt)
        echo("RETRY %s in %.0fs (attempt %d/%d failed: %s)"
             % (label, delay, attempt, policy.attempts,
                (output.strip().splitlines() or ["no output"])[-1][:200]))
        sleep(delay)
    raise AssertionError("unreachable")


def run_upload(command: Sequence[str], *, timeout: float,
               log_path: Path = ROOT / "Build" / "release_all_upload.log",
               interval: float = 30.0,
               env: Optional[Dict[str, str]] = None,
               echo: Callable[[str], None] = print) -> subprocess.CompletedProcess:
    """Run one large upload with a heartbeat and a complete log.

    ``gh`` shows progress with carriage returns; capturing it in memory gives
    no visible output for half an hour.  The child writes to a log instead, so
    it can never block on a full pipe, and the parent prints a heartbeat.
    """
    log_path = Path(log_path)
    log_path.parent.mkdir(parents=True, exist_ok=True)
    started = time.monotonic()
    next_beat = started + interval
    with log_path.open("ab") as log:
        start = log.tell()
        log.write(("\n===== upload %s =====\n" % time.strftime("%Y-%m-%d %H:%M:%S")).encode("utf-8"))
        log.flush()
        hidden = {"creationflags": subprocess.CREATE_NO_WINDOW} if os.name == "nt" else {}
        environment = {**os.environ, "GH_PROMPT_DISABLED": "1", **(env or {})}
        process = subprocess.Popen(
            [str(part) for part in command], cwd=str(ROOT), stdout=log, stderr=subprocess.STDOUT,
            env=environment, **hidden)
        while process.poll() is None:
            time.sleep(1)
            now = time.monotonic()
            if now - started > timeout:
                process.kill()
                process.wait()
                return subprocess.CompletedProcess(command, 124, "", "timeout after %.0fs" % timeout)
            if now >= next_beat:
                echo("WAIT  upload still running: %.0fs elapsed (%s)" % (now - started, log_path.name))
                next_beat = now + interval
        process.wait()
    with log_path.open("rb") as log:
        end = log.seek(0, os.SEEK_END)
        log.seek(max(start, end - 8192))
        tail = log.read().decode("utf-8", errors="replace")
    return subprocess.CompletedProcess(command, process.returncode, tail, "")


def git(*args: str, policy: Optional[RetryPolicy] = None) -> subprocess.CompletedProcess:
    command = ["git", *args]
    if policy is None:
        result = run(command)
        if result.returncode != 0:
            raise ReleaseError("git %s failed: %s" % (" ".join(args), combined_output(result).strip()))
        return result
    return run_with_retry(command, label="git %s" % " ".join(args), policy=policy,
                          timeout=120.0)


def git_text(*args: str) -> str:
    return git(*args).stdout.strip()


def repo_slug() -> str:
    remote = git_text("remote", "get-url", "origin")
    slug = parse_github_slug(remote)
    if not slug:
        raise ReleaseError("origin is not a GitHub remote: %s" % remote)
    return slug


def read_project_version() -> str:
    parser = configparser.RawConfigParser(strict=False, interpolation=None)
    parser.read(str(ROOT / "Config" / "DefaultGame.ini"), encoding="utf-8-sig")
    for section in parser.sections():
        if section.lstrip("/").lower() != "script/enginesettings.generalprojectsettings":
            continue
        for option in parser.options(section):
            if option.lower() == "projectversion":
                return parser.get(section, option).strip()
    raise ReleaseError("ProjectVersion is missing from Config/DefaultGame.ini")


def android_versions() -> Tuple[str, str]:
    parser = configparser.RawConfigParser(strict=False, interpolation=None)
    parser.read(str(ROOT / "Config" / "Android" / "AndroidEngine.ini"), encoding="utf-8-sig")
    section = "/Script/AndroidRuntimeSettings.AndroidRuntimeSettings"
    return (parser.get(section, "VersionDisplayName", fallback="").strip(),
            parser.get(section, "StoreVersion", fallback="").strip())


def store_version_from_text(text: str) -> Optional[int]:
    parser = configparser.RawConfigParser(strict=False, interpolation=None)
    # The Unreal .ini files carry a UTF-8 BOM; configparser.read_string rejects it.
    parser.read_string(text.lstrip("\ufeff"))
    section = "/Script/AndroidRuntimeSettings.AndroidRuntimeSettings"
    value = parser.get(section, "StoreVersion", fallback="").strip()
    return int(value) if value.isdecimal() else None


def check_store_version(version: str) -> Optional[int]:
    """Android only installs an update when StoreVersion grows."""
    current = int(android_versions()[1])
    previous = previous_version(version, stable_tags())
    if not previous:
        return None
    tag = "v" + previous
    result = run(["git", "show", "%s:Config/Android/AndroidEngine.ini" % tag])
    if result.returncode != 0:
        raise ReleaseError("cannot read StoreVersion from %s; fetch the tags first (%s)"
                           % (tag, combined_output(result).strip()))
    old = store_version_from_text(result.stdout)
    if old is None:
        raise ReleaseError("%s has no numeric StoreVersion" % tag)
    if current <= old:
        raise ReleaseError("Android StoreVersion=%d must be greater than %d in %s"
                           % (current, old, tag))
    return old


def check_version_contract(version: str) -> Tuple[str, str]:
    configured = read_project_version()
    display, store = android_versions()
    if configured != version:
        raise ReleaseError("Config/DefaultGame.ini says ProjectVersion=%s, but --version is %s"
                           % (configured, version))
    if display != version:
        raise ReleaseError("Android VersionDisplayName is %r, expected %r" % (display, version))
    if not store.isdecimal() or int(store) < 1:
        raise ReleaseError("Android StoreVersion is %r, expected a positive integer" % store)
    return display, store


def check_repository_state(version: str, policy: RetryPolicy) -> None:
    status = git_text("status", "--porcelain")
    if status:
        raise ReleaseError("the working tree is not clean:\n%s" % status)
    head = git_text("rev-parse", "HEAD")
    tag = "v" + version
    try:
        tagged = git_text("rev-parse", "%s^{commit}" % tag)
    except ReleaseError:
        raise ReleaseError("tag %s does not exist; create and push it first" % tag) from None
    if tagged != head:
        raise ReleaseError("tag %s points at %s, but HEAD is %s" % (tag, tagged[:12], head[:12]))
    remote = git("ls-remote", "--tags", "origin", "refs/tags/%s" % tag,
                 "refs/tags/%s^{}" % tag, policy=policy).stdout
    remote_ids = {line.split()[0] for line in remote.splitlines() if line.strip()}
    local_tag = git_text("rev-parse", tag)
    if head not in remote_ids and local_tag not in remote_ids:
        raise ReleaseError("tag %s is not on origin; run: git push origin %s" % (tag, tag))


def release_notes_path(version: str) -> Path:
    return ROOT / "Docs" / "Release" / ("v%s" % version) / "NOTIZEN.md"


def normalize_release_text(text: str) -> str:
    """Compare release text independent of line endings and trailing spaces."""
    normalized = text.replace("\r\n", "\n").replace("\r", "\n").strip()
    return "\n".join(line.rstrip() for line in normalized.splitlines())


def release_text_problems(version: str, release: dict) -> List[str]:
    """Compare the GitHub release body with the local NOTIZEN.md when present."""
    notes = release_notes_path(version)
    try:
        label = str(notes.relative_to(ROOT)).replace("\\", "/")
    except ValueError:
        label = str(notes)
    body = release.get("body")
    if not notes.is_file():
        if body is None:
            return []
        return ["local release notes are missing: %s; cannot verify release text" % label]
    if not isinstance(body, str):
        return ["release text (body) is missing; expected %s" % label]
    expected = notes.read_text(encoding="utf-8")
    if normalize_release_text(body) != normalize_release_text(expected):
        return ["release text does not match %s" % label]
    return []


def gh(args: Sequence[str], policy: RetryPolicy, *, timeout: Optional[float] = 180.0) -> str:
    result = run_with_retry(["gh", *args], label="gh %s" % (args[0] if args else ""),
                            policy=policy, timeout=timeout)
    return result.stdout


def get_release(repo: str, tag: str, policy: RetryPolicy) -> Optional[dict]:
    path = "repos/%s/releases/tags/%s" % (repo, tag)
    try:
        output = gh(["api", "--method", "GET", path], policy)
    except ReleaseError as error:
        if "http 404" not in str(error).lower():
            raise
        # The tag endpoint hides drafts.  The release list returns them to a
        # token with push access, which is exactly the token this tool needs.
        releases = json.loads(gh(["api", "repos/%s/releases?per_page=100" % repo], policy))
        for release in releases:
            if release.get("tag_name") == tag:
                return release
        return None
    return json.loads(output)


def release_assets(release: dict) -> Dict[str, dict]:
    return {asset.get("name", ""): asset for asset in release.get("assets", [])}


def digest_of(asset: dict) -> str:
    return str(asset.get("digest") or "").lower()


def asset_problems(expected: Sequence[Asset], published: Dict[str, dict]) -> List[str]:
    """Compare local files with the API view; an absent digest is a failure."""
    problems = []
    for asset in expected:
        current = published.get(asset.name)
        if current is None:
            problems.append("%s is missing from the release" % asset.name)
            continue
        if current.get("state") != "uploaded":
            problems.append("%s state is %r, expected 'uploaded'" % (asset.name, current.get("state")))
        if int(current.get("size") or -1) != asset.size:
            problems.append("%s size is %s, local file is %d"
                            % (asset.name, current.get("size"), asset.size))
        digest = digest_of(current)
        if not digest:
            problems.append("%s has no sha256 digest in the GitHub API" % asset.name)
        elif digest != "sha256:" + asset.sha256.lower():
            problems.append("%s digest is %s, local file is sha256:%s"
                            % (asset.name, digest, asset.sha256.lower()))
    return problems


def asset_download_endpoint(repo: str, asset: dict) -> Optional[str]:
    """Return the authenticated API endpoint for a release asset, draft or public."""
    asset_id = asset.get("id")
    if asset_id is not None:
        return "repos/%s/releases/assets/%s" % (repo, asset_id)
    url = str(asset.get("url") or "")
    prefix = "https://api.github.com/"
    if url.startswith(prefix):
        return url[len(prefix):]
    return None


def public_latest_download_url(repo: str, asset_name: str) -> str:
    """Return the stable anonymous URL used by the QR code and releases/latest."""
    return "https://github.com/%s/releases/latest/download/%s" % (repo.strip("/"), asset_name)


def parse_public_head_size(headers_text: str) -> int:
    """Read the final HTTP 200 Content-Length from a ``curl -I -L`` transcript."""
    blocks = [block.strip() for block in re.split(r"\r?\n\r?\n", headers_text or "") if block.strip()]
    final = None
    for block in blocks:
        if re.match(r"HTTP/\S+\s+\d{3}\b", block):
            final = block
    if final is None:
        raise ReleaseError("anonymous public download check returned no HTTP response headers")
    status = re.match(r"HTTP/\S+\s+(\d{3})\b", final)
    if status is None or int(status.group(1)) != 200:
        raise ReleaseError("anonymous public download check did not end in HTTP 200")
    lengths = re.findall(r"(?im)^content-length:\s*(\d+)\s*$", final)
    if not lengths:
        raise ReleaseError("anonymous public download response has no Content-Length")
    return int(lengths[-1])


def probe_public_download(url: str, *, timeout: float = 60.0) -> int:
    """Probe a public release asset with an anonymous HEAD request (no token)."""
    curl = os.environ.get("WS2_CURL") or shutil.which("curl")
    if not curl:
        raise ReleaseError("curl is required for the anonymous public download check")
    command = [curl, "-fsSIL", "--max-redirs", "5", "--max-time", str(max(1, int(timeout))),
               "-A", "ws2-release-verify/1", url]
    try:
        completed = subprocess.run(command, capture_output=True, text=True, timeout=timeout + 15)
    except (OSError, subprocess.TimeoutExpired) as error:
        raise ReleaseError("anonymous public download check failed: %s" % error) from error
    if completed.returncode != 0:
        detail = (completed.stderr or completed.stdout or "").strip().replace("\n", " ")[:300]
        raise ReleaseError("anonymous public download check failed for %s (curl exit %d%s)"
                           % (url, completed.returncode, ": " + detail if detail else ""))
    return parse_public_head_size(completed.stdout or "")


def probe_public_text(url: str, *, timeout: float = 30.0, max_bytes: int = 65536) -> str:
    """Fetch a small public text asset with an anonymous GET request (no token)."""
    curl = os.environ.get("WS2_CURL") or shutil.which("curl")
    if not curl:
        raise ReleaseError("curl is required for the anonymous public checksum check")
    command = [curl, "-fsSL", "--max-redirs", "5", "--max-time", str(max(1, int(timeout))),
               "--max-filesize", str(max(1, int(max_bytes))),
               "-A", "ws2-release-verify/1", url]
    try:
        completed = subprocess.run(command, capture_output=True, text=True,
                                   encoding="utf-8", errors="replace", timeout=timeout + 15)
    except (OSError, subprocess.TimeoutExpired) as error:
        raise ReleaseError("anonymous public checksum check failed: %s" % error) from error
    if completed.returncode != 0:
        detail = (completed.stderr or completed.stdout or "").strip().replace("\n", " ")[:300]
        raise ReleaseError("anonymous public checksum check failed for %s (curl exit %d%s)"
                           % (url, completed.returncode, ": " + detail if detail else ""))
    return completed.stdout or ""


def verify_public_latest_checksum(repo: str, sums_name: str, apk_name: str, expected_digest: str, *,
                                  probe: Optional[Callable[[str], str]] = None,
                                  policy: Optional[RetryPolicy] = None,
                                  echo: Callable[[str], None] = print) -> str:
    """Prove the anonymous latest SHA256SUMS.txt names the alias APK digest."""
    policy = policy or RetryPolicy()
    url = public_latest_download_url(repo, sums_name)
    probe = probe or probe_public_text
    expected_digest = expected_digest.lower()
    for attempt in range(1, policy.attempts + 1):
        try:
            entries = parse_checksums(probe(url))
        except ReleaseError as error:
            if attempt >= policy.attempts:
                raise ReleaseError("public checksum %s is not readable: %s" % (url, error)) from error
            reason = str(error)
        else:
            digest = entries.get(apk_name)
            if digest == expected_digest:
                echo("PASS  public checksum  %s (%s)" % (url, apk_name))
                return expected_digest
            reason = "names %s digest %s, expected %s" % (apk_name, digest or "missing", expected_digest)
            if attempt >= policy.attempts:
                raise ReleaseError("public checksum %s %s" % (url, reason))
        delay = policy.delay_for(attempt)
        echo("RETRY public checksum in %.0fs (attempt %d/%d: %s)"
             % (delay, attempt, policy.attempts, reason[:200]))
        time.sleep(delay)
    raise AssertionError("unreachable")


def verify_public_latest_alias(repo: str, alias_name: str, expected_size: int, *,
                               probe: Optional[Callable[[str], int]] = None,
                               policy: Optional[RetryPolicy] = None,
                               echo: Callable[[str], None] = print) -> int:
    """Prove the public QR/latest URL resolves anonymously to the expected APK size.

    A propagation lag can show either an HTTP error or the previous asset size;
    both are retried with the release RetryPolicy before the public release is
    declared verified.
    """
    policy = policy or RetryPolicy()
    url = public_latest_download_url(repo, alias_name)
    probe = probe or probe_public_download
    for attempt in range(1, policy.attempts + 1):
        try:
            size = probe(url)
        except ReleaseError as error:
            if attempt >= policy.attempts:
                raise ReleaseError("public QR download %s is not reachable: %s" % (url, error)) from error
            reason = str(error)
        else:
            if size == expected_size:
                echo("PASS  public QR download  %s (anonymous HEAD, bytes=%d)" % (url, size))
                return size
            if attempt >= policy.attempts:
                raise ReleaseError("public QR download %s reports %d bytes, expected %d for %s"
                                   % (url, size, expected_size, alias_name))
            reason = "reports %d bytes, expected %d" % (size, expected_size)
        delay = policy.delay_for(attempt)
        echo("RETRY public QR download in %.0fs (attempt %d/%d: %s)"
             % (delay, attempt, policy.attempts, reason[:200]))
        time.sleep(delay)
    raise AssertionError("unreachable")


def download_asset(repo: str, tag: str, name: str, directory: Path, policy: RetryPolicy,
                   *, asset: Optional[dict] = None,
                   echo: Callable[[str], None] = print) -> Path:
    """Download one asset; drafts use the authenticated asset API endpoint."""
    directory = Path(directory)
    directory.mkdir(parents=True, exist_ok=True)
    target = directory / name
    endpoint = asset_download_endpoint(repo, asset or {})
    if endpoint:
        command = ["gh", "api", "--method", "GET",
                   "-H", "Accept: application/octet-stream", endpoint]

        def runner(item):
            with target.open("wb") as handle:
                completed = subprocess.run(
                    [str(part) for part in item], cwd=str(ROOT), stdout=handle,
                    stderr=subprocess.PIPE, timeout=600,
                    env={**os.environ, "GH_PROMPT_DISABLED": "1"})
            error = (completed.stderr or b"").decode("utf-8", errors="replace")
            return subprocess.CompletedProcess(item, completed.returncode, "", error)

        run_with_retry(command, label="download %s" % name, policy=policy,
                       timeout=600.0, runner=runner, echo=echo)
    else:
        gh(["release", "download", tag, "--repo", repo, "--pattern", name,
            "--dir", str(directory), "--clobber"], policy)
    if not target.is_file():
        raise ReleaseError("download did not write %s" % target)
    return target


def verify_apk_signature(apk: Path, version: str, *, ue_root: Optional[Path] = None,
                         expected_asset: Optional[Asset] = None,
                         echo: Callable[[str], None] = print) -> dict:
    """Prove the Android APK is v2-signed and carries the release identity."""
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import package_android

    apk = Path(apk)
    if expected_asset is not None:
        if not apk.is_file():
            raise ReleaseError("local Android APK is missing: %s" % apk)
        if apk.stat().st_size != expected_asset.size:
            raise ReleaseError("local Android APK size changed: %d != %d"
                               % (apk.stat().st_size, expected_asset.size))
        if sha256_file(apk).lower() != expected_asset.sha256.lower():
            raise ReleaseError("local Android APK hash changed: %s" % apk)
    project = ROOT / "WiesbadenSurvivors2.uproject"
    root = Path(ue_root).resolve() if ue_root else default_ue_root()
    try:
        engine = package_android.find_ue_root(str(root) if root else None, project=project)
    except SystemExit as error:
        raise ReleaseError("cannot verify APK signature: %s" % error) from error
    sdk_versions = json.loads(
        (engine / "Engine/Config/Android/Android_SDK.json").read_text(encoding="utf-8-sig"))
    tools_version = str(sdk_versions.get("build-tools") or "")
    sdk = Path(os.environ.get("ANDROID_HOME") or os.environ.get("ANDROID_SDK_ROOT")
               or Path(os.environ.get("LOCALAPPDATA", "")) / "Android/Sdk").resolve()
    tools = sdk / "build-tools" / tools_version
    aapt2 = tools / "aapt2.exe"
    signer = tools / "lib" / "apksigner.jar"
    missing = [str(path) for path in (aapt2, signer) if not path.is_file()]
    if missing:
        raise ReleaseError("cannot verify APK signature; missing Android build tools: %s"
                           % ", ".join(missing))
    java = package_android.find_java_home(None)
    if java is None or not (java / "bin" / "java.exe").is_file():
        raise ReleaseError("cannot verify APK signature; JDK 21 was not found")
    try:
        contract_version, contract_code = package_android.android_version_contract(project)
        expected_min_sdk, expected_target_sdk = package_android.android_sdk_contract(project)
    except (OSError, ValueError, configparser.Error) as error:
        raise ReleaseError("cannot verify APK signature: %s" % error) from error
    expected_code = contract_code if version == contract_version else None
    require_installer = package_android.installer_required(version)
    try:
        verified = package_android.verify_apk(
            apk, aapt2, signer, java, "arm64",
            expected_package=package_android.RELEASE_PACKAGE,
            expected_version=version, expected_version_code=expected_code,
            expected_min_sdk=expected_min_sdk, expected_target_sdk=expected_target_sdk,
            require_v2=True, require_installer=require_installer,
            expected_signer_sha256=package_android.RELEASE_SIGNER_SHA256)
    except Exception as error:
        raise ReleaseError("APK signature check failed for %s: %s" % (apk.name, error)) from error
    echo("PASS  APK signature  %s (v2, package=%s, version=%s, arm64)"
         % (apk.name, package_android.RELEASE_PACKAGE, version))
    return verified


def verify_latest_release(repo: str, tag: str, policy: RetryPolicy,
                          *, allow_older: bool = False,
                          public_probe: Optional[Callable[[str], int]] = None,
                          public_checksum_probe: Optional[Callable[[str], str]] = None,
                          echo: Callable[[str], None] = print) -> dict:
    """Require GitHub's latest release to name this public release and serve the QR alias."""
    for attempt in range(1, policy.attempts + 1):
        latest = json.loads(gh(["api", "repos/%s/releases/latest" % repo], policy))
        if latest.get("tag_name") == tag:
            break
        if allow_older:
            echo("SKIP  public QR download: releases/latest is %s, checking older %s"
                 % (latest.get("tag_name"), tag))
            return latest
        if attempt >= policy.attempts:
            raise ReleaseError("GitHub releases/latest points to %r, expected %r"
                               % (latest.get("tag_name"), tag))
        delay = policy.delay_for(attempt)
        echo("RETRY releases/latest in %.0fs (attempt %d/%d: points to %r, expected %r)"
             % (delay, attempt, policy.attempts, latest.get("tag_name"), tag))
        time.sleep(delay)
    if latest.get("draft") or latest.get("prerelease"):
        raise ReleaseError("releases/latest %s is draft=%r prerelease=%r, expected public stable"
                           % (tag, latest.get("draft"), latest.get("prerelease")))
    version = tag[1:] if tag.startswith("v") else tag
    names = network_asset_names(version)
    alias_name = names["android_alias"]
    aliases = [asset for asset in latest.get("assets", []) if isinstance(asset, dict)
               and asset.get("name") == alias_name]
    alias = aliases[0] if len(aliases) == 1 else None
    expected_size = alias.get("size") if alias else None
    if (alias is None or alias.get("state") != "uploaded"
            or not isinstance(expected_size, int) or expected_size <= 0):
        raise ReleaseError("releases/latest %s has no uploaded %s asset for the public QR download"
                           % (tag, alias_name))
    alias_digest = digest_of(alias) or ""
    if not re.fullmatch(r"sha256:[0-9a-f]{64}", alias_digest):
        raise ReleaseError("releases/latest %s has no sha256 digest for %s"
                           % (tag, alias_name))
    verify_public_latest_alias(repo, alias_name, expected_size, probe=public_probe,
                               policy=policy, echo=echo)
    verify_public_latest_checksum(repo, names["sums"], names["android_apk"],
                                  alias_digest.removeprefix("sha256:"), probe=public_checksum_probe,
                                  policy=policy, echo=echo)
    echo("PASS  releases/latest = %s" % tag)
    return latest


def verify_published(repo: str, tag: str, expected: Sequence[Asset], policy: RetryPolicy,
                     *, allow_draft: bool = False,
                     ue_root: Optional[Path] = None,
                     apk_verifier: Optional[Callable[[Asset], object]] = None,
                     echo: Callable[[str], None] = print) -> dict:
    """Prove assets, checksums, release text and APK signature match the release."""
    release = get_release(repo, tag, policy)
    if release is None:
        raise ReleaseError("release %s does not exist" % tag)
    if release.get("draft") and not allow_draft:
        raise ReleaseError("release %s is still a draft" % tag)
    if not release.get("draft") and release.get("prerelease"):
        raise ReleaseError("release %s is still a prerelease" % tag)
    if release.get("tag_name") != tag:
        raise ReleaseError("release reports tag %r, expected %r" % (release.get("tag_name"), tag))
    version = tag[1:] if tag.startswith("v") else tag
    names = network_asset_names(version)
    published = release_assets(release)
    problems = release_text_problems(version, release)
    problems.extend(asset_problems(expected, published))
    missing_required = [name for name in names.values() if name not in published]
    for name in missing_required:
        if not any(name in problem for problem in problems):
            problems.append("%s is missing from the release" % name)
    expected_names = {asset.name for asset in expected}
    for name in names.values():
        current = published.get(name)
        if current is None or name in expected_names:
            continue
        if current.get("state") != "uploaded":
            problems.append("%s state is %r, expected 'uploaded'"
                            % (name, current.get("state")))
        size = current.get("size")
        if not isinstance(size, int) or size <= 0:
            problems.append("%s size is %r, expected a positive integer" % (name, size))
        digest = digest_of(current)
        if not re.fullmatch(r"sha256:[0-9a-f]{64}", digest):
            problems.append("%s digest is %r, expected sha256:<64 hex>"
                            % (name, digest or "missing"))
    alias_name = names["android_alias"]
    alias = published.get(alias_name)
    android_apk = published.get(names["android_apk"])
    if alias is not None and android_apk is not None:
        alias_digest = digest_of(alias)
        apk_digest = digest_of(android_apk)
        if not alias_digest or not apk_digest or alias_digest != apk_digest:
            problems.append("%s (QR alias) digest %s does not match %s digest %s"
                            % (alias_name, alias_digest or "missing",
                               names["android_apk"], apk_digest or "missing"))

    # Check the uploaded checksum files for drafts and public releases alike.
    # Draft assets are hidden from release-by-tag URLs, so download_asset uses
    # the authenticated asset API endpoint.
    with tempfile.TemporaryDirectory(prefix="ws2-release-verify-") as temp:
        checksum_dir = Path(temp)
        sums_path = download_asset(repo, tag, names["sums"], checksum_dir, policy,
                                   asset=published.get(names["sums"]), echo=echo)
        sums = parse_checksums(sums_path.read_text(encoding="utf-8", errors="replace"))
        for key in ("windows_zip", "android_apk"):
            name = names[key]
            asset = published.get(name)
            if asset is None:
                continue  # already reported
            digest = digest_of(asset).removeprefix("sha256:")
            if name not in sums:
                problems.append("%s is not listed in %s" % (name, names["sums"]))
            elif sums[name] != digest:
                problems.append("%s: %s says %s, API digest is %s"
                                % (name, names["sums"], sums[name], digest or "missing"))
        for key, asset_key in (("windows_sha", "windows_zip"), ("android_sha", "android_apk")):
            sidecar = published.get(names[key])
            if sidecar is None:
                continue
            sidecar_path = download_asset(repo, tag, names[key], checksum_dir, policy,
                                          asset=sidecar, echo=echo)
            entries = parse_checksums(sidecar_path.read_text(encoding="utf-8", errors="replace"))
            expected_name = names[asset_key]
            asset = published.get(expected_name)
            digest = digest_of(asset).removeprefix("sha256:") if asset else ""
            if entries != {expected_name: digest}:
                problems.append("%s does not match %s (expected one line %s *%s)"
                                % (names[key], expected_name, digest or "?", expected_name))

    expected_apk = next((asset for asset in expected if asset.name == names["android_apk"]), None)
    if expected_apk is None:
        problems.append("local %s is required to verify the APK signature" % names["android_apk"])
    else:
        apk_matches = (
            android_apk is not None
            and android_apk.get("state") == "uploaded"
            and int(android_apk.get("size") or -1) == expected_apk.size
            and digest_of(android_apk) == "sha256:" + expected_apk.sha256.lower()
        )
        if not apk_matches:
            if not any(names["android_apk"] in problem for problem in problems):
                problems.append("%s does not match the local APK; signature not verified"
                                % names["android_apk"])
        else:
            verifier = apk_verifier or (lambda asset: verify_apk_signature(
                asset.path, version, ue_root=ue_root, expected_asset=asset, echo=echo))
            try:
                verifier(expected_apk)
            except Exception as error:
                problems.append("Android APK signature verification failed: %s" % error)

    if problems:
        raise ReleaseError("release %s failed verification:\n  %s" % (tag, "\n  ".join(problems)))
    reported = set()
    for asset in expected:
        current = published.get(asset.name, {})
        echo("PASS  %-52s size=%d sha256=%s"
             % (asset.name, asset.size, digest_of(current).removeprefix("sha256:")))
        reported.add(asset.name)
    for name in names.values():
        if name in reported:
            continue
        current = published[name]
        echo("PASS  %-52s size=%s sha256=%s"
             % (name, current.get("size"), digest_of(current).removeprefix("sha256:")))
    return release



def make_asset(name: str, path: Path) -> Asset:
    path = Path(path)
    if not path.is_file():
        raise ReleaseError("asset is missing: %s" % path)
    return Asset(name, path, sha256_file(path), path.stat().st_size)


def link_or_copy(source: Path, target: Path) -> None:
    """Use a hard link when possible; never duplicate 400 MB without need."""
    source, target = Path(source), Path(target)
    if target.exists():
        if target.stat().st_size == source.stat().st_size and os.path.samefile(source, target):
            return
        target.unlink()
    try:
        os.link(source, target)
    except OSError:
        shutil.copyfile(source, target)


def local_delta_assets(version: str, dist: Path) -> List[Path]:
    """Optional Windows delta archives prepared for this version."""
    return sorted(dist.glob("%s-*-to-%s-Windows-x64-delta.zip" % (PRODUCT, version)))


def build_release_delta(version: str, base_version: Optional[str], dist: Path,
                        echo: Callable[[str], None] = print) -> Optional[dict]:
    """Build the Windows delta from the previous staged release when possible."""
    if not base_version:
        echo("SKIP  delta: no previous stable release")
        return None
    base_dir = dist / ("Release-%s" % base_version)
    target_dir = dist / ("Release-%s" % version)
    if not base_dir.is_dir() or not target_dir.is_dir():
        echo("SKIP  delta: staged release folder missing (%s or %s)" % (base_dir, target_dir))
        return None
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import package_windows_delta as delta_pkg

    output = dist / delta_pkg.delta_asset_name(base_version, version)
    try:
        return delta_pkg.build_delta(base_dir, target_dir, base_version, version, output)
    except SystemExit as error:
        echo("SKIP  delta: %s" % error)
        return None


def verify_only_assets(version: str, dist: Path, android_out: Path) -> List[Asset]:
    """Local files to compare against an already published release."""
    names = network_asset_names(version)
    expected: List[Asset] = []
    sources = {
        "windows_zip": (dist / names["windows_zip"],),
        "debug_symbols": (dist / names["debug_symbols"],),
        "engine_extras": (dist / names["engine_extras"],),
        # The publisher writes the versioned APK into the Android output
        # directory; older local runs may also have a copy in Dist, so prefer
        # the Android output copy.
        "android_apk": (android_out / names["android_apk"], dist / names["android_apk"]),
    }
    for key, candidates in sources.items():
        path = next((candidate for candidate in candidates if candidate.is_file()), None)
        if path is not None:
            expected.append(make_asset(names[key], path))
    for candidate in (android_out / names["android_alias"],
                      dist / ("Android-%s" % version) / names["android_alias"],
                      dist / names["android_alias"]):
        if candidate.is_file():
            expected.append(make_asset(names["android_alias"], candidate))
            break
    for delta_path in local_delta_assets(version, dist):
        expected.append(make_asset(delta_path.name, delta_path))
    return expected


def prepare_upload_assets(version: str, dist: Path, android_out: Path) -> List[Asset]:
    """Create the release-named files and the checksum files, then hash them."""
    names = network_asset_names(version)
    windows_local = dist / ("%s-%s.zip" % (PRODUCT, version))
    symbols_local = dist / names["debug_symbols"]
    extras_local = dist / names["engine_extras"]
    apk_local = android_out / ("%s-Android-arm64.apk" % PRODUCT)
    for path in (windows_local, symbols_local, extras_local, apk_local):
        if not path.is_file():
            raise ReleaseError("packaged asset is missing: %s" % path)

    windows_remote = dist / names["windows_zip"]
    apk_remote = android_out / names["android_apk"]
    link_or_copy(windows_local, windows_remote)
    link_or_copy(apk_local, apk_remote)

    windows = make_asset(names["windows_zip"], windows_remote)
    android = make_asset(names["android_apk"], apk_remote)
    symbols = make_asset(names["debug_symbols"], symbols_local)
    extras = make_asset(names["engine_extras"], extras_local)

    (dist / names["windows_sha"]).write_text(
        sidecar_text(windows.name, windows.sha256), encoding="ascii", newline="\n")
    (android_out / names["android_sha"]).write_text(
        sidecar_text(android.name, android.sha256), encoding="ascii", newline="\n")
    (dist / names["sums"]).write_text(
        sums_text((windows.name, windows.sha256), (android.name, android.sha256)),
        encoding="ascii", newline="\n")

    alias_name = names["android_alias"]
    if apk_local.name != alias_name:
        raise ReleaseError("QR alias source is %s, expected %s" % (apk_local.name, alias_name))
    alias = make_asset(alias_name, apk_local)
    if alias.sha256 != android.sha256:
        raise ReleaseError("%s (QR alias) differs from %s" % (alias_name, android.name))

    assets = [
        windows,
        make_asset(names["windows_sha"], dist / names["windows_sha"]),
        android,
        make_asset(names["android_sha"], android_out / names["android_sha"]),
        symbols,
        extras,
        make_asset(names["sums"], dist / names["sums"]),
        alias,
    ]
    delta_files = local_delta_assets(version, dist)
    if len(delta_files) > 1:
        raise ReleaseError("more than one Windows delta archive in %s: %s"
                           % (dist, ", ".join(path.name for path in delta_files)))
    if delta_files:
        assets.append(make_asset(delta_files[0].name, delta_files[0]))
    return assets


def ensure_release(repo: str, tag: str, version: str, policy: RetryPolicy,
                   echo: Callable[[str], None] = print) -> dict:
    """Return the release to upload into, creating it as a draft when missing."""
    release = get_release(repo, tag, policy)
    if release is not None:
        state = "draft" if release.get("draft") else "public"
        echo("PASS  release exists (%s): %s, %d assets"
             % (state, tag, len(release.get("assets", []))))
        return release
    notes = release_notes_path(version)
    args = ["release", "create", tag, "--repo", repo, "--draft",
            "--title", "Wiesbaden Survivors 2 %s" % version, "--verify-tag"]
    if notes.is_file():
        args += ["--notes-file", str(notes)]
    else:
        args += ["--generate-notes"]
    echo("CREATE draft release %s (notes: %s)"
         % (tag, notes.name if notes.is_file() else "generated"))
    try:
        gh(args, policy)
    except ReleaseError as error:
        # The create may have succeeded while the response was lost.  Fetch
        # the release instead of failing and starting a duplicate.
        if "already exists" not in str(error).lower():
            raise
        echo("NOTE  release appeared during create; using the existing one")
    for attempt in range(3):
        release = get_release(repo, tag, policy)
        if release is not None:
            return release
        time.sleep(2 * (attempt + 1))
    raise ReleaseError("release %s was created but the API does not show it" % tag)


def publish_release(repo: str, tag: str, policy: RetryPolicy, *,
                    expected: Optional[Sequence[Asset]] = None,
                    ue_root: Optional[Path] = None,
                    apk_verifier: Optional[Callable[[Asset], object]] = None,
                    require_latest: bool = True,
                    echo: Callable[[str], None] = print) -> dict:
    """Verify a draft completely, publish it, then verify public state and latest."""
    version = tag[1:] if tag.startswith("v") else tag
    names = network_asset_names(version)
    if not expected:
        raise ReleaseError("refusing to publish %s without expected assets" % tag)
    expected_names = {asset.name for asset in expected}
    missing = [name for name in names.values() if name not in expected_names]
    if missing:
        raise ReleaseError("refusing to publish %s: required assets are missing: %s"
                           % (tag, ", ".join(missing)))
    draft = verify_published(repo, tag, expected, policy, allow_draft=True, echo=echo,
                             ue_root=ue_root, apk_verifier=apk_verifier)
    if not draft.get("draft"):
        raise ReleaseError("refusing to publish %s: release is not a draft" % tag)
    echo("PUBLISH %s" % tag)
    gh(["release", "edit", tag, "--repo", repo, "--draft=false", "--latest"], policy)
    release = get_release(repo, tag, policy)
    if release is None or release.get("draft"):
        raise ReleaseError("release %s is still a draft after publish" % tag)
    if release.get("prerelease"):
        raise ReleaseError("release %s is still a prerelease after publish" % tag)
    echo("PASS  release is public: %s" % tag)
    verify_published(repo, tag, expected, policy, allow_draft=False, echo=echo,
                     ue_root=ue_root, apk_verifier=apk_verifier)
    if require_latest:
        verify_latest_release(repo, tag, policy, echo=echo)
    return release


def check_github_access(repo: str, policy: RetryPolicy,
                        echo: Callable[[str], None] = print) -> None:
    data = json.loads(gh(["api", "repos/%s" % repo], policy))
    permissions = data.get("permissions") or {}
    full_name = data.get("full_name") or repo
    # GitHub App installation tokens (the Actions GITHUB_TOKEN, prefix ghs_)
    # always report every user-permission flag as false in GET /repos, even
    # with contents: write. Only user/PAT tokens expose a usable push flag.
    token = os.environ.get("GH_TOKEN") or os.environ.get("GITHUB_TOKEN") or ""
    if permissions and permissions.get("push") is False:
        if not token.startswith("ghs_"):
            raise ReleaseError("the GitHub token cannot push to %s (read-only permission)" % repo)
        echo("PASS  GitHub access: %s (installation token; write access is verified on first write)"
             % full_name)
        return
    echo("PASS  GitHub access: %s" % full_name)


def upload_assets(repo: str, tag: str, assets: Sequence[Asset], policy: RetryPolicy,
                  replace: bool, *, fail_first: bool = False,
                  echo: Callable[[str], None] = print) -> None:
    release = get_release(repo, tag, policy)
    if release is None:
        raise ReleaseError("release %s disappeared before the upload" % tag)
    is_draft = bool(release.get("draft"))
    published = release_assets(release)
    state = {"failed_once": False}
    for asset in assets:
        current = published.get(asset.name)
        if current and int(current.get("size") or -1) == asset.size \
                and digest_of(current) == "sha256:" + asset.sha256.lower():
            echo("SKIP  %-52s already uploaded (%d bytes)" % (asset.name, asset.size))
            continue
        if current and current.get("state") == "uploaded" and not replace:
            raise ReleaseError("%s already exists with different bytes; rerun with --replace"
                               % asset.name)
        if not is_draft:
            raise ReleaseError("public release %s is immutable; %s cannot be uploaded or replaced"
                               % (tag, asset.name))
        # Always clobber: a retry after a broken transfer must replace the
        # partial asset, and --clobber makes the command repeatable.
        args = ["gh", "release", "upload", tag, str(asset.path), "--repo", repo, "--clobber"]
        echo("UPLOAD %-52s %d bytes" % (asset.name, asset.size))

        def runner(item):
            # Test hook: the first attempt goes through a dead proxy, so the
            # retry path is exercised on a real upload in a real run.
            if fail_first and not state["failed_once"]:
                state["failed_once"] = True
                echo("TEST  first upload attempt fails by design (dead proxy)")
                return run_upload(item, timeout=3600.0, env={
                    "HTTPS_PROXY": "http://127.0.0.1:9",
                    "HTTP_PROXY": "http://127.0.0.1:9",
                    "ALL_PROXY": "http://127.0.0.1:9",
                })
            return run_upload(item, timeout=3600.0)

        # A 424 MB upload at 220 KB/s needs about 32 minutes; allow an hour.
        run_with_retry(args, label="upload %s" % asset.name, policy=policy, runner=runner)
        echo("PASS  uploaded %s" % asset.name)


def publish_release_assets(repo: str, tag: str, version: str,
                           assets: Sequence[Asset], policy: RetryPolicy, *,
                           fail_first: bool = False,
                           ue_root: Optional[Path] = None,
                           apk_verifier: Optional[Callable[[Asset], object]] = None,
                           require_latest: bool = True,
                           stop_at_draft: bool = False,
                           echo: Callable[[str], None] = print) -> dict:
    """Upload all assets to a draft, verify them completely, then publish.

    With stop_at_draft the run ends after the draft is verified: nothing is
    published and the draft stays private.
    """
    names = network_asset_names(version)
    expected_names = {asset.name for asset in assets}
    missing = [name for name in names.values() if name not in expected_names]
    if missing:
        raise ReleaseError("refusing to publish %s: required local assets are missing: %s"
                           % (tag, ", ".join(missing)))
    verifier = apk_verifier or (lambda asset: verify_apk_signature(
        asset.path, version, ue_root=ue_root, expected_asset=asset, echo=echo))
    release = get_release(repo, tag, policy)
    if release is None:
        release = ensure_release(repo, tag, version, policy, echo=echo)
    if stop_at_draft and not release.get("draft"):
        raise ReleaseError("refusing draft-only run: release %s is already public" % tag)
    if not release.get("draft"):
        echo("PASS  release %s is already public; verifying without changes" % tag)
        verify_published(repo, tag, assets, policy, allow_draft=False, echo=echo,
                         ue_root=ue_root, apk_verifier=verifier)
        if require_latest:
            verify_latest_release(repo, tag, policy, echo=echo)
        return release

    echo("PASS  draft release ready: %s" % tag)
    # A draft is repaired automatically on rerun; public releases are never
    # uploaded to because the branch above returns or fails in verify_published.
    upload_assets(repo, tag, assets, policy, True,
                  fail_first=fail_first, echo=echo)
    echo("VERIFY draft release %s" % tag)
    if stop_at_draft:
        verify_published(repo, tag, assets, policy, allow_draft=True, echo=echo,
                         ue_root=ue_root, apk_verifier=verifier)
        echo("STOP  draft verified; not published: %s" % tag)
        return release
    # publish_release() repeats the full draft verification itself before any
    # edit, then verifies the public release and releases/latest.
    return publish_release(repo, tag, policy, expected=assets, ue_root=ue_root,
                           apk_verifier=verifier, require_latest=require_latest,
                           echo=echo)


def run_live(command: Sequence[str], *, label: str, cwd: Path = ROOT) -> None:
    print("RUN   %s" % label, flush=True)
    completed = subprocess.run([str(part) for part in command], cwd=str(cwd))
    if completed.returncode != 0:
        raise ReleaseError("%s failed with exit code %d" % (label, completed.returncode))


def default_ue_root() -> Optional[Path]:
    for candidate in (os.environ.get("WS2_UE_ROOT"), os.environ.get("UE_ROOT"),
                      "D:/Epic-Unreal/UE_5.9", "C:/Program Files/Epic Games/UE_5.9"):
        if candidate and (Path(candidate) / "Engine/Build/Build.version").is_file():
            return Path(candidate)
    return None


def stable_tags() -> List[str]:
    output = git("tag", "--list", "v*").stdout
    return [line.strip() for line in output.splitlines() if line.strip()]


def build_command(version: str, ue_root: Optional[Path], dist: Path) -> List[str]:
    command = [sys.executable, TOOLS / "release_build.py", "--version", version, "--step", "all"]
    if ue_root:
        command += ["--ue-root", str(ue_root)]
    if dist != ROOT / "Dist":
        command += ["--dist", str(dist)]
    return command


def windows_package_command(version: str, dist: Path) -> List[str]:
    return [sys.executable, TOOLS / "package_windows_release.py",
            "--release-dir", dist / ("Release-%s" % version),
            "--release-name", "Release-%s" % version,
            "--version", version, "--dist-dir", dist]


def android_package_command(version: str, android_out: Path, ue_root: Optional[Path],
                            zen_cache: Optional[Path]) -> List[str]:
    command = [sys.executable, TOOLS / "package_android.py", "--out", android_out,
               "--architecture", "arm64"]
    if ue_root:
        command += ["--ue-root", str(ue_root)]
    if zen_cache:
        command += ["--zen-cache", str(zen_cache)]
    return command


def download_size_command(version: str, dist: Path, android_out: Path) -> List[str]:
    return [sys.executable, TOOLS / "check_download_size.py",
            "--version", version, "--dist", str(dist), "--android-dir", str(android_out)]


def sim_command(version: str, from_version: str, dist: Path, android_out: Path,
                work: Path, timeout: float) -> List[str]:
    return [sys.executable, TOOLS / "update_cycle_sim.py",
            "--install", dist / ("Release-%s" % version) / "Windows",
            "--apk", android_out / ("%s-Android-arm64.apk" % PRODUCT),
            "--work", work.resolve(), "--from", from_version, "--to", version,
            "--timeout", str(timeout)]


def print_banner(version: str, step: str) -> None:
    print("== %s  %s" % (step, version), flush=True)


def main(argv: Optional[List[str]] = None) -> int:
    parser = argparse.ArgumentParser(
        description="Build, package, rehearse, publish and verify one release.",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog=("Release rules: the working tree must be clean, and tag v<version> must point "
                "at HEAD and exist on origin. A new release is created as a draft, every asset "
                "is uploaded and checked (size, SHA-256, checksum files, APK signature), and only "
                "then the release becomes public. A failed check leaves the release as a draft; "
                "rerun the same command with --skip-build --skip-package --skip-sim to repair it. "
                "Public releases are verified only and are never modified."))
    parser.add_argument("--version", default=None,
                        help="release version (default: ProjectVersion from DefaultGame.ini)")
    parser.add_argument("--repo", default=None, help="owner/name (default: origin remote)")
    parser.add_argument("--ue-root", default=None, help="Unreal engine root")
    parser.add_argument("--dist", type=Path, default=ROOT / "Dist", help="Dist root")
    parser.add_argument("--android-out", type=Path, default=None,
                        help="Android output directory (default: D:/WS2-Android-<version>)")
    parser.add_argument("--zen-cache", type=Path, default=None,
                        help="Zen cache directory for the Android cook (default: %s)" % DEFAULT_ZEN_CACHE)
    parser.add_argument("--sim-work", type=Path, default=None,
                        help="update-simulation sandbox (default: D:/WS2-Update-Sim-<version>)")
    parser.add_argument("--sim-from", default=None,
                        help="old version for the simulation (default: newest older stable tag)")
    parser.add_argument("--sim-timeout", type=float, default=420.0)
    parser.add_argument("--skip-build", action="store_true")
    parser.add_argument("--skip-package", action="store_true")
    parser.add_argument("--skip-sim", action="store_true")
    parser.add_argument("--stop-after-sim", action="store_true",
                        help="do not create or upload anything")
    parser.add_argument("--verify-only", action="store_true",
                        help="only check the published release; no build, upload or change")
    parser.add_argument("--replace", action="store_true",
                        help="kept for compatibility; drafts are repaired automatically and "
                             "public releases stay immutable")
    parser.add_argument("--draft-only", action="store_true",
                        help="run the full publish path up to a verified DRAFT release, then stop; "
                             "the release stays a private draft and is never made public")
    parser.add_argument("--fail-first-upload", action="store_true",
                        help="test only: make the first upload attempt fail through a dead "
                             "proxy to prove the retry path")
    parser.add_argument("--retry-attempts", type=int, default=RetryPolicy.attempts)
    parser.add_argument("--retry-delay", type=float, default=RetryPolicy.first_delay,
                        help="first retry delay; doubles up to the maximum")
    parser.add_argument("--max-delay", type=float, default=RetryPolicy.max_delay)
    args = parser.parse_args(argv)
    if args.draft_only and args.stop_after_sim:
        parser.error("--draft-only and --stop-after-sim cannot be used together")

    try:
        version = (args.version or read_project_version()).strip()
        if not VERSION_PATTERN.fullmatch(version):
            raise ReleaseError("invalid version %r (expected MAJOR.MINOR.PATCH)" % version)
        repo = args.repo or repo_slug()
        policy = RetryPolicy(max(1, args.retry_attempts), max(1.0, args.retry_delay),
                             max(1.0, args.max_delay))
        tag = "v" + version
        dist = args.dist.resolve()
        android_out = (args.android_out or Path("%s-%s" % (DEFAULT_ANDROID_ROOT, version))).resolve()
        ue_root = Path(args.ue_root).resolve() if args.ue_root else default_ue_root()
        zen_cache = args.zen_cache or Path(DEFAULT_ZEN_CACHE)

        print("release %s  repo %s" % (tag, repo), flush=True)

        if args.verify_only:
            expected = verify_only_assets(version, dist, android_out)
            verify_published(repo, tag, expected, policy, ue_root=ue_root)
            verify_latest_release(repo, tag, policy, allow_older=True)
            print("RELEASE_ALL_OK  verified published release %s" % tag)
            return 0

        print_banner(version, "preflight")
        check_version_contract(version)
        print("PASS  config  ProjectVersion=%s StoreVersion=%s" % (version, android_versions()[1]))
        previous_store = check_store_version(version)
        if previous_store is not None:
            print("PASS  StoreVersion=%s is newer than %d in the previous release"
                  % (android_versions()[1], previous_store))
        if not args.stop_after_sim:
            # Fail before a two-hour build when the tag, tree or token is wrong.
            check_repository_state(version, policy)
            print("PASS  tree clean, tag %s on origin and at HEAD" % tag)
            check_github_access(repo, policy)

        if not args.skip_build:
            print_banner(version, "build")
            run_live(build_command(version, ue_root, dist), label="release build")
        else:
            print("SKIP  build")

        if not args.skip_package:
            print_banner(version, "package windows")
            run_live(windows_package_command(version, dist), label="Windows package")
            print_banner(version, "package android")
            run_live(android_package_command(version, android_out, ue_root, zen_cache),
                     label="Android package")
        else:
            print("SKIP  package")

        print_banner(version, "download size")
        run_live(download_size_command(version, dist, android_out), label="download size gate")

        from_version = args.sim_from or previous_version(version, stable_tags())
        print_banner(version, "delta package")
        delta_built = build_release_delta(version, from_version, dist)
        if delta_built:
            print("PASS  delta %s (%d changed, %d removed, %.1f MiB)"
                  % (delta_built["path"].name, delta_built["files"], delta_built["removed"],
                     delta_built["size"] / (1024.0 * 1024.0)))
        else:
            print("SKIP  delta")

        if not args.skip_sim:
            if not from_version:
                raise ReleaseError("no older stable tag found for the simulation; pass --sim-from")
            work = args.sim_work or Path("D:/WS2-Update-Sim-%s" % version)
            print_banner(version, "update simulation %s -> %s" % (from_version, version))
            run_live(sim_command(version, from_version, dist, android_out, work, args.sim_timeout),
                     label="update simulation")
        else:
            print("SKIP  update simulation")

        if args.stop_after_sim:
            print("STOP  after simulation; nothing uploaded")
            print("RELEASE_ALL_LOCAL_OK  local steps passed for %s (not published)" % tag)
            return 0

        print_banner(version, "preflight publish")
        # A build must not change a tracked file after the first clean check.
        check_repository_state(version, policy)
        print("PASS  tree still clean, tag %s unchanged" % tag)

        print_banner(version, "assets")
        assets = prepare_upload_assets(version, dist, android_out)
        print("PASS  %d assets prepared (%.1f MiB)"
              % (len(assets), sum(asset.size for asset in assets) / (1024.0 * 1024.0)))

        print_banner(version, "publish")
        publish_release_assets(
            repo, tag, version, assets, policy,
            fail_first=args.fail_first_upload, ue_root=ue_root,
            stop_at_draft=args.draft_only)
        if args.draft_only:
            print("RELEASE_ALL_DRAFT_OK  %s verified as a private draft, not published (%d assets)"
                  % (tag, len(assets)))
            return 0
        print("RELEASE_ALL_OK  %s verified and public (%d assets)" % (tag, len(assets)))
        return 0
    except ReleaseError as error:
        print("RELEASE_ALL_FAILED: %s" % error, file=sys.stderr)
        return 1
    except KeyboardInterrupt:
        print("RELEASE_ALL_FAILED: stopped by user", file=sys.stderr)
        return 130


if __name__ == "__main__":
    raise SystemExit(main())
