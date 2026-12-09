"""Drive a launched WiesbadenSurvivors2 window: find it, click its buttons and
capture its client area, so hero-select browsing and merchant rerolls can be shown
from the shipped exe instead of only preselected states."""
import ctypes
import ctypes.wintypes as wt
import subprocess
import sys
import time

user32 = ctypes.WinDLL("user32", use_last_error=True)
gdi32 = ctypes.WinDLL("gdi32", use_last_error=True)

WNDENUMPROC = ctypes.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)
PW_RENDERFULLCONTENT = 2
SRCCOPY = 0x00CC0020
DIB_RGB_COLORS = 0
BI_RGB = 0


class BITMAPINFOHEADER(ctypes.Structure):
    _fields_ = [("biSize", wt.DWORD), ("biWidth", wt.LONG), ("biHeight", wt.LONG),
                ("biPlanes", wt.WORD), ("biBitCount", wt.WORD), ("biCompression", wt.DWORD),
                ("biSizeImage", wt.DWORD), ("biXPelsPerMeter", wt.LONG),
                ("biYPelsPerMeter", wt.LONG), ("biClrUsed", wt.DWORD), ("biClrImportant", wt.DWORD)]


class BITMAPINFO(ctypes.Structure):
    _fields_ = [("bmiHeader", BITMAPINFOHEADER), ("bmiColors", wt.DWORD * 3)]


def windows_for(pid):
    found = []

    def cb(hwnd, lparam):
        wpid = wt.DWORD()
        user32.GetWindowThreadProcessId(hwnd, ctypes.byref(wpid))
        if wpid.value == pid:
            length = user32.GetWindowTextLengthW(hwnd)
            buf = ctypes.create_unicode_buffer(length + 2)
            user32.GetWindowTextW(hwnd, buf, length + 2)
            rect = wt.RECT()
            user32.GetClientRect(hwnd, ctypes.byref(rect))
            found.append((hwnd, buf.value, rect.right - rect.left, rect.bottom - rect.top,
                          bool(user32.IsWindowVisible(hwnd))))
        return True

    user32.EnumWindows(WNDENUMPROC(cb), 0)
    return found


def capture(hwnd, path):
    rect = wt.RECT()
    user32.GetClientRect(hwnd, ctypes.byref(rect))
    w, h = rect.right - rect.left, rect.bottom - rect.top
    hdc = user32.GetDC(hwnd)
    mem = gdi32.CreateCompatibleDC(hdc)
    bmp = gdi32.CreateCompatibleBitmap(hdc, w, h)
    gdi32.SelectObject(mem, bmp)
    ok = user32.PrintWindow(hwnd, mem, PW_RENDERFULLCONTENT)
    info = BITMAPINFO()
    info.bmiHeader.biSize = ctypes.sizeof(BITMAPINFOHEADER)
    info.bmiHeader.biWidth = w
    info.bmiHeader.biHeight = -h
    info.bmiHeader.biPlanes = 1
    info.bmiHeader.biBitCount = 32
    info.bmiHeader.biCompression = BI_RGB
    buf = ctypes.create_string_buffer(w * h * 4)
    lines = gdi32.GetDIBits(mem, bmp, 0, h, buf, ctypes.byref(info), DIB_RGB_COLORS)
    gdi32.DeleteObject(bmp)
    gdi32.DeleteDC(mem)
    user32.ReleaseDC(hwnd, hdc)
    if lines != h:
        raise RuntimeError("GetDIBits returned %d of %d lines" % (lines, h))
    try:
        from PIL import Image
    except ImportError:
        return (ok, w, h, buf.raw)
    img = Image.frombuffer("RGBA", (w, h), buf.raw, "raw", "BGRA", 0, 1).convert("RGB")
    img.save(path)
    return (ok, w, h, img)


