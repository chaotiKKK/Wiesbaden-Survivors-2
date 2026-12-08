"""Capture a loop from the game window itself, frame by frame.

gdigrab records the desktop, so a Windows flyout or the taskbar can leak into a
broadcast asset. These frames come from PrintWindow on the game window only, and
are encoded to VP9 afterwards.

    py -3 Tools/brandmauer_obs_frames.py <kind> <seconds>
"""
import json
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import ws2_window_driver as driver

ROOT = Path(__file__).resolve().parents[1]
OBS = ROOT / "Mods" / "Brandmauer" / "OBS"
STATE = ROOT / "Build" / "brandmauer_capture.json"


def window():
    pid = json.loads(STATE.read_text(encoding="utf-8"))["pid"]
    for _ in range(60):
        found = [w for w in driver.windows_for(pid) if w[4] and w[2] > 1000]
        if found:
            return found[0][0]
        time.sleep(3)
    raise SystemExit("game window missing")


def main(kind, seconds, fps=10):
    hwnd = window()
    time.sleep(4)
    frames = Path(tempfile.mkdtemp(prefix="brandmauer_frames_"))
    count = int(seconds * fps)
    try:
        for index in range(count):
            # PrintWindow grabs this window only, so no taskbar or flyout leaks in.
            driver.capture(hwnd, str(frames / ("frame_%04d.png" % index)))
            time.sleep(1.0 / fps)
        target = OBS / (kind + "_loop.webm")
        ffmpeg = shutil.which("ffmpeg")
        subprocess.run([ffmpeg, "-y", "-framerate", str(fps), "-i", str(frames / "frame_%04d.png"),
                        "-c:v", "libvpx-vp9", "-pix_fmt", "yuv420p", "-b:v", "4M",
                        "-vf", "fps=30,format=yuv420p", str(target)], check=False,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        print("loop", target, target.stat().st_size if target.exists() else 0)
        still = OBS / (kind + "_1920.png")
        driver.capture(hwnd, str(still))
        print("still", still, still.stat().st_size)
    finally:
        shutil.rmtree(frames, ignore_errors=True)


if __name__ == "__main__":
    main(sys.argv[1], float(sys.argv[2]) if len(sys.argv) > 2 else 10.0)
