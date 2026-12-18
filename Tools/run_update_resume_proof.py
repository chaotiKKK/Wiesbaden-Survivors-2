"""Headless proof for Windows delta updates, resume and background retry.

Runs the real editor game target against a loopback update feed.  No source
file is modified and nothing outside the temporary work folder is touched.

Scenario ``resume``:
  1. The feed offers a full pair (zip + apk) and a smaller Windows delta for
     the installed base version.  The service must pick the delta.
  2. The first delta response is cut after about a third of the file.
  3. The service keeps the partial file, waits for the background retry and
     continues with ``Range: bytes=<offset>-``; the server answers 206.
  4. The verified delta is staged, the helper script is written next to it,
     and applying it changes the target payload and removes the old file.

Scenario ``ignore-range``:
  The server ignores ``Range`` on the retry and answers 200 with the full
  file.  The service must discard the partial file, restart once without a
  range header and still verify the delta.

Usage::

    python Tools/run_update_resume_proof.py \
        --editor D:/Epic-Unreal/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe \
        --project D:/WS2-FamilyFriendsBeta-1.1.23/WiesbadenSurvivors2.uproject \
        --from 1.1.0 --to 1.2.0
"""

from __future__ import annotations

import argparse
import hashlib
import json
import shutil
import socket
import subprocess
import sys
import tempfile
import threading
import time
import zipfile
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS))
import package_windows_delta as delta_pkg  # noqa: E402

