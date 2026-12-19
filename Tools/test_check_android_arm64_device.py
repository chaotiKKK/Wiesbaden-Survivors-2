"""Contract tests for the strengthened Android ARM64 acceptance gate.

Run with: python -m unittest Tools.test_check_android_arm64_device
"""

from __future__ import annotations

import contextlib
import hashlib
import io
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

TOOLS = Path(__file__).resolve().parent
if str(TOOLS) not in sys.path:
    sys.path.insert(0, str(TOOLS))

import check_android_arm64_device as device_check  # noqa: E402

SERIAL = "f030379a"
SHA = "861a92a1701682b841bb2e2ff7a051b02071c773ceba2e2267c218f1ac038ce6"
APK_PATH = "/data/app/~~abc==/de.wiesbadensurvivors.ws2-xyz==/base.apk"
PACKAGE = "de.wiesbadensurvivors.ws2"
ACTIVITY = "de.wiesbadensurvivors.ws2/com.epicgames.unreal.GameActivity"

GETPROP = """[ro.product.cpu.abi]: [arm64-v8a]
[ro.product.cpu.abilist]: [arm64-v8a,armeabi-v7a,armeabi]
[ro.product.cpu.abilist32]: [armeabi-v7a,armeabi]
[ro.kernel.qemu]: [0]
[ro.build.version.sdk]: [37]
[ro.build.version.release]: [17]
[ro.build.fingerprint]: [Xiaomi/fuxi/fuxi:17/UKQ1.2312/OS3.0:user/release-keys]
[ro.hardware]: [qcom]
[ro.dalvik.vm.native.bridge]: [0]
"""

INSTALLED = """Packages:
  Package [de.wiesbadensurvivors.ws2] (abc):
    versionCode=65 minSdk=26 targetSdk=36
    versionName=1.1.48
    primaryCpuAbi=arm64-v8a
"""

INSTALLED_OLD = """Packages:
  Package [de.wiesbadensurvivors.ws2] (abc):
    versionCode=63 minSdk=26 targetSdk=36
    versionName=1.1.46
    primaryCpuAbi=arm64-v8a
"""

START_OK = """Starting: Intent { cmp=de.wiesbadensurvivors.ws2/com.epicgames.unreal.SplashActivity }
Status: ok
Activity: de.wiesbadensurvivors.ws2/com.epicgames.unreal.SplashActivity
ThisTime: 200
TotalTime: 800
WaitTime: 850
"""

FOREGROUND_APP = (
    "topResumedActivity=ActivityRecord{107711550 u0 "
    "de.wiesbadensurvivors.ws2/com.epicgames.unreal.GameActivity t4813}\n"
)
FOREGROUND_LAUNCHER = (
    "topResumedActivity=ActivityRecord{107711550 u0 com.miui.home/.launcher.Launcher t1}\n"
)


class FakeAdb:
    def __init__(self, responder):
        self.responder = responder
        self.commands: list[str] = []

    def run(self, command, timeout=30):
        self.commands.append(" ".join(str(part) for part in command))
        joined = " ".join(str(part) for part in command)
        if joined.endswith("devices -l"):
            key = "devices"
        elif " shell " in joined:
            key = joined.split(" shell ", 1)[1]
        else:
            key = joined
        rc, stdout, stderr = self.responder(key)
        return subprocess.CompletedProcess(command, rc, stdout, stderr)


def base_responder(**overrides):
    values = {
        "devices": (0, f"{SERIAL}\tdevice product:fuxi model:24117RK2CG device:fuxi\n", ""),
        "getprop": (0, GETPROP, ""),
        f"dumpsys package {PACKAGE}": (0, INSTALLED, ""),
        f"pm path {PACKAGE}": (0, f"package:{APK_PATH}\n", ""),
        f"sha256sum {APK_PATH}": (0, f"{SHA}  {APK_PATH}\n", ""),
        f"am force-stop {PACKAGE}": (0, "", ""),
        "logcat -c": (0, "", ""),
        f"am start -W -n {PACKAGE}/com.epicgames.unreal.SplashActivity": (0, START_OK, ""),
        "dumpsys activity activities": (0, FOREGROUND_APP, ""),
        f"pidof {PACKAGE}": (0, "12345\n", ""),
        "logcat -d -v threadtime": (0, "12-19 13:40:00.000 I ActivityTaskManager: displayed\n", ""),
        "logcat -d -b crash -v threadtime": (0, "", ""),
    }
    values.update(overrides)
    return values


