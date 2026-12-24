"""Drive the installed WS2 Shipping APK on the Poco via ADB for perf/haptic runs.

Usage:
  python -B Build/ws2_drive.py practice --out Build/practice
  python -B Build/ws2_drive.py measure --out Build/evidence_1.1.66 --seconds 75 --card-x 1600 --card-y 760
"""
import argparse
import os
import subprocess
import sys
import time
from pathlib import Path

ADB = r"C:/Users/HP/AppData/Local/Android/Sdk/platform-tools/adb.exe"
SERIAL = "f030379a"
PKG = "de.wiesbadensurvivors.ws2"
ACTIVITY = f"{PKG}/com.epicgames.unreal.GameActivity"
SAVED = "files/UnrealGame/WiesbadenSurvivors2/WiesbadenSurvivors2/Saved/WS2"
FRAMES = f"{SAVED}/perf_frames.csv"
HAPTICS = f"{SAVED}/perf_haptics.csv"

# Physical 3200x1440 touch coordinates.
DPAD = {"up": (374, 528), "left": (251, 650), "right": (499, 650), "down": (374, 774)}
BTN = {"menu": (3065, 930), "slap": (2810, 1070), "evade": (2520, 1212), "ability": (2667, 1212),
       "close": (2940, 1212), "reroll": (3105, 1212), "fire": (2810, 1362)}


def adb(*args, timeout=30, capture=False):
    cmd = [ADB, "-s", SERIAL] + list(args)
    if capture:
        return subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, timeout=timeout).stdout
    return subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=timeout, text=True)


def sh(cmd, timeout=30):
    r = adb("shell", cmd, timeout=timeout)
    return (r.stdout or "") + (r.stderr or "")


def tap(x, y):
    sh(f"input tap {x} {y}", timeout=10)


def hold(x, y, ms):
    sh(f"input swipe {x} {y} {x} {y} {int(ms)}", timeout=ms / 1000.0 + 10)


def swipe(x1, y1, x2, y2, ms):
    sh(f"input swipe {x1} {y1} {x2} {y2} {int(ms)}", timeout=ms / 1000.0 + 10)


def screencap(path):
    path = Path(path)
    data = adb("exec-out", "screencap", "-p", timeout=20, capture=True)
    if not data.startswith(b"\x89PNG"):
        raise RuntimeError(f"screencap failed ({len(data)} bytes)")
    path.write_bytes(data)
    return path


def preview(png_path, jpg_path, width=640):
    from PIL import Image
    im = Image.open(png_path).convert("RGB")
    h = int(round(im.height * width / im.width))
    im.resize((width, h)).save(jpg_path, quality=82)


def read_csv_tail(rel_path, min_cols):
    r = adb("shell", f"run-as {PKG} tail -n 60 {rel_path}", timeout=10)
    rows = []
    for line in (r.stdout or "").splitlines():
        parts = line.strip().split(",")
        if len(parts) < min_cols:
            continue
        try:
            float(parts[0])
        except ValueError:
            continue
        rows.append(parts)
    return rows


def latest_state():
    rows = read_csv_tail(FRAMES, 8)
    best = None
    for p in rows:
        try:
            row = {"t": float(p[0]), "ms": float(p[1]), "wave": int(p[2]), "alive": int(p[3]),
                   "shop": int(p[4]), "levelup": int(p[5]), "run": int(p[6]), "finished": int(p[7])}
        except ValueError:
            continue
        if best is None or row["t"] > best["t"]:
            best = row
    return best


def haptic_events():
    rows = read_csv_tail(HAPTICS, 5)
    out = []
    for p in rows:
        try:
            out.append({"t": float(p[0]), "event": p[1], "dur": int(p[2]), "usage": p[3], "call_us": float(p[4])})
        except ValueError:
            continue
    return out


def read_haptic_counts():
    r = adb("shell", f"run-as {PKG} cat {HAPTICS}", timeout=15)
    counts = {}
    for line in (r.stdout or "").splitlines():
        p = line.strip().split(",")
        if len(p) < 5 or p[0] == "time_sec":
            continue
        counts[p[1]] = counts.get(p[1], 0) + 1
    return counts


def app_pid():
    r = sh(f"pidof {PKG}")
    return r.strip()


def clear_perf_files():
    sh(f"run-as {PKG} sh -c 'rm -f {FRAMES} {HAPTICS}'")


def launch_and_enter_groxs(log=print):
    """Cold start the Shipping app and navigate to GROXS/Neroberg/Einzelspieler start panel."""
    sh("input keyevent KEYCODE_WAKEUP")
    sh(f"am force-stop {PKG}")
    time.sleep(1.0)
    sh(f"am start -W -n {ACTIVITY}", timeout=30)
    time.sleep(9.0)
    tap(1028, 1048)  # EINZELSPIELER
    time.sleep(1.5)
    tap(1645, 795)  # GROXS hero tile
    time.sleep(1.0)
    swipe(1600, 1200, 1600, 450, 450)
    time.sleep(0.9)
    tap(1550, 1320)  # FIGUR BESTAETIGEN
    time.sleep(1.0)
    swipe(1600, 1200, 1600, 400, 450)
    time.sleep(0.5)
    swipe(1600, 1200, 1600, 400, 450)
    time.sleep(0.8)
    log("start panel ready")


def start_run(log=print):
    tap(1910, 735)  # EINZELSPIELER STARTEN
    t0 = time.time()
    while time.time() - t0 < 15:
        time.sleep(0.6)
        st = latest_state()
        if st and st["run"] == 1 and st["alive"] > 0 and st["wave"] >= 1:
            log(f"run started: {st}")
            return st
    st = latest_state()
    log(f"WARN run start timeout, latest state={st}")
    return st


