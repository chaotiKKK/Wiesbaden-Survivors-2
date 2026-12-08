"""One capture session for the "Einreissen der Brandmauer" artifacts.

    py -3 Tools/brandmauer_session.py title    # still + silent 10 s loop
    py -3 Tools/brandmauer_session.py run      # click start, capture the round
    py -3 Tools/brandmauer_session.py obs plenum|ballot
    py -3 Tools/brandmauer_session.py shot NAME
"""
import json
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import ws2_brandmauer_capture as capture
import ws2_window_driver as driver

OBS = Path(__file__).resolve().parents[1] / "Mods" / "Brandmauer" / "OBS"


def wait_window(timeout=300):
    pid = capture.saved()["pid"]
    deadline = time.time() + timeout
    while time.time() < deadline:
        found = [w for w in driver.windows_for(pid) if w[4] and w[2] > 1000]
        if found:
            return found[0][0]
        time.sleep(3)
    raise SystemExit("game window never appeared")


def shoot(relative, out_dir=None):
    hwnd = wait_window()
    time.sleep(6)  # let the title fade in / the wave settle
    target = (out_dir or capture.PREVIEW) / relative
    target.parent.mkdir(parents=True, exist_ok=True)
    driver.capture_client_screen(hwnd, str(target))
    print("still", target, target.stat().st_size, flush=True)
    return hwnd


def record(seconds, relative, out_dir=None):
    target = (out_dir or capture.PREVIEW) / relative
    target.parent.mkdir(parents=True, exist_ok=True)
    cmd = [capture.ffmpeg(), "-y", "-f", "gdigrab", "-framerate", "30", "-offset_x", "0",
           "-offset_y", "0", "-video_size", "1920x1080", "-draw_mouse", "0", "-i", "desktop", "-t", str(seconds),
           "-c:v", "libvpx-vp9", "-pix_fmt", "yuv420p", "-b:v", "4M", "-vf", "format=yuv420p",
           str(target)]
    subprocess.run(cmd, check=False, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    print("loop", target, target.stat().st_size if target.exists() else 0, flush=True)


def main(argv):
    action = argv[1]
    if action == "title":
        hwnd = shoot("title_1920.png")
        record(10, "title_loop.webm")
        print("HINT click (690, 740) to start", flush=True)
    elif action == "run":
        hwnd = wait_window()
        driver.click_real(hwnd, int(argv[2]) if len(argv) > 2 else 690,
            int(argv[3]) if len(argv) > 3 else 740)
        time.sleep(24)
        driver.capture_client_screen(hwnd, str(capture.PREVIEW / "run_1920.png"))
        print("still run_1920.png", (capture.PREVIEW / "run_1920.png").stat().st_size, flush=True)
    elif action == "obs":
        kind = argv[2]
        hwnd = shoot(kind + "_1920.png", OBS)
        record(10, kind + "_loop.webm", OBS)
    elif action == "shot":
        hwnd = shoot(argv[2])
    else:
        raise SystemExit("unknown " + action)


if __name__ == "__main__":
    main(sys.argv)
