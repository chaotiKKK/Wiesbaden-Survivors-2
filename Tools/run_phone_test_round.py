#!/usr/bin/env python3
"""One-step helper for the human phone test round (and LAN test preparation).

With a phone attached over ADB the script runs the whole technical part in one
go and leaves only the human test round open:

1. create a session folder with the fillable checklist ``PRUEFLISTE.md`` and a
   ``photos/`` folder,
2. install the expected APK from ``Dist`` (``adb install -r -d``),
3. run ``Tools/check_android_arm64_device.py`` (installed version/hash check,
   cold start after force-stop, foreground stability, crash/ANR window,
   screenshot),
4. collect diagnostics: device info, logcat, crash buffer and the app's
   session data from ``/sdcard/Android/data/de.wiesbadensurvivors.ws2/files``
   (including the in-game ``Saved/WS2/Perf.json`` if present),
5. write ``diagnosebericht.md`` and ``report.json``.

Without a device the script still prepares the session folder and reports
``PHONE_TEST_ROUND_BLOCKED``.  ``--prepare-only`` only creates the folder with
the checklist and photo directory.  The actual human test round (music,
flash receiver, game feel, result screen, LAN with two devices) stays with the
user; record date, time, result and a photo per issue in ``PRUEFLISTE.md``.

Usage:
    python Tools/run_phone_test_round.py --prepare-only
    python Tools/run_phone_test_round.py --version 1.1.73 --version-code 90
"""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import shutil
import subprocess
import sys
from datetime import datetime
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TOOLS = ROOT / "Tools"
if str(TOOLS) not in sys.path:
    sys.path.insert(0, str(TOOLS))

import check_android_arm64_device as device_check  # noqa: E402

DEFAULT_VERSION = device_check.DEFAULT_VERSION
DEFAULT_VERSION_CODE = device_check.DEFAULT_VERSION_CODE
PACKAGE = device_check.PACKAGE
CHECK_SCRIPT = TOOLS / "check_android_arm64_device.py"
EXTERNAL_FILES = f"/sdcard/Android/data/{PACKAGE}/files"
SAVED_ROOT = f"{EXTERNAL_FILES}/UnrealGame/WiesbadenSurvivors2/WiesbadenSurvivors2/Saved"
SAVED_WS2 = SAVED_ROOT + "/WS2"
SAVED_LOGS = SAVED_ROOT + "/Logs"
PERF_SUFFIX = "WS2/Perf.json"

VERDICT_OK = "PHONE_TEST_ROUND_OK"
VERDICT_BLOCKED = "PHONE_TEST_ROUND_BLOCKED"
VERDICT_FAILED = "PHONE_TEST_ROUND_FAILED"
VERDICT_PREPARED = "PHONE_TEST_ROUND_PREPARED"

PHONE_POINTS = (
    ("T1", "Musik BINKA 40: 2 Minuten zuhören – hörbar, klar, kein Knistern, nicht zu leise?"),
    ("T2", "Flash-Empfänger: im Lauf auslösen (Item aufnehmen und benutzen) – Wirkung sichtbar, HUD-Anzeige stimmt?"),
    ("T3", "Spielgefühl: bewegen, zielen, schießen, ausweichen – sofortige Reaktion, kein Ruckeln?"),
    ("T4", "Ergebnisbildschirm: Liste „SCHADEN JE QUELLE“ mit dem Finger scrollen – alle Zeilen lesbar, nichts abgeschnitten, Schließen klappt?"),
    ("T5", "Zwei Läufe: einmal gewinnen, einmal verlieren – beide Ergebnisbildschirme prüfen, kein Absturz/Einfrieren/Steuerungsverlust?"),
)
LAN_POINTS = (
    ("L1", "Beitritt: Host „Spiel starten → LAN eröffnen“, Gast „LAN suchen“ oder IP eingeben – in höchstens 2 Minuten in der Wartelobby?"),
    ("L2", "Zwei Wellen: gleiche Welle, gleiche Gegnerzahl, gleiche Stufenaufstiege, Bewegung/Schüsse des anderen sichtbar?"),
    ("L3", "Händlerpause: Kauf klappt, nächste Welle startet erst nach „Fertig“ beider Geräte?"),
    ("L4", "Trennen und wieder verbinden: Gast geht über Menü zum Titel und tritt derselben Partie bei – Partie läuft weiter, gleiche Welle?"),
    ("L5", "Rollen tauschen: einmal Host/Gast vertauscht wiederholen – kein Absturz, kein Verbindungsfehler?"),
)