def burst_touch(n=12, x=BTN["fire"][0], y=BTN["fire"][1]):
    # One on-device shell loop keeps inter-tap gaps tight (~80-120 ms).
    sh(f"for i in $(seq 1 {n}); do input tap {x} {y}; done", timeout=20)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("mode", choices=["practice", "measure", "curses"])
    ap.add_argument("--out", default="Build/practice")
    ap.add_argument("--seconds", type=float, default=60.0)
    ap.add_argument("--card-x", type=int, default=1600)
    ap.add_argument("--card-y", type=int, default=760)
    ap.add_argument("--skip-nav", action="store_true")
    args = ap.parse_args()
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    logf = open(out / "drive.log", "a", encoding="utf-8")

    def log(msg):
        line = f"[{time.strftime('%H:%M:%S')}] {msg}"
        print(line, flush=True)
        logf.write(line + "\n")
        logf.flush()

    if not args.skip_nav:
        sh("input keyevent KEYCODE_WAKEUP")
        sh(f"am force-stop {PKG}")
        clear_perf_files()
        time.sleep(1.0)
        launch_and_enter_groxs(log)
    st = start_run(log)
    if not st or st["run"] != 1:
        log("ABORT: run did not start")
        screencap(out / "abort.png")
        preview(out / "abort.png", out / "abort.jpg")
        return 2

    run_start = time.time()
    next_cast = 0.7
    next_burst = 7.5
    cast_gap = 13.0  # ability cooldown is 12 s
    cast_pending = None
    cast_plan = []
    burst_plan = []
    shot_idx = 0
    shop_entered = False
    shop_action_after = 0.0
    dirs = (("up", 1500), ("right", 1500), ("down", 1500), ("left", 1500))
    dir_i = 0
    reason = "time limit reached"

    def elapsed_now():
        return time.time() - run_start

    while elapsed_now() < args.seconds:
        st = latest_state()
        if st and st["finished"] == 1:
            reason = f"run finished (defeat) at {elapsed_now():.1f}s state={st}"
            break
        in_shop = bool(st and st["run"] == 1 and st["shop"] == 1)
        if in_shop:
            if not shop_entered:
                shop_entered = True
                log(f"SHOP open at {elapsed_now():.1f}s state={st}")
                time.sleep(0.3)
                if args.mode in ("practice", "curses"):
                    screencap(out / "shop_open.png")
                    preview(out / "shop_open.png", out / "shop_open.jpg")
                if st["levelup"] == 1 and args.mode == "practice":
                    log("practice: level-up shop left open for inspection")
                    return 0
            now = elapsed_now()
            if now >= shop_action_after:
                if st["levelup"] == 1:
                    log(f"tap reward card at ({args.card_x},{args.card_y}) t={now:.1f}s")
                    tap(args.card_x, args.card_y)
                else:
                    log(f"tap Fertig at t={now:.1f}s")
                    tap(3040, 1368)
                shop_action_after = now + 1.7
            time.sleep(0.25)
            continue
        shop_entered = False

        now = elapsed_now()
        if cast_pending and now - cast_pending["t"] >= 0.8:
            counts = read_haptic_counts()
            if counts.get("ability", 0) > cast_pending["before"]:
                log(f"cast {cast_pending['idx']} confirmed (tap at {cast_pending['t']:.1f}s, checked +{now - cast_pending['t']:.1f}s)")
                cast_plan.append(cast_pending["t"])
                next_cast = cast_pending["t"] + cast_gap
                cast_pending = None
            elif now - cast_pending["t"] > 4.5:
                log(f"cast {cast_pending['idx']} NOT confirmed; retry")
                cast_pending = None
                next_cast = now + 0.5

        now = elapsed_now()
        if cast_pending is None and now >= next_cast:
            before = read_haptic_counts().get("ability", 0)
            tap(*BTN["ability"])
            cast_t = elapsed_now()
            shot_idx += 1
            cast_pending = {"t": cast_t, "before": before, "idx": shot_idx}
            log(f"cast ability tap #{shot_idx} at {cast_t:.1f}s")
            time.sleep(0.42)
            if args.mode in ("practice", "curses"):
                name = f"cast_{shot_idx}"
                screencap(out / (name + ".png"))
                preview(out / (name + ".png"), out / (name + ".jpg"))
                log(f"screenshot {name}.png")
            next_cast = elapsed_now() + 1.0

        now = elapsed_now()
        if args.mode in ("practice", "measure") and now >= next_burst:
            n = 14 if args.mode == "measure" else 10
            log(f"touch burst ({n} taps) at {now:.1f}s")
            burst_plan.append((round(now, 2), n))
            burst_touch(n)
            next_burst = elapsed_now() + 10.0
            continue

        # Kite around the arena perimeter; one held D-pad press per loop pass.
        direction, ms = dirs[dir_i]
        dir_i = (dir_i + 1) % len(dirs)
        if elapsed_now() < args.seconds:
            hold(*DPAD[direction], ms)

    log(reason)
    if args.mode == "practice":
        screencap(out / "practice_end.png")
        preview(out / "practice_end.png", out / "practice_end.jpg")
    time.sleep(3.5)
    counts = read_haptic_counts()
    log(f"haptic counts so far: {counts}")
    log(f"casts={cast_plan} bursts={burst_plan}")
    logf.close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
