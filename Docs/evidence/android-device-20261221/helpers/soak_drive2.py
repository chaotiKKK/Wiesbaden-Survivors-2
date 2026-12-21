"""Drives the running solo match during the Rank-9 soak.

Alternates holding Fire (A) and moving with the virtual joystick, restarts the
run from the defeat card, records Perf.json samples and captures a few
screenshots for the evidence folder.
"""
import io
import subprocess
import sys
import time

from PIL import Image

ADB = r"C:\Users\HP\AppData\Local\Android\Sdk\platform-tools\adb.exe"
SERIAL = "f030379a"
PKG = "de.wiesbadensurvivors.ws2"
PERF = "files/UnrealGame/WiesbadenSurvivors2/WiesbadenSurvivors2/Saved/WS2/Perf.json"
EVID = "D:/WS2-FamilyFriendsBeta-1.1.23/Docs/evidence/android-device-20261221"
SERIES = "D:/WS2-FamilyFriendsBeta-1.1.23/Build/rank9-device-20261221/perf_series.jsonl"
TMP = "C:/Users/HP/AppData/Local/Temp/ws2phone"

DURATION = int(sys.argv[1]) if len(sys.argv) > 1 else 1400


def adb(args, timeout=40):
    try:
        return subprocess.run([ADB, "-s", SERIAL] + args, capture_output=True, timeout=timeout)
    except Exception:
        return None


def tap(x, y):
    adb(["shell", f"input touchscreen tap {x} {y}"])


def swipe(x1, y1, x2, y2, ms):
    adb(["shell", f"input swipe {x1} {y1} {x2} {y2} {ms}"], timeout=ms / 1000 + 15)


def log(line):
    with open(SERIES, "a", encoding="utf-8") as fh:
        fh.write(f"{time.strftime('%H:%M:%S')}\t{line}\n")


end = time.time() + DURATION
last_perf = 0.0
last_review = 0.0
last_game_shot = 0.0
deaths = 0
game_shots = 0
death_shot = False
i = 0
dirs = [(480, 1150, 560, 1050), (520, 1090, 440, 1190),
        (480, 1090, 560, 1190), (520, 1150, 440, 1050)]
log(f"DRIVER_START duration={DURATION}")
while time.time() < end:
    r = adb(["exec-out", "screencap", "-p"])
    img = None
    dead = False
    if r is not None and r.returncode == 0 and r.stdout[:8] == b"\x89PNG\r\n\x1a\n":
        try:
            img = Image.open(io.BytesIO(r.stdout)).convert("RGB")
            pr, pg, pb = img.getpixel((1250, 810))
            br = sum(img.getpixel((1400, 1050))) / 3
            dead = pr - pg > 30 and pr > 80 and br < 95
        except Exception:
            img = None
    now = time.time()
    if now - last_perf >= 8:
        p = adb(["shell", f"run-as {PKG} cat {PERF}"])
        if p is not None and p.returncode == 0:
            one = " ".join(p.stdout.decode("utf-8", "replace").split())
            log(one)
        last_perf = now
    if dead:
        deaths += 1
        if not death_shot and img is not None:
            img.save(f"{EVID}/phone/soak_defeat.png")
            death_shot = True
        log(f"DEATH_RESTART n={deaths}")
        tap(1453, 1027)
        time.sleep(3.0)
        continue
    # Hold fire, then move a bit in a rotating direction.
    swipe(2825, 768, 2827, 770, 2200)
    d = dirs[i % 4]
    swipe(d[0], d[1], d[2], d[3], 1400)
    i += 1
    now = time.time()
    if img is not None and now - last_game_shot >= 120 and game_shots < 3:
        img.save(f"{EVID}/phone/soak_gameplay_{game_shots + 1:02d}.png")
        game_shots += 1
        last_game_shot = now
    if img is not None and now - last_review >= 45:
        img.resize((900, int(900 * img.height / img.width))).save(
            f"{TMP}/soak_cur.jpg", quality=70)
        last_review = now
log(f"DRIVER_DONE deaths={deaths} game_shots={game_shots}")
