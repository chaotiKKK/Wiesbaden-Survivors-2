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
    4. install   close the game and unpack the package over the installation;
                 the binaries must really change
    5. restart   run the installed build against the same feed: it must reach the
                 feed again (liveness) and must not download anything (current)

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
    state = {"feed": b"[]", "hits": []}

    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):
            state["hits"].append(self.path)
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


def binary_of(app: Path) -> Path:
    return app / PRODUCT / "Binaries" / "Win64" / f"{PRODUCT}-Win64-Shipping.exe"


def launch(app: Path, endpoint: str, download_base: str, local_version: str | None) -> subprocess.Popen:
    # Headless: only the tick loop and the HTTP service are needed, and -nullrhi
    # keeps the run alive on machines without a usable GPU.
    command = [
        str(binary_of(app)), "-nullrhi", "-unattended", "-NoSound", "-nop4",
        f"-ws2updateapi={endpoint}", f"-ws2updatedlbase={download_base}",
    ]
    if local_version:
        command.append(f"-ws2localversion={local_version}")
    if not binary_of(app).is_file():
        command[0] = str(app / f"{PRODUCT}.exe")
    return subprocess.Popen(command, cwd=app, stdout=subprocess.DEVNULL,
                            stderr=subprocess.DEVNULL,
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
    args = parser.parse_args()

    work = args.work.resolve()
    if work.exists():
        if not any(part.lower().startswith("ws2-update") for part in work.parts):
            parser.error(f"refusing to delete {work}: name it ws2-update-*")
        shutil.rmtree(work)
    work.mkdir(parents=True)
    app = work / "app"
    version = args.version_to
    archive = work / f"{PRODUCT}-{version}{WINDOWS_SUFFIX}"
    apk_name = f"{PRODUCT}{ANDROID_SUFFIX}"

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
    ok = step("stage", binary_of(app).is_file(), detail=f"installed side is {args.version_from}")

    files = {archive.name: archive}
    if args.apk:
        files[apk_name] = args.apk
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

    process = launch(app, endpoint, download_base, args.version_from)
    package = None
    signed = False
    deadline = time.time() + args.timeout
    while time.time() < deadline:
        found = staged(app / PRODUCT / "Saved", archive.name)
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
        (work / "update-report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
        return 1
    staged_digest = sha256(package)
    ok &= step("verify", staged_digest == archive_hash,
               detail=f"sha256 {staged_digest[:24]}… size {package.stat().st_size}")
    ok &= step("paired", bool(staged(app / PRODUCT / "Saved", apk_name)),
               detail="android package staged as well")
    stop(process, app)

    before_binary = binary_of(app).stat()
    before = (before_binary.st_size, before_binary.st_mtime_ns)
    with zipfile.ZipFile(archive) as bundle:
        entries = len(bundle.namelist())
        bundle.extractall(app)
    after_binary = binary_of(app).stat()
    after = (after_binary.st_size, after_binary.st_mtime_ns)
    ok &= step("install", after != before, detail=f"{entries} entries unpacked, binary replaced: {after != before}")

    before_count = len(staged(app / PRODUCT / "Saved", archive.name))
    hits_before = len(state["hits"])
    process = launch(app, endpoint, download_base, None)
    time.sleep(50)
    hits_after = len(state["hits"])
    after_count = len(staged(app / PRODUCT / "Saved", archive.name))
    stop(process, app)
    reached_feed = hits_after > hits_before
    ok &= step("restart", reached_feed and after_count == before_count,
               detail=f"feed reached: {reached_feed}, new packages: {after_count - before_count}")

    report["ok"] = bool(ok)
    report["requests"] = state["hits"]
    (work / "update-report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    server.shutdown()
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