def now_local() -> datetime:
    return datetime.now().astimezone()


def run_process(command, timeout=180):
    """Run one command and return (returncode, stdout, stderr) as text."""
    try:
        completed = subprocess.run(
            [str(part) for part in command],
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=timeout,
        )
    except (OSError, subprocess.TimeoutExpired) as error:
        return 127, "", str(error)
    return completed.returncode, completed.stdout or "", completed.stderr or ""


def locate_adb(explicit: str | None = None) -> Path | None:
    if explicit:
        path = Path(explicit)
        return path if path.is_file() else None
    env = __import__("os").environ.get("ADB")
    if env and Path(env).is_file():
        return Path(env)
    for root in device_check.sdk_roots():
        for name in ("adb.exe", "adb"):
            candidate = root / "platform-tools" / name
            if candidate.is_file():
                return candidate
    for name in ("adb", "adb.exe"):
        found = shutil.which(name)
        if found:
            return Path(found)
    return None


def sha256_file(path: Path) -> str:
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def parse_devices(output: str) -> list[dict]:
    devices = []
    for raw in output.splitlines():
        line = raw.strip()
        if not line or line.startswith("List of devices") or line.startswith("*"):
            continue
        parts = line.split()
        if len(parts) < 2:
            continue
        state = parts[1]
        model = ""
        for token in parts[2:]:
            if token.startswith("model:"):
                model = token.split(":", 1)[1]
        devices.append({"serial": parts[0], "state": state, "model": model})
    return devices


def select_device(devices: list[dict], serial: str | None) -> tuple[dict | None, str]:
    if serial:
        for device in devices:
            if device["serial"] == serial:
                if device["state"] == "device":
                    return device, ""
                return None, f"device {serial} has adb state {device['state']}"
        return None, f"device {serial} is not attached"
    ready = [device for device in devices if device["state"] == "device"]
    if ready:
        return ready[0], ""
    if not devices:
        return None, "no ADB device attached"
    states = ", ".join(f"{item['serial']}={item['state']}" for item in devices)
    return None, f"no usable ADB device ({states})"


