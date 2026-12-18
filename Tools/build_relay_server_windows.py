#!/usr/bin/env python3
"""Build the small Windows relay server executable with PyInstaller."""
import subprocess
import sys
from pathlib import Path


def main():
    root = Path(__file__).resolve().parent.parent
    dist_dir = root / "Dist" / "WS2-Relay-Server"
    work_dir = root / "Build" / "relay_server_pyinstaller"
    work_dir.mkdir(parents=True, exist_ok=True)
    command = [
        sys.executable,
        "-m",
        "PyInstaller",
        "--noconfirm",
        "--clean",
        "--onefile",
        "--console",
        "--name",
        "WS2-Relay-Server",
        "--distpath",
        str(dist_dir),
        "--workpath",
        str(work_dir / "work"),
        "--specpath",
        str(work_dir),
        str(root / "Tools" / "ws2_relay_server.py"),
    ]
    print("RUN " + " ".join(command), flush=True)
    result = subprocess.run(command)
    executable = dist_dir / "WS2-Relay-Server.exe"
    if result.returncode != 0 or not executable.is_file():
        print(f"FAIL relay server build (exit {result.returncode})", flush=True)
        return result.returncode or 1
    print(f"PASS relay server build: {executable} ({executable.stat().st_size} bytes)", flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
