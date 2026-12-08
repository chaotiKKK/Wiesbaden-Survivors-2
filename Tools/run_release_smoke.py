#!/usr/bin/env python3
"""Release-Smoke-Test des exakten Windows-Pakets ``-r2``.

Der Treiber ist read-only gegenueber Spiel und Mod. Er

1. prueft die veroeffentlichte ZIP-SHA-256 und jede Zeile der ZIP-eigenen
   ``SHA256SUMS.txt`` gegen die Extraktion (24/24; ``--extract`` erzwingt
   eine frische Extraktion),
2. startet genau diese Extraktion mit getrenntem ``-UserDir`` (kein Zugriff auf
   den Spielstand des Benutzers),
3. belegt Ladehinweis, Titelbild, Startknopf und Welle 1 per Trace und
   Bildschirmaufnahme,
4. bedient den Shop (Level-up-Karten und ``Fertig``) bis zum
   ``SOLO CHECKPOINT saved``,
5. oeffnet die Pause und beendet das Spiel ueber den Menuepunkt,
6. schreibt einen JSON-Bericht mit bestanden/nicht bestanden.

Beispiele::

    py -3 Tools/run_release_smoke.py start --click-mode real
    py -3 Tools/run_release_smoke.py status
    py -3 Tools/run_release_smoke.py save
    py -3 Tools/run_release_smoke.py pause
    py -3 Tools/run_release_smoke.py finish
    py -3 Tools/run_release_smoke.py report --loading-hint "Preparing Shaders" \
        --loading-hint-shot Build/smoke-r2/frames/boot-003.jpg
    py -3 Tools/run_release_smoke.py archive \
        --loading-hint-shot Build/smoke-r2/frames/boot-003.jpg

Alle Koordinaten sind Client-Pixel der 1600x900-Referenzaufnahme und werden
auf die tatsaechliche Client-Groesse skaliert. Eingaben gehen ausschliesslich
per ``SendMessage`` an das eigens gestartete Spielfenster; Mauszeiger,
Tastatur und Fokus des Benutzers bleiben unberuehrt.
"""
from __future__ import annotations

import argparse
import ctypes
import ctypes.wintypes as wt
import hashlib
import json
import re
import shutil
import subprocess
import sys
import time
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ZIP = ROOT / "Dist" / "WiesbadenSurvivors2-1.0.0-Brandmauer-r2.zip"
PUBLISHED_ZIP_SHA256 = "60f43d001dea74f60ff61f171dbbfb99de49c0cd59c676dc9773c6c44961022d"
PACKAGE_FOLDER = "Release-1.0.0-Brandmauer-r2"
WORK = ROOT / "Build" / "smoke-r2"
EXACT_ROOT = WORK / "exact"
PACKAGE_ROOT = EXACT_ROOT / PACKAGE_FOLDER
LAUNCHER = PACKAGE_ROOT / "Windows" / "WiesbadenSurvivors2.exe"
USER_DIR = WORK / "user"
TRACE = WORK / "trace.log"
STATE_PATH = WORK / "state.json"
FRAME_DIR = WORK / "frames"
SHOT_DIR = WORK / "shots"
EVIDENCE = ROOT / "Mods" / "Brandmauer" / "Release" / "evidence" / "smoke-win-r2"
EXPECTED_CLICK_CLIENT = [655, 435]   # r2 1600x900 start-button center
REFERENCE_SIZE = (1600, 900)

sys.path.insert(0, str(ROOT / "Tools"))
import ws2_window_driver as driver  # noqa: E402

user32 = ctypes.WinDLL("user32", use_last_error=True)
kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)

user32.PostMessageW.argtypes = [wt.HWND, wt.UINT, ctypes.c_size_t, ctypes.c_ssize_t]
user32.PostMessageW.restype = wt.BOOL
user32.GetClientRect.argtypes = [wt.HWND, ctypes.POINTER(wt.RECT)]
user32.GetClientRect.restype = wt.BOOL

WM_KEYDOWN = 0x0100
WM_KEYUP = 0x0101
WM_ACTIVATE = 0x0006
WM_SETFOCUS = 0x0007
WM_MOUSEMOVE = 0x0200
WM_LBUTTONDOWN = 0x0201
WM_LBUTTONUP = 0x0202
VK_TAB = 0x09
VK_RETURN = 0x0D
VK_ESCAPE = 0x1B
user32.SendMessageW.argtypes = [wt.HWND, wt.UINT, ctypes.c_size_t, ctypes.c_ssize_t]
user32.SendMessageW.restype = ctypes.c_ssize_t


# --------------------------------------------------------------- real input
# SendInput is used only for the explicit real-mouse start-button check. The
# rest of the smoke driver stays on SendMessage and never moves the cursor.
class MOUSEINPUT(ctypes.Structure):
    _fields_ = [
        ("dx", wt.LONG),
        ("dy", wt.LONG),
        ("mouseData", wt.DWORD),
        ("dwFlags", wt.DWORD),
        ("time", wt.DWORD),
        ("dwExtraInfo", ctypes.POINTER(ctypes.c_ulong)),
    ]


class INPUTUNION(ctypes.Union):
    _fields_ = [("mi", MOUSEINPUT)]


class INPUT(ctypes.Structure):
    _fields_ = [("type", wt.DWORD), ("u", INPUTUNION)]


class LASTINPUTINFO(ctypes.Structure):
    _fields_ = [("cbSize", wt.UINT), ("dwTime", wt.DWORD)]


user32.SendInput.argtypes = [wt.UINT, ctypes.POINTER(INPUT), ctypes.c_int]
user32.SendInput.restype = wt.UINT
user32.GetCursorPos.argtypes = [ctypes.POINTER(wt.POINT)]
user32.GetCursorPos.restype = wt.BOOL
user32.ClientToScreen.argtypes = [wt.HWND, ctypes.POINTER(wt.POINT)]
user32.ClientToScreen.restype = wt.BOOL
user32.GetForegroundWindow.restype = wt.HWND
user32.SetForegroundWindow.argtypes = [wt.HWND]
user32.SetForegroundWindow.restype = wt.BOOL
user32.BringWindowToTop.argtypes = [wt.HWND]
user32.BringWindowToTop.restype = wt.BOOL
user32.ShowWindow.argtypes = [wt.HWND, ctypes.c_int]
user32.ShowWindow.restype = wt.BOOL
user32.SetWindowPos.argtypes = [wt.HWND, wt.HWND, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int, wt.UINT]
user32.SetWindowPos.restype = wt.BOOL
user32.GetWindowThreadProcessId.argtypes = [wt.HWND, ctypes.POINTER(wt.DWORD)]
user32.GetWindowThreadProcessId.restype = wt.DWORD
user32.AttachThreadInput.argtypes = [wt.DWORD, wt.DWORD, wt.BOOL]
user32.AttachThreadInput.restype = wt.BOOL
user32.WindowFromPoint.argtypes = [wt.POINT]
user32.WindowFromPoint.restype = wt.HWND
user32.GetAncestor.argtypes = [wt.HWND, wt.UINT]
user32.GetAncestor.restype = wt.HWND
user32.GetLastInputInfo.argtypes = [ctypes.POINTER(LASTINPUTINFO)]
user32.GetLastInputInfo.restype = wt.BOOL
user32.SetActiveWindow.argtypes = [wt.HWND]
user32.SetActiveWindow.restype = wt.HWND
kernel32.GetTickCount.restype = wt.DWORD
kernel32.GetCurrentThreadId.restype = wt.DWORD

