#!/usr/bin/env python3
"""Tests for Tools/run_phone_test_round.py (one-step phone test package)."""
from __future__ import annotations

import contextlib
import hashlib
import io
import json
import shutil
import sys
import tempfile
import unittest
from pathlib import Path

from Tools import run_phone_test_round as phone

ROOT = Path(__file__).resolve().parent.parent
SERIAL = "f030379a"


class FakeTools:
    """Fake adb plus fake device-check subprocess."""

    def __init__(self, *, devices="List of devices attached\n", check_verdict="ANDROID_ARM64_ACCEPTANCE_OK",
                 check_exit=0, install_out="Success\n", install_exit=0, pull_rc=0):
        self.devices = devices
        self.check_verdict = check_verdict
        self.check_exit = check_exit
        self.install_out = install_out
        self.install_exit = install_exit
        self.pull_rc = pull_rc
        self.adb_commands: list[list[str]] = []
        self.check_commands: list[list[str]] = []

    def adb(self, command, timeout=120):
        command = [str(part) for part in command]
        self.adb_commands.append(command)
        joined = " ".join(command)
        if joined.endswith("devices -l"):
            return 0, self.devices, ""
        if " install " in f" {joined} ":
            return self.install_exit, self.install_out, "" if self.install_exit == 0 else "Failure [INSTALL_FAILED]"
        if " pull " in f" {joined} ":
            if self.pull_rc != 0:
                return self.pull_rc, "", "remote object does not exist"
            target = Path(command[-1])
            if command[-2].endswith("/Saved/WS2"):
                perf = target / phone.PERF_SUFFIX
                perf.parent.mkdir(parents=True, exist_ok=True)
                perf.write_text(json.dumps({"fps_avg": 59.8, "frames": 3600}), encoding="utf-8")
                report_file = target / "WS2/RunReport_standard_kurpark.txt"
                report_file.write_text("run report\n", encoding="utf-8")
                return 0, "2 files pulled", ""
            if command[-2].endswith("/Saved/Logs"):
                log = target / "Logs/WiesbadenSurvivors2.log"
                log.parent.mkdir(parents=True, exist_ok=True)
                log.write_text("session log\n", encoding="utf-8")
                return 0, "1 file pulled", ""
            return 0, "", ""
        if " ls -la " in joined:
            return 0, "drwxrws--- files\n", ""
        if " shell " in joined:
            if joined.endswith("getprop"):
                return 0, (
                    "[ro.product.model]: [Pixel 8]\n"
                    "[ro.product.cpu.abi]: [arm64-v8a]\n"
                    "[ro.build.version.release]: [15]\n"
                    "[ro.build.version.sdk]: [35]\n"
                ), ""
            if joined.endswith("logcat -d -b crash -v threadtime"):
                return 0, "12-26 12:00:00.000  1000  1000 I crash: nothing\n", ""
            return 0, "ok\n", ""
        return 0, "", ""

    def check(self, command, timeout=180):
        command = [str(part) for part in command]
        self.check_commands.append(command)
        json_path = Path(command[command.index("--json") + 1])
        logcat_path = Path(command[command.index("--logcat-out") + 1])
        screenshot_dir = Path(command[command.index("--screenshot-dir") + 1])
        json_path.parent.mkdir(parents=True, exist_ok=True)
        json_path.write_text(json.dumps({"verdict": self.check_verdict}), encoding="utf-8")
        logcat_path.write_text("12-26 12:00:00 I WS2: started\n", encoding="utf-8")
        screenshot_dir.mkdir(parents=True, exist_ok=True)
        (screenshot_dir / "screenshot-1.png").write_bytes(b"\x89PNG\r\n\x1a\n")
        return self.check_exit, f"Android check output\n{self.check_verdict}\n", ""


