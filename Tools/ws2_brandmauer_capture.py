"""Capture the "Einreissen der Brandmauer" artifacts from the real game.

Nothing here renders a mock-up: every still and every loop is grabbed from the
launched WiesbadenSurvivors2 window, so the title screen, the OBS backdrops and
the combat round are exactly what a player sees.

    py -3 Tools/ws2_brandmauer_capture.py title
    py -3 Tools/ws2_brandmauer_capture.py loop
    py -3 Tools/ws2_brandmauer_capture.py run
    py -3 Tools/ws2_brandmauer_capture.py obs plenum
    py -3 Tools/ws2_brandmauer_capture.py click 960 640

The window is placed at (0,0) at 1920x1080 so gdigrab can record it 1:1 and the
clicks line up with the Slate layout.
"""
import json
import os
import shutil
import subprocess
import sys
import time
from pathlib import Path

import ws2_window_driver as driver

ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / "WiesbadenSurvivors2.uproject"
EDITOR = Path("F:/Epic-Unreal/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe")
PREVIEW = ROOT / "Mods" / "Brandmauer" / "Preview"
BUILD = ROOT / "Build"
STATE = BUILD / "brandmauer_capture.json"
FFMPEG = Path("F:/Epic-Unreal/tools/ffmpeg/ffmpeg.exe")


def ffmpeg():
    if FFMPEG.is_file():
        return str(FFMPEG)
    found = shutil.which("ffmpeg")
    if found:
        return found
    raise SystemExit("no ffmpeg on PATH")


def launch(extra):
    # Borderless fullscreen, so the still and the loop are the game alone with
    # no desktop chrome around it.
    args = [str(EDITOR), str(PROJECT), "L_Arena", "-game", "-fullscreen",
            "-nosound", "-nosplash", "-nopause", "-log"] + extra
    print("launch", " ".join(args), flush=True)
    proc = subprocess.Popen(args, cwd=str(ROOT), stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    STATE.parent.mkdir(parents=True, exist_ok=True)
    STATE.write_text(json.dumps({"pid": proc.pid, "args": extra}), encoding="utf-8")
    return proc


def saved():
    if not STATE.is_file():
        raise SystemExit("no captured game; run the launch action first")
    return json.loads(STATE.read_text(encoding="utf-8"))


def window():
    pid = saved()["pid"]
    found = driver.windows_for(pid)
    for attempt in range(30):
        visible = [w for w in found if w[4] and w[2] > 400 and w[3] > 300]
        if visible:
            return visible[0][0]
        time.sleep(2)
        found = driver.windows_for(pid)
    raise SystemExit("no game window for pid %d" % pid)


def force_size(hwnd, width=1920, height=1080):
    """Make the *client* area exactly 1920x1080, then park the window at 0,0.

    PrintWindow/BitBlt grab the client area, so this is what makes the still an
    honest 1920x1080 frame instead of an upscaled smaller one.
    """
    import ctypes
    import ctypes.wintypes as wt
    user32 = ctypes.WinDLL("user32", use_last_error=True)
    frame_w, frame_h = 16, 39
    for _ in range(6):
        user32.SetWindowPos(hwnd, 0, 0, 0, width + frame_w, height + frame_h, 0x0040)
        time.sleep(0.4)
        rect = wt.RECT()
        user32.GetClientRect(hwnd, ctypes.byref(rect))
        client_w, client_h = rect.right - rect.left, rect.bottom - rect.top
        if (client_w, client_h) == (width, height):
            break
        frame_w += width - client_w
        frame_h += height - client_h
    user32.ShowWindow(hwnd, 9)
    user32.SetForegroundWindow(hwnd)
    time.sleep(0.6)
    rect = wt.RECT()
    user32.GetClientRect(hwnd, ctypes.byref(rect))
    print("client", rect.right - rect.left, rect.bottom - rect.top, flush=True)


def still(hwnd, relative):
    path = PREVIEW / relative
    path.parent.mkdir(parents=True, exist_ok=True)
    driver.capture_client_screen(hwnd, str(path))
    print("still", path, os.path.getsize(path), flush=True)
    return path


def loop(seconds, relative, fps=30):
    path = PREVIEW / relative
    path.parent.mkdir(parents=True, exist_ok=True)
    cmd = [ffmpeg(), "-y", "-f", "gdigrab", "-framerate", str(fps), "-offset_x", "0",
           "-offset_y", "0", "-video_size", "1920x1080", "-draw_mouse", "0", "-i", "desktop",
           "-t", str(seconds), "-c:v", "libvpx-vp9", "-pix_fmt", "yuv420p", "-b:v", "3M",
           "-vf", "format=yuv420p", str(path)]
    print("loop", " ".join(cmd), flush=True)
    subprocess.run(cmd, check=False)
    print("loop", path, os.path.getsize(path) if path.exists() else 0, flush=True)
    return path


def main(argv):
    action = argv[1] if len(argv) > 1 else "title"
    if action == "title":
        launch(["-ws2brandmauer=1"])
    elif action == "run":
        launch(["-ws2brandmauer=2"])
    elif action == "obs":
        kind = argv[2] if len(argv) > 2 else "plenum"
        launch(["-ws2brandmauerobs=" + kind])
    elif action == "still":
        force_size(window())
        still(window(), argv[2])
    elif action == "loop":
        force_size(window())
        loop(float(argv[2]) if len(argv) > 2 else 10.0, argv[3] if len(argv) > 3 else "title_loop.webm")
    elif action == "click":
        hwnd = window()
        force_size(hwnd)
        driver.click_real(hwnd, int(argv[2]), int(argv[3]))
    elif action == "shot":
        force_size(window())
        still(window(), argv[2])
    else:
        raise SystemExit("unknown action " + action)


if __name__ == "__main__":
    main(sys.argv)