def checklist_text(version: str, version_code: str, session: Path) -> str:
    lines = [
        f"# Prüfliste Telefon- und LAN-Test – Version {version} (Versionscode {version_code})",
        "",
        "Automatischer Teil: `python Tools/run_phone_test_round.py` (Ordner dieser Runde: "
        f"`{session.name}`).",
        "Die menschliche Prüfung bleibt offen; jeden Fehler mit Datum, Uhrzeit und Foto belegen.",
        "",
        "## Kopfdaten",
        "",
        "- **Datum:** ____.____.________  **Beginn (Uhrzeit):** ________  **Ende:** ________",
        "- **Prüfer/in:** ____________________  **Telefonmodell:** ____________________",
        "- **Android-Version:** ________  **ADB-Seriennummer:** ____________________",
        f"- **Spielversion laut Titel:** {version} (Versionscode {version_code})  "
        "**Titel zeigt Version 1.1.73:** [ ] ja [ ] nein",
        "- **WLAN/LAN:** Host-IP ____________________  Gast-IP ____________________  "
        "Firewall-Regel gesetzt: [ ] ja [ ] nein",
        "",
        "## A. Telefon-Testrunde (ein Gerät)",
        "",
        "| Nr. | Prüfpunkt | Datum | Uhrzeit | Ergebnis (gut/Fehler) | Beobachtung | Foto/Datei |",
        "| --- | --- | --- | --- | --- | --- | --- |",
    ]
    for code, text in PHONE_POINTS:
        lines.append(f"| {code} | {text} | | | | | |")
    lines += [
        "",
        "**Bestanden, wenn:** alle 5 Prüfpunkte mit `gut` bewertet sind, kein Absturz/Einfrieren/"
        "Steuerungsverlust in beiden Läufen auftritt, Musik hörbar und klar ist, der "
        "Ergebnisbildschirm komplett scrollbar ist und die Prüfliste vollständig ist.",
        "",
        "**Ergebnis Telefonrunde:** [ ] bestanden  [ ] nicht bestanden  "
        "**Unterschrift/Kürzel:** ____________________",
        "",
        "## B. LAN-Test mit zwei Geräten",
        "",
        "| Nr. | Prüfpunkt | Datum | Uhrzeit | Host-Ergebnis | Gast-Ergebnis | Beobachtung | Foto/Datei |",
        "| --- | --- | --- | --- | --- | --- | --- | --- |",
    ]
    for code, text in LAN_POINTS:
        lines.append(f"| {code} | {text} | | | | | | |")
    lines += [
        "",
        "**Bestanden, wenn:** Beitritt in höchstens 2 Minuten, zwei volle Wellen mit gleicher "
        "Welle/Gegnerzahl/Stufenaufstiegen, Händlerpause funktioniert, Wiederbeitritt in dieselbe "
        "Partie klappt, kein Absturz oder Verbindungsfehler auf beiden Geräten, Notiz mit Datum, "
        "Geräten, Version, Ergebnis je Punkt und Fehlern mit Foto vorliegt.",
        "",
        "**Ergebnis LAN-Test:** [ ] bestanden  [ ] nicht bestanden  "
        "**Unterschrift/Kürzel:** ____________________",
        "",
        "## C. Automatische Belege dieser Runde",
        "",
        "- `photosp/` – Screenshot aus dem Kaltstart (automatisch), weitere Fotos ergänzen.",
        "- `diagnostics/check-report.json` – Ergebnis von `check_android_arm64_device.py` "
        "(Version, Hash, Kaltstart, Vordergrund, Abstürze).",
        "- `diagnostics/logcat.txt`, `diagnostics/logcat-crash.txt` – Log und Absturzpuffer.",
        "- `diagnostics/device-info.txt` – Geräteinfos (Modell, Android, ABI, Batterie, Paket).",
        "- `diagnostics/session/` – Sitzungsdaten aus dem Spiel inklusive `Saved/WS2/Perf.json`.",
        "- `diagnosebericht.md`, `report.json` – Zusammenfassung und Maschinenbericht.",
        "",
    ]
    return "\n".join(lines).replace("photosp/", "photos/")


def prepare_session(session: Path, version: str, version_code: str) -> list[str]:
    session.mkdir(parents=True, exist_ok=True)
    (session / "photos").mkdir(exist_ok=True)
    (session / "diagnostics").mkdir(exist_ok=True)
    created = []
    checklist = session / "PRUEFLISTE.md"
    if not checklist.exists():
        checklist.write_text(checklist_text(version, version_code, session),
                             encoding="utf-8", newline="\n")
        created.append(str(checklist))
    return created