def invoke_main(responder, args):
    handler = responder if callable(responder) else lambda key: responder.get(key, (0, "", ""))
    fake = FakeAdb(handler)
    stdout = io.StringIO()
    stderr = io.StringIO()
    with (
        patch.object(device_check, "find_adb", return_value=Path("adb")),
        patch.object(device_check, "find_aapt2", return_value="aapt2"),
        patch.object(device_check, "run", side_effect=fake.run),
        patch.object(device_check.time, "sleep", lambda _seconds: None),
        patch.object(sys, "argv", ["check_android_arm64_device.py", *args]),
        contextlib.redirect_stdout(stdout),
        contextlib.redirect_stderr(stderr),
    ):
        rc = device_check.main()
    return rc, stdout.getvalue(), stderr.getvalue(), fake


class ParseTests(unittest.TestCase):
    def test_parse_package_info(self) -> None:
        info = device_check.parse_package_info(INSTALLED)
        self.assertEqual(info["version_name"], "1.1.48")
        self.assertEqual(info["version_code"], "65")
        self.assertEqual(info["primary_cpu_abi"], "arm64-v8a")

    def test_parse_foreground(self) -> None:
        self.assertEqual(device_check.parse_foreground(FOREGROUND_APP), ACTIVITY)
        self.assertIsNone(device_check.parse_foreground("no activity here"))

    def test_parse_am_start(self) -> None:
        parsed = device_check.parse_am_start(START_OK)
        self.assertTrue(parsed["ok"])
        self.assertEqual(parsed["status"], "ok")
        self.assertEqual(parsed["wait_time_ms"], 850)
        self.assertEqual(parsed["total_time_ms"], 800)

    def test_find_crash_hits_ignores_other_packages(self) -> None:
        text = "FATAL EXCEPTION: main\nProcess: com.example.other, PID: 999\n"
        self.assertEqual(device_check.find_crash_hits(text, PACKAGE, "12345"), [])

    def test_find_crash_hits_detects_package_anr(self) -> None:
        text = "E ActivityManager: ANR in de.wiesbadensurvivors.ws2 (pid 12345)\n"
        hits = device_check.find_crash_hits(text, PACKAGE, "12345")
        self.assertEqual(len(hits), 1)
        self.assertIn("ANR in de.wiesbadensurvivors.ws2", hits[0])

    def test_classify_rejects_translated_emulator_and_accepts_hardware(self) -> None:
        hardware = {
            "ro.product.cpu.abi": "arm64-v8a",
            "ro.product.cpu.abilist": "arm64-v8a,armeabi-v7a,armeabi",
            "ro.dalvik.vm.native.bridge": "0",
            "ro.kernel.qemu": "0",
            "ro.build.version.sdk": "37",
        }
        kind, _reason = device_check.classify(hardware, 26, SERIAL)
        self.assertEqual(kind, "hardware-arm64")
        translated = {
            "ro.product.cpu.abi": "x86_64",
            "ro.product.cpu.abilist": "x86_64,arm64-v8a",
            "ro.dalvik.vm.native.bridge": "libndk_translation.so",
            "ro.dalvik.vm.isa.arm64": "x86_64",
            "ro.kernel.qemu": "1",
            "ro.build.version.sdk": "34",
        }
        kind, _reason = device_check.classify(translated, 26, "emulator-5554")
        self.assertEqual(kind, "translated")
        emulator = {
            "ro.product.cpu.abi": "arm64-v8a",
            "ro.product.cpu.abilist": "arm64-v8a",
            "ro.dalvik.vm.native.bridge": "",
            "ro.kernel.qemu": "1",
            "ro.build.version.sdk": "36",
        }
        kind, _reason = device_check.classify(emulator, 26, "emulator-5556")
        self.assertEqual(kind, "emulator-arm64")