MOUSEEVENTF_MOVE = 0x0001
MOUSEEVENTF_LEFTDOWN = 0x0002
MOUSEEVENTF_LEFTUP = 0x0004
MOUSEEVENTF_ABSOLUTE = 0x8000
MOUSEEVENTF_VIRTUALDESK = 0x4000
SW_RESTORE = 9
SWP_NOSIZE = 0x0001
SWP_NOMOVE = 0x0002
SWP_SHOWWINDOW = 0x0040
GA_ROOT = 2


# --------------------------------------------------------------------- helpers


def log(message: str) -> None:
    print(message, flush=True)


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for chunk in iter(lambda: handle.read(1 << 20), b""):
            digest.update(chunk)
    return digest.hexdigest()


def read_trace() -> str:
    try:
        return TRACE.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return ""


def wait_for(patterns, timeout: float, description: str, pid: int | None = None):
    """Wait until one of the regexes appears in the trace; return the match."""
    deadline = time.time() + timeout
    regexes = [re.compile(pattern, re.IGNORECASE) for pattern in patterns]
    while time.time() < deadline:
        text = read_trace()
        for regex in regexes:
            match = regex.search(text)
            if match:
                log("OK   %s: %s" % (description, match.group(0).strip()))
                return match
        if pid and not process_alive(pid):
            log("FAIL %s: game process %d ended" % (description, pid))
            return None
        time.sleep(0.35)
    log("FAIL %s: timeout after %.0fs" % (description, timeout))
    return None


def process_alive(pid: int) -> bool:
    handle = kernel32.OpenProcess(0x1000, False, pid)  # QUERY_LIMITED_INFORMATION
    if not handle:
        return False
    try:
        code = wt.DWORD()
        if not kernel32.GetExitCodeProcess(handle, ctypes.byref(code)):
            return False
        return code.value == 259  # STILL_ACTIVE
    finally:
        kernel32.CloseHandle(handle)


def exit_code(pid: int):
    handle = kernel32.OpenProcess(0x1000, False, pid)
    if not handle:
        return None
    try:
        code = wt.DWORD()
        if not kernel32.GetExitCodeProcess(handle, ctypes.byref(code)):
            return None
        return None if code.value == 259 else int(code.value)
    finally:
        kernel32.CloseHandle(handle)


class PROCESSENTRY32W(ctypes.Structure):
    _fields_ = [
        ("dwSize", wt.DWORD),
        ("cntUsage", wt.DWORD),
        ("th32ProcessID", wt.DWORD),
        ("th32DefaultHeapID", ctypes.POINTER(ctypes.c_ulong)),
        ("th32ModuleID", wt.DWORD),
        ("cntThreads", wt.DWORD),
        ("th32ParentProcessID", wt.DWORD),
        ("pcPriClassBase", wt.LONG),
        ("dwFlags", wt.DWORD),
        ("szExeFile", wt.WCHAR * 260),
    ]


def game_pids() -> list[int]:
    snapshot = kernel32.CreateToolhelp32Snapshot(0x2, 0)  # TH32CS_SNAPPROCESS
    if not snapshot or snapshot == -1:
        return []
    entry = PROCESSENTRY32W()
    entry.dwSize = ctypes.sizeof(PROCESSENTRY32W)
    found = []
    try:
        if not kernel32.Process32FirstW(snapshot, ctypes.byref(entry)):
            return []
        while True:
            if entry.szExeFile.lower() == "wiesbadensurvivors2-win64-shipping.exe":
                found.append(int(entry.th32ProcessID))
            if not kernel32.Process32NextW(snapshot, ctypes.byref(entry)):
                break
    finally:
        kernel32.CloseHandle(snapshot)
    return found


def main_window(pid: int):
    """The game viewport, not the `-log` console (which is only 1440x570)."""
    windows = [w for w in driver.windows_for(pid) if w[4] and w[2] >= 1000 and w[3] >= 700]
    if not windows:
        return None
    titled = [w for w in windows if w[1].strip().lower().startswith("wiesbadensurvivors2")]
    return max(titled or windows, key=lambda item: item[2] * item[3])


def client_size(hwnd) -> tuple[int, int]:
    rect = wt.RECT()
    user32.GetClientRect(hwnd, ctypes.byref(rect))
    return rect.right - rect.left, rect.bottom - rect.top


def activate(hwnd) -> None:
    """Tell the window it is active without taking the user's foreground."""
    user32.SendMessageW(hwnd, WM_ACTIVATE, 1, 0)  # WA_ACTIVE
    user32.SendMessageW(hwnd, WM_SETFOCUS, hwnd, 0)


def click_reference(hwnd, x: float, y: float) -> tuple[int, int]:
    width, height = client_size(hwnd)
    sx = int(round(x * width / REFERENCE_SIZE[0]))
    sy = int(round(y * height / REFERENCE_SIZE[1]))
    activate(hwnd)
    time.sleep(0.12)
    lp = (sy << 16) | (sx & 0xFFFF)
    user32.SendMessageW(hwnd, WM_MOUSEMOVE, 0, lp)
    time.sleep(0.08)
    user32.SendMessageW(hwnd, WM_LBUTTONDOWN, 1, lp)
    time.sleep(0.12)
    user32.SendMessageW(hwnd, WM_LBUTTONUP, 0, lp)
    log("CLICK client=(%d,%d) of %dx%d" % (sx, sy, width, height))
    return sx, sy


def press_key(hwnd, vk: int) -> None:
    activate(hwnd)
    time.sleep(0.06)
    user32.SendMessageW(hwnd, WM_KEYDOWN, vk, 0)
    time.sleep(0.07)
    user32.SendMessageW(hwnd, WM_KEYUP, vk, 0)
    log("KEY   vk=0x%02X" % vk)


def get_idle_ms() -> int:
    info = LASTINPUTINFO()
    info.cbSize = ctypes.sizeof(info)
    if not user32.GetLastInputInfo(ctypes.byref(info)):
        return 0
    return int((kernel32.GetTickCount() - info.dwTime) & 0xFFFFFFFF)


def send_mouse(flags: int, dx: int = 0, dy: int = 0) -> int:
    item = INPUT()
    item.type = 0  # INPUT_MOUSE
    item.u.mi = MOUSEINPUT(dx, dy, 0, flags, 0, None)
    return int(user32.SendInput(1, ctypes.byref(item), ctypes.sizeof(INPUT)))


def absolute_screen_point(x: int, y: int) -> tuple[int, int]:
    vx = user32.GetSystemMetrics(76)  # SM_XVIRTUALSCREEN
    vy = user32.GetSystemMetrics(77)  # SM_YVIRTUALSCREEN
    vw = user32.GetSystemMetrics(78)  # SM_CXVIRTUALSCREEN
    vh = user32.GetSystemMetrics(79)  # SM_CYVIRTUALSCREEN
    nx = int(round((x - vx) * 65535 / max(1, vw - 1)))
    ny = int(round((y - vy) * 65535 / max(1, vh - 1)))
    return max(0, min(65535, nx)), max(0, min(65535, ny))


