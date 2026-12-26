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

INSTALLED = f"""Packages:
  Package [de.wiesbadensurvivors.ws2] (abc):
    versionCode={device_check.DEFAULT_VERSION_CODE} minSdk=26 targetSdk=36
    versionName={device_check.DEFAULT_VERSION}
    primaryCpuAbi=arm64-v8a
    dataDir=/data/user/0/de.wiesbadensurvivors.ws2
    firstInstallTime=2026-12-15 18:00:00
    lastUpdateTime=2026-12-20 13:00:00
"""

INSTALLED_OLD = """Packages:
  Package [de.wiesbadensurvivors.ws2] (abc):
    versionCode=63 minSdk=26 targetSdk=36
    versionName=1.1.46
    primaryCpuAbi=arm64-v8a
    dataDir=/data/user/0/de.wiesbadensurvivors.ws2
    firstInstallTime=2026-12-15 18:00:00
    lastUpdateTime=2026-12-15 18:00:00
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


def invoke_main(responder, args, bytes_responder=None):
    handler = responder if callable(responder) else lambda key: responder.get(key, (0, "", ""))
    fake = FakeAdb(handler)
    stdout = io.StringIO()
    stderr = io.StringIO()
    patches = [
        patch.object(device_check, "find_adb", return_value=Path("adb")),
        patch.object(device_check, "find_aapt2", return_value="aapt2"),
        patch.object(device_check, "run", side_effect=fake.run),
        patch.object(device_check.time, "sleep", lambda _seconds: None),
        patch.object(sys, "argv", ["check_android_arm64_device.py", *args]),
        contextlib.redirect_stdout(stdout),
        contextlib.redirect_stderr(stderr),
    ]
    if bytes_responder is not None:
        patches.append(patch.object(device_check, "run_bytes", side_effect=bytes_responder))
    with contextlib.ExitStack() as stack:
        for item in patches:
            stack.enter_context(item)
        rc = device_check.main()
    return rc, stdout.getvalue(), stderr.getvalue(), fake


class ParseTests(unittest.TestCase):
    def test_parse_package_info(self) -> None:
        info = device_check.parse_package_info(INSTALLED)
        self.assertEqual(info["version_name"], device_check.DEFAULT_VERSION)
        self.assertEqual(info["version_code"], device_check.DEFAULT_VERSION_CODE)
        self.assertEqual(info["primary_cpu_abi"], "arm64-v8a")
        self.assertEqual(info["first_install_time"], "2026-12-15 18:00:00")
        self.assertEqual(info["data_dir"], "/data/user/0/de.wiesbadensurvivors.ws2")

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

    def test_find_crash_hits_detects_process_death_but_ignores_smartpower_state(self) -> None:
        smartpower = (
            "12-21 06:46:59.927  2706  7099 I SmartPower: "
            "de.wiesbadensurvivors.ws2/10681(0): died->visible(381ms) R(become visible) adj=-10000\n"
        )
        self.assertEqual(device_check.find_crash_hits(smartpower, PACKAGE, "12345"), [])
        died = (
            "12-21 06:46:59.927  2706  7099 I ActivityManager: "
            "Process de.wiesbadensurvivors.ws2 (pid 12345) has died: fg TOP\n"
        )
        hits = device_check.find_crash_hits(died, PACKAGE, "12345")
        self.assertEqual(len(hits), 1)
        self.assertIn("has died", hits[0])

    def test_find_crash_hits_ignores_activity_manager_slow_startprocess(self) -> None:
        text = "\n".join([
            "12-21 08:32:54.900  2706  5702 I ActivityTaskManager: START u0 {cmp="
            "de.wiesbadensurvivors.ws2/com.epicgames.unreal.SplashActivity}",
            "12-21 08:32:55.022  2706  5702 W ActivityManager: Slow operation: 52ms "
            "so far, now at startProcess: done updating battery stats",
            "12-21 08:32:55.022  2706  5702 W ActivityManager: Slow operation: 53ms "
            "so far, now at startProcess: building log message",
            "12-21 08:32:55.022  2706  5702 W ActivityManager: Slow operation: 53ms "
            "so far, now at startProcess: starting to update pids map",
            "12-21 08:32:55.025  2706  5702 W ActivityManager: Slow operation: 56ms "
            "so far, now at startProcess: done updating pids map",
            "12-21 08:32:55.037  2706  2964 W ActivityManager: Slow operation: 67ms "
            "so far, now at startProcess: returned from zygote!",
            "12-21 08:32:55.211  2706  5702 I ActivityTaskManager: The Process "
            "de.wiesbadensurvivors.ws2 Already Exists in BG. So sending its PID: 29009",
        ])
        self.assertEqual(device_check.find_crash_hits(text, PACKAGE, "29009"), [])
        crash = (
            "12-21 09:00:00.000  29009  29009 E AndroidRuntime: FATAL EXCEPTION: main\n"
            "12-21 09:00:00.001  29009  29009 E AndroidRuntime: Process: "
            "de.wiesbadensurvivors.ws2, PID: 29009\n"
        )
        hits = device_check.find_crash_hits(crash, PACKAGE, "29009")
        self.assertEqual(len(hits), 2)
        self.assertTrue(any("Process: de.wiesbadensurvivors.ws2" in hit for hit in hits))

    def test_find_crash_hits_ignores_other_app_crash_with_package_in_window(self) -> None:
        text = "\n".join([
            "12-21 09:20:00.000  1000  1001 E AndroidRuntime: FATAL EXCEPTION: main",
            "12-21 09:20:00.001  1000  1001 E AndroidRuntime: Process: com.example.other, PID: 999",
            "12-21 09:20:00.002  1000  1001 E AndroidRuntime: java.lang.RuntimeException: boom",
            "12-21 09:20:00.100  2706  5702 I ActivityManager: Start proc 29009:"
            "de.wiesbadensurvivors.ws2/u0a123 for activity",
            "12-21 09:20:00.101  2706  5702 I ActivityManager: Start proc 29010:"
            "com.example.third/u0a124 for broadcast",
        ])
        self.assertEqual(device_check.find_crash_hits(text, PACKAGE, "29009"), [])
        anr = (
            "12-21 09:20:01.000  2706  5702 E ActivityManager: ANR in com.example.other "
            "(pid 999)\n"
            "12-21 09:20:01.001  2706  5702 I ActivityManager: Start proc 29009:"
            "de.wiesbadensurvivors.ws2/u0a123 for activity\n"
        )
        self.assertEqual(device_check.find_crash_hits(anr, PACKAGE, "29009"), [])

    def test_find_crash_hits_keeps_package_and_owner_boundaries(self) -> None:
        # Only the later Process line counts; the foreign FATAL header must
        # not be attributed to our package.
        other_then_ours = "\n".join([
            "12-21 09:20:00.000  1000  1001 E AndroidRuntime: FATAL EXCEPTION: main",
            "12-21 09:20:00.001  1000  1001 E AndroidRuntime: Process: com.example.other, PID: 999",
            "12-21 09:20:00.002  1000  1001 E AndroidRuntime: java.lang.RuntimeException: boom",
        ] + [f"12-21 09:20:00.{100 + i:03d}  2706  5702 I ActivityManager: filler {i}" for i in range(4)] + [
            "12-21 09:20:00.500  2706  5702 I ActivityManager: Process: " + PACKAGE,
        ])
        hits = device_check.find_crash_hits(other_then_ours, PACKAGE, "29009")
        self.assertEqual(len(hits), 1)
        self.assertIn(f"Process: {PACKAGE}", hits[0])
        self.assertFalse(any("FATAL EXCEPTION" in hit for hit in hits))
        # A package with our name as prefix is a different app.
        prefixed = "\n".join([
            "FATAL EXCEPTION: main",
            f"Process: {PACKAGE}.beta, PID: 999",
            f"ANR in {PACKAGE}.beta (pid 999)",
            f"Force finishing activity {PACKAGE}.beta/.Main",
            f"Process {PACKAGE}.beta (pid 999) has died",
        ])
        self.assertEqual(device_check.find_crash_hits(prefixed, PACKAGE, "29009"), [])
        # A PID that only starts with the target PID is not the target PID.
        truncated = "FATAL EXCEPTION: main\njava.lang.RuntimeException: boom\nPID: 123456\n"
        self.assertEqual(device_check.find_crash_hits(truncated, PACKAGE, "12345"), [])
        # A Process line six lines after the header still owns that header.
        separated = "\n".join([
            "FATAL EXCEPTION: main",
            "java.lang.RuntimeException: boom",
            "  at android.app.ActivityThread.main(ActivityThread.java:1)",
            "line 3",
            "line 4",
            "line 5",
            f"Process: {PACKAGE}, PID: 29009",
        ])
        hits = device_check.find_crash_hits(separated, PACKAGE, "29009")
        self.assertEqual(len(hits), 2)
        self.assertTrue(any("FATAL EXCEPTION" in hit for hit in hits))
        # A truncated own crash still counts via its stack frame, while a
        # prefixed foreign package in a stack frame does not.
        own_stack = "FATAL EXCEPTION: main\njava.lang.RuntimeException: boom\n  at " + PACKAGE + ".GameActivity.onCreate(GameActivity.java:1)"
        self.assertTrue(any("FATAL EXCEPTION" in hit for hit in device_check.find_crash_hits(own_stack, PACKAGE, None)))
        foreign_stack = "FATAL EXCEPTION: main\njava.lang.RuntimeException: boom\n  at " + PACKAGE + ".beta.Other.run(Other.java:1)"
        self.assertEqual(device_check.find_crash_hits(foreign_stack, PACKAGE, None), [])

    def test_find_crash_hits_force_finishing_other_app_is_ignored(self) -> None:
        text = "\n".join([
            "12-21 09:20:00.000  2706  5702 I ActivityManager: Force finishing activity "
            "com.example.other/.Main",
            "12-21 09:20:00.050  2706  5702 I ActivityManager: Force finishing activity "
            f"com.example.other/.Main cmp={PACKAGE}/.Main",
            "12-21 09:20:00.100  2706  5702 I ActivityManager: Start proc 29009:"
            f"{PACKAGE}/u0a123 for activity",
            "12-21 09:20:00.200  2706  5702 I ActivityManager: Force finishing activity "
            f"{PACKAGE}/com.epicgames.unreal.SplashActivity",
        ])
        hits = device_check.find_crash_hits(text, PACKAGE, "29009")
        self.assertEqual(len(hits), 1)
        self.assertIn(f"Force finishing activity {PACKAGE}/", hits[0])

    def test_find_crash_hits_native_tombstone_uses_matching_fatal_signal(self) -> None:
        # The Fatal signal line can be several debug header lines before the
        # tombstone marker; it is still paired by PID.
        long_tombstone = "\n".join([
            "12-21 09:21:00.000  2706  5702 F libc    : Fatal signal 11 (SIGSEGV), "
            "code 1 (SEGV_MAPERR), fault addr 0x0 in tid 27301 (GameThread), pid 27300 (ws2)",
        ] + [f"12-21 09:21:00.{100 + i:03d} 27301 27301 F DEBUG   : header {i}" for i in range(18)] + [
            "12-21 09:21:00.300 27301 27301 F DEBUG   : pid: 27300, tid: 27301, name: "
            f"GameThread  >>> {PACKAGE} <<<",
        ])
        hits = device_check.find_crash_hits(long_tombstone, PACKAGE, "27300")
        self.assertTrue(any(f">>> {PACKAGE} <<<" in hit for hit in hits))
        self.assertTrue(any("Fatal signal 11" in hit for hit in hits))
        # A short Fatal signal line without a pid still pairs with the tombstone.
        short_tombstone = "\n".join([
            "F libc    : Fatal signal 11 (SIGSEGV), code 1",
            "F DEBUG   : pid: 27300, tid: 27301, name: GameThread  >>> " + PACKAGE + " <<<",
        ])
        hits = device_check.find_crash_hits(short_tombstone, PACKAGE, "27300")
        self.assertTrue(any("Fatal signal 11" in hit for hit in hits))
        # A foreign Fatal signal in the lookback window must not be attached to
        # our tombstone; the marker itself still counts.
        foreign_fatal = "\n".join([
            "12-21 09:21:00.000  2706  5702 F libc    : Fatal signal 6 (SIGABRT) in tid 999, pid 998 (other)",
            "12-21 09:21:00.100 27301 27301 F DEBUG   : pid: 27300, tid: 27301, name: "
            f"GameThread  >>> {PACKAGE} <<<",
        ])
        hits = device_check.find_crash_hits(foreign_fatal, PACKAGE, "27300")
        self.assertEqual(len(hits), 1)
        self.assertIn(f">>> {PACKAGE} <<<", hits[0])
        self.assertFalse(any("Fatal signal 6" in hit for hit in hits))
        # A marker without pid also does not take an explicitly foreign PID.
        pidless_marker = "\n".join([
            "12-21 09:21:00.000  2706  5702 F libc    : Fatal signal 6 (SIGABRT) in tid 999, pid 998 (other)",
            f"12-21 09:21:00.100   999   999 F DEBUG   : >>> {PACKAGE} <<<",
        ])
        hits = device_check.find_crash_hits(pidless_marker, PACKAGE, "27300")
        self.assertEqual(len(hits), 1)
        self.assertIn(f">>> {PACKAGE} <<<", hits[0])
        # Our Fatal signal followed by another app's tombstone stays clean.
        other_tombstone = "\n".join([
            "12-21 09:21:00.000  2706  5702 F libc    : Fatal signal 11 (SIGSEGV) in tid 27301, pid 27300 (ws2)",
            "12-21 09:21:00.100   999   999 F DEBUG   : pid: 998, tid: 999, name: "
            "GameThread  >>> com.example.other <<<",
        ])
        self.assertEqual(device_check.find_crash_hits(other_tombstone, PACKAGE, "27300"), [])

    def test_find_crash_hits_detects_native_tombstone_for_package(self) -> None:
        text = "\n".join([
            "12-21 09:21:00.000  2706  5702 F libc    : Fatal signal 11 (SIGSEGV), "
            "code 1 (SEGV_MAPERR), fault addr 0x0 in tid 27301 (GameThread), pid 27300 (ws2)",
            "12-21 09:21:00.100 27301 27301 F DEBUG   : pid: 27300, tid: 27301, name: "
            "GameThread  >>> de.wiesbadensurvivors.ws2 <<<",
            "12-21 09:21:00.200 27301 27301 F DEBUG   : Abort message: 'test'",
        ])
        hits = device_check.find_crash_hits(text, PACKAGE, "27300")
        self.assertTrue(any(">>> de.wiesbadensurvivors.ws2 <<<" in hit for hit in hits))
        self.assertTrue(any("Fatal signal 11" in hit for hit in hits))
        other = "\n".join([
            "12-21 09:21:00.000  2706  5702 F libc    : Fatal signal 11 (SIGSEGV) "
            "in tid 999 (GameThread), pid 998 (other)",
            "12-21 09:21:00.100   999   999 F DEBUG   : pid: 998, tid: 999, name: "
            "GameThread  >>> com.example.other <<<",
        ])
        self.assertEqual(device_check.find_crash_hits(other, PACKAGE, "27300"), [])

    def test_parse_metric_sources(self) -> None:
        self.assertEqual(device_check.parse_meminfo("App Summary\n TOTAL PSS: 204800 kB\n")["pss_kb"], 204800)
        self.assertEqual(device_check.parse_meminfo("App Summary\n TOTAL: 12345\n")["pss_kb"], 12345)
        self.assertEqual(device_check.parse_battery("temperature: 305\nlevel: 88\n"),
                         {"temperature_c": 30.5, "level": 88})
        thermal = device_check.parse_thermal(
            "Thermal Status: 1\nTemperature{mValue=30.5, mType=0}\nTemperature{mValue=34.0, mType=1}\n")
        self.assertEqual(thermal, {"status": 1, "values": [30.5, 34.0]})
        gfx = device_check.parse_gfxinfo("Total frames rendered: 120\nJanky frames: 2 (1.67%)\n")
        self.assertEqual(gfx, {"frames": 120, "janky_frames": 2})
        self.assertEqual(device_check.parse_logcat_fps(
            "LogWS2: WS2 PERF t=20.0s arena=kurpark avg=58.5fps min=41.0fps enemies=20\n"), 58.5)
        self.assertIsNone(device_check.parse_logcat_fps("no performance line here\n"))
        self.assertEqual(device_check.parse_perf_json(
            '{"t": 113.0, "avgFps": 59.92, "minFps": 3.55}\n'),
            {"avg_fps": 59.92, "t": 113.0})
        self.assertEqual(device_check.parse_perf_json('{"avgFps": 59.9}\n'),
                         {"avg_fps": 59.9, "t": None})
        self.assertIsNone(device_check.parse_perf_json("not json\n"))
        self.assertIsNone(device_check.parse_perf_json('{"avgFps": "fast"}\n'))
        self.assertIsNone(device_check.parse_perf_json(""))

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
        self.assertIn(
            f"does not match expected {device_check.DEFAULT_VERSION} ({device_check.DEFAULT_VERSION_CODE})",
            out,
        )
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
                        f"package: name='de.wiesbadensurvivors.ws2' versionCode='{device_check.DEFAULT_VERSION_CODE}' versionName='{device_check.DEFAULT_VERSION}'\n"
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
        self.assertEqual(report["apk"]["version_name"], device_check.DEFAULT_VERSION)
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
        self.assertEqual(report["installed"]["version_name"], device_check.DEFAULT_VERSION)
        self.assertEqual(report["installed"]["version_code"], device_check.DEFAULT_VERSION_CODE)
        self.assertEqual(report["installed_sha256"], SHA)
        self.assertEqual(report["start"]["status"], "ok")
        self.assertTrue(report["start"]["started_at"])
        self.assertEqual(report["foreground"]["stable_pid"], "12345")
        self.assertEqual(report["foreground"]["activity"], ACTIVITY)
        self.assertGreaterEqual(len(report["foreground"]["samples"]), 2)
        self.assertTrue(any("dumpsys package" in command for command in fake.commands))
        self.assertTrue(any("am start -W" in command for command in fake.commands))


OLD_BADGING = (
    "package: name='de.wiesbadensurvivors.ws2' versionCode='63' versionName='1.1.46'\n"
    "native-code: 'arm64-v8a'\nsdkVersion:'26'\ntargetSdkVersion:'36'\n"
)
NEW_BADGING = (
    f"package: name='de.wiesbadensurvivors.ws2' versionCode='{device_check.DEFAULT_VERSION_CODE}' versionName='{device_check.DEFAULT_VERSION}'\n"
    "native-code: 'arm64-v8a'\nsdkVersion:'26'\ntargetSdkVersion:'36'\n"
)
SOAK_METRICS = {
    f"dumpsys meminfo {PACKAGE}": (
        0, "App Summary\n TOTAL PSS: 204800 kB\n TOTAL RSS: 260000 kB\n", ""),
    "dumpsys battery": (0, "temperature: 305\nlevel: 88\n", ""),
    "dumpsys thermalservice": (
        0, "Thermal Status: 1\nTemperature{mValue=30.5, mType=0, mName=cpu}\n"
           "Temperature{mValue=34.0, mType=1, mName=gpu}\n", ""),
    f"dumpsys gfxinfo {PACKAGE}": (
        0, "Total frames rendered: 120\nJanky frames: 2 (1.67%)\n", ""),
    "logcat -d -v brief -t 1000": (
        0, "12-19 13:40:01.000 I LogWS2: WS2 PERF t=20.0s arena=kurpark "
           "avg=58.5fps min=41.0fps enemies=20 peak=40 projectiles=2 wave=5\n", ""),
}


class Rank9FeatureTests(unittest.TestCase):
    def _badging_responder(self, old_apk, new_apk, state, new_sha, fail_new_install=False,
                           new_installed_text=INSTALLED):
        def responder(key):
            if key.startswith("aapt2 dump badging"):
                return (0, OLD_BADGING if str(old_apk) in key else NEW_BADGING, "")
            if " install -r -d " in key and str(old_apk) in key:
                state["installed"] = "old"
                return (0, "Performing Streamed Install\nSuccess\n", "")
            if " install -r " in key and str(new_apk) in key:
                if fail_new_install:
                    return (1, "", "Failure [INSTALL_FAILED_UPDATE_INCOMPATIBLE]\n")
                state["installed"] = "new"
                return (0, "Performing Streamed Install\nSuccess\n", "")
            if key == f"dumpsys package {PACKAGE}":
                return (0, INSTALLED_OLD if state["installed"] == "old"
                        else new_installed_text, "")
            if key == f"sha256sum {APK_PATH}":
                return (0, f"{new_sha}  {APK_PATH}\n", "")
            return base_responder().get(key, (0, "", ""))
        return responder

    def test_update_flow_installs_old_then_new_and_preserves_data(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            old_apk = root / "old.apk"
            new_apk = root / "new.apk"
            old_apk.write_bytes(b"old-apk")
            new_apk.write_bytes(b"new-apk-payload")
            new_sha = hashlib.sha256(new_apk.read_bytes()).hexdigest()
            report_path = root / "report.json"
            state = {"installed": "new"}
            rc, out, err, fake = invoke_main(
                self._badging_responder(old_apk, new_apk, state, new_sha),
                [
                    "--apk", str(new_apk),
                    "--update-from-apk", str(old_apk),
                    "--observe-seconds", "0",
                    "--json", str(report_path),
                ],
            )
            report = json.loads(report_path.read_text(encoding="utf-8"))
        self.assertEqual(rc, 0, out + err)
        self.assertEqual(report["verdict"], "ANDROID_ARM64_ACCEPTANCE_OK")
        self.assertTrue(report["checks"]["update"])
        update = report["update"]
        self.assertTrue(update["ok"])
        self.assertTrue(update["data_preserved"])
        self.assertEqual(update["old_version_name"], "1.1.46")
        self.assertEqual(update["installed_new"]["version_name"], device_check.DEFAULT_VERSION)
        self.assertEqual(update["first_install_time_before"],
                         update["first_install_time_after"])
        self.assertIn("Success", update["steps"]["install_old"]["output"])
        self.assertIn("Success", update["steps"]["install_new"]["output"])
        self.assertTrue(any(" install -r -d " in command for command in fake.commands))
        self.assertTrue(any(str(new_apk) in command and " install -r " in command
                            for command in fake.commands))
        self.assertTrue(any("am start -W" in command for command in fake.commands))

    def test_failed_update_fails_without_launch(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            old_apk = root / "old.apk"
            new_apk = root / "new.apk"
            old_apk.write_bytes(b"old-apk")
            new_apk.write_bytes(b"new-apk-payload")
            new_sha = hashlib.sha256(new_apk.read_bytes()).hexdigest()
            report_path = root / "report.json"
            state = {"installed": "new"}
            rc, out, _err, fake = invoke_main(
                self._badging_responder(old_apk, new_apk, state, new_sha, fail_new_install=True),
                [
                    "--apk", str(new_apk),
                    "--update-from-apk", str(old_apk),
                    "--observe-seconds", "0",
                    "--json", str(report_path),
                ],
            )
            report = json.loads(report_path.read_text(encoding="utf-8"))
        self.assertEqual(rc, 1)
        self.assertIn("ANDROID_ARM64_ACCEPTANCE_UPDATE_FAILED", out)
        self.assertIn("new version install over old version failed", out)
        self.assertEqual(report["verdict"], "ANDROID_ARM64_ACCEPTANCE_UPDATE_FAILED")
        self.assertFalse(report["checks"]["update"])
        self.assertFalse(any("am start" in command for command in fake.commands))

    def test_update_rejects_unpreserved_or_missing_data_identity(self) -> None:
        missing_first = "\n".join(
            line for line in INSTALLED.splitlines() if "firstInstallTime=" not in line) + "\n"
        changed_dir = INSTALLED.replace(
            "dataDir=/data/user/0/de.wiesbadensurvivors.ws2",
            "dataDir=/data/user/0/de.wiesbadensurvivors.other")
        variants = (
            ("firstInstallTime changed",
             INSTALLED.replace("firstInstallTime=2026-12-15 18:00:00",
                               "firstInstallTime=2026-12-20 12:00:00"),
             "firstInstallTime changed"),
            ("firstInstallTime missing", missing_first, "firstInstallTime is missing"),
            ("dataDir changed", changed_dir, "dataDir changed"),
        )
        for label, installed_new, expected_error in variants:
            with self.subTest(label=label), tempfile.TemporaryDirectory() as tmp:
                root = Path(tmp)
                old_apk = root / "old.apk"
                new_apk = root / "new.apk"
                old_apk.write_bytes(b"old-apk")
                new_apk.write_bytes(b"new-apk-payload")
                new_sha = hashlib.sha256(new_apk.read_bytes()).hexdigest()
                report_path = root / "report.json"
                state = {"installed": "new"}
                rc, out, _err, fake = invoke_main(
                    self._badging_responder(old_apk, new_apk, state, new_sha,
                                            new_installed_text=installed_new),
                    [
                        "--apk", str(new_apk),
                        "--update-from-apk", str(old_apk),
                        "--observe-seconds", "0",
                        "--json", str(report_path),
                    ],
                )
                report = json.loads(report_path.read_text(encoding="utf-8"))
                self.assertEqual(rc, 1)
                self.assertIn("ANDROID_ARM64_ACCEPTANCE_UPDATE_FAILED", out)
                self.assertIn(expected_error, out)
                self.assertEqual(report["verdict"],
                                 "ANDROID_ARM64_ACCEPTANCE_UPDATE_FAILED")
                self.assertFalse(report["update"]["data_preserved"])
                self.assertFalse(any("am start" in command for command in fake.commands))

    def test_soak_collects_fps_thermal_and_memory(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            report_path = Path(tmp) / "report.json"
            responder = base_responder(**SOAK_METRICS)
            rc, out, err, fake = invoke_main(
                responder,
                [
                    "--apk", "none",
                    "--expected-sha256", SHA,
                    "--observe-seconds", "0",
                    "--duration-seconds", "0.3",
                    "--poll-interval", "0.1",
                    "--metrics-interval", "0.2",
                    "--json", str(report_path),
                ],
            )
            report = json.loads(report_path.read_text(encoding="utf-8"))
        self.assertEqual(rc, 0, out + err)
        self.assertEqual(report["verdict"], "ANDROID_ARM64_ACCEPTANCE_OK")
        soak = report["soak"]
        self.assertTrue(report["checks"]["soak"])
        self.assertTrue(report["checks"]["soak_metrics"])
        self.assertTrue(report["checks"]["soak_crash"])
        self.assertEqual(soak["planned_seconds"], 0.3)
        self.assertEqual(soak["polls"], 3)
        self.assertEqual(soak["metrics_polls"], 2)
        self.assertEqual(soak["missing_metrics"], [])
        self.assertEqual(soak["foreground_lost"], False)
        self.assertEqual(soak["pid_changed"], False)
        self.assertEqual(soak["metrics"]["fps_avg"], 58.5)
        self.assertEqual(soak["metrics"]["pss_kb_min"], 204800)
        self.assertEqual(soak["metrics"]["battery_temp_c_min"], 30.5)
        self.assertEqual(soak["metrics"]["battery_temp_c_max"], 30.5)
        self.assertEqual(soak["metrics"]["thermal_status_max"], 1)
        self.assertEqual(soak["metrics"]["thermal_values_c"], [30.5, 34.0, 30.5, 34.0])
        self.assertTrue(any("dumpsys meminfo" in command for command in fake.commands))
        self.assertTrue(any("dumpsys battery" in command for command in fake.commands))
        self.assertTrue(any("dumpsys thermalservice" in command for command in fake.commands))
        self.assertTrue(any("logcat -d -v brief" in command for command in fake.commands))

    def test_soak_reads_game_fps_from_perf_json_when_logcat_has_none(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            report_path = Path(tmp) / "report.json"
            metrics = dict(SOAK_METRICS)
            metrics["logcat -d -v brief -t 1000"] = (0, "", "")
            perf_key = f"run-as {PACKAGE} cat {device_check.PERF_JSON_PATH}"
            state = {"perf_calls": 0}

            base = base_responder(**metrics)

            def responder(key):
                if key == perf_key:
                    state["perf_calls"] += 1
                    body = ('{\n  "t": %.1f,\n  "avgFps": 59.92,\n  "minFps": 3.55\n}\n'
                            % (50.0 + 10.0 * state["perf_calls"]))
                    return (0, body, "")
                return base.get(key, (0, "", ""))

            rc, out, err, fake = invoke_main(
                responder,
                [
                    "--apk", "none",
                    "--expected-sha256", SHA,
                    "--observe-seconds", "0",
                    "--duration-seconds", "0.3",
                    "--poll-interval", "0.1",
                    "--metrics-interval", "0.2",
                    "--json", str(report_path),
                ],
            )
            report = json.loads(report_path.read_text(encoding="utf-8"))
        self.assertEqual(rc, 0, out + err)
        self.assertEqual(report["verdict"], "ANDROID_ARM64_ACCEPTANCE_OK")
        soak = report["soak"]
        self.assertEqual(soak["missing_metrics"], [])
        self.assertEqual(soak["metrics"]["fps_avg"], 59.9)
        # The first value is only a baseline; it counts after the run time changes.
        self.assertIsNone(soak["metric_samples"][0]["fps"])
        self.assertEqual(soak["metric_samples"][1]["fps_source"], "perf_json")
        self.assertEqual(soak["metric_samples"][1]["fps"], 59.92)
        self.assertTrue(any("run-as" in command and "Perf.json" in command
                            for command in fake.commands))

    def test_soak_rejects_frozen_perf_json_and_constant_gfxinfo(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            report_path = Path(tmp) / "report.json"
            metrics = dict(SOAK_METRICS)
            metrics["logcat -d -v brief -t 1000"] = (0, "", "")
            metrics[f"dumpsys gfxinfo {PACKAGE}"] = (
                0, "Total frames rendered: 8\nJanky frames: 2 (25.00%)\n", "")
            metrics[f"run-as {PACKAGE} cat {device_check.PERF_JSON_PATH}"] = (
                0, '{"t": 60.0, "avgFps": 59.92}\n', "")
            rc, out, _err, _fake = invoke_main(
                base_responder(**metrics),
                [
                    "--apk", "none",
                    "--expected-sha256", SHA,
                    "--observe-seconds", "0",
                    "--duration-seconds", "0.3",
                    "--poll-interval", "0.1",
                    "--metrics-interval", "0.2",
                    "--json", str(report_path),
                ],
            )
            report = json.loads(report_path.read_text(encoding="utf-8"))
        self.assertEqual(rc, 1, out)
        self.assertIn("ANDROID_ARM64_ACCEPTANCE_METRICS_FAILED", out)
        self.assertEqual(report["soak"]["missing_metrics"], ["fps"])
        self.assertTrue(all(m.get("fps") is None for m in report["soak"]["metric_samples"]))

    def test_soak_rejects_stale_perf_json_even_with_animating_gfxinfo(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            report_path = Path(tmp) / "report.json"
            metrics = dict(SOAK_METRICS)
            metrics["logcat -d -v brief -t 1000"] = (0, "", "")
            gfx_key = f"dumpsys gfxinfo {PACKAGE}"
            metrics[f"run-as {PACKAGE} cat {device_check.PERF_JSON_PATH}"] = (
                0, '{"t": 60.0, "avgFps": 59.92}\n', "")
            base = base_responder(**metrics)
            state = {"gfx_calls": 0}

            def responder(key):
                if key == gfx_key:
                    state["gfx_calls"] += 1
                    frames = 8 + 16 * state["gfx_calls"]
                    return (0, f"Total frames rendered: {frames}\nJanky frames: 2 (25.00%)\n", "")
                return base.get(key, (0, "", ""))

            rc, out, _err, _fake = invoke_main(
                responder,
                [
                    "--apk", "none",
                    "--expected-sha256", SHA,
                    "--observe-seconds", "0",
                    "--duration-seconds", "0.4",
                    "--poll-interval", "0.1",
                    "--metrics-interval", "0.2",
                    "--json", str(report_path),
                ],
            )
            report = json.loads(report_path.read_text(encoding="utf-8"))
        self.assertEqual(rc, 1, out)
        self.assertIn("ANDROID_ARM64_ACCEPTANCE_METRICS_FAILED", out)
        self.assertEqual(report["soak"]["missing_metrics"], ["fps"])
        self.assertTrue(all(m.get("fps_source") is None
                            for m in report["soak"]["metric_samples"]))

    def test_soak_rejects_repeated_perf_json_t_then_accepts_change(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            report_path = Path(tmp) / "report.json"
            metrics = dict(SOAK_METRICS)
            metrics["logcat -d -v brief -t 1000"] = (0, "", "")
            perf_key = f"run-as {PACKAGE} cat {device_check.PERF_JSON_PATH}"
            seq = [60.0, 60.0, 70.0]
            state = {"i": 0}
            base = base_responder(**metrics)

            def responder(key):
                if key == perf_key:
                    idx = min(state["i"], len(seq) - 1)
                    state["i"] += 1
                    return (0, '{"t": %.1f, "avgFps": 59.92}\n' % seq[idx], "")
                return base.get(key, (0, "", ""))

            rc, out, err, _fake = invoke_main(
                responder,
                [
                    "--apk", "none",
                    "--expected-sha256", SHA,
                    "--observe-seconds", "0",
                    "--duration-seconds", "0.4",
                    "--poll-interval", "0.1",
                    "--metrics-interval", "0.2",
                    "--json", str(report_path),
                ],
            )
            report = json.loads(report_path.read_text(encoding="utf-8"))
        self.assertEqual(rc, 0, out + err)
        samples = report["soak"]["metric_samples"]
        self.assertEqual(len(samples), 3)
        self.assertIsNone(samples[0]["fps"])
        self.assertIsNone(samples[1]["fps"])
        self.assertIsNone(samples[1]["fps_source"])
        self.assertEqual(samples[2]["fps_source"], "perf_json")
        self.assertEqual(samples[2]["fps"], 59.92)
        self.assertEqual(report["soak"]["metrics"]["fps_avg"], 59.9)
        self.assertEqual(report["soak"]["missing_metrics"], [])

    def test_soak_missing_measurements_fails(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            report_path = Path(tmp) / "report.json"
            rc, out, _err, _fake = invoke_main(
                base_responder(),
                [
                    "--apk", "none",
                    "--expected-sha256", SHA,
                    "--observe-seconds", "0",
                    "--duration-seconds", "0.3",
                    "--poll-interval", "0.1",
                    "--metrics-interval", "0.2",
                    "--json", str(report_path),
                ],
            )
            report = json.loads(report_path.read_text(encoding="utf-8"))
        self.assertEqual(rc, 1)
        self.assertIn("ANDROID_ARM64_ACCEPTANCE_METRICS_FAILED", out)
        self.assertIn("missing measurements", out)
        self.assertEqual(report["verdict"], "ANDROID_ARM64_ACCEPTANCE_METRICS_FAILED")
        self.assertFalse(report["checks"]["soak_metrics"])
        self.assertEqual(report["soak"]["missing_metrics"], ["memory", "thermal", "fps"])

    def test_soak_foreground_loss_fails(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            report_path = Path(tmp) / "report.json"
            state = {"activity_calls": 0}

            def responder(key):
                if key == "dumpsys activity activities":
                    state["activity_calls"] += 1
                    output = FOREGROUND_APP if state["activity_calls"] == 1 else FOREGROUND_LAUNCHER
                    return (0, output, "")
                return base_responder(**SOAK_METRICS).get(key, (0, "", ""))

            rc, out, _err, _fake = invoke_main(
                responder,
                [
                    "--apk", "none",
                    "--expected-sha256", SHA,
                    "--observe-seconds", "0",
                    "--duration-seconds", "0.3",
                    "--poll-interval", "0.1",
                    "--metrics-interval", "0.2",
                    "--json", str(report_path),
                ],
            )
            report = json.loads(report_path.read_text(encoding="utf-8"))
        self.assertEqual(rc, 1)
        self.assertIn("ANDROID_ARM64_ACCEPTANCE_SOAK_FAILED", out)
        self.assertEqual(report["verdict"], "ANDROID_ARM64_ACCEPTANCE_SOAK_FAILED")
        self.assertFalse(report["checks"]["soak"])
        self.assertTrue(report["soak"]["foreground_lost"])

    def test_soak_crash_fails(self) -> None:
        crash_log = (
            "12-19 13:40:02.000 E AndroidRuntime: FATAL EXCEPTION: main\n"
            "12-19 13:40:02.001 E AndroidRuntime: Process: de.wiesbadensurvivors.ws2, PID: 12345\n"
            "12-19 13:40:02.002 E AndroidRuntime: java.lang.RuntimeException: soak boom\n"
        )
        with tempfile.TemporaryDirectory() as tmp:
            report_path = Path(tmp) / "report.json"
            state = {"threadtime_calls": 0}

            def responder(key):
                if key == "logcat -d -v threadtime":
                    state["threadtime_calls"] += 1
                    if state["threadtime_calls"] >= 2:
                        return (0, crash_log, "")
                return base_responder(**SOAK_METRICS).get(key, (0, "", ""))

            rc, out, _err, _fake = invoke_main(
                responder,
                [
                    "--apk", "none",
                    "--expected-sha256", SHA,
                    "--observe-seconds", "0",
                    "--duration-seconds", "0.3",
                    "--poll-interval", "0.1",
                    "--metrics-interval", "0.2",
                    "--json", str(report_path),
                ],
            )
            report = json.loads(report_path.read_text(encoding="utf-8"))
        self.assertEqual(rc, 1)
        self.assertIn("ANDROID_ARM64_ACCEPTANCE_CRASH_DETECTED", out)
        self.assertEqual(report["verdict"], "ANDROID_ARM64_ACCEPTANCE_CRASH_DETECTED")
        self.assertFalse(report["checks"]["soak_crash"])
        self.assertTrue(report["soak"]["crash_hits"])

    def test_screenshots_are_captured(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            shot_dir = root / "shots"
            report_path = root / "report.json"
            captures = []

            def capture(command, timeout=60):
                captures.append((list(command), timeout))
                return subprocess.CompletedProcess(
                    command, 0, b"\x89PNG\r\n\x1a\n" + b"\x00" * 128, b"")

            rc, out, err, _fake = invoke_main(
                base_responder(),
                [
                    "--apk", "none",
                    "--expected-sha256", SHA,
                    "--observe-seconds", "0",
                    "--screenshot-dir", str(shot_dir),
                    "--screenshot-count", "2",
                    "--screenshot-interval", "0.1",
                    "--json", str(report_path),
                ],
                bytes_responder=capture,
            )
            report = json.loads(report_path.read_text(encoding="utf-8"))
            files = [Path(path) for path in report["screenshots"]["files"]]
            existing = [path.is_file() for path in files]
            headers = [path.read_bytes()[:8] for path in files]
        self.assertEqual(rc, 0, out + err)
        self.assertEqual(report["verdict"], "ANDROID_ARM64_ACCEPTANCE_OK")
        self.assertTrue(report["checks"]["screenshots"])
        self.assertTrue(report["screenshots"]["ok"])
        self.assertEqual(len(captures), 2)
        self.assertIn("exec-out", captures[0][0])
        self.assertIn("screencap", captures[0][0])
        self.assertEqual(len(files), 2)
        self.assertTrue(all(existing))
        self.assertTrue(all(header == b"\x89PNG\r\n\x1a\n" for header in headers))

    def test_failed_screenshot_fails(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            shot_dir = root / "shots"
            report_path = root / "report.json"

            def capture(command, timeout=60):
                return subprocess.CompletedProcess(command, 0, b"not a png", b"")

            rc, out, _err, _fake = invoke_main(
                base_responder(),
                [
                    "--apk", "none",
                    "--expected-sha256", SHA,
                    "--observe-seconds", "0",
                    "--screenshot-dir", str(shot_dir),
                    "--json", str(report_path),
                ],
                bytes_responder=capture,
            )
            report = json.loads(report_path.read_text(encoding="utf-8"))
            files = list(shot_dir.glob("*.png"))
        self.assertEqual(rc, 1)
        self.assertIn("ANDROID_ARM64_ACCEPTANCE_SCREENSHOT_FAILED", out)
        self.assertIn("not a PNG image", out)
        self.assertEqual(report["verdict"], "ANDROID_ARM64_ACCEPTANCE_SCREENSHOT_FAILED")
        self.assertFalse(report["checks"]["screenshots"])
        self.assertEqual(files, [])


if __name__ == "__main__":
    unittest.main()
