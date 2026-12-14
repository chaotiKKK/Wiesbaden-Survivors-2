"""Rehearse the full update cycle against the real packaged build.

The shipped updater talks to github.com, so a normal run can never download
locally. This tool closes that gap without weakening the shipped check: it
serves a loopback feed and uses two documented test switches.

    -ws2updateapi=<url>      release list endpoint (already used by the QA runs)
    -ws2updatedlbase=<url>   download root for the rehearsal; rejected unless it
                             is https or loopback
    -ws2localversion=<ver>   play the older side of the update (test only)

The feed must offer both platforms, because the shipped build asks for paired
packages (bDownloadPairedUpdates=True): a Windows zip and the Android APK.

Steps, each asserted and written to update-report.json:

    1. stage     copy the packaged build into a sandbox
    2. check     old version against a newer feed: the real service parses the
                 GitHub payload, compares versions and starts the download
    3. download  wait for the staged package, verify size and SHA-256 as the
                 game does
    4. paired    the feed must offer the versioned APK as well; a Windows game
                 proves that it accepted the pair by downloading the zip
    5. install   close the game and unpack the package over the installation;
                 the files must be rewritten (a rehearsal uses the same build
                 on both sides, so the bytes can stay the same)
    6. restart   run the installed build against the same feed: it must reach the
                 feed again (liveness) and must not download anything (current)

A Shipping build writes no log, so --editor <UnrealEditor-Cmd.exe> with
--project <uproject> runs the same service with full logging. That mode is a
diagnostic: it skips install and restart, because the editor has no packaged
binaries to replace.

Usage:

    py -3 Tools/update_cycle_sim.py \
        --install D:/WS2-1.1.6-Build2/Release-1.1.6/Windows \
        --apk D:/WS2-Android-1.1.6/WiesbadenSurvivors2-Android-arm64.apk \
        --work D:/WS2-Update-Sim --from 1.1.5 --to 1.1.6
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import shutil
import subprocess
import threading
import time
import zipfile
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path

PRODUCT = "WiesbadenSurvivors2"
GITHUB = "https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases"
WINDOWS_SUFFIX = "-Windows-x64.zip"
ANDROID_SUFFIX = "-Android-arm64.apk"


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def serve(files: dict[str, Path]) -> tuple[HTTPServer, dict]:
    state = {"feed": b"[]", "hits": [], "agents": []}

    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):
            state["hits"].append(self.path)
            state["agents"].append(self.headers.get("User-Agent", ""))
            if self.path.endswith("/releases"):
                body = state["feed"]
                self.send_response(200)
                self.send_header("Content-Type", "application/json")
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)
                return
            target = files.get(self.path.rsplit("/", 1)[-1])
            if target is not None:
                self.send_response(200)
                self.send_header("Content-Type", "application/octet-stream")
                self.send_header("Content-Length", str(target.stat().st_size))
                self.end_headers()
                with target.open("rb") as stream:
                    shutil.copyfileobj(stream, self.wfile, 1 << 20)
                return
            self.send_response(404)
            self.end_headers()

        def log_message(self, *args):
            pass

    server = HTTPServer(("127.0.0.1", 0), Handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    return server, state


def staged(root: Path, name: str) -> list[Path]:
    return [p for p in root.rglob(name) if p.is_file()] if root.exists() else []


def update_lines(log_path: Path) -> list[str]:
    """The updater's own log lines, to prove why a check or download stopped."""
    if not log_path.exists():
        return []
    text = log_path.read_text(encoding="utf-8", errors="replace")
    return [line.strip() for line in text.splitlines() if "WS2 UPDATE" in line]


def binary_of(app: Path) -> Path:
    return app / PRODUCT / "Binaries" / "Win64" / f"{PRODUCT}-Win64-Shipping.exe"


def launch(app: Path, endpoint: str, download_base: str, local_version: str | None,
           log_path: Path, editor: Path | None = None,
           project: Path | None = None,
           user_dir: Path | None = None) -> subprocess.Popen:
    # Headless: only the tick loop and the HTTP service are needed, and -nullrhi
    # keeps the run alive on machines without a usable GPU. The game log is kept
    # so a failed check can be explained from its own lines.
    # The editor mode (editor + -game) exists because a Shipping build writes no
    # log at all: the same C++ service then runs with full logging.
    switches = [
        "-nullrhi", "-unattended", "-NoSound", "-nop4",
        "-log", "-stdout", "-FullStdOutLogOutput", f"-abslog={log_path}",
        f"-ws2updateapi={endpoint}", f"-ws2updatedlbase={download_base}",
    ]
    if user_dir is not None:
        # UE 5.9 derives ProjectPersistentDownloadDir from ProjectSavedDir,
        # which follows -UserDir on Windows. LOCALAPPDATA alone does not move it.
        user_dir.mkdir(parents=True, exist_ok=True)
        switches.append(f"-UserDir={user_dir}")
    if local_version:
        switches.append(f"-ws2localversion={local_version}")
    if editor and project:
        command = [str(editor), str(project), "-game", *switches]
        working = project.parent
    else:
        command = [str(binary_of(app)), *switches]
        working = app
        if not binary_of(app).is_file():
            command[0] = str(app / f"{PRODUCT}.exe")
    stream = log_path.open("ab")
    return subprocess.Popen(command, cwd=working, stdout=stream,
                            stderr=subprocess.STDOUT,
                            creationflags=subprocess.CREATE_NO_WINDOW)