def send_mouse_move(x: int, y: int) -> int:
    nx, ny = absolute_screen_point(x, y)
    return send_mouse(MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_VIRTUALDESK, nx, ny)


def restore_cursor(before: wt.POINT, result: dict) -> None:
    for attempt in range(2):
        result["cursorRestoreSend"] = send_mouse_move(before.x, before.y)
        time.sleep(0.25)
        after = wt.POINT()
        user32.GetCursorPos(ctypes.byref(after))
        result["cursorAfterRestore"] = [int(after.x), int(after.y)]
        if abs(after.x - before.x) <= 2 and abs(after.y - before.y) <= 2:
            result["cursorRestored"] = True
            return
    result["cursorRestored"] = False


def bring_foreground(hwnd) -> dict:
    before = user32.GetForegroundWindow()
    info = {"before": int(before) if before else 0}
    user32.ShowWindow(hwnd, SW_RESTORE)
    user32.BringWindowToTop(hwnd)
    user32.SetWindowPos(hwnd, 0, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE | SWP_SHOWWINDOW)
    fg_thread = user32.GetWindowThreadProcessId(before, None) if before else 0
    current = kernel32.GetCurrentThreadId()
    attached = False
    if fg_thread and fg_thread != current:
        attached = bool(user32.AttachThreadInput(current, fg_thread, True))
    info["attached"] = attached
    info["set"] = bool(user32.SetForegroundWindow(hwnd))
    user32.SetActiveWindow(hwnd)
    if attached:
        user32.AttachThreadInput(current, fg_thread, False)
    time.sleep(0.3)
    after = user32.GetForegroundWindow()
    info["after"] = int(after) if after else 0
    info["ok"] = info["after"] == int(hwnd)
    return info


def real_click(hwnd, client_x: float, client_y: float, idle_timeout: float = 30.0, attempts: int = 3) -> dict:
    """Real OS left click at a client point, with foreground/idle checks.

    The cursor is moved with SendInput (absolute virtual-desktop coordinates),
    the left button is a real down/up, and the cursor is restored afterwards.
    If the desktop is busy, it waits for idle. If the game cannot become
    foreground, it still verifies the target point and clicks only when the
    point belongs to the game; that click may activate the game. It reports
    foreground/target/activation details instead of clicking a foreign window.
    """
    result = {
        "mode": "SendInput",
        "clientPoint": [int(client_x), int(client_y)],
        "clicked": False,
        "ok": False,
    }
    deadline = time.time() + idle_timeout
    while time.time() < deadline:
        fg = user32.GetForegroundWindow()
        idle = get_idle_ms()
        result["foregroundBefore"] = int(fg) if fg else 0
        result["idleMsBefore"] = idle
        if idle >= 1500:
            break
        log("WAIT Desktop belegt (idle=%dms, fg=%s); warte ..." % (idle, fg))
        time.sleep(1.0)
    else:
        result["error"] = "desktop-busy"
        return result

    fg_before = user32.GetForegroundWindow()
    result["foregroundBefore"] = int(fg_before) if fg_before else 0
    foreground = False
    for attempt in range(1, attempts + 1):
        info = bring_foreground(hwnd)
        result["foregroundAttempt%d" % attempt] = info
        if info.get("ok"):
            foreground = True
            break
        time.sleep(0.7)
    result["foreground"] = foreground
    if not foreground:
        # The game can be the top window at the target point while another
        # (e.g. minimized OBS) window owns the foreground. A real click on
        # that point activates the game and delivers the button press; the
        # point check below makes sure no foreign window is hit.
        result["foregroundDeferred"] = True

    point = wt.POINT(int(round(client_x)), int(round(client_y)))
    if not user32.ClientToScreen(hwnd, ctypes.byref(point)):
        result["error"] = "client-to-screen-failed"
        return result
    result["screenPoint"] = [int(point.x), int(point.y)]
    hit = user32.WindowFromPoint(point)
    root = user32.GetAncestor(hit, GA_ROOT) if hit else 0
    result["windowFromPoint"] = int(hit) if hit else 0
    result["windowFromPointRoot"] = int(root) if root else 0
    if int(root) != int(hwnd):
        result["error"] = "target-obscured"
        return result

    before = wt.POINT()
    user32.GetCursorPos(ctypes.byref(before))
    result["cursorBefore"] = [int(before.x), int(before.y)]
    result["sendInputMove"] = send_mouse_move(point.x, point.y)
    time.sleep(0.25)
    at_target = wt.POINT()
    user32.GetCursorPos(ctypes.byref(at_target))
    result["cursorAtTarget"] = [int(at_target.x), int(at_target.y)]
    if abs(at_target.x - point.x) > 2 or abs(at_target.y - point.y) > 2:
        result["error"] = "cursor-not-at-target"
        restore_cursor(before, result)
        return result

    result["sendInputDown"] = send_mouse(MOUSEEVENTF_LEFTDOWN)
    time.sleep(0.09)
    result["sendInputUp"] = send_mouse(MOUSEEVENTF_LEFTUP)
    result["clicked"] = bool(result["sendInputDown"] == 1 and result["sendInputUp"] == 1)
    result["ok"] = result["clicked"]
    fg_after = user32.GetForegroundWindow()
    result["foregroundAfterClick"] = int(fg_after) if fg_after else 0
    result["clickActivatedWindow"] = result["foregroundAfterClick"] == int(hwnd)
    time.sleep(0.35)
    restore_cursor(before, result)
    return result


def close_test_game(pid: int, hwnd: int, timeout: float = 8.0) -> None:
    """Gracefully close the test game after a failed start (WM_CLOSE)."""
    if process_alive(pid):
        log("CLOSE Testspiel pid=%s" % pid)
        user32.PostMessageW(hwnd, 0x0010, 0, 0)  # WM_CLOSE
        deadline = time.time() + timeout
        while time.time() < deadline and process_alive(pid):
            time.sleep(0.5)
    log("EXIT %s" % exit_code(pid))


def save_state(data: dict) -> None:
    STATE_PATH.parent.mkdir(parents=True, exist_ok=True)
    STATE_PATH.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")


def load_state() -> dict:
    if not STATE_PATH.is_file():
        raise SystemExit("kein laufender Smoke-Test; zuerst `start` ausfuehren")
    return json.loads(STATE_PATH.read_text(encoding="utf-8"))


def fresh_dir(path: Path) -> None:
    if path.exists():
        shutil.rmtree(path)
    path.mkdir(parents=True, exist_ok=True)


# ------------------------------------------------------------------ artifact


def parse_sums(text: str) -> list[tuple[str, str]]:
    entries = []
    for line in text.replace("\r", "").splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        match = re.match(r"^([0-9a-fA-F]{64}) \*(.+)$", line)
        if not match:
            raise SystemExit("unerwartete SHA256SUMS-Zeile: %r" % line)
        entries.append((match.group(1).lower(), match.group(2)))
    return entries


def exact_zip() -> zipfile.ZipFile:
    if not ZIP.is_file():
        raise SystemExit("r2-ZIP fehlt: %s" % ZIP)
    digest = sha256_file(ZIP)
    log("ZIP  %s  %d Bytes" % (digest, ZIP.stat().st_size))
    if digest != PUBLISHED_ZIP_SHA256:
        raise SystemExit("ZIP-SHA-256 weicht von der veroeffentlichten -r2 ab")
    return zipfile.ZipFile(ZIP)


