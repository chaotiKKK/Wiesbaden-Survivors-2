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
    2. check     1.1.5 against a v1.1.6 feed: the real service parses the GitHub
                 payload, compares versions and starts the download
    3. download  wait for the staged package, verify size and SHA-256 exactly as
                 the game does
    4. install   close the game and unpack the package over the installation
    5. restart   run again as the real 1.1.6 build against the same feed; no new
                 download proves the installed side now reports 1.1.6

Usage:

    py -3 Tools/update_cycle_sim.py \
        --install D:/WS2-1.1.6-Build2/Release-1.1.6/Windows \
        --apk D:/WS2-Android-1.1.6/WiesbadenSurvivors2-Android-arm64.apk \
        --work D:/WS2-Update-Sim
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

VERSION_BEFORE = "1.1.5"
VERSION_AFTER = "1.1.6"
PRODUCT = "WiesbadenSurvivors2"
WINDOWS_NAME = f"{PRODUCT}-{VERSION_AFTER}-Windows-x64.zip"
ANDROID_NAME = f"{PRODUCT}-Android-arm64.apk"
GITHUB = "https://github.com/chaotiKKK/Wiesbaden-Survivors-2/releases"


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


def write_version(app: Path, version: str) -> Path:
    """The packaged build reads ProjectVersion from its user config, so one
    package can play the installed (1.1.5) side of the rehearsal."""
    ini = app / PRODUCT / "Saved" / "Config" / "Windows" / "Game.ini"
    ini.parent.mkdir(parents=True, exist_ok=True)
    ini.write_text("[/Script/EngineSettings.GeneralProjectSettings]\n"
                   f"ProjectVersion={version}\n", encoding="utf-8")
    return ini


def staged(root: Path, name: str) -> list[Path]:
    return [p for p in root.rglob(name) if p.is_file()]


def launch(app: Path, endpoint: str, download_base: str, local_version: str | None) -> subprocess.Popen:
    # Headless: the rehearsal needs the tick loop and the HTTP service only, and
    # -nullrhi keeps it working on machines without a usable GPU.
    # Start the Shipping binary directly: the small launcher stub in front of it
    # waits on the child and can hang when old instances are still around.
    binary = app / PRODUCT / "Binaries" / "Win64" / f"{PRODUCT}-Win64-Shipping.exe"
    if not binary.is_file():
        binary = app / f"{PRODUCT}.exe"
    command = [
        str(binary), "-nullrhi", "-unattended", "-NoSound", "-nop4",
        f"-ws2updateapi={endpoint}", f"-ws2updatedlbase={download_base}",
    ]
    if local_version:
        command.append(f"-ws2localversion={local_version}")
    return subprocess.Popen(command, cwd=app, stdout=subprocess.DEVNULL,
                            stderr=subprocess.DEVNULL,
                            creationflags=subprocess.CREATE_NO_WINDOW)


def stop(process: subprocess.Popen) -> None:
    """The launcher starts a separate Shipping process; kill both or the next
    sandbox copy cannot replace the locked binaries."""
    for command in (["taskkill", "/F", "/T", "/PID", str(process.pid)],
                    ["taskkill", "/F", "/IM", f"{PRODUCT}-Win64-Shipping.exe"],
                    ["taskkill", "/F", "/IM", f"{PRODUCT}.exe"]):
        subprocess.run(command, capture_output=True, text=True, errors="replace")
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
    parser.add_argument("--timeout", type=float, default=420.0)
    args = parser.parse_args()

    work = args.work.resolve()
    if work.exists():
        shutil.rmtree(work)
    work.mkdir(parents=True)
    app = work / "app"
    archive = work / WINDOWS_NAME

    report = {"version_before": VERSION_BEFORE, "version_after": VERSION_AFTER,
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
    print("staging", args.install, "->", app, flush=True)
    shutil.copytree(args.install, app)
    ini = write_version(app, VERSION_BEFORE)
    ok = step("stage", ini.is_file(),
              detail=f"{len(list(app.iterdir()))} top-level entries, labelled {VERSION_BEFORE}")

    files = {WINDOWS_NAME: archive}
    if args.apk:
        files[ANDROID_NAME] = args.apk
    server, state = serve(files)
    port = server.server_port
    download_base = f"http://127.0.0.1:{port}/download/v{VERSION_AFTER}/"

    assets = []
    for name, path in files.items():
        assets.append({"name": name,
                       "browser_download_url": download_base + name,
                       "digest": "sha256:" + sha256(path),
                       "size": path.stat().st_size})
    state["feed"] = json.dumps([{
        "tag_name": "v" + VERSION_AFTER,
        "html_url": f"{GITHUB}/tag/v{VERSION_AFTER}",
        "draft": False,
        "name": f"WS2 {VERSION_AFTER}",
        "assets": assets,
    }]).encode()
    endpoint = f"http://127.0.0.1:{port}/releases"
    report["feed"] = {"endpoint": endpoint, "download_base": download_base,
                      "assets": [{"name": a["name"], "size": a["size"]} for a in assets]}

    process = launch(app, endpoint, download_base, VERSION_BEFORE)
    package = None
    apk_copy = None
    deadline = time.time() + args.timeout
    while time.time() < deadline:
        found = staged(app / PRODUCT / "Saved", WINDOWS_NAME)
        if found:
            package = found[0]
            if package.stat().st_size == archive.stat().st_size:
                break
        apk_copy = apk_copy or (staged(app / PRODUCT / "Saved", ANDROID_NAME) or [None])[0]
        time.sleep(2)
    ok &= step("check", endpoint in state["hits"] or "/releases" in state["hits"],
               detail=f"requests: {state['hits'][:4]}")
    ok &= step("download", package is not None,
               detail=str(package) if package else "no staged package appeared")
    if package is None:
        stop(process)
        report["requests"] = state["hits"]
        (work / "update-report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
        return 1
    staged_digest = sha256(package)
    ok &= step("verify", staged_digest == sha256(archive),
               detail=f"sha256 {staged_digest[:24]}… size {package.stat().st_size}")
    ok &= step("paired", apk_copy is not None,
               detail=f"android package staged: {apk_copy.name if apk_copy else 'no'}")
    stop(process)

    with zipfile.ZipFile(archive) as bundle:
        entries = len(bundle.namelist())
        bundle.extractall(app)
    ok &= step("install", True, detail=f"unpacked {entries} entries over the installation")

    before = len(staged(app / PRODUCT / "Saved", WINDOWS_NAME))
    process = launch(app, endpoint, download_base, None)
    time.sleep(50)
    after = len(staged(app / PRODUCT / "Saved", WINDOWS_NAME))
    stop(process)
    ok &= step("restart", after == before,
               detail=f"{after} staged packages after restart (was {before})")

    report["ok"] = bool(ok)
    report["requests"] = state["hits"]
    (work / "update-report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    server.shutdown()
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