def click(hwnd, x, y):
    lp = (y << 16) | (x & 0xFFFF)
    user32.PostMessageW(hwnd, 0x0200, 0, lp)      # WM_MOUSEMOVE
    time.sleep(0.15)
    user32.PostMessageW(hwnd, 0x0201, 0x0001, lp)  # WM_LBUTTONDOWN
    time.sleep(0.12)
    user32.PostMessageW(hwnd, 0x0202, 0, lp)       # WM_LBUTTONUP


def key(hwnd, vk):
    user32.PostMessageW(hwnd, 0x0100, vk, 0)  # WM_KEYDOWN
    time.sleep(0.08)
    user32.PostMessageW(hwnd, 0x0101, vk, 0)  # WM_KEYUP



def child_pids(parent):
    """The packaged launcher starts WiesbadenSurvivors2-Win64-Shipping; input has
    to go to that child's window, not to the launcher stub."""
    out = subprocess.run(
        ["powershell.exe", "-NoProfile", "-Command",
         "(Get-CimInstance Win32_Process -Filter \"name='WiesbadenSurvivors2-Win64-Shipping.exe'\" | "
         "Where-Object { $_.ParentProcessId -eq %d } | Select-Object -ExpandProperty ProcessId)" % parent],
        capture_output=True, text=True)
    return [int(x) for x in out.stdout.split()]


def wait_game_window(launcher_pid, timeout=60):
    end = time.time() + timeout
    while time.time() < end:
        for pid in child_pids(launcher_pid):
            wins = [w for w in windows_for(pid) if w[3] > 300 and w[4]]
            if wins:
                return max(wins, key=lambda w: w[2] * w[3])
        time.sleep(1)
    raise SystemExit("no game window for launcher pid %d" % launcher_pid)

def wait_window(pid, timeout=45):
    end = time.time() + timeout
    while time.time() < end:
        wins = [w for w in windows_for(pid) if w[3] > 300 and w[4]]
        if wins:
            return max(wins, key=lambda w: w[2] * w[3])
        time.sleep(1)
    raise SystemExit("no window for pid %d: %r" % (pid, windows_for(pid)))


def client_to_screen(hwnd, x, y):
    pt = wt.POINT(x, y)
    user32.ClientToScreen(hwnd, ctypes.byref(pt))
    return pt.x, pt.y


def click_real(hwnd, x, y):
    """Real cursor click, for Slate widgets that ignore posted messages."""
    old = wt.POINT()
    user32.GetCursorPos(ctypes.byref(old))
    sx, sy = client_to_screen(hwnd, x, y)
    user32.SetCursorPos(sx, sy)
    time.sleep(0.08)
    user32.mouse_event(0x0002, 0, 0, 0, 0)  # LEFTDOWN
    time.sleep(0.08)
    user32.mouse_event(0x0004, 0, 0, 0, 0)  # LEFTUP
    time.sleep(0.1)
    user32.SetCursorPos(old.x, old.y)


def place_onscreen(hwnd):
    """Past runs left the window at a negative x, where real clicks can never land.

    The window is put on the primary monitor, not at a fixed offset, because
    multi-monitor desktops can start left of x=0."""
    screen_w = user32.GetSystemMetrics(0)
    screen_h = user32.GetSystemMetrics(1)
    width = min(1600, max(640, screen_w - 80))
    height = min(900, max(480, screen_h - 80))
    user32.MoveWindow(hwnd, 40, 30, width, height, True)
    time.sleep(0.6)
    user32.ShowWindow(hwnd, 9)  # SW_RESTORE
    force_foreground(hwnd)
    time.sleep(0.4)