def sandbox_pids(app: Path) -> list[int]:
    """Only processes whose image lives in this sandbox, never the user's game."""
    script = ("Get-CimInstance Win32_Process -Filter \"name='%s-Win64-Shipping.exe'\" | "
              "Where-Object { $_.ExecutablePath -like '%s*' } | "
              "Select-Object -ExpandProperty ProcessId" % (PRODUCT, str(app).replace("'", "''")))
    result = subprocess.run(["powershell.exe", "-NoProfile", "-Command", script],
                            capture_output=True, text=True, errors="replace")
    return [int(line) for line in result.stdout.split() if line.strip().isdigit()]


def stop(process: subprocess.Popen, app: Path) -> None:
    # Collect the sandbox PIDs before the parent dies, then stop both the launcher
    # tree and its Shipping child.
    for pid in sandbox_pids(app):
        subprocess.run(["taskkill", "/F", "/PID", str(pid)], capture_output=True,
                       text=True, errors="replace")
    subprocess.run(["taskkill", "/F", "/T", "/PID", str(process.pid)], capture_output=True,
                   text=True, errors="replace")
    try:
        process.wait(timeout=30)
    except subprocess.TimeoutExpired:
        process.kill()
    time.sleep(2)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--install", type=Path, required=True, help="staged Shipping folder")
    parser.add_argument("--apk", type=Path, help="Android APK served as the paired package")
    parser.add_argument("--work", type=Path, required=True)
    parser.add_argument("--from", dest="version_from", default="1.1.5")
    parser.add_argument("--to", dest="version_to", default="1.1.6")
    parser.add_argument("--timeout", type=float, default=420.0)
    parser.add_argument("--editor", type=Path, help="UnrealEditor-Cmd.exe; runs the project as a game")
    parser.add_argument("--project", type=Path, help=".uproject for --editor")
    args = parser.parse_args()

    work = args.work.resolve()
    if work.exists():
        if not any(part.lower().startswith("ws2-update") for part in work.parts):
            parser.error(f"refusing to delete {work}: name it ws2-update-*")
        shutil.rmtree(work)
    work.mkdir(parents=True)
    app = work / "app"
    user_dir = work / "user" / "ProjectUserDir"
    version = args.version_to
    archive = work / f"{PRODUCT}-{version}{WINDOWS_SUFFIX}"
    # Releases publish the APK with the version in the name, like the zip; the
    # build folder only holds the unversioned output.
    apk_name = f"{PRODUCT}-{version}{ANDROID_SUFFIX}"

    # A package left in the isolated update folder would be reused instead of
    # downloaded, so every run starts without one. Never touch the real cache.
    update_cache = user_dir / "Saved" / \
        "PersistentDownloadDir" / "Updates"
    for stale in (update_cache / archive.name, update_cache / apk_name):
        if stale.exists():
            stale.unlink()

    report = {"version_before": args.version_from, "version_after": version,
              "steps": [], "ok": False}

    def step(name: str, ok: bool, **fields) -> bool:
        report["steps"].append({"step": name, "ok": bool(ok), **fields})
        print(("PASS " if ok else "FAIL ") + name + " " + str(fields.get("detail", "")), flush=True)
        return ok

    print("packing", archive, flush=True)
    with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED, compresslevel=6) as bundle:
        for item in args.install.rglob("*"):
            if item.is_file() and "Saved" not in item.relative_to(args.install).parts:
                bundle.write(item, item.relative_to(args.install))
    archive_hash, archive_size = sha256(archive), archive.stat().st_size
    print("staging", args.install, "->", app, flush=True)
    shutil.copytree(args.install, app)
    ok = step("stage", binary_of(app).is_file(),
              detail=f"packaged build plays {args.version_from} (test override)")

    files = {archive.name: archive}
    if args.apk:
        files[apk_name] = args.apk
    # A packaged game writes saved data either beside the build or under the
    # per-user folder. Both places count as "staged by the game".
    local_saved = update_cache.parent.parent
    editor_mode = bool(args.editor and args.project)
    search_roots = [app / PRODUCT / "Saved", local_saved]
    if editor_mode:
        search_roots.append(args.project.resolve().parent / "Saved")
    run_start = time.time()
    log_path = work / "game.log"

    def staged_any(name: str) -> list[Path]:
        found: list[Path] = []
        for root in search_roots:
            for item in staged(root, name):
                if item.stat().st_mtime >= run_start - 60:
                    found.append(item)
        return found

    server, state = serve(files)
    port = server.server_port
    download_base = f"http://127.0.0.1:{port}/download/v{version}/"
    assets = [{"name": name,
               "browser_download_url": download_base + name,
               "digest": "sha256:" + sha256(path),
               "size": path.stat().st_size} for name, path in files.items()]
    state["feed"] = json.dumps([{
        "tag_name": "v" + version,
        "html_url": f"{GITHUB}/tag/v{version}",
        "draft": False,
        "name": f"WS2 {version}",
        "assets": assets,
    }]).encode()
    endpoint = f"http://127.0.0.1:{port}/releases"
    report["feed"] = {"endpoint": endpoint, "download_base": download_base,
                      "assets": [{"name": a["name"], "size": a["size"]} for a in assets]}
    (work / "feed.json").write_bytes(state["feed"])

    def start(local_version: str | None) -> subprocess.Popen:
        return launch(app, endpoint, download_base, local_version, log_path,
                      args.editor, args.project, user_dir)

    process = start(args.version_from)
    package = None
    signed = False
    deadline = time.time() + args.timeout
    while time.time() < deadline:
        found = staged_any(archive.name)
        if found:
            package = found[0]
            if package.stat().st_size == archive_size:
                break
        signed = signed or any(h.endswith("/" + archive.name) for h in state["hits"])
        time.sleep(2)
    # A release is only accepted when its package is actually requested.
    ok &= step("check", "/releases" in state["hits"] and (signed or package is not None),
               detail=f"{len(state['hits'])} requests, package requested: {signed or package is not None}")
    ok &= step("download", package is not None,
               detail=str(package) if package else "no staged package appeared")
    if package is None:
        stop(process, app)
        report["requests"] = state["hits"]
        report["agents"] = state["agents"]
        report["game_log"] = str(log_path)
        for hit, agent in zip(state["hits"], state["agents"]):
            print(f"  request {hit} user-agent={agent}", flush=True)
        lines = update_lines(log_path)
        report["update_log"] = lines[-12:]
        print("GAME UPDATE LOG:", flush=True)
        for line in lines[-12:]:
            print("  " + line, flush=True)
        (work / "update-report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
        return 1
    staged_digest = sha256(package)
    ok &= step("verify", staged_digest == archive_hash,
               detail=f"sha256 {staged_digest} size {package.stat().st_size}")
    # The shipped rule only accepts a release that offers both packages, and a
    # Windows game downloads only the Windows zip. So the proof is: the feed
    # offers the versioned APK, and the game downloaded the zip (it would stay
    # quiet otherwise).
    apk_asset = next((a for a in assets if a["name"] == apk_name), None)
    ok &= step("paired", apk_asset is not None and "sha256:" + sha256(files[apk_name]) in state["feed"].decode(),
               detail=f"feed offers {apk_name}, android download not expected on Windows")
    stop(process, app)

    if editor_mode:
        print("SKIP install/restart: the editor runs from the project, no packaged binaries to replace", flush=True)
    else:
        before_binary = binary_of(app).stat()
        before = (before_binary.st_size, before_binary.st_mtime_ns)
        with zipfile.ZipFile(archive) as bundle:
            entries = len(bundle.namelist())
            bundle.extractall(app)
        after_binary = binary_of(app).stat()
        after = (after_binary.st_size, after_binary.st_mtime_ns)
        ok &= step("install", after != before,
                   detail=f"{entries} entries unpacked, binary rewritten: {after != before} "
                          f"(same {version} build on both sides)")

        zip_hits_before = sum(1 for hit in state["hits"] if hit.endswith("/" + archive.name))
        hits_before = len(state["hits"])
        process = start(None)
        time.sleep(50)
        hits_after = len(state["hits"])
        zip_hits_after = sum(1 for hit in state["hits"] if hit.endswith("/" + archive.name))
        stop(process, app)
        reached_feed = hits_after > hits_before
        # A file count cannot see a second download: it overwrites the same name.
        # The request count can.
        ok &= step("restart", reached_feed and zip_hits_after == zip_hits_before,
                   detail=f"feed reached: {reached_feed}, new download requests: {zip_hits_after - zip_hits_before}")

    # Editor mode only diagnoses: it cannot run install and restart, so the
    # cycle is not complete and must never look green.
    report["complete"] = not editor_mode
    report["ok"] = bool(ok) and not editor_mode
    if editor_mode:
        print("DIAGNOSTIC ONLY: editor mode skips install and restart", flush=True)
    report["requests"] = state["hits"]
    report["update_log"] = update_lines(log_path)[-12:]
    for line in report["update_log"]:
        print("  " + line, flush=True)
    (work / "update-report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    server.shutdown()
    return 0 if (ok and not editor_mode) else 1


if __name__ == "__main__":
    raise SystemExit(main())