def _write_log(path: Path, command, rc: int, stdout: str, stderr: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    body = [f"$ {' '.join(str(part) for part in command)}", f"exit={rc}", ""]
    if stdout:
        body += ["--- stdout ---", stdout.rstrip("\n"), ""]
    if stderr:
        body += ["--- stderr ---", stderr.rstrip("\n"), ""]
    path.write_text("\n".join(body), encoding="utf-8", errors="replace", newline="\n")


def collect_diagnostics(adb: Path, serial: str, session: Path, runner) -> dict:
    diagnostics = session / "diagnostics"
    diagnostics.mkdir(parents=True, exist_ok=True)
    result: dict = {"errors": [], "commands": []}

    def run(cmd, timeout=120):
        command = [str(adb), "-s", serial] + [str(part) for part in cmd]
        rc, stdout, stderr = runner(command, timeout=timeout)
        result["commands"].append({"command": " ".join(str(part) for part in command), "exit": rc})
        return rc, stdout, stderr

    info_blocks = []
    for label, command in (
        ("getprop", ["shell", "getprop"]),
        ("wm size", ["shell", "wm", "size"]),
        ("wm density", ["shell", "wm", "density"]),
        ("dumpsys battery", ["shell", "dumpsys", "battery"]),
        ("dumpsys package", ["shell", "dumpsys", "package", PACKAGE]),
    ):
        rc, stdout, stderr = run(command)
        info_blocks.append(f"=== {label} (exit {rc}) ===\n{stdout.rstrip()}\n{stderr.rstrip()}\n")
    device_info = diagnostics / "device-info.txt"
    device_info.write_text("\n".join(info_blocks), encoding="utf-8", errors="replace",
                           newline="\n")
    result["device_info"] = str(device_info)

    rc, stdout, stderr = run(["logcat", "-d", "-b", "crash", "-v", "threadtime"], timeout=60)
    crash_path = diagnostics / "logcat-crash.txt"
    crash_text = stdout if rc == 0 else f"adb crash buffer failed (exit {rc}): {stderr}"
    crash_path.write_text(crash_text, encoding="utf-8", errors="replace", newline="\n")
    result["logcat_crash"] = str(crash_path)
    result["crash_lines"] = len(crash_text.splitlines())
    result["fatal_lines"] = [
        line.strip() for line in crash_text.splitlines()
        if re.search(r"FATAL EXCEPTION|\bANR\b", line)
    ][:20]

    listing = diagnostics / "session-listing.txt"
    lrc, lout, lerr = run(["shell", "ls", "-la", EXTERNAL_FILES], timeout=60)
    listing.write_text(lout + lerr, encoding="utf-8", errors="replace", newline="\n")
    result["listing"] = str(listing)

    session_target = diagnostics / "session"
    session_target.mkdir(exist_ok=True)
    # Pull the two relevant folders separately: the generic files directory can
    # contain files the shell user may list but not read (for example the UFS
    # manifest), and one protected file must not block the session data.
    ws2_rc, ws2_out, ws2_err = run(["pull", SAVED_WS2, str(session_target)], timeout=180)
    logs_rc, logs_out, logs_err = run(["pull", SAVED_LOGS, str(session_target)], timeout=180)
    if ws2_rc != 0:
        result["errors"].append(f"adb pull {SAVED_WS2} failed: {ws2_err.strip() or ws2_out.strip()}")
    if logs_rc != 0:
        result["errors"].append(f"adb pull {SAVED_LOGS} failed: {logs_err.strip() or logs_out.strip()}")
    files = []
    if session_target.exists():
        files = [path.relative_to(session_target).as_posix()
                 for path in sorted(session_target.rglob("*")) if path.is_file()]
    result["session_pull_ok"] = ws2_rc == 0
    result["logs_pull_ok"] = logs_rc == 0
    result["session_files"] = files[:200]
    perf_path = session_target / PERF_SUFFIX
    if perf_path.is_file():
        result["perf_file"] = str(perf_path)
        try:
            result["perf"] = json.loads(perf_path.read_text(encoding="utf-8", errors="replace"))
        except (OSError, ValueError) as error:
            result["errors"].append(f"cannot parse {perf_path}: {error}")
    return result


def _device_summary(device_info_path: Path) -> dict:
    summary: dict = {}
    try:
        text = device_info_path.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return summary
    for key in ("ro.product.model", "ro.product.cpu.abi", "ro.build.version.release",
                "ro.build.version.sdk"):
        match = re.search(rf"^\[{re.escape(key)}\]: \[(.*)\]$", text, re.MULTILINE)
        if match:
            summary[key] = match.group(1)
    return summary


def write_diagnose_report(session: Path, report: dict, checklist_name="PRUEFLISTE.md") -> Path:
    path = session / "diagnosebericht.md"
    lines = [
        f"# Diagnosebericht Telefon-Testrunde – Version {report['version']} "
        f"(Versionscode {report['version_code']})",
        "",
        f"- **Erstellt:** {report['finished']}",
        f"- **Urteil:** `{report['verdict']}`",
        f"- **Sitzungsordner:** `{session}`",
        f"- **Paket:** `{PACKAGE}`",
    ]
    if report.get("device"):
        device = report["device"]
        lines.append(f"- **Gerät:** {device.get('model') or '?'} "
                     f"(Serie `{device.get('serial')}`, ADB-Status `{device.get('state')}`)")
    if report.get("apk"):
        apk = report["apk"]
        lines.append(f"- **APK:** `{apk.get('path')}` – {apk.get('bytes')} Bytes, "
                     f"SHA-256 `{apk.get('sha256')}`" if apk.get("exists")
                     else f"- **APK:** `{apk.get('path')}` fehlt")
    lines += ["", "## Automatischer Installations- und Kaltstart-Check", ""]
    if report.get("blocked_reason"):
        lines.append(f"- **Blockiert:** {report['blocked_reason']}")
    install = report.get("install") or {}
    if install.get("attempted"):
        lines.append(f"- **Installation:** {'OK' if install.get('ok') else 'FEHLGESCHLAGEN'} – "
                     f"{install.get('message', '')}")
        lines.append(f"- Installationsprotokoll: `{install.get('log')}`")
    check = report.get("check") or {}
    if check.get("ran"):
        lines.append(f"- **`check_android_arm64_device.py`:** Exit {check.get('exit_code')}, "
                     f"Urteil `{check.get('verdict')}`")
        lines.append(f"- Check-Bericht: `{check.get('report')}`, Protokoll: `{check.get('log')}`")
        lines.append(f"- Screenshot(s): {report.get('photos') or 'keine'}")
    lines += ["", "## Geräteinfos", ""]
    device_info = report.get("device_props") or {}
    if device_info:
        for key, value in device_info.items():
            lines.append(f"- `{key}`: {value}")
    else:
        lines.append("- Keine Geräteinfos gesammelt.")
    lines.append(f"- Vollständig: `diagnostics/device-info.txt`")
    lines += ["", "## Log und Abstürze", ""]
    diagnostics = report.get("diagnostics") or {}
    if diagnostics:
        lines.append(f"- Logcat: `diagnostics/logcat.txt`")
        lines.append(f"- Absturzpuffer: `diagnostics/logcat-crash.txt` "
                     f"({diagnostics.get('crash_lines', 0)} Zeilen, "
                     f"{len(diagnostics.get('fatal_lines') or [])} FATAL/ANR-Treffer)")
        for line in diagnostics.get("fatal_lines") or []:
            lines.append(f"  - `{line}`")
    else:
        lines.append("- Keine Logs gesammelt.")
    lines += ["", "## Sitzungsdaten aus dem Spiel", ""]
    if diagnostics:
        lines.append(f"- Quelle auf dem Gerät: `{SAVED_WS2}` (Sitzung) und `{SAVED_LOGS}` (Logs)")
        lines.append(f"- Abzug: `diagnostics/session/` "
                     f"(Sitzung {'OK' if diagnostics.get('session_pull_ok') else 'fehlgeschlagen'}, "
                     f"Logs {'OK' if diagnostics.get('logs_pull_ok') else 'fehlgeschlagen'}), "
                     f"{len(diagnostics.get('session_files') or [])} Dateien")
        for name in diagnostics.get("session_files") or []:
            lines.append(f"  - `{name}`")
        perf = diagnostics.get("perf")
        if perf is not None:
            lines.append(f"- `Perf.json`: `{diagnostics.get('perf_file')}`")
            compact = json.dumps(perf, ensure_ascii=False)
            lines.append(f"  - Inhalt (gekürzt): `{compact[:600]}`")
        else:
            lines.append("- `Perf.json` nicht gefunden (Spiel erzeugt sie erst nach einem Lauf).")
        for error in diagnostics.get("errors") or []:
            lines.append(f"- Hinweis: {error}")
    else:
        lines.append("- Keine Sitzungsdaten gesammelt.")
    lines += [
        "",
        "## Menschliche Prüfliste",
        "",
        f"- Ausfüllbar: `{checklist_name}` (Datum, Uhrzeit, Ergebnis, Beobachtung, Foto je Punkt).",
        "- Fotos und Screenshot in `photos/` ablegen; jeder Fehler braucht Datum, Uhrzeit und Foto.",
        "- Die eigentliche Telefon- und LAN-Testrunde bleibt beim Nutzer.",
        "",
    ]
    path.write_text("\n".join(lines), encoding="utf-8", newline="\n")
    return path


def run_round(
    *,
    version: str,
    version_code: str,
    apk: Path,
    out_dir: Path | None = None,
    adb_path: Path | None = None,
    serial: str | None = None,
    prepare_only: bool = False,
    observe_seconds: float = 15.0,
    runner=run_process,
    check_runner=None,
    explicit_adb: str | None = None,
    stamp: str | None = None,
) -> tuple[int, dict]:
    """Run one phone test round; returns (exit code, report dict)."""
    started = now_local()
    if out_dir is None:
        out_dir = ROOT / "Build" / f"PhoneTest-{version}-{started.strftime('%Y%m%d-%H%M%S')}"
    session = Path(out_dir)
    prepare_session(session, version, version_code)
    checklist = session / "PRUEFLISTE.md"
    photos = session / "photos"
    diagnostics = session / "diagnostics"
    report: dict = {
        "version": version,
        "version_code": version_code,
        "package": PACKAGE,
        "started": started.isoformat(timespec="seconds"),
        "finished": None,
        "session": str(session),
        "checklist": str(checklist),
        "apk": {"path": str(apk), "exists": apk.is_file()},
        "status": "prepared",
        "verdict": VERDICT_PREPARED,
        "blocked_reason": None,
        "device": None,
        "device_props": {},
        "install": {"attempted": False, "ok": False, "message": "", "log": str(diagnostics / "install.log")},
        "check": {"ran": False, "exit_code": None, "verdict": None,
                  "report": str(diagnostics / "check-report.json"),
                  "log": str(diagnostics / "check.log")},
        "diagnostics": {},
        "photos": [],
    }
    if apk.is_file():
        report["apk"]["sha256"] = sha256_file(apk)
        report["apk"]["bytes"] = apk.stat().st_size

    def finish(status: str, verdict: str, exit_code: int, reason: str | None = None) -> tuple[int, dict]:
        report["status"] = status
        report["verdict"] = verdict
        report["blocked_reason"] = reason
        report["finished"] = now_local().isoformat(timespec="seconds")
        write_diagnose_report(session, report)
        (session / "report.json").write_text(
            json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8", newline="\n"
        )
        if verdict != VERDICT_PREPARED:
            print(verdict)
            if reason:
                print(f"INFO  {reason}")
            print(f"INFO  Sitzungsordner: {session}")
        return exit_code, report

    if prepare_only:
        return finish("prepared", VERDICT_PREPARED, 0)

    adb = Path(adb_path) if adb_path else (locate_adb(explicit_adb) if explicit_adb is not False else None)
    if adb is None or not adb.is_file():
        return finish("blocked", VERDICT_BLOCKED, 1,
                       "adb not found; set ADB, ANDROID_HOME or --adb")
    report["adb"] = str(adb)
    rc, stdout, stderr = runner([str(adb), "devices", "-l"], timeout=60)
    if rc != 0:
        return finish("blocked", VERDICT_BLOCKED, 1,
                       f"adb devices failed: {stderr.strip() or stdout.strip()}")
    devices = parse_devices(stdout)
    device, reason = select_device(devices, serial)
    if device is None:
        return finish("blocked", VERDICT_BLOCKED, 1, reason)
    report["device"] = device
    report["serial"] = device["serial"]

    install_log = diagnostics / "install.log"
    install_command = [str(adb), "-s", device["serial"], "install", "-r", "-d", str(apk)]
    if apk.is_file():
        irc, iout, ierr = runner(install_command, timeout=300)
        _write_log(install_log, install_command, irc, iout, ierr)
        ok = irc == 0 and "Success" in iout
        report["install"] = {
            "attempted": True,
            "ok": ok,
            "message": (iout.strip() or ierr.strip() or f"exit={irc}")[-400:],
            "log": str(install_log),
        }
    else:
        report["install"]["attempted"] = False

    if check_runner is None:
        check_runner = runner
    check_cmd = [
        sys.executable, str(CHECK_SCRIPT),
        "--adb", str(adb),
        "--serial", device["serial"],
        "--apk", str(apk),
        "--expected-version", version,
        "--expected-version-code", str(version_code),
        "--observe-seconds", str(observe_seconds),
        "--screenshot-dir", str(photos),
        "--screenshot-count", "1",
        "--logcat-out", str(diagnostics / "logcat.txt"),
        "--json", str(diagnostics / "check-report.json"),
    ]
    crc, cout, cerr = check_runner(check_cmd, timeout=max(120, observe_seconds + 90))
    _write_log(diagnostics / "check.log", check_cmd, crc, cout, cerr)
    check_report_path = diagnostics / "check-report.json"
    check_verdict = None
    if check_report_path.is_file():
        try:
            parsed = json.loads(check_report_path.read_text(encoding="utf-8", errors="replace"))
            check_verdict = parsed.get("verdict") if isinstance(parsed, dict) else None
        except (OSError, ValueError):
            check_verdict = None
    if not check_verdict:
        lines = [line.strip() for line in cout.splitlines() if line.strip()]
        check_verdict = lines[-1] if lines else None
    report["check"] = {
        "ran": True,
        "exit_code": crc,
        "verdict": check_verdict,
        "report": str(check_report_path),
        "log": str(diagnostics / "check.log"),
    }

    try:
        collected = collect_diagnostics(adb, device["serial"], session, runner)
    except Exception as error:  # diagnostics must never hide the check verdict
        collected = {"errors": [f"diagnostic collection failed: {error}"], "commands": []}
    report["diagnostics"] = collected
    device_info = collected.get("device_info")
    report["device_props"] = _device_summary(Path(device_info)) if device_info else {}
    report["photos"] = sorted(
        path.relative_to(session).as_posix() for path in photos.rglob("*")
        if path.is_file()
    )

    install_ok = bool(report["install"]["ok"]) or not report["install"]["attempted"]
    check_ok = crc == 0 and check_verdict == device_check.VERDICT_OK
    if install_ok and check_ok:
        return finish("ok", VERDICT_OK, 0)
    reason = None
    if not install_ok:
        reason = "APK installation failed; see diagnostics/install.log"
    elif not check_ok:
        reason = f"device check ended with {check_verdict or 'no verdict'} (exit {crc})"
    return finish("failed", VERDICT_FAILED, 1, reason)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--version", default=DEFAULT_VERSION, help="expected release version")
    parser.add_argument("--version-code", default=DEFAULT_VERSION_CODE, help="expected version code")
    parser.add_argument("--apk", type=Path, default=None, help="APK to install and verify")
    parser.add_argument("--adb", default=None, help="path to adb (default: PATH, ADB, ANDROID_HOME)")
    parser.add_argument("--serial", default=None, help="adb serial when several devices are attached")
    parser.add_argument("--out", type=Path, default=None, help="session folder (default: Build/PhoneTest-<version>-<time>)")
    parser.add_argument("--prepare-only", action="store_true",
                        help="only create the session folder with PRUEFLISTE.md, photos/ and diagnostics/")
    parser.add_argument("--observe-seconds", type=float, default=15.0,
                        help="foreground observation window for the cold-start check (default 15)")
    args = parser.parse_args(argv)
    apk = args.apk or (ROOT / "Dist" / f"WiesbadenSurvivors2-{args.version}-Android-arm64.apk")
    if not apk.is_absolute():
        apk = (Path.cwd() / apk).resolve()
    code, report = run_round(
        version=args.version,
        version_code=str(args.version_code),
        apk=apk,
        out_dir=args.out,
        serial=args.serial,
        prepare_only=args.prepare_only,
        observe_seconds=args.observe_seconds,
        explicit_adb=args.adb,
    )
    if report["verdict"] == VERDICT_PREPARED:
        print(f"{VERDICT_PREPARED} dir={report['session']}")
    return code


if __name__ == "__main__":
    raise SystemExit(main())