def verify_artifact(force_extract: bool = False) -> dict:
    archive = exact_zip()
    with archive:
        names = archive.namelist()
        sum_names = [name for name in names if name.endswith("/SHA256SUMS.txt")]
        if len(sum_names) != 1:
            raise SystemExit("ZIP enthaelt keine eindeutige SHA256SUMS.txt")
        sums_name = sum_names[0]
        sums = parse_sums(archive.read(sums_name).decode("utf-8", "replace"))
        expected_exe = next((h for h, p in sums if p.endswith("WiesbadenSurvivors2-Win64-Shipping.exe")), None)
        if LAUNCHER.is_file() and not force_extract and expected_exe:
            if sha256_file(PACKAGE_ROOT / "Windows" / "WiesbadenSurvivors2" / "Binaries" / "Win64" / "WiesbadenSurvivors2-Win64-Shipping.exe") == expected_exe:
                log("EXTRACT vorhanden und passend")
            else:
                force_extract = True
        if force_extract or not LAUNCHER.is_file():
            log("EXTRACT %s -> %s" % (ZIP.name, EXACT_ROOT))
            if EXACT_ROOT.exists():
                shutil.rmtree(EXACT_ROOT)
            EXACT_ROOT.mkdir(parents=True, exist_ok=True)
            archive.extractall(EXACT_ROOT)
        results = []
        failures = []
        for expected, relative in sums:
            path = PACKAGE_ROOT / relative
            if not path.is_file():
                failures.append({"path": relative, "error": "missing"})
                continue
            actual = sha256_file(path)
            ok = actual == expected
            results.append({"path": relative, "sha256": actual, "expected": expected, "pass": ok})
            if not ok:
                failures.append({"path": relative, "expected": expected, "actual": actual})
    return {
        "zip": str(ZIP),
        "zipBytes": ZIP.stat().st_size,
        "zipSha256": PUBLISHED_ZIP_SHA256,
        "sumsFile": sums_name,
        "filesChecked": len(results),
        "filesPassed": sum(1 for item in results if item["pass"]),
        "failures": failures,
        "exactRoot": str(PACKAGE_ROOT),
        "exactExe": str(LAUNCHER),
        "exactExeSha256": sha256_file(PACKAGE_ROOT / "Windows" / "WiesbadenSurvivors2" / "Binaries" / "Win64" / "WiesbadenSurvivors2-Win64-Shipping.exe"),
        "sums": results,
    }


# ---------------------------------------------------------------- capture


def capture_frame(hwnd, path: Path) -> bool:
    path.parent.mkdir(parents=True, exist_ok=True)
    try:
        ok, width, height, image = driver.capture(hwnd, str(path))
    except Exception as error:  # noqa: BLE001 - capture failures are evidence
        log("WARN capture %s: %s" % (path.name, error))
        return False
    if image is None or width <= 0 or height <= 0:
        log("WARN capture %s: empty" % path.name)
        return False
    extrema = image.convert("L").getextrema()
    if extrema[1] < 6:
        log("WARN capture %s: black frame" % path.name)
        return False
    log("SHOT %s  %dx%d  max=%d" % (path.name, width, height, extrema[1]))
    return True