class PhoneRoundTests(unittest.TestCase):
    def setUp(self):
        self.temp = Path(tempfile.mkdtemp(prefix="ws2-phone-round-"))
        self.adb = self.temp / "adb"
        self.adb.write_text("fake adb", encoding="utf-8")
        self.apk = self.temp / "WiesbadenSurvivors2-1.1.73-Android-arm64.apk"
        self.apk.write_bytes(b"fake-apk-bytes")
        self.out = self.temp / "session"

    def tearDown(self):
        shutil.rmtree(self.temp, ignore_errors=True)

    def run_round(self, tools: FakeTools, **kwargs):
        return phone.run_round(
            version="1.1.73",
            version_code="90",
            apk=self.apk,
            out_dir=self.out,
            adb_path=self.adb,
            runner=tools.adb,
            check_runner=tools.check,
            **kwargs,
        )

    def test_prepare_only_creates_checklist_and_folders_without_adb(self):
        class NoAdb:
            def __call__(self, *args, **kwargs):
                raise AssertionError("adb must not run in --prepare-only")

        code, report = phone.run_round(
            version="1.1.73", version_code="90", apk=self.apk, out_dir=self.out,
            prepare_only=True, runner=NoAdb(),
        )
        self.assertEqual(code, 0)
        self.assertEqual(report["verdict"], phone.VERDICT_PREPARED)
        checklist = (self.out / "PRUEFLISTE.md").read_text(encoding="utf-8")
        for needle in ("Datum", "Uhrzeit", "Foto", "BINKA 40", "Flash-Empfänger",
                       "Ergebnisbildschirm", "Beitritt", "Händlerpause", "Rollen tauschen",
                       "Version 1.1.73 (Versionscode 90)", "Titel zeigt Version 1.1.73:",
                       "`photos/` – Screenshot"):
            self.assertIn(needle, checklist)
        self.assertNotIn("photosp", checklist)
        self.assertTrue((self.out / "photos").is_dir())
        self.assertTrue((self.out / "diagnostics").is_dir())
        self.assertTrue((self.out / "report.json").is_file())
        self.assertTrue((self.out / "diagnosebericht.md").is_file())

    def test_checklist_uses_the_requested_version(self):
        text = phone.checklist_text("1.2.0", "95", Path("PhoneTest-1.2.0"))
        self.assertIn("Version 1.2.0 (Versionscode 95)", text)
        self.assertIn("Titel zeigt Version 1.2.0:", text)
        self.assertNotIn("1.1.73", text)

    def test_prepare_only_keeps_existing_filled_checklist(self):
        self.out.mkdir()
        (self.out / "PRUEFLISTE.md").write_text("filled by user\n", encoding="utf-8")
        code, _ = phone.run_round(
            version="1.1.73", version_code="90", apk=self.apk, out_dir=self.out,
            prepare_only=True, runner=lambda *a, **k: (0, "", ""),
        )
        self.assertEqual(code, 0)
        self.assertEqual((self.out / "PRUEFLISTE.md").read_text(encoding="utf-8"),
                         "filled by user\n")

    def test_no_device_is_blocked_with_report(self):
        tools = FakeTools(devices="List of devices attached\n\n")
        code, report = self.run_round(tools)
        self.assertEqual(code, 1)
        self.assertEqual(report["verdict"], phone.VERDICT_BLOCKED)
        self.assertIn("no ADB device attached", report["blocked_reason"])
        self.assertTrue((self.out / "PRUEFLISTE.md").is_file())
        data = json.loads((self.out / "report.json").read_text(encoding="utf-8"))
        self.assertEqual(data["verdict"], phone.VERDICT_BLOCKED)
        self.assertFalse(any(" install " in f" {' '.join(cmd)} " for cmd in tools.adb_commands))
        self.assertEqual(tools.check_commands, [])
        markdown = (self.out / "diagnosebericht.md").read_text(encoding="utf-8")
        self.assertIn("PHONE_TEST_ROUND_BLOCKED", markdown)
        self.assertIn("no ADB device attached", markdown)

    def test_offline_or_unauthorized_device_is_blocked(self):
        tools = FakeTools(devices="List of devices attached\nabc123\tunauthorized\n")
        code, report = self.run_round(tools)
        self.assertEqual(code, 1)
        self.assertEqual(report["verdict"], phone.VERDICT_BLOCKED)
        self.assertIn("unauthorized", report["blocked_reason"])

    def test_missing_adb_is_blocked(self):
        code, report = phone.run_round(
            version="1.1.73", version_code="90", apk=self.apk, out_dir=self.out,
            adb_path=self.temp / "missing-adb", runner=lambda *a, **k: (0, "", ""),
        )
        self.assertEqual(code, 1)
        self.assertEqual(report["verdict"], phone.VERDICT_BLOCKED)
        self.assertIn("adb not found", report["blocked_reason"])

    def test_full_successful_round_runs_install_check_and_collects_diagnostics(self):
        tools = FakeTools(devices=f"List of devices attached\n{SERIAL}\tdevice product:fuxi model:Pixel_8\n")
        code, report = self.run_round(tools)
        self.assertEqual(code, 0, report)
        self.assertEqual(report["verdict"], phone.VERDICT_OK)
        self.assertEqual(report["device"]["serial"], SERIAL)
        self.assertEqual(report["device"]["model"], "Pixel_8")
        self.assertTrue(report["install"]["attempted"])
        self.assertTrue(report["install"]["ok"])
        install_log = (self.out / "diagnostics/install.log").read_text(encoding="utf-8")
        self.assertIn("install -r -d", install_log)
        self.assertIn("Success", install_log)
        self.assertTrue(report["check"]["ran"])
        self.assertEqual(report["check"]["verdict"], "ANDROID_ARM64_ACCEPTANCE_OK")
        cmd = tools.check_commands[0]
        self.assertIn("--apk", cmd)
        self.assertIn(str(self.apk), cmd)
        self.assertEqual(cmd[cmd.index("--expected-version") + 1], "1.1.73")
        self.assertEqual(cmd[cmd.index("--expected-version-code") + 1], "90")
        self.assertEqual(cmd[cmd.index("--screenshot-count") + 1], "1")
        self.assertEqual(cmd[cmd.index("--screenshot-dir") + 1], str(self.out / "photos"))
        self.assertEqual(cmd[cmd.index("--logcat-out") + 1],
                         str(self.out / "diagnostics/logcat.txt"))
        self.assertIn("photos/screenshot-1.png", report["photos"])
        self.assertTrue(report["diagnostics"]["session_pull_ok"])
        self.assertTrue(report["diagnostics"]["logs_pull_ok"])
        self.assertIn(phone.PERF_SUFFIX, report["diagnostics"]["session_files"])
        self.assertIn("Logs/WiesbadenSurvivors2.log", report["diagnostics"]["session_files"])
        self.assertEqual(report["diagnostics"]["perf"]["fps_avg"], 59.8)
        self.assertTrue((self.out / "diagnostics/session-listing.txt").is_file())
        self.assertEqual(report["device_props"]["ro.product.model"], "Pixel 8")
        self.assertEqual(report["device_props"]["ro.product.cpu.abi"], "arm64-v8a")
        diag = (self.out / "diagnostics/device-info.txt").read_text(encoding="utf-8")
        self.assertIn("dumpsys package", diag)
        self.assertTrue((self.out / "diagnostics/logcat-crash.txt").is_file())
        markdown = (self.out / "diagnosebericht.md").read_text(encoding="utf-8")
        for needle in ("PHONE_TEST_ROUND_OK", "Pixel 8", "Installation:** OK",
                       "Perf.json", "fps_avg", "PRUEFLISTE.md"):
            self.assertIn(needle, markdown)
        data = json.loads((self.out / "report.json").read_text(encoding="utf-8"))
        self.assertEqual(data["status"], "ok")
        self.assertEqual(data["apk"]["sha256"], hashlib.sha256(b"fake-apk-bytes").hexdigest())

    def test_failed_install_marks_round_failed(self):
        tools = FakeTools(
            devices=f"List of devices attached\n{SERIAL}\tdevice\n",
            install_out="Failure [INSTALL_FAILED_VERSION_DOWNGRADE]\n", install_exit=1,
        )
        code, report = self.run_round(tools)
        self.assertEqual(code, 1)
        self.assertEqual(report["verdict"], phone.VERDICT_FAILED)
        self.assertFalse(report["install"]["ok"])
        self.assertIn("INSTALL_FAILED_VERSION_DOWNGRADE", report["install"]["message"])
        self.assertTrue((self.out / "report.json").is_file())

    def test_failed_device_check_marks_round_failed_and_keeps_diagnostics(self):
        tools = FakeTools(
            devices=f"List of devices attached\n{SERIAL}\tdevice\n",
            check_verdict="ANDROID_ARM64_ACCEPTANCE_CRASH_DETECTED", check_exit=1,
        )
        code, report = self.run_round(tools)
        self.assertEqual(code, 1)
        self.assertEqual(report["verdict"], phone.VERDICT_FAILED)
        self.assertEqual(report["check"]["verdict"], "ANDROID_ARM64_ACCEPTANCE_CRASH_DETECTED")
        self.assertTrue(report["diagnostics"]["session_pull_ok"])

    def test_pull_failure_is_reported_but_check_verdict_survives(self):
        tools = FakeTools(
            devices=f"List of devices attached\n{SERIAL}\tdevice\n", pull_rc=1,
        )
        code, report = self.run_round(tools)
        self.assertEqual(code, 0)
        self.assertEqual(report["verdict"], phone.VERDICT_OK)
        self.assertFalse(report["diagnostics"]["session_pull_ok"])
        self.assertTrue(any("adb pull" in error for error in report["diagnostics"]["errors"]))
        self.assertFalse(report["diagnostics"]["logs_pull_ok"])
        markdown = (self.out / "diagnosebericht.md").read_text(encoding="utf-8")
        self.assertIn("fehlgeschlagen", markdown)

    def test_serial_selection(self):
        devices = phone.parse_devices(
            "List of devices attached\n"
            "first\tdevice model:A\n"
            "second\tdevice model:B\n"
        )
        device, reason = phone.select_device(devices, "second")
        self.assertEqual(device["model"], "B")
        self.assertEqual(reason, "")
        device, reason = phone.select_device(devices, "third")
        self.assertIsNone(device)
        self.assertIn("not attached", reason)

    def test_cli_prepare_only(self):
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            code = phone.main(["--prepare-only", "--out", str(self.out)])
        self.assertEqual(code, 0, out.getvalue())
        self.assertIn("PHONE_TEST_ROUND_PREPARED", out.getvalue())
        self.assertTrue((self.out / "PRUEFLISTE.md").is_file())

    def test_docs_checklist_template_exists(self):
        template = (ROOT / "Docs/Pruefliste-Telefon-LAN-Test.md").read_text(encoding="utf-8")
        for needle in ("Datum", "Uhrzeit", "Foto", "BINKA 40", "Flash-Empfänger",
                       "Ergebnisbildschirm", "Beitritt", "Rollen tauschen",
                       "run_phone_test_round.py"):
            self.assertIn(needle, template)


if __name__ == "__main__":
    unittest.main()