PRODUCT = "WiesbadenSurvivors2"
GITHUB = "https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases"


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for block in iter(lambda: handle.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def deterministic_bytes(seed: int, size: int) -> bytes:
    chunks = []
    index = 0
    while sum(len(chunk) for chunk in chunks) < size:
        chunks.append(hashlib.sha256(f"{seed}:{index}".encode()).digest())
        index += 1
    return b"".join(chunks)[:size]


def build_fixture_releases(root: Path, base_version: str, target_version: str):
    base = root / ("Release-" + base_version)
    target = root / ("Release-" + target_version)
    shared = deterministic_bytes(1, 600_000)
    old_game = deterministic_bytes(2, 800_000)
    new_game = deterministic_bytes(3, 850_000)
    new_file = deterministic_bytes(4, 150_000)
    old_extra = deterministic_bytes(5, 40_000)
    for folder, files in (
        (base, {
            "Windows/shared.bin": shared,
            "Windows/Game.bin": old_game,
            "Windows/old.bin": old_extra,
            "Windows/WiesbadenSurvivors2.exe": b"fake-launcher",
            "LAN_Play.ps1": b"helper",
        }),
        (target, {
            "Windows/shared.bin": shared,
            "Windows/Game.bin": new_game,
            "Windows/new.bin": new_file,
            "Windows/WiesbadenSurvivors2.exe": b"fake-launcher",
            "LAN_Play.ps1": b"helper",
        }),
    ):
        for name, data in files.items():
            path = folder / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
    delta_zip = root / delta_pkg.delta_asset_name(base_version, target_version)
    delta_result = delta_pkg.build_delta(base, target, base_version, target_version, delta_zip)
    full_zip = root / f"{PRODUCT}-{target_version}-Windows-x64.zip"
    with zipfile.ZipFile(full_zip, "w", zipfile.ZIP_DEFLATED, compresslevel=6) as archive:
        for path in sorted(target.rglob("*")):
            if path.is_file():
                archive.write(path, f"Release-{target_version}/" + path.relative_to(target).as_posix())
    apk = root / f"{PRODUCT}-{target_version}-Android-arm64.apk"
    apk.write_bytes(b"fake-apk-" + deterministic_bytes(6, 4096))
    return {
        "base": base,
        "target": target,
        "delta": delta_zip,
        "delta_result": delta_result,
        "full": full_zip,
        "apk": apk,
        "version_from": base_version,
        "version_to": target_version,
    }


class UpdateServer:
    """Loopback feed with controllable truncation and Range behaviour."""

    def __init__(self, files: dict[str, Path], feed: bytes, delta_name: str, mode: str):
        self.files = files
        self.feed = feed
        self.delta_name = delta_name
        self.mode = mode
        self.hits: list[dict] = []
        self.delta_requests = 0
        self.lock = threading.Lock()
        self.cut_bytes = 0
        outer = self

        class Handler(BaseHTTPRequestHandler):
            protocol_version = "HTTP/1.0"

            def do_GET(self):
                path_name = self.path.rsplit("/", 1)[-1]
                range_header = self.headers.get("Range", "")
                if self.path.endswith("/releases"):
                    self.respond_bytes(200, outer.feed, {}, extra_headers={
                        "Content-Type": "application/json"})
                    with outer.lock:
                        outer.hits.append({"path": self.path, "range": range_header, "status": 200,
                                           "sent": len(outer.feed)})
                    return
                target = outer.files.get(path_name)
                if target is None:
                    self.respond_bytes(404, b"", {})
                    with outer.lock:
                        outer.hits.append({"path": self.path, "range": range_header, "status": 404, "sent": 0})
                    return
                total = target.stat().st_size
                record = {"path": self.path, "range": range_header, "status": 0, "sent": 0}
                try:
                    if path_name == outer.delta_name:
                        with outer.lock:
                            outer.delta_requests += 1
                            request_number = outer.delta_requests
                        if request_number == 1:
                            cut = max(1, total // 3)
                            outer.cut_bytes = cut
                            record["status"] = 200
                            record["sent"] = cut
                            record["truncated"] = True
                            self.send_response(200)
                            self.send_header("Content-Type", "application/octet-stream")
                            self.send_header("Content-Length", str(total))
                            self.end_headers()
                            with target.open("rb") as stream:
                                self.wfile.write(stream.read(cut))
                            self.wfile.flush()
                            try:
                                self.connection.shutdown(socket.SHUT_RDWR)
                            except OSError:
                                pass
                            self.close_connection = True
                            return
                        if range_header:
                            if outer.mode == "ignore-range":
                                record["status"] = 200
                                record["sent"] = total
                                record["ignored_range"] = True
                                self.respond_file(target, 200, None, None, total)
                                return
                            start = parse_range(range_header)
                            if start is not None and 0 <= start < total:
                                length = total - start
                                record["status"] = 206
                                record["sent"] = length
                                record["range_start"] = start
                                self.respond_file(target, 206, start, total, length)
                                return
                            record["status"] = 416
                            self.send_response(416)
                            self.send_header("Content-Range", f"bytes */{total}")
                            self.send_header("Content-Length", "0")
                            self.end_headers()
                            return
                    record["status"] = 200
                    record["sent"] = total
                    self.respond_file(target, 200, None, None, total)
                finally:
                    with outer.lock:
                        outer.hits.append(record)

            def respond_file(self, target, status, start, total, length):
                self.send_response(status)
                self.send_header("Content-Type", "application/octet-stream")
                self.send_header("Content-Length", str(length))
                if status == 206:
                    self.send_header("Content-Range", f"bytes {start}-{total - 1}/{total}")
                self.end_headers()
                with target.open("rb") as stream:
                    if start:
                        stream.seek(start)
                    remaining = length
                    while remaining > 0:
                        chunk = stream.read(min(1 << 16, remaining))
                        if not chunk:
                            break
                        self.wfile.write(chunk)
                        remaining -= len(chunk)

            def respond_bytes(self, status, data, headers, extra_headers=None):
                self.send_response(status)
                self.send_header("Content-Length", str(len(data)))
                for key, value in headers.items():
                    self.send_header(key, value)
                for key, value in (extra_headers or {}).items():
                    self.send_header(key, value)
                self.end_headers()
                if data:
                    self.wfile.write(data)

            def log_message(self, *args):
                pass

        class QuietServer(ThreadingHTTPServer):
            daemon_threads = True

            def handle_error(self, request, client_address):
                # The client intentionally drops the connection after a cut or
                # when a test stops the game; do not print that as an error.
                pass

        self.server = QuietServer(("127.0.0.1", 0), Handler)
        self.thread = threading.Thread(target=self.server.serve_forever, daemon=True)
        self.thread.start()

    @property
    def port(self) -> int:
        return self.server.server_port

    def close(self):
        self.server.shutdown()
        self.server.server_close()


def parse_range(header: str):
    if not header.startswith("bytes="):
        return None
    first = header[6:].split("-", 1)[0].strip()
    return int(first) if first.isdigit() else None


def update_lines(log_path: Path) -> list[str]:
    if not log_path.exists():
        return []
    text = log_path.read_text(encoding="utf-8", errors="replace")
    return [line.strip() for line in text.splitlines() if "WS2 UPDATE" in line]


def stop_process(process: subprocess.Popen):
    if process.poll() is not None:
        return
    subprocess.run(["taskkill", "/F", "/T", "/PID", str(process.pid)],
                   capture_output=True, text=True, errors="replace")
    try:
        process.wait(timeout=30)
    except subprocess.TimeoutExpired:
        process.kill()
    time.sleep(2)


def run_scenario(editor: Path, project: Path, fixture: dict, work: Path, mode: str, timeout: float):
    version_from = fixture["version_from"]
    version_to = fixture["version_to"]
    delta_path: Path = fixture["delta"]
    full_path: Path = fixture["full"]
    apk_path: Path = fixture["apk"]
    delta_name = delta_path.name
    full_name = full_path.name
    apk_name = apk_path.name
    files = {delta_name: delta_path, full_name: full_path, apk_name: apk_path}
    download_base_placeholder = ""
    feed_assets = []
    # Bind the server first to know its port, then build the feed.
    server_placeholder = None
    # Build feed after server port is known: use a tiny temporary server-less
    # URL via a first server instance; simpler: create server with empty feed
    # and set its feed/port-dependent data after start.
    server = UpdateServer(files, b"[]", delta_name, mode)
    download_base = f"http://127.0.0.1:{server.port}/download/v{version_to}/"
    feed_assets = [
        {"name": name, "browser_download_url": download_base + name,
         "digest": "sha256:" + sha256_file(path), "size": path.stat().st_size}
        for name, path in ((full_name, full_path), (apk_name, apk_path), (delta_name, delta_path))
    ]
    server.feed = json.dumps([{
        "tag_name": "v" + version_to,
        "html_url": f"{GITHUB}/tag/v{version_to}",
        "draft": False,
        "name": "WS2 " + version_to,
        "assets": feed_assets,
    }]).encode("utf-8")
    endpoint = f"http://127.0.0.1:{server.port}/releases"
    user_dir = work / "user" / "ProjectUserDir"
    user_dir.mkdir(parents=True, exist_ok=True)
    updates_dir = user_dir / "Saved" / "PersistentDownloadDir" / "Updates"
    if updates_dir.exists():
        shutil.rmtree(updates_dir)
    log_path = work / "game.log"
    if log_path.exists():
        log_path.unlink()
    switches = [
        "-nullrhi", "-unattended", "-NoSound", "-nop4", "-ForceLogFlush",
        "-log", "-stdout", "-FullStdOutLogOutput", f"-abslog={log_path}",
        f"-ws2updateapi={endpoint}", f"-ws2updatedlbase={download_base}",
        f"-ws2localversion={version_from}", f"-UserDir={user_dir}",
    ]
    process = subprocess.Popen(
        [str(editor), str(project), "-game", *switches], cwd=str(project.parent),
        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
        creationflags=subprocess.CREATE_NO_WINDOW)
    staged = updates_dir / delta_name
    verified_line = ""
    deadline = time.time() + timeout
    try:
        while time.time() < deadline:
            lines = update_lines(log_path)
            if any("package result=verified" in line for line in lines):
                verified_line = next(line for line in lines if "package result=verified" in line)
                break
            if any("package result=unavailable" in line or "retries-exhausted" in line for line in lines):
                break
            if process.poll() is not None:
                time.sleep(1)
                break
            time.sleep(1)
    finally:
        stop_process(process)
    time.sleep(1)
    lines = update_lines(log_path)
    report = {
        "mode": mode,
        "endpoint": endpoint,
        "download_base": download_base,
        "assets": [{"name": a["name"], "size": a["size"], "digest": a["digest"]} for a in feed_assets],
    }
    checks = []

    def check(name, condition, detail=""):
        checks.append({"check": name, "ok": bool(condition), "detail": detail})
        print(("PASS " if condition else "FAIL ") + name + (" " + detail if detail else ""), flush=True)
        return bool(condition)

    def has_line(fragment):
        return any(fragment in line for line in lines)

    server.close()
    hits = server.hits
    delta_hits = [hit for hit in hits if hit["path"].endswith("/" + delta_name)]
    full_hits = [hit for hit in hits if hit["path"].endswith("/" + full_name)]
    apk_hits = [hit for hit in hits if hit["path"].endswith("/" + apk_name)]
    report["requests"] = [
        {"path": hit["path"], "range": hit["range"], "status": hit["status"], "sent": hit["sent"]}
        for hit in hits
    ]
    report["update_log"] = lines
    report["staged_present"] = staged.is_file()
    report["staged_digest"] = sha256_file(staged) if staged.is_file() else ""
    report["expected_digest"] = sha256_file(delta_path)
    report["checks"] = checks

    check("feed-requested", any(hit["path"].endswith("/releases") for hit in hits))
    check("delta-selected", bool(delta_hits) and not full_hits and not apk_hits,
          f"delta={len(delta_hits)} full={len(full_hits)} apk={len(apk_hits)}")
    check("delta-log-start", has_line("download start") and f"target={delta_name}" in "\n".join(lines)
          and "delta=1" in "\n".join(lines))
    check("interrupted-partial-kept", has_line("download interrupted") and "retry_attempt=1" in "\n".join(lines))
    check("background-retry", has_line("retry target=" + delta_name))
    if mode == "resume":
        check("first-response-truncated", bool(delta_hits) and delta_hits[0].get("truncated", False)
              and delta_hits[0]["sent"] == server.cut_bytes)
        resumed_hits = [hit for hit in delta_hits if hit["status"] == 206]
        check("range-request-sent", bool(resumed_hits)
              and resumed_hits[0]["range"] == f"bytes={server.cut_bytes}-",
              resumed_hits[0]["range"] if resumed_hits else "no 206 request")
        check("resume-offset-log", f"resume={server.cut_bytes}" in "\n".join(lines),
              f"cut={server.cut_bytes}")
        check("verified-delta", verified_line != "" and "source=delta" in verified_line and "resumed=1" in verified_line,
              verified_line)
    else:
        check("ignored-range-fallback", has_line("resume fallback=fresh") and "reason=ignored" in "\n".join(lines))
        fresh_hits = [hit for hit in delta_hits if hit["status"] == 200 and not hit.get("truncated", False)]
        check("fresh-restart-without-range", bool(fresh_hits) and fresh_hits[-1]["range"] == "",
              str(len(fresh_hits)) + " complete 200 response(s)")
        check("verified-after-fallback", verified_line != "" and "source=delta" in verified_line,
              verified_line)
    check("staged-package-verified", staged.is_file()
          and staged.stat().st_size == delta_path.stat().st_size
          and sha256_file(staged) == sha256_file(delta_path),
          f"size={staged.stat().st_size if staged.is_file() else 0}")
    check("no-partial-left", not (updates_dir / (delta_name + ".part")).exists())

    helper = updates_dir / "Apply-WS2Update.ps1"
    check("helper-written", helper.is_file() and "WS2_DELTA_APPLIED" in helper.read_text(encoding="utf-8", errors="replace"))
    report["helper_present"] = helper.is_file()
    if mode == "resume" and staged.is_file() and helper.is_file():
        install = work / "fake-install"
        if install.exists():
            shutil.rmtree(install)
        shutil.copytree(fixture["base"], install)
        base_files = delta_pkg.runtime_files(fixture["base"])
        (install / "SHA256SUMS.txt").write_bytes(delta_pkg.manifest_bytes(fixture["base"], base_files))
        apply_result = subprocess.run(
            ["powershell.exe", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", str(helper),
             "-DeltaZip", str(staged), "-InstallDir", str(install)],
            capture_output=True, text=True, timeout=180)
        apply_ok = apply_result.returncode == 0 and "WS2_DELTA_APPLIED" in apply_result.stdout
        check("delta-applies-to-base", apply_ok, apply_result.stdout.strip().splitlines()[-1]
              if apply_result.stdout.strip() else apply_result.stderr.strip()[-200:])
        target_frontend = fixture["target"]
        payload_matches = all(
            (install / name).read_bytes() == (target_frontend / name).read_bytes()
            for name in delta_pkg.runtime_files(target_frontend)
        )
        check("target-files-match", payload_matches and not (install / "Windows/old.bin").exists())
        report["apply_stdout"] = apply_result.stdout.strip().splitlines()[-3:]
    report["ok"] = all(item["ok"] for item in checks)
    return report


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--editor", type=Path, required=True)
    parser.add_argument("--project", type=Path, required=True)
    parser.add_argument("--from", dest="version_from", default="1.1.0")
    parser.add_argument("--to", dest="version_to", default="1.2.0")
    parser.add_argument("--work", type=Path, help="work folder (default: a ws2-update-proof-* temp folder)")
    parser.add_argument("--report", type=Path, help="write the JSON report here")
    parser.add_argument("--timeout", type=float, default=150.0)
    parser.add_argument("--only", choices=["resume", "ignore-range"], help="run one scenario")
    parser.add_argument("--keep", action="store_true", help="keep the temporary work folder")
    args = parser.parse_args()

    if not args.editor.is_file():
        parser.error(f"editor not found: {args.editor}")
    if not args.project.is_file():
        parser.error(f"project not found: {args.project}")
    if args.work:
        work = args.work.resolve()
        if work.exists():
            if not any(part.lower().startswith("ws2-update") for part in work.parts):
                parser.error(f"refusing to delete {work}: name it ws2-update-*")
            shutil.rmtree(work)
        work.mkdir(parents=True)
    else:
        work = Path(tempfile.mkdtemp(prefix="ws2-update-proof-"))
    fixture = build_fixture_releases(work / "fixtures", args.version_from, args.version_to)
    modes = [args.only] if args.only else ["resume", "ignore-range"]
    reports = {}
    ok = True
    for mode in modes:
        print(f"=== scenario {mode} ===", flush=True)
        scenario_work = work / mode
        scenario_work.mkdir(parents=True, exist_ok=True)
        result = run_scenario(args.editor, args.project, fixture, scenario_work, mode, args.timeout)
        reports[mode] = result
        ok = ok and result["ok"]
        for line in result["update_log"]:
            print("  " + line, flush=True)
    summary = {
        "ok": ok,
        "from": args.version_from,
        "to": args.version_to,
        "delta": {"name": fixture["delta"].name, "size": fixture["delta"].stat().st_size,
                  "sha256": sha256_file(fixture["delta"]),
                  "files": fixture["delta_result"]["files"],
                  "removed": fixture["delta_result"]["removed"]},
        "full": {"name": fixture["full"].name, "size": fixture["full"].stat().st_size},
        "scenarios": reports,
    }
    if args.report:
        args.report.parent.mkdir(parents=True, exist_ok=True)
        args.report.write_text(json.dumps(summary, indent=2, ensure_ascii=False), encoding="utf-8")
    print("UPDATE_RESUME_PROOF_" + ("OK" if ok else "FAILED"), flush=True)
    if not args.keep and not args.work:
        shutil.rmtree(work, ignore_errors=True)
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