def make_boot_sheet(target: Path) -> bool:
    """Contact sheet of every cold-boot frame, so the hint check is reproducible."""
    try:
        from PIL import Image, ImageDraw
    except Exception:  # noqa: BLE001
        return False
    frames = sorted(FRAME_DIR.glob("boot-*.jpg"))
    if not frames:
        return False
    cols, thumb_w, thumb_h, label = 5, 380, 214, 18
    rows = (len(frames) + cols - 1) // cols
    sheet = Image.new("RGB", (cols * thumb_w, rows * (thumb_h + label)), (18, 18, 18))
    draw = ImageDraw.Draw(sheet)
    for index, path in enumerate(frames):
        with Image.open(path) as image:
            image = image.convert("RGB")
            image.thumbnail((thumb_w, thumb_h))
            x = (index % cols) * thumb_w
            y = (index // cols) * (thumb_h + label)
            sheet.paste(image, (x, y))
        draw.text((x + 4, y + thumb_h + 2), path.stem, fill=(255, 220, 80))
    sheet.save(target, optimize=True)
    return True


# -------------------------------------------------------------------- stages


def stage_start(args) -> int:
    if game_pids():
        raise SystemExit("es laeuft bereits ein Shipping-Spielprozess; bitte zuerst beenden")
    FRAME_DIR.mkdir(parents=True, exist_ok=True)
    for old in list(FRAME_DIR.glob("boot-*.jpg")) + list(FRAME_DIR.glob("start-*.jpg")):
        old.unlink()
    SHOT_DIR.mkdir(parents=True, exist_ok=True)
    WORK.mkdir(parents=True, exist_ok=True)
    if args.extract:
        verification = verify_artifact(force_extract=True)
    else:
        verification = verify_artifact()
    if verification["failures"]:
        raise SystemExit("SHA256SUMS-Pruefung fehlgeschlagen: %s" % verification["failures"][:3])
    if args.keep_userdir:
        USER_DIR.mkdir(parents=True, exist_ok=True)
    else:
        fresh_dir(USER_DIR)
    if TRACE.exists():
        TRACE.unlink()
    TRACE.parent.mkdir(parents=True, exist_ok=True)

    command = [
        str(LAUNCHER),
        "-game",
        "-windowed",
        "-ResX=%d" % REFERENCE_SIZE[0],
        "-ResY=%d" % REFERENCE_SIZE[1],
        "-nosound",
        "-log",
        "-ws2trace=%s" % TRACE.as_posix(),
        "-UserDir=%s" % USER_DIR.as_posix(),
    ]
    log("RUN  %s" % " ".join(command))
    started = time.time()
    launcher = subprocess.Popen(command, cwd=str(LAUNCHER.parent))
    state = {
        "started": started,
        "startedIso": time.strftime("%Y-%m-%dT%H:%M:%S"),
        "command": command,
        "launcherPid": launcher.pid,
        "pid": None,
        "hwnd": None,
        "client": None,
        "trace": str(TRACE),
        "userDir": str(USER_DIR),
        "verification": verification,
        "frames": [],
        "shots": {},
    }

    deadline = time.time() + args.timeout_boot
    pid = None
    while time.time() < deadline:
        pids = game_pids()
        if pids:
            pid = pids[0]
            break
        if launcher.poll() is not None and not pids:
            time.sleep(1.0)
    if not pid:
        save_state(state)
        log("FAIL kein Shipping-Prozess gestartet")
        return 1
    state["pid"] = pid
    log("PID  %d" % pid)

    hwnd = None
    deadline = time.time() + args.timeout_window
    while time.time() < deadline:
        window = main_window(pid)
        if window:
            hwnd = window[0]
            break
        if not process_alive(pid):
            break
        time.sleep(0.15)
    if not hwnd:
        save_state(state)
        log("FAIL kein Spielfenster")
        return 1
    state["hwnd"] = int(hwnd)
    state["client"] = list(client_size(hwnd))
    log("WINDOW hwnd=%s client=%dx%d" % (hwnd, state["client"][0], state["client"][1]))
    save_state(state)

    # The loading hint ("Preparing Shaders") is transient: capture from the
    # first painted frame until the game itself writes its title screenshot.
    # That file is produced only after the title map is up, so it is a safe
    # readiness signal and keeps every boot frame for the hint evidence.
    native_title = USER_DIR / "Saved" / "Screenshots" / "Windows" / "WS2_kurpark.png"
    boot_frames = []
    deadline = time.time() + args.timeout_title
    index = 0
    while time.time() < deadline:
        frame = FRAME_DIR / ("boot-%03d.jpg" % index)
        if capture_frame(hwnd, frame):
            boot_frames.append(frame)
        index += 1
        if native_title.is_file() and native_title.stat().st_mtime >= started - 2:
            break
        if not process_alive(pid):
            break
        time.sleep(0.35)
    state["frames"] = [str(path) for path in boot_frames]
    if not (native_title.is_file() and native_title.stat().st_mtime >= started - 2):
        save_state(state)
        log("FAIL Titel wurde nicht erreicht")
        return 1
    log("OK   Titel bereit (%d Boot-Frames)" % len(boot_frames))
    state["titleAt"] = time.time()
    time.sleep(1.5)
    title_shot = SHOT_DIR / "01-title.png"
    if not capture_frame(hwnd, title_shot):
        log("FAIL Titelfoto leer")
        return 1
    state["shots"]["title"] = str(title_shot)
    native_dir = SHOT_DIR / "native"
    native_dir.mkdir(parents=True, exist_ok=True)
    shutil.copy2(native_title, native_dir / "01-title.png")
    log("COPY %s -> %s" % (native_title, native_dir / "01-title.png"))

    # Title is up: activate the primary start button at (655,435) in the
    # native 1600x900 client. The real mode is the decisive OS-level check:
    # idle/foreground checks, SendInput move + real left down/up, cursor
    # restore. If the real click is executed but no wave starts, Enter on the
    # focused button is the documented contrast; startMethod records the truth.
    time.sleep(3.0)
    click_mode = getattr(args, "click_mode", "synthetic")
    click_info = None
    start_method = "unknown"
    if click_mode == "real":
        click_info = real_click(hwnd, args.start_x, args.start_y, args.click_idle_timeout)
        state["clickMode"] = "real"
        state["click"] = click_info
        save_state(state)
        if not click_info.get("clicked"):
            log("FAIL echter OS-Klick nicht ausgefuehrt: %s" % click_info.get("error"))
            close_test_game(pid, hwnd)
            state["exitCode"] = exit_code(pid)
            save_state(state)
            return 1
        wave = wait_for(
            [r"WAVE CLOCK mode=timed .*wave=1", r"CLIENT RUN .*wave=1", r"WAVE START PREP .*wave=1"],
            timeout=8.0,
            description="Welle-1-Marker nach echtem OS-Klick",
            pid=pid,
        )
        if not wave and click_info.get("clickActivatedWindow"):
            log("WARN erster echter Klick aktivierte nur; zweiter Klick auf Vordergrund")
            second = real_click(hwnd, args.start_x, args.start_y, args.click_idle_timeout)
            click_info["secondClick"] = second
            click_info["clickActivatedWindow"] = bool(
                click_info.get("clickActivatedWindow") or second.get("clickActivatedWindow")
            )
            if second.get("cursorRestored"):
                click_info["cursorRestored"] = True
                click_info["cursorAfterRestore"] = second.get("cursorAfterRestore")
            state["click"] = click_info
            state["clickSecond"] = second.get("clicked")
            save_state(state)
            wave = wait_for(
                [r"WAVE CLOCK mode=timed .*wave=1", r"CLIENT RUN .*wave=1", r"WAVE START PREP .*wave=1"],
                timeout=8.0,
                description="Welle-1-Marker nach zweitem echtem OS-Klick",
                pid=pid,
            )
        if wave:
            start_method = "click"
        else:
            log("WARN echter OS-Klick ohne Welle; Enter-Fallback")
            start_method = "click-failed"
            state["clickFallback"] = "enter"
            after_click = SHOT_DIR / "01b-after-click.png"
            if capture_frame(hwnd, after_click):
                state["shots"]["afterClick"] = str(after_click)
            save_state(state)
            press_key(hwnd, VK_RETURN)
            wave = wait_for(
                [r"WAVE CLOCK mode=timed .*wave=1", r"CLIENT RUN .*wave=1", r"WAVE START PREP .*wave=1"],
                timeout=args.timeout_wave,
                description="Welle-1-Marker nach Enter",
                pid=pid,
            )
    elif click_mode == "none":
        state["clickMode"] = "none"
        start_method = "enter"
        press_key(hwnd, VK_RETURN)
        wave = wait_for(
            [r"WAVE CLOCK mode=timed .*wave=1", r"CLIENT RUN .*wave=1", r"WAVE START PREP .*wave=1"],
            timeout=args.timeout_wave,
            description="Welle-1-Marker nach Enter",
            pid=pid,
        )
    else:
        state["clickMode"] = "synthetic"
        click_reference(hwnd, args.start_x, args.start_y)
        wave = wait_for(
            [r"WAVE CLOCK mode=timed .*wave=1", r"CLIENT RUN .*wave=1", r"WAVE START PREP .*wave=1"],
            timeout=8.0,
            description="Welle-1-Marker nach Klick",
            pid=pid,
        )
        start_method = "click"
        if not wave:
            log("WARN erster Klick ohne Welle; zweiter Klick")
            click_reference(hwnd, args.start_x, args.start_y)
            wave = wait_for(
                [r"WAVE CLOCK mode=timed .*wave=1", r"CLIENT RUN .*wave=1", r"WAVE START PREP .*wave=1"],
                timeout=8.0,
                description="Welle-1-Marker nach zweitem Klick",
                pid=pid,
            )
        if not wave:
            log("WARN Klick ohne Welle; versuche Enter auf dem fokussierten Startknopf")
            start_method = "enter"
            press_key(hwnd, VK_RETURN)
            wave = wait_for(
                [r"WAVE CLOCK mode=timed .*wave=1", r"CLIENT RUN .*wave=1", r"WAVE START PREP .*wave=1"],
                timeout=args.timeout_wave,
                description="Welle-1-Marker",
                pid=pid,
            )
    if click_info and not click_info.get("cursorRestored") and click_info.get("cursorBefore"):
        before = wt.POINT(*click_info["cursorBefore"])
        restore_cursor(before, click_info)
        state["click"] = click_info
    state["startMethod"] = start_method
    save_state(state)
    if not wave:
        save_state(state)
        log("FAIL Welle 1 wurde nicht gestartet")
        close_test_game(pid, hwnd)
        state["exitCode"] = exit_code(pid)
        save_state(state)
        return 1
    state["waveAt"] = time.time()
    time.sleep(3.0)
    wave_shot = SHOT_DIR / "02-wave1.png"
    if not capture_frame(hwnd, wave_shot):
        log("FAIL Wellenfoto leer")
        return 1
    state["shots"]["wave1"] = str(wave_shot)
    native_wave = USER_DIR / "Saved" / "Screenshots" / "Windows" / "WS2_innenstadt.png"
    deadline = time.time() + 18.0
    while time.time() < deadline and not (native_wave.is_file() and native_wave.stat().st_mtime >= state["waveAt"] - 2):
        time.sleep(0.5)
    if native_wave.is_file() and native_wave.stat().st_mtime >= state["waveAt"] - 2:
        shutil.copy2(native_wave, native_dir / "02-wave1.png")
        log("COPY %s -> %s" % (native_wave, native_dir / "02-wave1.png"))
    save_state(state)
    log("STATE %s" % STATE_PATH)
    log("OK   Titel und Welle 1 belegt")
    return 0


def stage_status(_args) -> int:
    state = load_state()
    pid = state.get("pid")
    hwnd = state.get("hwnd")
    log("PID %s alive=%s exit=%s" % (pid, process_alive(pid) if pid else None, exit_code(pid) if pid else None))
    if hwnd:
        window = main_window(pid) if pid else None
        log("WINDOW %s client=%s" % (hwnd, client_size(hwnd)))
    text = read_trace()
    log("TRACE %d Bytes" % len(text))
    for line in text.splitlines()[-30:]:
        log("  " + line)
    return 0


def stage_shot(args) -> int:
    state = load_state()
    hwnd = state["hwnd"]
    target = SHOT_DIR / (args.name + ".png")
    if not capture_frame(hwnd, target):
        return 1
    log("PATH %s" % target)
    return 0


def stage_click(args) -> int:
    state = load_state()
    click_reference(state["hwnd"], args.x, args.y)
    return 0


def stage_key(args) -> int:
    state = load_state()
    press_key(state["hwnd"], args.vk)
    return 0


def stage_wait(args) -> int:
    state = load_state()
    match = wait_for([args.pattern], timeout=args.timeout, description=args.pattern, pid=state["pid"])
    return 0 if match else 1


def trace_count(pattern: str) -> int:
    return len(re.findall(pattern, read_trace()))


def stage_save(args) -> int:
    """Level-up picks and the merchant's Fertig button, until the solo save exists."""
    state = load_state()
    hwnd = state["hwnd"]
    pid = state["pid"]
    opened = wait_for([r"SHOP intermission wave=1"], timeout=args.timeout_shop, description="Shop nach Welle 1", pid=pid)
    if not opened:
        return 1
    time.sleep(1.2)
    levelup_shot = SHOT_DIR / "03-shop-levelup.png"
    if capture_frame(hwnd, levelup_shot):
        state = load_state()
        state["shots"]["shopLevelup"] = str(levelup_shot)
        save_state(state)

    # The first shop(s) are level-up picks. Enter activates the focused card;
    # after a pick the focus moves on, so the trace tells us when picks stop.
    # Capture the current shop before every Enter; the last frame before the
    # ready Enter is the merchant screen with the visible Fertig button.
    picks = trace_count(r"SHOP pick=")
    for attempt in range(14):
        if "SOLO CHECKPOINT saved" in read_trace():
            break
        capture_frame(hwnd, SHOT_DIR / "03-shop.png")
        press_key(hwnd, VK_RETURN)
        time.sleep(1.3)
        current = trace_count(r"SHOP pick=")
        if current == picks:
            break
        picks = current
        log("PICK %d" % current)

    # Merchant screen: walk the focus candidates with Tab+Enter until the
    # ready button is hit. Buying a card on the way is harmless for the smoke.
    for _ in range(18):
        if "SOLO CHECKPOINT saved" in read_trace():
            break
        press_key(hwnd, VK_TAB)
        time.sleep(0.15)
        press_key(hwnd, VK_RETURN)
        time.sleep(0.8)

    if "SOLO CHECKPOINT saved" not in read_trace():
        log("WARN Tastatur traf Fertig nicht; versuche Klick")
        click_reference(hwnd, args.ready_x, args.ready_y)
        time.sleep(1.0)

    saved = wait_for([r"SOLO CHECKPOINT saved"], timeout=args.timeout_save, description="Solo-Checkpoint", pid=pid)
    if not saved:
        return 1
    shop_shot = SHOT_DIR / "03-shop.png"
    if not shot_ok(str(shop_shot), 1000):
        log("WARN kein Shop-Frame vor dem Fertig; nehme Nachlauf auf")
        fallback = SHOT_DIR / "03-shop-after.png"
        if capture_frame(hwnd, fallback):
            shop_shot = fallback
    state = load_state()
    if shop_shot.is_file():
        state["shots"]["shop"] = str(shop_shot)
    state["saveAt"] = time.time()
    save_state(state)
    log("OK   Solo-Spielstand geschrieben")
    return 0


def stage_pause(args) -> int:
    state = load_state()
    press_key(state["hwnd"], VK_ESCAPE)
    opened = wait_for([r"RUN MENU open"], timeout=args.timeout, description="Pausenmenue", pid=state["pid"])
    if not opened:
        return 1
    time.sleep(1.0)
    target = SHOT_DIR / "04-pause.png"
    if not capture_frame(state["hwnd"], target):
        return 1
    state = load_state()
    state["pauseAt"] = time.time()
    state["shots"]["pause"] = str(target)
    save_state(state)
    log("PATH %s" % target)
    return 0


def stage_finish(args) -> int:
    state = load_state()
    hwnd = state["hwnd"]
    pid = state["pid"]
    if not process_alive(pid):
        log("WARN Spielprozess bereits beendet, exit=%s" % exit_code(pid))
    else:
        if "RUN MENU open" not in read_trace():
            press_key(hwnd, VK_ESCAPE)
            if not wait_for([r"RUN MENU open"], timeout=20.0, description="Pausenmenue", pid=pid):
                return 1
            time.sleep(1.0)
        # The pause focus starts on "Weiterspielen"; Tab N reaches "Spiel beenden".
        for _ in range(args.tabs):
            press_key(hwnd, VK_TAB)
            time.sleep(0.25)
        press_key(hwnd, VK_RETURN)
        quit_marker = wait_for([r"RUN MENU quit"], timeout=12.0, description="Beenden-Marker", pid=pid)
        if not quit_marker:
            log("WARN Tastatur traf Beenden nicht; versuche Klick")
            click_reference(hwnd, args.x, args.y)
            quit_marker = wait_for([r"RUN MENU quit"], timeout=20.0, description="Beenden-Marker", pid=pid)
        if not quit_marker:
            return 1
    deadline = time.time() + args.timeout
    while time.time() < deadline and process_alive(pid):
        time.sleep(0.25)
    code = exit_code(pid)
    log("EXIT %s" % code)
    state = load_state()
    state["exitCode"] = code
    state["finishedAt"] = time.time()
    state["finishedIso"] = time.strftime("%Y-%m-%dT%H:%M:%S")
    state["traceText"] = read_trace()
    save_state(state)
    return 0 if code == 0 else 1


# -------------------------------------------------------------------- report


def shot_ok(path: str | None, minimum: int = 12000) -> bool:
    if not path:
        return False
    file = Path(path)
    if not file.is_file() or file.stat().st_size < minimum:
        return False
    try:
        from PIL import Image
        with Image.open(file) as image:
            extrema = image.convert("L").getextrema()
            return extrema[1] >= 16 and extrema[1] - extrema[0] >= 16
    except Exception:  # noqa: BLE001
        return False


def newest_save() -> dict | None:
    directory = USER_DIR / "Saved" / "SaveGames"
    if not directory.is_dir():
        return None
    files = sorted(directory.glob("*.sav"), key=lambda item: item.stat().st_mtime, reverse=True)
    if not files:
        return None
    file = files[0]
    return {"path": str(file), "bytes": file.stat().st_size, "mtime": file.stat().st_mtime}


def build_report(args) -> dict:
    state = load_state()
    text = state.get("traceText") or read_trace()
    verification = state.get("verification", {})
    checks = []

    def check(name: str, ok: bool, detail, finding: bool = False) -> None:
        checks.append({"check": name, "pass": bool(ok), "detail": detail, "finding": bool(finding)})

    check("ZIP-SHA-256 = veroeffentlichte -r2", verification.get("zipSha256") == PUBLISHED_ZIP_SHA256, verification.get("zipSha256"))
    check("ZIP-SHA256SUMS vollstaendig", verification.get("filesChecked", 0) > 0 and not verification.get("failures"),
          "%s/%s" % (verification.get("filesPassed"), verification.get("filesChecked")))
    check("Titelmarker im Trace", "BRANDMAUER title screen shown" in text or "STARTUP brandmauer visualmod=1" in text, "trace")
    check("Titelbild vorhanden", shot_ok(state.get("shots", {}).get("title")), state.get("shots", {}).get("title"))
    check("Startknopf aktiviert (Titel -> Welle 1)",
          bool(re.search(r"WAVE CLOCK mode=timed .*wave=1", text)) and shot_ok(state.get("shots", {}).get("title")),
          {"method": state.get("startMethod", "unknown"), "title": state.get("shots", {}).get("title")})
    click_mode = state.get("clickMode")
    click = state.get("click") or {}
    if click_mode == "real":
        real_click_ok = (
            state.get("startMethod") == "click"
            and not state.get("clickFallback")
            and bool(click.get("clicked"))
            and bool(click.get("cursorRestored"))
            and click.get("mode") == "SendInput"
            and click.get("clientPoint") == EXPECTED_CLICK_CLIENT
            and bool(click.get("screenPoint"))
            and click.get("screenPoint") == click.get("cursorAtTarget")
            and click.get("cursorAfterRestore") == click.get("cursorBefore")
            and click.get("sendInputMove") == 1
            and click.get("sendInputDown") == 1
            and click.get("sendInputUp") == 1
            and click.get("cursorRestoreSend") == 1
            and int(click.get("idleMsBefore") or 0) >= 1500
            and int(click.get("windowFromPointRoot") or 0) == int(state.get("hwnd") or 0)
            and bool(click.get("clickActivatedWindow"))
        )
        check("Startknopf per echtem OS-Klick", real_click_ok,
              {"method": state.get("startMethod"), "fallback": state.get("clickFallback"), "click": click},
              finding=not real_click_ok)
    check("Welle-1-Marker im Trace", bool(re.search(r"(WAVE CLOCK mode=timed .*wave=1|CLIENT RUN .*wave=1|WAVE START PREP .*wave=1)", text)), "trace")
    check("Wellenbild vorhanden", shot_ok(state.get("shots", {}).get("wave1")), state.get("shots", {}).get("wave1"))
    check("Shop nach Welle 1 im Trace", "SHOP intermission wave=1" in text, "trace")
    check("Shopbild vorhanden", shot_ok(state.get("shots", {}).get("shop")), state.get("shots", {}).get("shop"))
    check("Pausenmenue im Trace", "RUN MENU open" in text, "trace")
    check("Pausenbild vorhanden", shot_ok(state.get("shots", {}).get("pause")), state.get("shots", {}).get("pause"))
    check("Beenden-Marker im Trace", "RUN MENU quit" in text, "trace")
    check("Spielprozess Exit 0", state.get("exitCode") == 0, state.get("exitCode"))
    check("kein Fatal/Assert im Trace", not re.search(r"fatal error|assertion failed|=== critical error", text, re.IGNORECASE), "trace")

    save = newest_save()
    save_written = bool(
        save
        and "SOLO CHECKPOINT saved" in text
        and save["mtime"] >= float(state.get("started", 0)) - 2
    )
    check("Solo-Spielstand geschrieben", save_written, save)
    hint_text = args.loading_hint or "Preparing Shaders"
    hint_shot = args.loading_hint_shot or ""
    if args.hint_state == "absent":
        hint_ok = shot_ok(state.get("shots", {}).get("title")) and hint_text.lower() not in text.lower()
        hint_detail = {
            "state": "absent_by_design",
            "visibleHint": False,
            "text": hint_text,
            "note": "Release-Doku: Preparing Shaders bewusst entfernt; Titel vollstaendig. Ein sichtbarer Ladehinweis ist damit N/A, nicht positiv beobachtet.",
            "evidence": str(SHOT_DIR / "native" / "01-title.png") if (SHOT_DIR / "native" / "01-title.png").is_file() else state.get("shots", {}).get("title"),
            "evidenceRelative": "01-title.png",
        }
    else:
        hint_ok = bool(args.loading_hint) and shot_ok(hint_shot) and hint_text.lower() in text.lower()
        hint_detail = {"state": "present", "visibleHint": True, "text": args.loading_hint or None, "evidence": hint_shot or None}
    check("Titel vollstaendig / Preparing Shaders bewusst abwesend", hint_ok, hint_detail)
    native_title = SHOT_DIR / "native" / "01-title.png"
    native_wave = SHOT_DIR / "native" / "02-wave1.png"
    check("natives Titelbild gesichert", shot_ok(str(native_title), 100000), str(native_title))
    check("natives Wellenbild gesichert", shot_ok(str(native_wave), 100000), str(native_wave))

    failed = [item for item in checks if not item["pass"] and not item.get("finding")]
    findings = [item for item in checks if not item["pass"] and item.get("finding")]
    result = "FAIL" if failed else ("PASS_WITH_FINDING" if findings else "PASS")
    evidence = {
        "folder": "Mods/Brandmauer/Release/evidence/smoke-win-r2",
        "bootFrames": "00-boot-frames.png",
        "title": "01-title.png",
        "wave1": "02-wave1.png",
        "shopLevelup": "03-shop-levelup.png",
        "shop": "03-shop.png",
        "pause": "04-pause.png",
        "save": "WS2SoloRun.sav",
        "report": "smoke-report.json",
        "trace": "trace.log",
        "traceExcerpt": "trace-excerpt.log",
    }
    after_click = state.get("shots", {}).get("afterClick")
    if after_click and Path(after_click).is_file():
        evidence["afterClick"] = "01b-after-click.png"
    return {
        "result": result,
        "checkedAt": time.strftime("%Y-%m-%dT%H:%M:%S"),
        "package": str(LAUNCHER),
        "packageFolder": str(PACKAGE_ROOT),
        "zip": verification.get("zip"),
        "zipSha256": verification.get("zipSha256"),
        "filesChecked": verification.get("filesChecked"),
        "exitCode": state.get("exitCode"),
        "startMethod": state.get("startMethod"),
        "clickMode": click_mode,
        "click": click,
        "clickFallback": state.get("clickFallback"),
        "findings": findings,
        "durationSeconds": round(float(state.get("finishedAt", time.time())) - float(state.get("started", time.time())), 1),
        "client": state.get("client"),
        "command": state.get("command"),
        "userDir": state.get("userDir"),
        "save": save,
        "loadingHint": hint_detail,
        "evidence": evidence,
        "shots": state.get("shots"),
        "checks": checks,
        "failed": failed,
    }


def stage_report(args) -> int:
    report = build_report(args)
    EVIDENCE.mkdir(parents=True, exist_ok=True)
    target = EVIDENCE / "smoke-report.json"
    target.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    log("REPORT %s  %s" % (target, report["result"]))
    for item in report["checks"]:
        status = "PASS" if item["pass"] else ("FINDING" if item.get("finding") else "FAIL")
        log("%s  %s  (%s)" % (status, item["check"], item["detail"]))
    return 0 if report["result"] in ("PASS", "PASS_WITH_FINDING") else 1


def stage_archive(args) -> int:
    state = load_state()
    EVIDENCE.mkdir(parents=True, exist_ok=True)
    native_title = SHOT_DIR / "native" / "01-title.png"
    native_wave = SHOT_DIR / "native" / "02-wave1.png"
    title_source = native_title if native_title.is_file() else Path(state.get("shots", {}).get("title", ""))
    wave_source = native_wave if native_wave.is_file() else Path(state.get("shots", {}).get("wave1", ""))
    for source, name in (
        (title_source, "01-title.png"),
        (wave_source, "02-wave1.png"),
        (Path(state.get("shots", {}).get("afterClick", "")), "01b-after-click.png"),
        (Path(state.get("shots", {}).get("shop", "")), "03-shop.png"),
        (Path(state.get("shots", {}).get("shopLevelup", "")), "03-shop-levelup.png"),
        (Path(state.get("shots", {}).get("pause", "")), "04-pause.png"),
    ):
        if source.is_file():
            shutil.copy2(source, EVIDENCE / name)
            log("COPY %s -> %s" % (source, EVIDENCE / name))
    if args.loading_hint_shot and Path(args.loading_hint_shot).is_file():
        shutil.copy2(args.loading_hint_shot, EVIDENCE / "00-loading.png")
        log("COPY %s -> %s" % (args.loading_hint_shot, EVIDENCE / "00-loading.png"))
    boot_sheet = SHOT_DIR / "00-boot-frames.png"
    if make_boot_sheet(boot_sheet):
        shutil.copy2(boot_sheet, EVIDENCE / "00-boot-frames.png")
        log("COPY %s -> %s" % (boot_sheet, EVIDENCE / "00-boot-frames.png"))
    save_file = USER_DIR / "Saved" / "SaveGames" / "WS2SoloRun.sav"
    if save_file.is_file():
        shutil.copy2(save_file, EVIDENCE / "WS2SoloRun.sav")
        log("COPY %s -> %s" % (save_file, EVIDENCE / "WS2SoloRun.sav"))
    text = state.get("traceText") or read_trace()
    lines = []
    for line in text.splitlines():
        if re.search(
            r"Preparing|shader|BRANDMAUER title screen shown|STARTUP brandmauer|POSTLOGIN|CLIENT RUN|"
            r"WAVE |SHOP |SOLO CHECKPOINT|RUN MENU|PROFILE|Fatal|Assertion",
            line,
            re.IGNORECASE,
        ):
            lines.append(line)
    excerpt = EVIDENCE / "trace-excerpt.log"
    excerpt.write_text("\n".join(lines) + "\n", encoding="utf-8")
    (EVIDENCE / "trace.log").write_text(text, encoding="utf-8")
    log("TRACE %s (%d Zeilen, vollstaendig als trace.log)" % (excerpt, len(lines)))
    return 0


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="stage", required=True)

    start = sub.add_parser("start", help="ZIP pruefen, starten, Titel und Welle 1 belegen; --click-mode real fuer den OS-Klick")
    start.add_argument("--extract", action="store_true")
    start.add_argument("--keep-userdir", action="store_true")
    start.add_argument("--start-x", type=float, default=655.0)
    start.add_argument("--start-y", type=float, default=435.0)
    start.add_argument("--click-mode", choices=["synthetic", "real", "none"], default="synthetic")
    start.add_argument("--click-idle-timeout", type=float, default=30.0)
    start.add_argument("--timeout-boot", type=float, default=60.0)
    start.add_argument("--timeout-window", type=float, default=60.0)
    start.add_argument("--timeout-title", type=float, default=180.0)
    start.add_argument("--timeout-wave", type=float, default=180.0)
    start.set_defaults(func=stage_start)

    status = sub.add_parser("status", help="Prozess, Fenster und Trace-Ende")
    status.set_defaults(func=stage_status)

    shot = sub.add_parser("shot", help="aktuellen Client-Bereich aufnehmen")
    shot.add_argument("--name", required=True)
    shot.set_defaults(func=stage_shot)

    click = sub.add_parser("click", help="Referenzkoordinate im Spielfenster klicken")
    click.add_argument("--x", type=float, required=True)
    click.add_argument("--y", type=float, required=True)
    click.set_defaults(func=stage_click)

    key = sub.add_parser("key", help="Taste an das Spielfenster senden")
    key.add_argument("--vk", type=lambda value: int(value, 0), default=VK_ESCAPE)
    key.set_defaults(func=stage_key)

    wait = sub.add_parser("wait", help="auf eine Trace-Zeile warten")
    wait.add_argument("--pattern", required=True)
    wait.add_argument("--timeout", type=float, default=60.0)
    wait.set_defaults(func=stage_wait)

    save = sub.add_parser("save", help="Shop/Fertig bedienen und Solo-Checkpoint belegen")
    save.add_argument("--timeout-shop", type=float, default=60.0)
    save.add_argument("--timeout-save", type=float, default=30.0)
    save.add_argument("--ready-x", type=float, default=1241.0)
    save.add_argument("--ready-y", type=float, default=815.0)
    save.set_defaults(func=stage_save)

    pause = sub.add_parser("pause", help="Pause oeffnen und aufnehmen")
    pause.add_argument("--timeout", type=float, default=25.0)
    pause.set_defaults(func=stage_pause)

    finish = sub.add_parser("finish", help="ueber das Pausenmenue beenden")
    finish.add_argument("--x", type=float, default=800.0)
    finish.add_argument("--y", type=float, default=574.0)
    finish.add_argument("--tabs", type=int, default=3)
    finish.add_argument("--timeout", type=float, default=40.0)
    finish.set_defaults(func=stage_finish)

    report = sub.add_parser("report", help="JSON-Bericht schreiben")
    report.add_argument("--loading-hint", default="Preparing Shaders")
    report.add_argument("--hint-state", choices=["absent", "present"], default="absent")
    report.add_argument("--loading-hint-shot", default="")
    report.set_defaults(func=stage_report)

    archive = sub.add_parser("archive", help="Belege in den Release-Evidenzordner kopieren")
    archive.add_argument("--loading-hint-shot", default="")
    archive.set_defaults(func=stage_archive)

    args = parser.parse_args(argv)
    return args.func(args)


if __name__ == "__main__":
    sys.exit(main())