class AcceptanceGateTests(unittest.TestCase):
    def test_no_device_is_blocked_not_pass(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            report_path = Path(tmp) / "report.json"
            rc, out, _err, _fake = invoke_main(
                base_responder(devices=(0, "List of devices attached\n\n", "")),
                ["--apk", "none", "--expected-sha256", SHA, "--json", str(report_path)],
            )
            report = json.loads(report_path.read_text(encoding="utf-8"))
        self.assertEqual(rc, 1)
        self.assertIn("ANDROID_ARM64_ACCEPTANCE_BLOCKED", out)
        self.assertNotIn("ANDROID_ARM64_ACCEPTANCE_OK", out)
        self.assertEqual(report["verdict"], "ANDROID_ARM64_ACCEPTANCE_BLOCKED")

    def test_installed_detection_alone_never_passes(self) -> None:
        rc, out, _err, fake = invoke_main(base_responder(), ["--apk", "none", "--observe-seconds", "0"])
        self.assertEqual(rc, 1)
        self.assertIn("ANDROID_ARM64_ACCEPTANCE_HASH_NOT_VERIFIED", out)
        self.assertNotIn("\nANDROID_ARM64_ACCEPTANCE_OK\n", f"\n{out}")
        self.assertTrue(any("am start" in command and " -W " in command for command in fake.commands))

    def test_old_installed_version_is_mismatch_and_not_launched(self) -> None:
        rc, out, _err, fake = invoke_main(
            base_responder(**{f"dumpsys package {PACKAGE}": (0, INSTALLED_OLD, "")}),
            ["--apk", "none", "--expected-sha256", SHA],
        )
        self.assertEqual(rc, 1)
        self.assertIn("ANDROID_ARM64_ACCEPTANCE_VERSION_MISMATCH", out)
        self.assertIn("FAIL installed-version", out)
        self.assertFalse(any("am start" in command for command in fake.commands))

    def test_missing_app_is_not_installed(self) -> None:
        rc, out, _err, _fake = invoke_main(
            base_responder(**{f"dumpsys package {PACKAGE}": (0, "Unable to find package\n", "")}),
            ["--apk", "none", "--expected-sha256", SHA],
        )
        self.assertEqual(rc, 1)
        self.assertIn("ANDROID_ARM64_ACCEPTANCE_APP_NOT_INSTALLED", out)

    def test_wrong_installed_abi_fails(self) -> None:
        wrong_abi = INSTALLED.replace("primaryCpuAbi=arm64-v8a", "primaryCpuAbi=armeabi-v7a")
        rc, out, _err, fake = invoke_main(
            base_responder(**{f"dumpsys package {PACKAGE}": (0, wrong_abi, "")}),
            ["--apk", "none", "--expected-sha256", SHA],
        )
        self.assertEqual(rc, 1)
        self.assertIn("ANDROID_ARM64_ACCEPTANCE_ABI_MISMATCH", out)
        self.assertFalse(any("am start" in command for command in fake.commands))

    def test_hash_mismatch_fails(self) -> None:
        rc, out, _err, fake = invoke_main(
            base_responder(**{f"sha256sum {APK_PATH}": (0, "0" * 64 + "  base.apk\n", "")}),
            ["--apk", "none", "--expected-sha256", SHA],
        )
        self.assertEqual(rc, 1)
        self.assertIn("ANDROID_ARM64_ACCEPTANCE_HASH_MISMATCH", out)
        self.assertFalse(any("am start" in command for command in fake.commands))

    def test_hash_query_failure_fails(self) -> None:
        rc, out, _err, _fake = invoke_main(
            base_responder(**{f"sha256sum {APK_PATH}": (1, "", "sha256sum: permission denied\n")}),
            ["--apk", "none", "--expected-sha256", SHA],
        )
        self.assertEqual(rc, 1)
        self.assertIn("ANDROID_ARM64_ACCEPTANCE_HASH_FAILED", out)

    def test_start_failure_blocks_pass(self) -> None:
        rc, out, _err, _fake = invoke_main(
            base_responder(
                **{
                    f"am start -W -n {PACKAGE}/com.epicgames.unreal.SplashActivity": (
                        0,
                        "Status: timeout\nActivity: de.wiesbadensurvivors.ws2/com.epicgames.unreal.SplashActivity\n",
                        "",
                    )
                }
            ),
            ["--apk", "none", "--expected-sha256", SHA],
        )
        self.assertEqual(rc, 1)
        self.assertIn("ANDROID_ARM64_ACCEPTANCE_START_FAILED", out)

    def test_not_foreground_fails(self) -> None:
        rc, out, _err, _fake = invoke_main(
            base_responder(**{"dumpsys activity activities": (0, FOREGROUND_LAUNCHER, "")}),
            ["--apk", "none", "--expected-sha256", SHA, "--start-timeout", "0.2", "--poll-interval", "0.1"],
        )
        self.assertEqual(rc, 1)
        self.assertIn("ANDROID_ARM64_ACCEPTANCE_NOT_FOREGROUND", out)

    def test_foreground_lost_during_window_fails(self) -> None:
        state = {"poll": 0}

        def responder(key):
            if key == "dumpsys activity activities":
                state["poll"] += 1
                output = FOREGROUND_APP if state["poll"] == 1 else FOREGROUND_LAUNCHER
                return (0, output, "")
            return base_responder().get(key, (0, "", ""))

        rc, out, _err, _fake = invoke_main(
            responder,
            ["--apk", "none", "--expected-sha256", SHA, "--observe-seconds", "0.2", "--poll-interval", "0.1"],
        )
        self.assertEqual(rc, 1)
        self.assertIn("ANDROID_ARM64_ACCEPTANCE_NOT_STABLE", out)

    def test_pid_change_during_window_fails(self) -> None:
        state = {"poll": 0}

        def responder(key):
            if key == f"pidof {PACKAGE}":
                state["poll"] += 1
                return (0, "12345\n" if state["poll"] == 1 else "54321\n", "")
            return base_responder().get(key, (0, "", ""))

        rc, out, _err, _fake = invoke_main(
            responder,
            ["--apk", "none", "--expected-sha256", SHA, "--observe-seconds", "0.2", "--poll-interval", "0.1"],
        )
        self.assertEqual(rc, 1)
        self.assertIn("ANDROID_ARM64_ACCEPTANCE_NOT_STABLE", out)

    def test_crash_in_logcat_fails(self) -> None:
        crash_log = (
            "12-19 13:40:02.000 E AndroidRuntime: FATAL EXCEPTION: main\n"
            "12-19 13:40:02.001 E AndroidRuntime: Process: de.wiesbadensurvivors.ws2, PID: 12345\n"
            "12-19 13:40:02.002 E AndroidRuntime: java.lang.RuntimeException: boom\n"
        )
        rc, out, _err, _fake = invoke_main(
            base_responder(**{"logcat -d -v threadtime": (0, crash_log, "")}),
            ["--apk", "none", "--expected-sha256", SHA, "--observe-seconds", "0"],
        )
        self.assertEqual(rc, 1)
        self.assertIn("ANDROID_ARM64_ACCEPTANCE_CRASH_DETECTED", out)

    def test_crash_buffer_anr_fails(self) -> None:
        rc, out, _err, _fake = invoke_main(
            base_responder(
                **{
                    "logcat -d -b crash -v threadtime": (
                        0,
                        "12-19 13:40:02.000 E ActivityManager: ANR in de.wiesbadensurvivors.ws2 (pid 12345)\n",
                        "",
                    )
                }
            ),
            ["--apk", "none", "--expected-sha256", SHA, "--observe-seconds", "0"],
        )
        self.assertEqual(rc, 1)
        self.assertIn("ANDROID_ARM64_ACCEPTANCE_CRASH_DETECTED", out)

    def test_local_apk_version_mismatch_fails_before_launch(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            apk = Path(tmp) / "old.apk"
            apk.write_bytes(b"fake-old-apk")

            def responder(key):
                if key.startswith("aapt2 dump badging"):
                    return (
                        0,
                        "package: name='de.wiesbadensurvivors.ws2' versionCode='64' versionName='1.1.47'\n"
                        "native-code: 'arm64-v8a'\nsdkVersion:'26'\ntargetSdkVersion:'36'\n",
                        "",
                    )
                return base_responder().get(key, (0, "", ""))

            rc, out, _err, fake = invoke_main(responder, ["--apk", str(apk)])
        self.assertEqual(rc, 1)
        self.assertIn("ANDROID_ARM64_ACCEPTANCE_APK_FAILED", out)
        self.assertIn("does not match expected 1.1.48 (65)", out)
        self.assertFalse(any("am start" in command for command in fake.commands))

    def test_full_pass_with_local_apk_identity(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            apk = Path(tmp) / "ws2.apk"
            payload = b"fake-published-apk-for-identity-test"
            apk.write_bytes(payload)
            sha = hashlib.sha256(payload).hexdigest()
            report_path = Path(tmp) / "report.json"

            def responder(key):
                if key.startswith("aapt2 dump badging"):
                    return (
                        0,
                        "package: name='de.wiesbadensurvivors.ws2' versionCode='65' versionName='1.1.48'\n"
                        "native-code: 'arm64-v8a'\nsdkVersion:'26'\ntargetSdkVersion:'36'\n",
                        "",
                    )
                if key == f"sha256sum {APK_PATH}":
                    return (0, f"{sha}  {APK_PATH}\n", "")
                return base_responder().get(key, (0, "", ""))

            rc, out, _err, _fake = invoke_main(
                responder,
                ["--apk", str(apk), "--observe-seconds", "0", "--json", str(report_path)],
            )
            report = json.loads(report_path.read_text(encoding="utf-8"))
        self.assertEqual(rc, 0, out)
        self.assertEqual(report["verdict"], "ANDROID_ARM64_ACCEPTANCE_OK")
        self.assertTrue(report["checks"]["apk"])
        self.assertEqual(report["apk"]["sha256"], sha)
        self.assertEqual(report["apk"]["version_name"], "1.1.48")
        self.assertEqual(report["apk"]["min_sdk"], "26")
        self.assertEqual(report["installed_sha256"], sha)
        self.assertEqual(report["expected_sha256"], sha)

    def test_full_pass_requires_version_hash_start_foreground_and_no_crash(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            report_path = Path(tmp) / "report.json"
            rc, out, _err, fake = invoke_main(
                base_responder(),
                [
                    "--apk",
                    "none",
                    "--expected-sha256",
                    SHA,
                    "--observe-seconds",
                    "0.2",
                    "--poll-interval",
                    "0.1",
                    "--json",
                    str(report_path),
                ],
            )
            report = json.loads(report_path.read_text(encoding="utf-8"))
        self.assertEqual(rc, 0, out)
        self.assertTrue(out.rstrip().endswith("ANDROID_ARM64_ACCEPTANCE_OK"), out)
        self.assertEqual(report["verdict"], "ANDROID_ARM64_ACCEPTANCE_OK")
        self.assertEqual(report["exit_code"], 0)
        self.assertTrue(report["checks"]["installed"])
        self.assertTrue(report["checks"]["version"])
        self.assertTrue(report["checks"]["installed_abi"])
        self.assertTrue(report["checks"]["start"])
        self.assertTrue(report["checks"]["foreground"])
        self.assertTrue(report["checks"]["crash_check"])
        self.assertTrue(report["checks"]["installed_hash"])
        self.assertEqual(report["installed"]["version_name"], "1.1.48")
        self.assertEqual(report["installed"]["version_code"], "65")
        self.assertEqual(report["installed_sha256"], SHA)
        self.assertEqual(report["start"]["status"], "ok")
        self.assertTrue(report["start"]["started_at"])
        self.assertEqual(report["foreground"]["stable_pid"], "12345")
        self.assertEqual(report["foreground"]["activity"], ACTIVITY)
        self.assertGreaterEqual(len(report["foreground"]["samples"]), 2)
        self.assertTrue(any("dumpsys package" in command for command in fake.commands))
        self.assertTrue(any("am start -W" in command for command in fake.commands))


if __name__ == "__main__":
    unittest.main()