def force_foreground(hwnd):
    """SetForegroundWindow fails while another app owns the input queue.

    Attaching to the foreground thread lifts that restriction, so real keys and
    wheel events reach the game window instead of the editor."""
    foreground = user32.GetForegroundWindow()
    if foreground == hwnd:
        return True
    current = ctypes.windll.kernel32.GetCurrentThreadId()
    target = user32.GetWindowThreadProcessId(foreground, None)
    attached = bool(user32.AttachThreadInput(current, target, True))
    try:
        user32.ShowWindow(hwnd, 9)
        user32.SetForegroundWindow(hwnd)
        user32.BringWindowToTop(hwnd)
        user32.SetFocus(hwnd)
    finally:
        if attached:
            user32.AttachThreadInput(current, target, False)
    time.sleep(0.4)
    return user32.GetForegroundWindow() == hwnd


def wheel_real(hwnd, client_x, client_y, clicks):
    """Real wheel input over the window; posted WM_MOUSEWHEEL is dropped by Slate."""
    sx, sy = client_to_screen(hwnd, client_x, client_y)
    user32.SetCursorPos(sx, sy)
    time.sleep(0.2)
    for _ in range(clicks):
        user32.mouse_event(0x0800, 0, 0, ctypes.c_uint(-120).value, 0)
        time.sleep(0.12)


def capture_client_screen(hwnd, path):
    """BitBlt the visible client area, so the bitmap is exactly what Slate draws
    and click coordinates in it are client coordinates."""
    rect = wt.RECT()
    user32.GetClientRect(hwnd, ctypes.byref(rect))
    w, h = rect.right - rect.left, rect.bottom - rect.top
    origin = wt.POINT(0, 0)
    user32.ClientToScreen(hwnd, ctypes.byref(origin))
    screen = user32.GetDC(None)
    mem = gdi32.CreateCompatibleDC(screen)
    bmp = gdi32.CreateCompatibleBitmap(screen, w, h)
    gdi32.SelectObject(mem, bmp)
    ok = gdi32.BitBlt(mem, 0, 0, w, h, screen, origin.x, origin.y, SRCCOPY)
    info = BITMAPINFO()
    info.bmiHeader.biSize = ctypes.sizeof(BITMAPINFOHEADER)
    info.bmiHeader.biWidth = w
    info.bmiHeader.biHeight = -h
    info.bmiHeader.biPlanes = 1
    info.bmiHeader.biBitCount = 32
    info.bmiHeader.biCompression = BI_RGB
    buf = ctypes.create_string_buffer(w * h * 4)
    lines = gdi32.GetDIBits(mem, bmp, 0, h, buf, ctypes.byref(info), DIB_RGB_COLORS)
    gdi32.DeleteObject(bmp)
    gdi32.DeleteDC(mem)
    user32.ReleaseDC(None, screen)
    if not ok or lines != h:
        raise RuntimeError("BitBlt %r lines %d of %d" % (ok, lines, h))
    from PIL import Image
    if w <= 0 or h <= 0:
        raise RuntimeError("empty client area")
    img = Image.frombuffer("RGBA", (w, h), buf.raw, "raw", "BGRA", 0, 1).convert("RGB")
    if path:
        img.save(path)
    return img


def key_real(vk):
    """Real keyboard event; posted keys are dropped while the game window is not active."""
    user32.keybd_event(vk, 0, 0, 0)
    time.sleep(0.06)
    user32.keybd_event(vk, 0, 2, 0)
    time.sleep(0.06)


def click_post(hwnd, x, y):
    """Post a click to the window itself.

    Windows refuses foreground focus while the Freebuff app is active, and a
    synthetic cursor click would land on that app instead. The window still
    processes WM_LBUTTONDOWN in its own client coordinates.
    """
    lparam = (y << 16) | (x & 0xFFFF)
    user32.PostMessageW(hwnd, 0x0200, 0, lparam)  # WM_MOUSEMOVE
    time.sleep(0.1)
    user32.PostMessageW(hwnd, 0x0201, 1, lparam)  # WM_LBUTTONDOWN, MK_LBUTTON
    time.sleep(0.08)
    user32.PostMessageW(hwnd, 0x0202, 0, lparam)  # WM_LBUTTONUP
    time.sleep(0.2)
