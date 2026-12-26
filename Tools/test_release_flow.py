"""Tests for the UBT-mutex retry and the release build path.

Collected by the repository's tooling suite: `Tools/test_lan_tools.py` imports
`ReleaseFlowTests`, so `python -m unittest Tools.test_lan_tools` runs them.

Covered here:

* a clean step runs exactly once and never sleeps,
* a "conflicting instance of Global\\UnrealBuildTool_Mutex" abort waits and is
  retried, with a visible hint naming the mutex - not the SDK,
* running out of budget fails hard with the mutex/foreign-build cause,
* a genuine compile failure is never retried and keeps its own cause,
* exit 0 is not trusted when the log carries a failure banner,
* the release commands carry exactly the documented targets, flags and paths.
"""
import contextlib
import hashlib
import io
import json
import os
import subprocess
import sys
import tempfile
import threading
import time
import unittest
import zipfile
from pathlib import Path
from unittest.mock import patch

TOOLS = Path(__file__).resolve().parent
ROOT = TOOLS.parent
if str(TOOLS) not in sys.path:
    sys.path.insert(0, str(TOOLS))

import package_android  # noqa: E402
import package_lan_pair  # noqa: E402
import package_windows_release  # noqa: E402
import release_all  # noqa: E402
import release_build  # noqa: E402
import run_ue59_comparison  # noqa: E402
import stage_ue59_preview  # noqa: E402
import unreal_step  # noqa: E402
import weapon_balance  # noqa: E402

MUTEX_LOG = (
    'Running: dotnet.exe "UnrealBuildTool.dll" -Target="WiesbadenSurvivors2Editor Win64 Development"\n'
    "A conflicting instance of Global\\UnrealBuildTool_Mutex_096b8b11a8779fc55e9da244f4a8ecf6 is already running.\n"
    "\n"
    "Result: Failed (ConflictingInstance)\n"
    "Total execution time: 0.37 seconds\n"
    "UnrealBuildTool failed. See log for more details.\n"
    "AutomationTool exiting with ExitCode=10 (Error_SDKNotFound)\n"
    "BUILD FAILED\n"
)

SUCCESS_LOG = "Result: Succeeded\nTotal execution time: 2.38 seconds\n"
UAT_SUCCESS_LOG = "********** BUILD COMMAND COMPLETED **********\nBUILD SUCCESSFUL\nAutomationTool exiting with ExitCode=0 (Success)\n"
UAT_SINGLETON_LOG = (
    "Unhandled exception: System.Exception: A conflicting instance of AutomationTool is "
    "already running. Current location: C:\\Epic\\AutomationTool\\AutomationTool.dll\n"
    "AutomationTool exiting with ExitCode=1 (Error_Unknown)\n"
    "BUILD FAILED\n"
)
COMPILE_ERROR_LOG = (
    "C:\\repo\\Source\\WS2Gameplay\\Board.cpp(42): error C2065: 'Foo': undeclared identifier\n"
    "Result: Failed (OtherCompilationError)\n"
    "BUILD FAILED\n"
)


class UnrealStepRetryTests(unittest.TestCase):
    def run_with(self, outputs, **kwargs):
        """Drive run_step with canned outputs and record attempts/sleeps/messages."""
        remaining = list(outputs)
        calls = []
        sleeps = []
        messages = []

        def runner(command, log_path):
            calls.append((list(command), Path(log_path)))
            return remaining.pop(0)

        result = unreal_step.run_step(
            ["fake-build"], Path(tempfile.gettempdir()) / "ws2_unreal_step.log",
            runner=runner, sleep=sleeps.append, echo=messages.append, **kwargs)
        return result, calls, sleeps, messages

    def test_clean_step_runs_once_and_never_waits(self):
        result, calls, sleeps, messages = self.run_with([(0, SUCCESS_LOG)])
        self.assertEqual(result.status, "passed")
        self.assertEqual(result.attempts, 1)
        self.assertEqual(len(calls), 1)
        self.assertEqual(sleeps, [])
        self.assertEqual(messages, [])
        self.assertIn("PASS", unreal_step.format_result("shipping", result))

    def test_mutex_conflict_waits_and_retries(self):
        result, calls, sleeps, messages = self.run_with(
            [(10, MUTEX_LOG), (0, UAT_SUCCESS_LOG)], budget_seconds=300.0)
        self.assertEqual(result.status, "passed")
        self.assertEqual(result.attempts, 2)
        self.assertEqual(len(calls), 2)
        self.assertEqual(sleeps, [30.0])
        self.assertEqual(result.waited_seconds, 30.0)
        self.assertEqual(len(messages), 1)
        self.assertIn("UnrealBuildTool mutex", messages[0])
        self.assertIn("budget", messages[0])
        # The hint must name the real cause instead of repeating AutomationTool's label.
        self.assertNotIn("SDKNotFound", messages[0])

    def test_automationtool_singleton_conflict_waits_and_retries(self):
        """A foreign BuildCookRun holds the UAT singleton: wait, do not fail."""
        result, calls, sleeps, messages = self.run_with(
            [(1, UAT_SINGLETON_LOG), (0, UAT_SUCCESS_LOG)], budget_seconds=300.0)
        self.assertEqual(result.status, "passed")
        self.assertEqual(result.attempts, 2)
        self.assertEqual(len(calls), 2)
        self.assertEqual(sleeps, [30.0])
        self.assertEqual(len(messages), 1)
        self.assertIn("AutomationTool singleton", messages[0])
        self.assertNotIn("SDKNotFound", messages[0])
        self.assertIn("AutomationTool", unreal_step.describe_failure(
            unreal_step.StepResult("mutex-timeout", 2, 1, UAT_SINGLETON_LOG, 30.0)))

    def test_uat_singleton_is_recognised_as_a_retryable_conflict(self):
        self.assertTrue(unreal_step.is_uat_singleton_conflict(UAT_SINGLETON_LOG))
        self.assertTrue(unreal_step.is_mutex_conflict(UAT_SINGLETON_LOG))
        self.assertFalse(unreal_step.is_uat_singleton_conflict(MUTEX_LOG))
        self.assertEqual(unreal_step.conflict_label(MUTEX_LOG), "UnrealBuildTool mutex")

    def test_budget_exhaustion_fails_with_mutex_cause(self):
        result, _calls, sleeps, _messages = self.run_with(
            [(10, MUTEX_LOG)] * 8, budget_seconds=100.0, first_delay=40.0)
        self.assertEqual(result.status, "mutex-timeout")
        self.assertEqual(result.attempts, 2)  # 40s waited, 80s would exceed the budget
        self.assertEqual(sleeps, [40.0])
        cause = unreal_step.describe_failure(result)
        self.assertIn("UnrealBuildTool mutex", cause)
        self.assertIn("different Unreal project", cause)
        self.assertIn("rerun", cause)
        self.assertNotIn("SDKNotFound", cause)
        verdict = unreal_step.format_result("buildcookrun", result)
        self.assertIn("FAIL  buildcookrun", verdict)
        self.assertIn("cause:", verdict)

    def test_attempt_cap_stops_a_zero_delay_conflict_loop(self):
        result, _calls, _sleeps, _messages = self.run_with(
            [(10, MUTEX_LOG)] * 8, budget_seconds=1000.0, first_delay=0.0, max_attempts=3)
        self.assertEqual(result.status, "mutex-timeout")
        self.assertEqual(result.attempts, 3)

    def test_compile_error_is_not_retried_and_keeps_its_cause(self):
        result, calls, sleeps, messages = self.run_with([(6, COMPILE_ERROR_LOG)])
        self.assertEqual(result.status, "failed")
        self.assertEqual(result.attempts, 1)
        self.assertEqual(len(calls), 1)
        self.assertEqual(sleeps, [])
        self.assertEqual(messages, [])
        cause = unreal_step.describe_failure(result)
        self.assertIn("C2065", cause)
        self.assertNotIn("UnrealBuildTool mutex", cause)

    def test_exit_zero_with_failure_banner_is_not_success(self):
        result, _calls, _sleeps, _messages = self.run_with([(0, "BUILD FAILED\n")])
        self.assertNotEqual(result.status, "passed")

    def test_exit_zero_without_a_success_marker_is_not_success(self):
        result, _calls, _sleeps, _messages = self.run_with([(0, "Total execution time: 0.2 seconds\n")])
        self.assertNotEqual(result.status, "passed")
        self.assertIn("no success marker", unreal_step.describe_failure(result))

    def test_success_marker_is_required_even_with_exit_zero(self):
        for marker in ("BUILD SUCCESSFUL", "Result: Succeeded"):
            result, _calls, _sleeps, _messages = self.run_with([(0, marker + "\n")])
            self.assertEqual(result.status, "passed", marker)

    def test_output_is_streamed_to_the_log_before_the_step_finishes(self):
        with tempfile.TemporaryDirectory() as tmp:
            log = Path(tmp) / "stream.log"
            script = (
                "import time\n"
                "print('first-line', flush=True)\n"
                "time.sleep(1.5)\n"
                "print('Result: Succeeded', flush=True)\n"
            )
            outcome = {}

            def run():
                with contextlib.redirect_stdout(io.StringIO()):
                    outcome["result"] = unreal_step.run_command(
                        [sys.executable, "-u", "-c", script], log)

            worker = threading.Thread(target=run)
            worker.start()
            streamed = False
            deadline = time.time() + 1.2
            while time.time() < deadline:
                if log.is_file() and "first-line" in log.read_text(encoding="utf-8"):
                    streamed = True
                    break
                time.sleep(0.05)
            worker.join(timeout=20)
            self.assertTrue(streamed, "the step log was not written while the step was still running")
            code, analysis = outcome["result"]
            self.assertEqual(code, 0)
            self.assertIn("result: succeeded", analysis.lower())
            self.assertIn("first-line", log.read_text(encoding="utf-8"))

    def test_long_output_keeps_a_complete_log_but_a_bounded_analysis(self):
        with tempfile.TemporaryDirectory() as tmp:
            log = Path(tmp) / "long.log"
            script = (
                "for index in range(3000):\n"
                "    print('noise line %d' % index, flush=True)\n"
                "print('BUILD SUCCESSFUL', flush=True)\n"
            )
            with contextlib.redirect_stdout(io.StringIO()):
                code, analysis = unreal_step.run_command(
                    [sys.executable, "-u", "-c", script], log)
            self.assertEqual(code, 0)
            self.assertLess(len(analysis), 20000, "the analysis buffer is not bounded")
            self.assertIn("BUILD SUCCESSFUL", analysis)
            # attempt header + 3000 lines + marker
            self.assertEqual(len(log.read_text(encoding="utf-8").splitlines()), 3002)

    def test_batch_steps_are_launched_through_cmd(self):
        self.assertEqual(unreal_step.build_argv(["C:/UE/Build.bat", "Target"]),
                         ["cmd", "/c", "C:/UE/Build.bat", "Target"])
        self.assertEqual(unreal_step.build_argv(["C:/UE/RunUAT.CMD"]),
                         ["cmd", "/c", "C:/UE/RunUAT.CMD"])
        self.assertEqual(unreal_step.build_argv(["C:/Python/python.exe", "-c", "pass"]),
                         ["C:/Python/python.exe", "-c", "pass"])

    def test_mutex_detection_ignores_unrelated_text(self):
        self.assertTrue(unreal_step.is_mutex_conflict(MUTEX_LOG))
        self.assertTrue(unreal_step.is_mutex_conflict("Result: Failed (ConflictingInstance)"))
        self.assertFalse(unreal_step.is_mutex_conflict(COMPILE_ERROR_LOG))
        self.assertFalse(unreal_step.is_mutex_conflict(SUCCESS_LOG))

    def test_real_subprocess_retry_writes_both_attempts_to_the_log(self):
        with tempfile.TemporaryDirectory() as tmp:
            state = Path(tmp) / "attempts"
            script = (
                "import pathlib, sys\n"
                "state = pathlib.Path(sys.argv[1])\n"
                "seen = int(state.read_text()) if state.exists() else 0\n"
                "state.write_text(str(seen + 1))\n"
                "if seen == 0:\n"
                "    print('A conflicting instance of Global\\\\UnrealBuildTool_Mutex_x is already running.')\n"
                "    print('Result: Failed (ConflictingInstance)')\n"
                "    print('AutomationTool exiting with ExitCode=10 (Error_SDKNotFound)')\n"
                "    sys.exit(10)\n"
                "print('BUILD SUCCESSFUL')\n"
            )
            log = Path(tmp) / "step.log"
            with contextlib.redirect_stdout(io.StringIO()):
                result = unreal_step.run_step(
                    [sys.executable, "-c", script, str(state)], log,
                    budget_seconds=30.0, first_delay=0.01, max_delay=0.01,
                    echo=lambda _message: None)
            self.assertEqual(result.status, "passed")
            self.assertEqual(result.attempts, 2)
            self.assertEqual(state.read_text(), "2")
            self.assertIn("conflicting instance", log.read_text(encoding="utf-8"))


class ReleaseBuildCommandTests(unittest.TestCase):
    def test_paired_package_reports_changed_and_missing_cooked_data(self):
        source = {"arenas.json": "original-arena-hash", "weapons.json": "original-weapon-hash"}
        cooked = {"arenas.json": "changed-arena-hash", "extra.json": "extra-data-hash"}
        expected = r"Android game data differs.*arenas\.json, extra\.json, weapons\.json"
        with self.assertRaisesRegex(RuntimeError, expected):
            package_lan_pair.assert_same_data("Android", source, cooked)

    def test_preview_project_rejects_an_explicit_older_engine(self):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            project = root / "WiesbadenSurvivors2.uproject"
            project.write_text('{"EngineAssociation": "5.9"}', encoding="utf-8")
            engine = root / "UE_5.9"
            for entry in (release_build.BUILD_BAT, release_build.RUN_UAT, release_build.EDITOR_CMD):
                tool = engine / entry
                tool.parent.mkdir(parents=True, exist_ok=True)
                tool.touch()
            build_version = engine / "Engine/Build/Build.version"
            build_version.write_text(json.dumps({"MajorVersion": 5, "MinorVersion": 8}), encoding="utf-8")
            with self.assertRaisesRegex(SystemExit, "requires Unreal Engine 5.9.*reports 5.8"):
                release_build.find_ue_root(str(engine), project=project)
            build_version.write_text(json.dumps({"MajorVersion": 5, "MinorVersion": 9}), encoding="utf-8")
            self.assertEqual(release_build.find_ue_root(str(engine), project=project), engine.resolve())

    def test_incomplete_explicit_engine_does_not_fall_back_to_environment(self):
        with tempfile.TemporaryDirectory() as work:
            missing = Path(work) / "incomplete"
            with patch.dict("os.environ", {"UE_ROOT": str(missing.parent / "other")}):
                with self.assertRaisesRegex(SystemExit, "incomplete.*Build.bat"):
                    release_build.find_ue_root(str(missing))

    def test_find_ue_root_defaults_to_ue59_without_ue_root(self):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            project = root / "WiesbadenSurvivors2.uproject"
            project.write_text('{"EngineAssociation": "5.9"}', encoding="utf-8")
            program_files = root / "ProgramFiles"
            engine = program_files / "Epic Games" / "UE_5.9"
            for entry in (release_build.BUILD_BAT, release_build.RUN_UAT, release_build.EDITOR_CMD):
                tool = engine / entry
                tool.parent.mkdir(parents=True, exist_ok=True)
                tool.touch()
            (engine / "Engine/Build/Build.version").write_text(
                json.dumps({"MajorVersion": 5, "MinorVersion": 9}), encoding="utf-8")
            with patch.dict("os.environ", {"ProgramFiles": str(program_files), "UE_ROOT": ""}):
                found = release_build.find_ue_root(None, project=project)
            self.assertEqual(found.resolve(), engine.resolve())

    def test_shipping_command_matches_the_documented_target(self):
        command = release_build.shipping_command(Path("C:/UE_5.9"))
        self.assertEqual(command[1:4], ["WiesbadenSurvivors2", "Win64", "Shipping"])
        self.assertTrue(Path(command[0]).as_posix().endswith("Engine/Build/BatchFiles/Build.bat"))
        self.assertIn("-WaitMutex", command)
        self.assertTrue(any(item.startswith("-Project=") and item.endswith("WiesbadenSurvivors2.uproject")
                            for item in command))

    def test_editor_command_matches_the_documented_target(self):
        command = release_build.editor_command(Path("C:/UE_5.9"))
        self.assertEqual(command[1:4], ["WiesbadenSurvivors2Editor", "Win64", "Development"])
        self.assertIn("-WaitMutex", command)

    def test_buildcookrun_command_matches_the_workflow_flags(self):
        archive = Path("C:/repo/Dist/Release-1.2.3")
        command = release_build.buildcookrun_command(Path("C:/UE_5.9"), archive)
        self.assertEqual(command[1], "BuildCookRun")
        for flag in ("-noP4", "-platform=Win64", "-clientconfig=Shipping",
                     "-serverconfig=Shipping", "-cook", "-build", "-stage", "-pak",
                     "-archive", "-unattended", "-utf8output"):
            self.assertIn(flag, command)
        self.assertIn("-archivedirectory=%s" % archive, command)
        self.assertTrue(any(item.startswith("-project=") and item.endswith("WiesbadenSurvivors2.uproject")
                            for item in command))

    def test_archive_dir_and_launcher_follow_the_version(self):
        archive = release_build.archive_dir_for("1.2.3", Path("C:/repo/Dist"))
        self.assertEqual(archive, Path("C:/repo/Dist") / "Release-1.2.3")
        self.assertTrue(archive.is_absolute())
        self.assertEqual(release_build.launcher_path(archive),
                         archive / "Windows" / "WiesbadenSurvivors2.exe")

    def test_relative_dist_is_resolved_before_it_reaches_uat(self):
        archive = release_build.archive_dir_for("1.2.3", Path("Dist"))
        self.assertTrue(archive.is_absolute())
        self.assertEqual(archive.name, "Release-1.2.3")
        self.assertTrue(archive.as_posix().endswith("/Dist/Release-1.2.3"))

    def test_normalizes_flat_ue_archive_only_once(self):
        with tempfile.TemporaryDirectory() as temp_dir:
            archive = Path(temp_dir).resolve()
            (archive / "WiesbadenSurvivors2.exe").write_bytes(b"launcher")
            (archive / "Engine").mkdir()
            (archive / "Engine" / "runtime.dat").write_bytes(b"runtime")
            launcher = release_build.normalize_windows_archive(archive)
            self.assertEqual(launcher, release_build.launcher_path(archive))
            self.assertEqual(launcher.read_bytes(), b"launcher")
            self.assertEqual((launcher.parent / "Engine" / "runtime.dat").read_bytes(), b"runtime")
            self.assertEqual(release_build.normalize_windows_archive(archive), launcher)
            self.assertEqual(list(archive.iterdir()), [archive / "Windows"])

    def test_cli_help_documents_steps_and_budget(self):
        completed = subprocess.run(
            [sys.executable, str(TOOLS / "release_build.py"), "--help"],
            capture_output=True, text=True, timeout=60)
        self.assertEqual(completed.returncode, 0, completed.stderr)
        for needle in ("--version", "--step", "--budget-seconds", "--ue-root"):
            self.assertIn(needle, completed.stdout)

    def test_preview_stages_the_lan_runtime_helpers_for_packaging(self):
        with tempfile.TemporaryDirectory() as work:
            folder = Path(work)
            source = folder / "source"
            helpers = source / "Packaging" / "Runtime"
            helpers.mkdir(parents=True)
            helper = helpers / "LAN_Setup.ps1"
            helper.write_text("# existing runtime helper\n", encoding="utf-8")
            project = source / "WiesbadenSurvivors2.uproject"
            project.write_text('{"EngineAssociation": "5.8"}\n', encoding="utf-8")
            stage = folder / "preview"
            with patch.object(stage_ue59_preview, "PROJECT", project):
                staged_project = stage_ue59_preview.stage_preview(stage, "avboit")
            self.assertEqual(staged_project.parent, stage.resolve())
            self.assertEqual((stage / helper.relative_to(source)).read_bytes(), helper.read_bytes())

    def test_android_qa_stage_changes_only_the_copy_and_keeps_game_version(self):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            source = root / "source"
            android = source / "Config/Android/AndroidEngine.ini"
            android.parent.mkdir(parents=True)
            original = ("[/Script/AndroidRuntimeSettings.AndroidRuntimeSettings]\n"
                        "PackageName=de.wiesbadensurvivors.ws2\n"
                        "ApplicationDisplayName=Wiesbaden Survivors 2\n"
                        "VersionDisplayName=0.5.2\nStoreVersion=10\n"
                        "bUseExternalFilesDir=false\n[SystemSettings]\nt.MaxFPS=60\n")
            android.write_text(original, encoding="utf-8")
            project = source / "WiesbadenSurvivors2.uproject"
            project.write_text('{"EngineAssociation": "5.8"}', encoding="utf-8")
            version = source / "Config/DefaultGame.ini"
            version.write_text("[/Script/EngineSettings.GeneralProjectSettings]\nProjectVersion=0.5.2\n",
                               encoding="utf-8")
            with patch.object(stage_ue59_preview, "PROJECT", project):
                default = stage_ue59_preview.stage_preview(root / "default", "standard")
                qa = stage_ue59_preview.stage_preview(root / "qa", "standard", android_qa=True)
            self.assertEqual(android.read_text(encoding="utf-8"), original)
            self.assertEqual((default.parent / android.relative_to(source)).read_text(encoding="utf-8"), original)
            staged = (qa.parent / android.relative_to(source)).read_text(encoding="utf-8")
            self.assertIn("PackageName=de.wiesbadensurvivors.ws2.qa\n", staged)
            self.assertIn("ApplicationDisplayName=Wiesbaden Survivors 2 (Test)\n", staged)
            self.assertIn("bUseExternalFilesDir=true\n", staged)
            self.assertIn("t.MaxFPS=60\n", staged)
            self.assertEqual(package_lan_pair.version_contract(qa.parent), ("0.5.2", "10"))

    def test_android_qa_requires_an_explicit_id_and_app_scoped_storage(self):
        with tempfile.TemporaryDirectory() as work:
            project = Path(work) / "WiesbadenSurvivors2.uproject"
            config = project.parent / "Config/Android/AndroidEngine.ini"
            config.parent.mkdir(parents=True)
            base = ("[/Script/AndroidRuntimeSettings.AndroidRuntimeSettings]\n"
                    "PackageName=de.wiesbadensurvivors.ws2.qa\n"
                    "ApplicationDisplayName=Wiesbaden Survivors 2 (Test)\n")
            config.write_text(base + "bUseExternalFilesDir=false\n", encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "PackageName.*de.wiesbadensurvivors.ws2"):
                package_android.validate_android_project(project, "de.wiesbadensurvivors.ws2")
            with self.assertRaisesRegex(ValueError, "bUseExternalFilesDir=true"):
                package_android.validate_android_project(project, "de.wiesbadensurvivors.ws2.qa")
            config.write_text(base + "bUseExternalFilesDir=true\n", encoding="utf-8")
            package_android.validate_android_project(project, "de.wiesbadensurvivors.ws2.qa")

    def test_android_version_contract_requires_project_and_store_to_agree(self):
        with tempfile.TemporaryDirectory() as work:
            project = Path(work) / "WiesbadenSurvivors2.uproject"
            game = project.parent / "Config/DefaultGame.ini"
            android = project.parent / "Config/Android/AndroidEngine.ini"
            game.parent.mkdir(parents=True)
            android.parent.mkdir(parents=True)
            game.write_text("[/Script/EngineSettings.GeneralProjectSettings]\nProjectVersion=0.5.2\n",
                            encoding="utf-8")
            android.write_text("[/Script/AndroidRuntimeSettings.AndroidRuntimeSettings]\n"
                               "PackageName=de.wiesbadensurvivors.ws2\nVersionDisplayName=0.5.2\n"
                               "StoreVersion=10\n", encoding="utf-8")
            self.assertEqual(package_android.android_version_contract(project), ("0.5.2", "10"))
            android.write_text(android.read_text(encoding="utf-8").replace(
                "VersionDisplayName=0.5.2", "VersionDisplayName=0.5.3"), encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "Inconsistent Android version"):
                package_android.android_version_contract(project)

    def test_android_verifier_rejects_wrong_id_and_requires_packaged_qa_storage(self):
        with tempfile.TemporaryDirectory() as work:
            apk = Path(work) / "test.apk"
            obb = io.BytesIO()
            with zipfile.ZipFile(obb, "w") as archive:
                archive.writestr("WiesbadenSurvivors2/Content/Paks/Game.pak", b"cooked")
            with zipfile.ZipFile(apk, "w") as archive:
                archive.writestr("lib/arm64-v8a/libUnreal.so", b"native")
                archive.writestr("assets/main.obb.png", obb.getvalue())

            def run(args, **_kwargs):
                if "badging" in args:
                    stdout = (f"package: name='{app_id}' versionCode='10' versionName='0.5.2'\n"
                              "launchable-activity: name='com.epicgames.unreal.SplashActivity'\n"
                              "uses-permission: name='android.permission.INTERNET'\n"
                              "uses-permission: name='android.permission.CHANGE_WIFI_MULTICAST_STATE'\n")
                elif "xmltree" in args:
                    stdout = ('A: http://schemas.android.com/apk/res/android:name(0x01010003)='
                              '"com.epicgames.unreal.GameActivity.bUseExternalFilesDir"\n'
                              f'A: http://schemas.android.com/apk/res/android:value(0x01010024)={storage}\n')
                else:
                    stdout = "signed"
                return subprocess.CompletedProcess(args, 0, stdout, "")

            tools = (Path("aapt2"), Path("apksigner.jar"), Path("jdk"), "arm64")
            with patch.object(package_android.subprocess, "run", side_effect=run):
                app_id, storage = "de.wiesbadensurvivors.ws2.qa", "false"
                with self.assertRaisesRegex(RuntimeError, "application identity"):
                    package_android.verify_apk(apk, *tools)
                with self.assertRaisesRegex(RuntimeError, "bUseExternalFilesDir=true"):
                    package_android.verify_apk(apk, *tools, expected_package=app_id)
                storage = "true"
                self.assertEqual(package_android.verify_apk(apk, *tools, expected_package=app_id)["package"], app_id)
                app_id = "de.wiesbadensurvivors.ws2"
                self.assertEqual(package_android.verify_apk(apk, *tools)["package"], app_id)
                with self.assertRaisesRegex(RuntimeError, "application identity"):
                    package_android.verify_apk(apk, *tools, expected_package=app_id + ".qa")
                with self.assertRaisesRegex(RuntimeError, "expected version"):
                    package_android.verify_apk(apk, *tools, expected_version="9.9.9")
                with self.assertRaisesRegex(RuntimeError, "expected 99"):
                    package_android.verify_apk(apk, *tools, expected_version_code="99")
                with self.assertRaisesRegex(RuntimeError, "APK Signature Scheme v2"):
                    package_android.verify_apk(apk, *tools, require_v2=True)

    def test_android_verifier_matches_all_game_containers_with_staging(self):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            apk = root / "test.apk"
            obb = io.BytesIO()
            with zipfile.ZipFile(obb, "w") as archive:
                for suffix in (".pak", ".ucas", ".utoc"):
                    archive.writestr(
                        f"WiesbadenSurvivors2/Content/Paks/WiesbadenSurvivors2-Android_ETC2{suffix}",
                        b"cooked" + suffix.encode(),
                    )
                archive.writestr("WiesbadenSurvivors2/Content/Paks/global.utoc", b"global")
            with zipfile.ZipFile(apk, "w") as archive:
                archive.writestr("lib/arm64-v8a/libUnreal.so", b"native")
                archive.writestr("assets/main.obb.png", obb.getvalue())
            staged = root / "staged"
            staged.mkdir()
            for suffix in (".pak", ".ucas", ".utoc"):
                (staged / f"WiesbadenSurvivors2-Android_ETC2{suffix}").write_bytes(b"cooked" + suffix.encode())

            def run(args, **_kwargs):
                if "badging" in args:
                    stdout = ("package: name='de.wiesbadensurvivors.ws2' versionCode='10' versionName='0.5.2'\n"
                              "launchable-activity: name='com.epicgames.unreal.SplashActivity'\n"
                              "uses-permission: name='android.permission.INTERNET'\n"
                              "uses-permission: name='android.permission.CHANGE_WIFI_MULTICAST_STATE'\n")
                else:
                    stdout = "signed"
                return subprocess.CompletedProcess(args, 0, stdout, "")

            tools = (Path("aapt2"), Path("apksigner.jar"), Path("jdk"), "arm64")
            with patch.object(package_android.subprocess, "run", side_effect=run):
                info = package_android.verify_apk(apk, *tools, expected_version="0.5.2",
                                                  expected_version_code="10", staged_paks=staged)
                self.assertEqual(info["version_code"], "10")
                (staged / "WiesbadenSurvivors2-Android_ETC2.utoc").write_bytes(b"stale")
                with self.assertRaisesRegex(RuntimeError, "differs from the staged"):
                    package_android.verify_apk(apk, *tools, staged_paks=staged)

    def test_android_fingerprint_rejects_changed_source_or_content(self):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            project = root / "WiesbadenSurvivors2.uproject"
            project.write_text("{}", encoding="utf-8")
            config = root / "Config/DefaultGame.ini"
            content = root / "Content/a.uasset"
            binary = root / "Binaries/Android/WiesbadenSurvivors2-Android-Shipping-arm64.so"
            for path in (config, content, binary):
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(b"x")
            first = package_android.android_input_fingerprint(
                project, "arm64", "0.5.2", "10", "de.wiesbadensurvivors.ws2", "ETC2",
                "Shipping", root / "Engine", root / "Sdk", root / "Ndk", root / "Jdk")
            output = root / "out"
            output.mkdir()
            self.assertTrue(any("missing" in problem
                                for problem in package_android.fingerprint_problems(output, first)))
            self.assertTrue(package_android.write_fingerprint(output, first).is_file())
            self.assertEqual(package_android.fingerprint_problems(output, first), [])
            config.write_text("[/Script/EngineSettings.GeneralProjectSettings]\nProjectVersion=0.5.3\n",
                              encoding="utf-8")
            second = package_android.android_input_fingerprint(
                project, "arm64", "0.5.2", "10", "de.wiesbadensurvivors.ws2", "ETC2",
                "Shipping", root / "Engine", root / "Sdk", root / "Ndk", root / "Jdk")
            self.assertTrue(any("code_sha256" in problem
                                for problem in package_android.fingerprint_problems(output, second)))
            content.write_bytes(b"changed content")
            third = package_android.android_input_fingerprint(
                project, "arm64", "0.5.2", "10", "de.wiesbadensurvivors.ws2", "ETC2",
                "Shipping", root / "Engine", root / "Sdk", root / "Ndk", root / "Jdk")
            self.assertTrue(any("content_sha256" in problem
                                for problem in package_android.fingerprint_problems(output, third)))

    def test_pair_qa_mode_reaches_build_and_apk_verification(self):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            android = root / "Config/Android/AndroidEngine.ini"
            android.parent.mkdir(parents=True)
            android.write_text("[/Script/AndroidRuntimeSettings.AndroidRuntimeSettings]\n"
                               "PackageName=de.wiesbadensurvivors.ws2.qa\n"
                               "ApplicationDisplayName=Wiesbaden Survivors 2 (Test)\n"
                               "bUseExternalFilesDir=true\nVersionDisplayName=0.5.2\nStoreVersion=10\n",
                               encoding="utf-8")
            (root / "Config/DefaultGame.ini").write_text(
                "[/Script/EngineSettings.GeneralProjectSettings]\nProjectVersion=0.5.2\n", encoding="utf-8",
            )
            output = root / "output"
            windows, apk = root / "Windows.zip", root / "Android.apk"
            receipt = {"windows": {"sha256": "windows"}, "android": {"sha256": "android"},
                       "shared_game_data_sha256": {}}
            with (patch.object(package_lan_pair, "ROOT", root),
                  patch.object(package_lan_pair, "PROJECT", root / "WiesbadenSurvivors2.uproject"),
                  patch.object(package_lan_pair, "find_ue_root", return_value=root / "Engine"),
                  patch.object(package_lan_pair, "build_packages", return_value=(windows, apk)) as build,
                  patch.object(package_lan_pair, "verify_pair", return_value=receipt) as verify,
                  patch.object(sys, "argv", ["package_lan_pair.py", "--android-qa", "--out", str(output)]),
                  contextlib.redirect_stdout(io.StringIO())):
                self.assertEqual(package_lan_pair.main(), 0)
            self.assertTrue(build.call_args.kwargs["android_qa"])
            self.assertEqual(verify.call_args.kwargs["expected_package"], "de.wiesbadensurvivors.ws2.qa")

    def test_preview_reads_the_runtime_cvar_not_the_startup_config(self):
        log = (
            'LogConfig: Set CVar [[r.OIT.Method:1]]\n'
            '[2026.12.05-03.23.09:295][  0]r.OIT.Method = "0"      LastSetBy: DeviceProfile\n'
        )
        self.assertEqual(run_ue59_comparison.cvar(log, "r.OIT.Method"), 0)
        with self.assertRaisesRegex(RuntimeError, "conflicting runtime CVar"):
            run_ue59_comparison.cvar(log + 'r.OIT.Method = "1"      LastSetBy: Console\n', "r.OIT.Method")

    def test_preview_requires_measured_avboit_on_a_gpu_track(self):
        with tempfile.TemporaryDirectory() as work:
            root = Path(work)
            (root / "gpu-threads.csv").write_text(
                "Id,Name,Group\n42,GPU0-Graphics0,GPU\n7,RenderThread 0,Rendering\n", encoding="utf-8")
            (root / "gpu-timer-index.csv").write_text(
                "Id,Type,Name\n1,GPU,RenderTranslucency\n2,CPU,AVBOIT Setup\n3,GPU,AVBOIT BuildVoxels\n",
                encoding="utf-8")
            events = root / "transparency-events.csv"
            samples = ("ThreadId,TimerId,StartTime,EndTime\n"
                       "42,1,1.0,1.001\n7,2,1.0,1.002\n42,3,1.0,1.0\n")
            events.write_text(samples, encoding="utf-8")
            standard = run_ue59_comparison.transparency_gpu_evidence(root)
            self.assertEqual(standard["avboitPasses"], [])
            run_ue59_comparison.require_transparency_profile(0, standard)
            with self.assertRaisesRegex(RuntimeError, "No measured AVBOIT GPU pass"):
                run_ue59_comparison.require_transparency_profile(1, standard)

            events.write_text(samples + "42,3,1.1,1.102\n42,3,1.2,1.204\n", encoding="utf-8")
            avboit = run_ue59_comparison.transparency_gpu_evidence(root)
            run_ue59_comparison.require_transparency_profile(1, avboit)
            self.assertEqual(avboit["avboitPasses"], ["AVBOIT BuildVoxels"])
            measured = avboit["passes"]["GPU0-Graphics0"]["AVBOIT BuildVoxels"]
            self.assertEqual(measured["samples"], 2)
            self.assertAlmostEqual(measured["medianMs"], 3.0)
            with self.assertRaisesRegex(RuntimeError, "standard profile measured an AVBOIT GPU pass"):
                run_ue59_comparison.require_transparency_profile(0, avboit)

    def test_cli_rejects_an_unsafe_version(self):
        completed = subprocess.run(
            [sys.executable, str(TOOLS / "release_build.py"), "--version", "../escape"],
            capture_output=True, text=True, timeout=60)
        self.assertNotEqual(completed.returncode, 0)
        self.assertIn("--version", completed.stderr)


def _wave_trace(*events: str) -> str:
    return "\n".join(f"[qa] {event}" for event in events)


_WAVE_JOIN = "PLAYER JOIN slot=0 name=PC hero=sylvia pawn=Pawn players=1"
_WAVE_RUN = "RUN START players=1 full=1 arena=warmerdamm hero=Sylvia"
_WAVE_START = "WAVE CADENCE START mode=standard wave=1 duration=21.000 queued=2 rosterHash=6105fc0d"
_WAVE_WARNINGS = [
    "WAVE SPAWN WARNING wave=1 beat=0 serial=1 side=3 starts=0.401 arrival=1.040 x=-461.7 y=82.7",
    "WAVE SPAWN WARNING wave=1 beat=0 serial=2 side=1 starts=0.401 arrival=1.040 x=573.8 y=146.7",
]
_WAVE_RELEASES = [
    "WAVE SPAWN RELEASE wave=1 beat=0 serial=1 side=3 time=1.041 x=-461.7 y=82.7 nearest=539.513 standing=1",
    "WAVE CADENCE SPAWN mode=standard wave=1 t=1.041 index=1 id=runner alive=1 nearest=539.513 standing=1",
    "WAVE SPAWN RELEASE wave=1 beat=0 serial=2 side=1 time=1.041 x=573.8 y=146.7 nearest=500.802 standing=1",
    "WAVE CADENCE SPAWN mode=standard wave=1 t=1.041 index=2 id=runner alive=2 nearest=500.802 standing=1",
]
_WAVE_EDGE = "WAVE SPAWN VIEW role=SOLO wave=1 serial=2 paths=1 starts=0.401 arrival=1.040 mode=edge"
_WAVE_WORLD = "WAVE SPAWN VIEW role=SOLO wave=1 serial=1 paths=3 starts=0.401 arrival=1.040 mode=world"


class WaveCadenceProofTest(unittest.TestCase):
    def test_wave_launch_uses_a_single_authoritative_autostart(self):
        args = run_ue59_comparison.wave_trial_arguments("warmerdamm", "sylvia")
        self.assertIn("L_Arena?autostart=1?arena=warmerdamm?hero=sylvia", args)
        self.assertNotIn("-ws2shoptestsolo=1", args)
        self.assertIn("-ws2wavecadence=standard", args)

    def test_rejects_retravel_using_a_different_hero(self):
        observed = _wave_trace(
            _WAVE_JOIN, _WAVE_START, _WAVE_RUN, _WAVE_JOIN.replace("sylvia", "david"), _WAVE_START,
            _WAVE_RUN.replace("Sylvia", "David"), *_WAVE_WARNINGS, _WAVE_EDGE, *_WAVE_RELEASES,
        )
        with self.assertRaisesRegex(RuntimeError, "expected one solo run"):
            run_ue59_comparison.wave_scene_evidence(observed, "warmerdamm", "sylvia")

    def test_rejects_wrong_authority_hero_even_if_title_preview_is_sylvia(self):
        observed = _wave_trace(
            _WAVE_JOIN.replace("sylvia", "david"), _WAVE_START, _WAVE_RUN.replace("Sylvia", "David"),
            "HERO PREVIEW hero=sylvia mesh=SK_Sylvia", *_WAVE_WARNINGS, _WAVE_EDGE, *_WAVE_RELEASES,
        )
        with self.assertRaisesRegex(RuntimeError, "authority hero.*david"):
            run_ue59_comparison.wave_scene_evidence(observed, "warmerdamm", "sylvia")

    def test_counts_edge_fallback_without_claiming_visible_world_warning(self):
        observed = _wave_trace(_WAVE_JOIN, _WAVE_START, _WAVE_RUN, *_WAVE_WARNINGS, _WAVE_EDGE, *_WAVE_RELEASES)
        report = run_ue59_comparison.wave_scene_evidence(observed, "warmerdamm", "sylvia")
        self.assertEqual(report["viewCounts"], {"edge": 1, "world": 0})
        self.assertEqual(report["mixedViewBeats"], [])
        self.assertEqual(report["released"], 2)
        self.assertEqual(report["firstReleaseSeconds"], 1.041)

    def test_counts_both_warning_modes_for_a_beat_when_observed(self):
        observed = _wave_trace(_WAVE_JOIN, _WAVE_START, _WAVE_RUN, *_WAVE_WARNINGS, _WAVE_EDGE, _WAVE_WORLD, *_WAVE_RELEASES)
        report = run_ue59_comparison.wave_scene_evidence(observed, "warmerdamm", "sylvia")
        self.assertEqual(report["viewCounts"], {"edge": 1, "world": 1})
        self.assertEqual(report["mixedViewBeats"], [0])

    def test_requires_full_roster_release_and_warning_lead(self):
        partial = _wave_trace(_WAVE_JOIN, _WAVE_START, _WAVE_RUN, *_WAVE_WARNINGS, _WAVE_EDGE, *_WAVE_RELEASES[:2])
        with self.assertRaisesRegex(RuntimeError, "released roster"):
            run_ue59_comparison.wave_scene_evidence(partial, "warmerdamm", "sylvia")
        no_lead = _WAVE_WARNINGS[0].replace("starts=0.401", "starts=1.040")
        late_warning = _wave_trace(_WAVE_JOIN, _WAVE_START, _WAVE_RUN, no_lead, _WAVE_WARNINGS[1], _WAVE_EDGE, *_WAVE_RELEASES)
        with self.assertRaisesRegex(RuntimeError, "warning lead"):
            run_ue59_comparison.wave_scene_evidence(late_warning, "warmerdamm", "sylvia")



class ReleaseVersionInferenceTests(unittest.TestCase):
    def test_newest_packaged_version_does_not_depend_on_the_module_default(self):
        with tempfile.TemporaryDirectory() as tmp:
            dist = Path(tmp)
            version = "0.6.0-Beta1"
            for name in ("WiesbadenSurvivors2-%s.zip" % version,
                         "WiesbadenSurvivors2-%s-debug-symbols.zip" % version,
                         "WiesbadenSurvivors2-%s-engine-extras.zip" % version,
                         "WiesbadenSurvivors2-%s.sha256" % version):
                (dist / name).write_bytes(b"x")
            previous = package_windows_release.VERSION
            try:
                package_windows_release.VERSION = "0.2.0-LevelUpProof"
                self.assertEqual(package_windows_release.newest_packaged_version(dist), version)
            finally:
                package_windows_release.VERSION = previous


class ArchiveVerificationTests(unittest.TestCase):
    def test_verify_rejects_an_archive_that_does_not_match_the_staging(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            release = root / "release"
            (release / "Windows").mkdir(parents=True)
            staged = release / "Windows" / "game.exe"
            staged.write_bytes(b"staged")
            files = ["Windows/game.exe"]
            archive = root / "payload.zip"
            previous_name = package_windows_release.RELEASE_NAME
            try:
                package_windows_release.RELEASE_NAME = "Release-test"
                package_windows_release.write_archive(
                    archive, release, files, package_windows_release.RUNTIME_MANIFEST,
                    package_windows_release.manifest_text(release, files))
                package_windows_release.verify_archive(
                    archive, release, files, package_windows_release.RUNTIME_MANIFEST)
                staged.write_bytes(b"drifted")
                with self.assertRaisesRegex(SystemExit, "staged hash mismatch"):
                    package_windows_release.verify_archive(
                        archive, release, files, package_windows_release.RUNTIME_MANIFEST)
            finally:
                package_windows_release.RELEASE_NAME = previous_name


class ReleaseStagingOverrideTests(unittest.TestCase):
    """The gates stay argument-free on machines whose staging lives outside the repo."""

    def _write(self, directory, text):
        path = Path(directory) / "release_paths.local.json"
        path.write_text(text, encoding="utf-8")
        return path

    def test_missing_file_returns_none(self):
        with tempfile.TemporaryDirectory() as tmp:
            self.assertIsNone(package_windows_release.local_staging_override(Path(tmp) / "absent.json"))

    def test_reads_the_staging_path(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = self._write(tmp, json.dumps({"staging": "F:/Builds/Release-0.6.0-Beta1"}))
            self.assertEqual(package_windows_release.local_staging_override(path),
                             "F:/Builds/Release-0.6.0-Beta1")

    def test_empty_staging_returns_none(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = self._write(tmp, json.dumps({"staging": "  "}))
            self.assertIsNone(package_windows_release.local_staging_override(path))

    def test_rejects_malformed_json(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = self._write(tmp, "{not json")
            with self.assertRaisesRegex(SystemExit, "cannot read"):
                package_windows_release.local_staging_override(path)

    def test_rejects_a_non_string_staging(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = self._write(tmp, json.dumps({"staging": 42}))
            with self.assertRaisesRegex(SystemExit, "'staging' must be a path string"):
                package_windows_release.local_staging_override(path)


class ReleaseAllTests(unittest.TestCase):
    """The one-command release: retries only network errors and checks every byte."""

    def _checksum_download(self, assets, names):
        by_name = {asset.name: asset for asset in assets}

        def fake_download(repo, tag, name, directory, policy, *, asset=None, echo=print):
            target = Path(directory) / name
            target.parent.mkdir(parents=True, exist_ok=True)
            if name == names["sums"]:
                text = release_all.sums_text(
                    (names["windows_zip"], by_name[names["windows_zip"]].sha256),
                    (names["android_apk"], by_name[names["android_apk"]].sha256))
            elif name == names["windows_sha"]:
                text = release_all.sidecar_text(
                    names["windows_zip"], by_name[names["windows_zip"]].sha256)
            elif name == names["android_sha"]:
                text = release_all.sidecar_text(
                    names["android_apk"], by_name[names["android_apk"]].sha256)
            else:
                raise AssertionError("unexpected checksum download: %s" % name)
            target.write_text(text, encoding="ascii")
            return target

        return fake_download

    def _release_assets(self, version="9.9.9"):
        names = release_all.network_asset_names(version)
        assets = [release_all.Asset(name, Path(name), ("%02x" % index) * 32, 100 + index)
                  for index, name in enumerate(names.values())]
        by_name = {asset.name: asset for asset in assets}
        apk = by_name[names["android_apk"]]
        by_name[names["android_alias"]] = release_all.Asset(
            names["android_alias"], Path(names["android_alias"]), apk.sha256, apk.size)
        assets = [by_name[name] for name in names.values()]
        return names, assets

    def _asset_dicts(self, assets, *, include=None, override_digest=None):
        result = []
        for index, asset in enumerate(assets):
            if include is not None and asset.name not in include:
                continue
            digest = asset.sha256
            if override_digest and asset.name in override_digest:
                digest = override_digest[asset.name]
            result.append({"id": index + 1, "name": asset.name, "size": asset.size,
                           "state": "uploaded", "digest": "sha256:" + digest,
                           "url": "https://api.github.com/repos/o/r/releases/assets/%d" % (index + 1)})
        return result

    def test_dns_and_server_errors_are_transient(self):
        self.assertTrue(release_all.is_transient_network_error(
            "dial tcp: lookup uploads.github.com: getaddrinfow: No such host is known."))
        self.assertTrue(release_all.is_transient_network_error("HTTP 503: Service Unavailable"))
        self.assertTrue(release_all.is_transient_network_error("read: connection reset by peer"))
        self.assertFalse(release_all.is_transient_network_error("HTTP 401: Bad credentials"))
        self.assertFalse(release_all.is_transient_network_error("HTTP 404: Not Found"))
        self.assertFalse(release_all.is_transient_network_error("asset already exists"))

    def test_retry_waits_then_succeeds(self):
        remaining = [
            subprocess.CompletedProcess([], 1, "", "getaddrinfo failed: no such host"),
            subprocess.CompletedProcess([], 0, "ok", ""),
        ]
        calls, sleeps = [], []

        def runner(command):
            calls.append(list(command))
            return remaining.pop(0)

        result = release_all.run_with_retry(
            ["gh", "release", "upload"], label="upload",
            policy=release_all.RetryPolicy(attempts=3, first_delay=5, max_delay=10),
            runner=runner, sleep=sleeps.append, echo=lambda _line: None)
        self.assertEqual(result.returncode, 0)
        self.assertEqual(len(calls), 2)
        self.assertEqual(sleeps, [5])

    def test_upload_timeout_is_retried(self):
        sleeps = []
        remaining = [subprocess.TimeoutExpired(["gh"], 1),
                     subprocess.CompletedProcess([], 0, "ok", "")]

        def runner(command):
            outcome = remaining.pop(0)
            if isinstance(outcome, subprocess.TimeoutExpired):
                raise outcome
            return outcome

        result = release_all.run_with_retry(
            ["gh", "release", "upload"], label="upload", timeout=1,
            policy=release_all.RetryPolicy(attempts=2, first_delay=5),
            runner=runner, sleep=sleeps.append, echo=lambda _line: None)
        self.assertEqual(result.returncode, 0)
        self.assertEqual(sleeps, [5])

    def test_run_upload_reports_only_current_upload_output(self):
        import tempfile
        from pathlib import Path
        with tempfile.TemporaryDirectory() as tmp:
            log_path = Path(tmp) / "upload.log"
            log_path.write_text("HTTP 404: Not Found\n", encoding="utf-8")
            command = [sys.executable, "-c",
                       "import sys; print('HTTP 408: Upload body timed out'); sys.exit(1)"]
            result = release_all.run_upload(command, timeout=30.0, log_path=log_path,
                                            interval=60.0, echo=lambda _line: None)
        self.assertEqual(result.returncode, 1)
        self.assertNotIn("http 404", result.stdout.lower())
        self.assertIn("timed out", result.stdout.lower())

    def test_permanent_error_is_not_retried(self):
        calls, sleeps = [], []

        def runner(command):
            calls.append(list(command))
            return subprocess.CompletedProcess(command, 1, "", "HTTP 401: Bad credentials")

        with self.assertRaisesRegex(release_all.ReleaseError, "401"):
            release_all.run_with_retry(
                ["gh", "release", "upload"], label="upload",
                policy=release_all.RetryPolicy(attempts=4, first_delay=5),
                runner=runner, sleep=sleeps.append, echo=lambda _line: None)
        self.assertEqual(len(calls), 1)
        self.assertEqual(sleeps, [])

    def test_network_error_stops_after_the_attempt_limit(self):
        sleeps = []

        def runner(command):
            return subprocess.CompletedProcess(command, 1, "", "dial tcp: i/o timeout")

        with self.assertRaisesRegex(release_all.ReleaseError, "3/3"):
            release_all.run_with_retry(
                ["gh", "release", "upload"], label="upload",
                policy=release_all.RetryPolicy(attempts=3, first_delay=5, max_delay=10),
                runner=runner, sleep=sleeps.append, echo=lambda _line: None)
        self.assertEqual(sleeps, [5, 10])

    def test_github_access_accepts_installation_token_with_false_push_flag(self):
        data = {"full_name": "o/r", "permissions": {
            "admin": False, "maintain": False, "push": False, "triage": False, "pull": True}}
        messages = []
        with patch.dict(os.environ, {"GH_TOKEN": "ghs_dummy", "GITHUB_TOKEN": ""}), \
                patch.object(release_all, "gh", return_value=json.dumps(data)) as gh_mock:
            release_all.check_github_access("o/r", release_all.RetryPolicy(),
                                            echo=messages.append)
        gh_mock.assert_called_once()
        self.assertTrue(any("PASS  GitHub access: o/r" in line for line in messages))

    def test_github_access_rejects_read_only_user_token(self):
        data = {"full_name": "o/r", "permissions": {"push": False, "pull": True}}
        with patch.dict(os.environ, {"GH_TOKEN": "ghp_dummy", "GITHUB_TOKEN": ""}), \
                patch.object(release_all, "gh", return_value=json.dumps(data)):
            with self.assertRaisesRegex(release_all.ReleaseError, "read-only permission"):
                release_all.check_github_access("o/r", release_all.RetryPolicy(),
                                                echo=lambda _line: None)

    def test_download_size_command_uses_the_android_output_directory(self):
        dist = Path("C:/repo/Dist")
        android = dist / "Android-1.2.3"
        command = release_all.download_size_command("1.2.3", dist, android)
        joined = " ".join(str(part) for part in command)
        self.assertIn("check_download_size.py", joined)
        self.assertEqual(command[command.index("--version") + 1], "1.2.3")
        self.assertEqual(command[command.index("--dist") + 1], str(dist))
        self.assertEqual(command[command.index("--android-dir") + 1], str(android))

    def test_release_names_and_checksum_text_match_the_published_format(self):
        names = release_all.network_asset_names("1.2.3")
        self.assertEqual(names["windows_zip"], "WiesbadenSurvivors2-1.2.3-Windows-x64.zip")
        self.assertEqual(names["android_apk"], "WiesbadenSurvivors2-1.2.3-Android-arm64.apk")
        self.assertEqual(names["android_alias"], "WiesbadenSurvivors2-Android-arm64.apk")
        self.assertEqual(names["sums"], "SHA256SUMS.txt")
        self.assertEqual(release_all.sidecar_text("x.zip", "AB"), "ab *x.zip\n")
        self.assertEqual(
            release_all.sums_text(("a.zip", "AA"), ("b.apk", "BB")),
            "aa  a.zip\nbb  b.apk\n")

    def test_asset_preparation_uses_release_names_and_writes_checksums(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            dist = root / "dist"
            android = root / "android"
            dist.mkdir()
            android.mkdir()
            (dist / "WiesbadenSurvivors2-9.9.9.zip").write_bytes(b"windows-zip")
            (dist / "WiesbadenSurvivors2-9.9.9-debug-symbols.zip").write_bytes(b"symbols")
            (dist / "WiesbadenSurvivors2-9.9.9-engine-extras.zip").write_bytes(b"extras")
            (android / "WiesbadenSurvivors2-Android-arm64.apk").write_bytes(b"apk")
            assets = release_all.prepare_upload_assets("9.9.9", dist, android)
            by_name = {asset.name: asset for asset in assets}
            self.assertEqual(set(by_name), set(release_all.network_asset_names("9.9.9").values()))
            windows = by_name["WiesbadenSurvivors2-9.9.9-Windows-x64.zip"]
            android_apk = by_name["WiesbadenSurvivors2-9.9.9-Android-arm64.apk"]
            alias = by_name["WiesbadenSurvivors2-Android-arm64.apk"]
            self.assertEqual(windows.sha256, release_all.sha256_file(windows.path))
            self.assertEqual(android_apk.sha256, release_all.sha256_file(android_apk.path))
            self.assertEqual(alias.sha256, android_apk.sha256)
            self.assertEqual(alias.path.name, "WiesbadenSurvivors2-Android-arm64.apk")
            self.assertEqual(
                (dist / "WiesbadenSurvivors2-9.9.9-Windows-x64.sha256").read_text(encoding="ascii"),
                "%s *WiesbadenSurvivors2-9.9.9-Windows-x64.zip\n" % windows.sha256)
            self.assertEqual(
                (dist / "SHA256SUMS.txt").read_text(encoding="ascii"),
                "%s  WiesbadenSurvivors2-9.9.9-Windows-x64.zip\n"
                "%s  WiesbadenSurvivors2-9.9.9-Android-arm64.apk\n"
                % (windows.sha256, android_apk.sha256))

    def test_asset_preparation_includes_optional_delta_and_rejects_duplicates(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            dist = root / "dist"
            android = root / "android"
            dist.mkdir()
            android.mkdir()
            (dist / "WiesbadenSurvivors2-9.9.9.zip").write_bytes(b"windows-zip")
            (dist / "WiesbadenSurvivors2-9.9.9-debug-symbols.zip").write_bytes(b"symbols")
            (dist / "WiesbadenSurvivors2-9.9.9-engine-extras.zip").write_bytes(b"extras")
            (android / "WiesbadenSurvivors2-Android-arm64.apk").write_bytes(b"apk")
            delta = dist / "WiesbadenSurvivors2-9.9.8-to-9.9.9-Windows-x64-delta.zip"
            delta.write_bytes(b"delta")
            assets = release_all.prepare_upload_assets("9.9.9", dist, android)
            by_name = {asset.name: asset for asset in assets}
            self.assertIn(delta.name, by_name)
            self.assertEqual(by_name[delta.name].sha256, release_all.sha256_file(delta))
            self.assertEqual(len(assets), 9)
            (dist / "WiesbadenSurvivors2-9.9.7-to-9.9.9-Windows-x64-delta.zip").write_bytes(b"other")
            with self.assertRaisesRegex(release_all.ReleaseError, "more than one Windows delta"):
                release_all.prepare_upload_assets("9.9.9", dist, android)

    def test_checksum_parser_accepts_both_separators_and_rejects_noise(self):
        digest = "a" * 64
        self.assertEqual(release_all.parse_checksums("%s  a.zip\n%s *b.apk\n" % (digest, digest)),
                         {"a.zip": digest, "b.apk": digest})
        with self.assertRaisesRegex(release_all.ReleaseError, "malformed"):
            release_all.parse_checksums("not a checksum\n")

    def test_previous_version_uses_the_newest_older_stable_tag(self):
        tags = ["v1.1.6", "v1.1.7", "v1.1.8", "v1.1.9", "v1.2.0-beta", "nightly"]
        self.assertEqual(release_all.previous_version("1.1.9", tags), "1.1.8")
        self.assertEqual(release_all.previous_version("1.2.0-beta", tags), "1.1.9")
        self.assertIsNone(release_all.previous_version("1.1.6", tags))

    def test_store_version_is_read_from_the_previous_tag(self):
        text = ("[/Script/AndroidRuntimeSettings.AndroidRuntimeSettings]\n"
                "StoreVersion=26\n")
        self.assertEqual(release_all.store_version_from_text(text), 26)
        self.assertEqual(release_all.store_version_from_text("\ufeff" + text), 26)
        self.assertIsNone(release_all.store_version_from_text("[X]\nStoreVersion=abc\n"))

    def test_version_pattern_rejects_build_metadata(self):
        self.assertIsNotNone(release_all.VERSION_PATTERN.fullmatch("1.2.3"))
        self.assertIsNotNone(release_all.VERSION_PATTERN.fullmatch("1.2.3-beta.1"))
        self.assertIsNone(release_all.VERSION_PATTERN.fullmatch("1.2.3+meta"))

    def test_verify_only_assets_reads_the_android_output_directory(self):
        with tempfile.TemporaryDirectory() as folder:
            dist = Path(folder) / "Dist"
            android = Path(folder) / "Android-9.9.9"
            dist.mkdir()
            android.mkdir()
            names = release_all.network_asset_names("9.9.9")
            for name in (names["windows_zip"], names["debug_symbols"], names["engine_extras"]):
                (dist / name).write_bytes(b"x")
            (android / names["android_apk"]).write_bytes(b"apk")
            (android / names["android_alias"]).write_bytes(b"apk")
            assets = {asset.name: asset for asset in release_all.verify_only_assets("9.9.9", dist, android)}
            self.assertIn(names["android_apk"], assets)
            self.assertEqual(assets[names["android_apk"]].path, android / names["android_apk"])
            self.assertIn(names["android_alias"], assets)
            self.assertEqual(assets[names["windows_zip"]].size, 1)

    def test_verify_only_assets_prefers_android_output_apk_over_stale_dist_copy(self):
        with tempfile.TemporaryDirectory() as folder:
            dist = Path(folder) / "Dist"
            android = Path(folder) / "Android-9.9.9"
            dist.mkdir()
            android.mkdir()
            names = release_all.network_asset_names("9.9.9")
            (dist / names["android_apk"]).write_bytes(b"stale")
            (android / names["android_apk"]).write_bytes(b"fresh")
            assets = {asset.name: asset for asset in release_all.verify_only_assets("9.9.9", dist, android)}
            apk = assets[names["android_apk"]]
            self.assertEqual(apk.path, android / names["android_apk"])
            self.assertEqual(apk.sha256, hashlib.sha256(b"fresh").hexdigest())
            self.assertEqual(apk.size, len(b"fresh"))

    def test_verify_only_assets_omits_missing_android_apk(self):
        with tempfile.TemporaryDirectory() as folder:
            dist = Path(folder) / "Dist"
            android = Path(folder) / "Android-9.9.9"
            dist.mkdir()
            android.mkdir()
            names = release_all.network_asset_names("9.9.9")
            (dist / names["windows_zip"]).write_bytes(b"x")
            assets = {asset.name: asset for asset in release_all.verify_only_assets("9.9.9", dist, android)}
            self.assertNotIn(names["android_apk"], assets)
            self.assertNotIn(names["android_alias"], assets)
            self.assertIn(names["windows_zip"], assets)

    def test_verify_published_requires_qr_alias_and_matching_digest(self):
        names, assets = self._release_assets()
        alias_name = names["android_alias"]
        release = {"tag_name": "v9.9.9", "draft": True,
                   "assets": self._asset_dicts(assets)}
        downloads = self._checksum_download(assets, names)
        with patch.object(release_all, "get_release", return_value=release), \
                patch.object(release_all, "download_asset", side_effect=downloads):
            release_all.verify_published("o/r", "v9.9.9", assets, release_all.RetryPolicy(),
                                         allow_draft=True, apk_verifier=lambda _asset: None,
                                         echo=lambda _line: None)

        missing = {"tag_name": "v9.9.9", "draft": True,
                   "assets": self._asset_dicts(assets, include=set(names.values()) - {alias_name})}
        with patch.object(release_all, "get_release", return_value=missing), \
                patch.object(release_all, "download_asset", side_effect=downloads):
            with self.assertRaisesRegex(release_all.ReleaseError, "QR alias|Android-arm64\\.apk"):
                release_all.verify_published("o/r", "v9.9.9", assets, release_all.RetryPolicy(),
                                             allow_draft=True, apk_verifier=lambda _asset: None,
                                             echo=lambda _line: None)

        mismatched = {"tag_name": "v9.9.9", "draft": True,
                      "assets": self._asset_dicts(
                          assets, override_digest={alias_name: "ff" * 32})}
        with patch.object(release_all, "get_release", return_value=mismatched), \
                patch.object(release_all, "download_asset", side_effect=downloads):
            with self.assertRaisesRegex(release_all.ReleaseError, "QR alias"):
                release_all.verify_published("o/r", "v9.9.9", assets,
                                             release_all.RetryPolicy(), allow_draft=True,
                                             apk_verifier=lambda _asset: None,
                                             echo=lambda _line: None)

    def test_verify_published_accepts_release_text_matching_notes(self):
        names, assets = self._release_assets()
        with tempfile.TemporaryDirectory() as tmp:
            notes = Path(tmp) / "NOTIZEN.md"
            notes.write_text("# Release 9.9.9\n\nText mit Umlauten: Größe, Wärme.\n", encoding="utf-8")
            release = {"tag_name": "v9.9.9", "draft": True,
                       "body": "# Release 9.9.9\r\n\r\nText mit Umlauten: Größe, Wärme.\r\n\r\n",
                       "assets": self._asset_dicts(assets)}
            downloads = self._checksum_download(assets, names)
            with patch.object(release_all, "release_notes_path", return_value=notes), \
                    patch.object(release_all, "get_release", return_value=release), \
                    patch.object(release_all, "download_asset", side_effect=downloads):
                release_all.verify_published(
                    "o/r", "v9.9.9", assets, release_all.RetryPolicy(),
                    allow_draft=True, apk_verifier=lambda _asset: None,
                    echo=lambda _line: None)

    def test_verify_published_rejects_release_text_that_differs_from_notes(self):
        names, assets = self._release_assets()
        with tempfile.TemporaryDirectory() as tmp:
            notes = Path(tmp) / "NOTIZEN.md"
            notes.write_text("# Release 9.9.9\n\nErwarteter Text.\n", encoding="utf-8")
            release = {"tag_name": "v9.9.9", "draft": True,
                       "body": "# Release 9.9.9\n\nAbweichender Text.\n",
                       "assets": self._asset_dicts(assets)}
            downloads = self._checksum_download(assets, names)
            with patch.object(release_all, "release_notes_path", return_value=notes), \
                    patch.object(release_all, "get_release", return_value=release), \
                    patch.object(release_all, "download_asset", side_effect=downloads):
                with self.assertRaisesRegex(release_all.ReleaseError,
                                            "release text does not match.*NOTIZEN\\.md"):
                    release_all.verify_published(
                        "o/r", "v9.9.9", assets, release_all.RetryPolicy(),
                        allow_draft=True, apk_verifier=lambda _asset: None,
                        echo=lambda _line: None)

                missing_body = dict(release)
                missing_body.pop("body")
                with patch.object(release_all, "get_release", return_value=missing_body), \
                        patch.object(release_all, "download_asset", side_effect=downloads):
                    with self.assertRaisesRegex(release_all.ReleaseError,
                                                "release text \\(body\\) is missing.*NOTIZEN\\.md"):
                        release_all.verify_published(
                            "o/r", "v9.9.9", assets, release_all.RetryPolicy(),
                            allow_draft=True, apk_verifier=lambda _asset: None,
                            echo=lambda _line: None)

                missing_notes = Path(tmp) / "missing" / "NOTIZEN.md"
                with patch.object(release_all, "release_notes_path", return_value=missing_notes):
                    with self.assertRaisesRegex(release_all.ReleaseError,
                                                "local release notes are missing.*NOTIZEN\\.md"):
                        release_all.verify_published(
                            "o/r", "v9.9.9", assets, release_all.RetryPolicy(),
                            allow_draft=True, apk_verifier=lambda _asset: None,
                            echo=lambda _line: None)

                stderr = io.StringIO()
                published = dict(release, draft=False, prerelease=False)
                with patch.object(release_all, "verify_only_assets", return_value=assets), \
                        patch.object(release_all, "get_release", return_value=published), \
                        patch.object(release_all, "verify_apk_signature",
                                     lambda *_args, **_kwargs: None), \
                        patch.object(release_all, "verify_latest_release",
                                     lambda *_args, **_kwargs: None), \
                        contextlib.redirect_stdout(io.StringIO()), \
                        contextlib.redirect_stderr(stderr):
                    rc = release_all.main(["--version", "9.9.9", "--repo", "o/r",
                                           "--verify-only"])
        self.assertEqual(rc, 1)
        self.assertIn("RELEASE_ALL_FAILED", stderr.getvalue())
        self.assertIn("release text does not match", stderr.getvalue())

    def test_draft_verification_downloads_and_checks_all_checksum_files(self):
        names, assets = self._release_assets()
        release = {"tag_name": "v9.9.9", "draft": True,
                   "assets": self._asset_dicts(assets)}
        downloads = self._checksum_download(assets, names)
        verified = []
        with patch.object(release_all, "get_release", return_value=release), \
                patch.object(release_all, "download_asset", side_effect=downloads):
            release_all.verify_published("o/r", "v9.9.9", assets, release_all.RetryPolicy(),
                                         allow_draft=True,
                                         apk_verifier=lambda asset: verified.append(asset.name),
                                         echo=lambda _line: None)
        self.assertEqual(verified, [names["android_apk"]])

        def corrupt_download(repo, tag, name, directory, policy, *, asset=None, echo=print):
            target = downloads(repo, tag, name, directory, policy, asset=asset, echo=echo)
            if name == names["sums"]:
                target.write_text("%s  %s\n%s  %s\n"
                                  % ("0" * 64, names["windows_zip"],
                                     "0" * 64, names["android_apk"]),
                                  encoding="ascii")
            return target

        with patch.object(release_all, "get_release", return_value=release), \
                patch.object(release_all, "download_asset", side_effect=corrupt_download):
            with self.assertRaisesRegex(release_all.ReleaseError, "SHA256SUMS\\.txt|failed verification"):
                release_all.verify_published("o/r", "v9.9.9", assets, release_all.RetryPolicy(),
                                             allow_draft=True,
                                             apk_verifier=lambda _asset: None,
                                             echo=lambda _line: None)

        def bad_sidecar(repo, tag, name, directory, policy, *, asset=None, echo=print):
            target = downloads(repo, tag, name, directory, policy, asset=asset, echo=echo)
            if name == names["android_sha"]:
                target.write_text("%s *wrong.apk\n" % ("0" * 64), encoding="ascii")
            return target

        with patch.object(release_all, "get_release", return_value=release), \
                patch.object(release_all, "download_asset", side_effect=bad_sidecar):
            with self.assertRaisesRegex(release_all.ReleaseError, "does not match"):
                release_all.verify_published("o/r", "v9.9.9", assets, release_all.RetryPolicy(),
                                             allow_draft=True,
                                             apk_verifier=lambda _asset: None,
                                             echo=lambda _line: None)

    def test_verify_published_rejects_an_unsigned_or_invalid_apk(self):
        names, assets = self._release_assets()
        release = {"tag_name": "v9.9.9", "draft": True,
                   "assets": self._asset_dicts(assets)}
        downloads = self._checksum_download(assets, names)

        def fail_signature(asset):
            raise release_all.ReleaseError("APK is not signed with APK Signature Scheme v2")

        with patch.object(release_all, "get_release", return_value=release), \
                patch.object(release_all, "download_asset", side_effect=downloads):
            with self.assertRaisesRegex(release_all.ReleaseError, "signature"):
                release_all.verify_published("o/r", "v9.9.9", assets, release_all.RetryPolicy(),
                                             allow_draft=True, apk_verifier=fail_signature,
                                             echo=lambda _line: None)

    def test_download_asset_uses_authenticated_asset_endpoint(self):
        self.assertEqual(release_all.asset_download_endpoint("o/r", {"id": 42}),
                         "repos/o/r/releases/assets/42")
        self.assertEqual(
            release_all.asset_download_endpoint(
                "o/r", {"url": "https://api.github.com/repos/o/r/releases/assets/43"}),
            "repos/o/r/releases/assets/43")
        self.assertIsNone(release_all.asset_download_endpoint("o/r", {}))
        captured = {}

        def fake_subprocess(command, **kwargs):
            kwargs["stdout"].write(b"checksum bytes")
            return subprocess.CompletedProcess(command, 0, b"", b"")

        with tempfile.TemporaryDirectory() as tmp:
            def fake_retry(command, **kwargs):
                captured["command"] = list(command)
                return kwargs["runner"](command)

            with patch.object(release_all.subprocess, "run", side_effect=fake_subprocess), \
                    patch.object(release_all, "run_with_retry", side_effect=fake_retry):
                path = release_all.download_asset(
                    "o/r", "v9.9.9", "SHA256SUMS.txt", Path(tmp),
                    release_all.RetryPolicy(), asset={"id": 42}, echo=lambda _line: None)
            self.assertEqual(path.read_bytes(), b"checksum bytes")
        self.assertEqual(captured["command"][:6],
                         ["gh", "api", "--method", "GET", "-H",
                          "Accept: application/octet-stream"])
        self.assertEqual(captured["command"][-1], "repos/o/r/releases/assets/42")

    def _latest_with_alias(self, tag="v9.9.9", *, alias_size=323181171, include_alias=True):
        names = release_all.network_asset_names(tag[1:] if tag.startswith("v") else tag)
        assets = []
        if include_alias:
            assets.append({"id": 99, "name": names["android_alias"], "size": alias_size,
                           "state": "uploaded", "digest": "sha256:" + "ab" * 32})
        return {"tag_name": tag, "draft": False, "prerelease": False, "assets": assets}

    def _latest_sums(self, tag="v9.9.9", digest="ab" * 32):
        names = release_all.network_asset_names(tag[1:] if tag.startswith("v") else tag)
        return "%s  %s\n" % (digest, names["android_apk"])

    def test_verify_latest_release_requires_exact_public_tag(self):
        probed = []
        checksum_probed = []
        with patch.object(release_all, "gh", return_value=json.dumps(self._latest_with_alias())):
            latest = release_all.verify_latest_release(
                "o/r", "v9.9.9", release_all.RetryPolicy(),
                public_probe=lambda url: (probed.append(url) or 323181171),
                public_checksum_probe=lambda url: (checksum_probed.append(url) or self._latest_sums()),
                echo=lambda _line: None)
        self.assertEqual(latest["tag_name"], "v9.9.9")
        self.assertEqual(probed, [
            "https://github.com/o/r/releases/latest/download/WiesbadenSurvivors2-Android-arm64.apk"])
        self.assertEqual(checksum_probed, [
            "https://github.com/o/r/releases/latest/download/SHA256SUMS.txt"])

        with patch.object(release_all, "gh", return_value=json.dumps(self._latest_with_alias("v9.9.9"))):
            with self.assertRaisesRegex(release_all.ReleaseError, "releases/latest"):
                release_all.verify_latest_release(
                    "o/r", "v9.9.8", release_all.RetryPolicy(attempts=1),
                    public_probe=lambda _url: 323181171,
                    public_checksum_probe=lambda _url: self._latest_sums(), echo=lambda _line: None)
            older = release_all.verify_latest_release(
                "o/r", "v9.9.8", release_all.RetryPolicy(), allow_older=True,
                public_probe=lambda _url: self.fail("older release must not probe the latest alias"),
                public_checksum_probe=lambda _url: self.fail("older release must not probe the checksum"),
                echo=lambda _line: None)
            self.assertEqual(older["tag_name"], "v9.9.9")

        with patch.object(release_all, "gh", side_effect=[
                    json.dumps(self._latest_with_alias("v9.9.8")),
                    json.dumps(self._latest_with_alias("v9.9.9"))]) as gh, \
                patch.object(release_all.time, "sleep") as sleep:
            latest = release_all.verify_latest_release(
                "o/r", "v9.9.9", release_all.RetryPolicy(attempts=2, first_delay=1, max_delay=2),
                public_probe=lambda _url: 323181171,
                public_checksum_probe=lambda _url: self._latest_sums(), echo=lambda _line: None)
        self.assertEqual(latest["tag_name"], "v9.9.9")
        self.assertEqual(gh.call_count, 2)
        sleep.assert_called_once_with(1.0)

    def test_verify_latest_release_rejects_unreachable_or_wrong_public_alias(self):
        def missing(_url):
            raise release_all.ReleaseError("curl exit 22: HTTP 404")

        retry = release_all.RetryPolicy(attempts=3, first_delay=1, max_delay=2)
        with patch.object(release_all, "gh", return_value=json.dumps(self._latest_with_alias())):
            with patch.object(release_all.time, "sleep") as sleep:
                with self.assertRaisesRegex(release_all.ReleaseError,
                                            r"public QR download.*reports 123455 bytes, expected 323181171"):
                    release_all.verify_latest_release(
                        "o/r", "v9.9.9", retry,
                        public_probe=lambda _url: 123455,
                        public_checksum_probe=lambda _url: self._latest_sums(),
                        echo=lambda _line: None)
            self.assertEqual([call.args[0] for call in sleep.call_args_list], [1.0, 2.0])
            sizes = iter([123455, 323181171])
            with patch.object(release_all.time, "sleep") as sleep:
                latest = release_all.verify_latest_release(
                    "o/r", "v9.9.9", release_all.RetryPolicy(attempts=2, first_delay=1, max_delay=2),
                    public_probe=lambda _url: next(sizes),
                    public_checksum_probe=lambda _url: self._latest_sums(), echo=lambda _line: None)
            self.assertEqual(latest["tag_name"], "v9.9.9")
            sleep.assert_called_once_with(1.0)
            with patch.object(release_all.time, "sleep") as sleep:
                with self.assertRaisesRegex(release_all.ReleaseError,
                                            r"public QR download.*not reachable"):
                    release_all.verify_latest_release(
                        "o/r", "v9.9.9", retry,
                        public_probe=missing,
                        public_checksum_probe=lambda _url: self._latest_sums(),
                        echo=lambda _line: None)
            self.assertEqual(sleep.call_count, 2)
        with patch.object(release_all, "gh",
                          return_value=json.dumps(self._latest_with_alias(include_alias=False))):
            with self.assertRaisesRegex(release_all.ReleaseError, "no uploaded.*Android-arm64\\.apk"):
                release_all.verify_latest_release(
                    "o/r", "v9.9.9", release_all.RetryPolicy(attempts=1),
                    public_probe=lambda _url: 323181171,
                    public_checksum_probe=lambda _url: self._latest_sums(), echo=lambda _line: None)

    def test_verify_latest_release_rejects_missing_or_wrong_public_checksum(self):
        retry = release_all.RetryPolicy(attempts=3, first_delay=1, max_delay=2)
        with patch.object(release_all, "gh", return_value=json.dumps(self._latest_with_alias())):
            with patch.object(release_all.time, "sleep") as sleep:
                with self.assertRaisesRegex(release_all.ReleaseError,
                                            "public checksum .*SHA256SUMS\\.txt.*digest " + "cd" * 32):
                    release_all.verify_latest_release(
                        "o/r", "v9.9.9", retry,
                        public_probe=lambda _url: 323181171,
                        public_checksum_probe=lambda _url: self._latest_sums(digest="cd" * 32),
                        echo=lambda _line: None)
            self.assertEqual([call.args[0] for call in sleep.call_args_list], [1.0, 2.0])
            texts = iter([self._latest_sums(digest="cd" * 32), self._latest_sums()])
            with patch.object(release_all.time, "sleep") as sleep:
                latest = release_all.verify_latest_release(
                    "o/r", "v9.9.9", release_all.RetryPolicy(attempts=2, first_delay=1, max_delay=2),
                    public_probe=lambda _url: 323181171,
                    public_checksum_probe=lambda _url: next(texts), echo=lambda _line: None)
            self.assertEqual(latest["tag_name"], "v9.9.9")
            sleep.assert_called_once_with(1.0)

            def missing(_url):
                raise release_all.ReleaseError("curl exit 22: HTTP 404")

            with patch.object(release_all.time, "sleep") as sleep:
                with self.assertRaisesRegex(release_all.ReleaseError, "public checksum.*not readable"):
                    release_all.verify_latest_release(
                        "o/r", "v9.9.9", retry,
                        public_probe=lambda _url: 323181171,
                        public_checksum_probe=missing, echo=lambda _line: None)
            self.assertEqual(sleep.call_count, 2)

    def test_public_head_parser_and_anonymous_probe(self):
        transcript = (
            "HTTP/1.1 302 Found\r\nLocation: https://example.invalid/a\r\nContent-Length: 0\r\n\r\n"
            "HTTP/2 200\r\ncontent-length: 323181171\r\n"
            "content-type: application/vnd.android.package-archive\r\n\r\n"
        )
        self.assertEqual(release_all.parse_public_head_size(transcript), 323181171)
        with self.assertRaisesRegex(release_all.ReleaseError, "HTTP 200"):
            release_all.parse_public_head_size("HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\n\r\n")
        with self.assertRaisesRegex(release_all.ReleaseError, "Content-Length"):
            release_all.parse_public_head_size("HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n")

        captured = {}
        completed = subprocess.CompletedProcess(
            ["curl"], 0,
            "HTTP/1.1 302 Found\r\nLocation: https://example.invalid/b\r\n\r\n"
            "HTTP/1.1 200 OK\r\nContent-Length: 77\r\n\r\n", "")

        def fake_run(command, **kwargs):
            captured["command"] = list(command)
            return completed

        url = release_all.public_latest_download_url("o/r/", "app.apk")
        self.assertEqual(url, "https://github.com/o/r/releases/latest/download/app.apk")
        with patch.dict(os.environ, {"WS2_CURL": ""}), \
                patch.object(release_all.shutil, "which", return_value="curl"), \
                patch.object(release_all.subprocess, "run", side_effect=fake_run):
            self.assertEqual(release_all.probe_public_download(url, timeout=5), 77)
        self.assertEqual(captured["command"][0], "curl")
        self.assertIn("-fsSIL", captured["command"])
        self.assertEqual(captured["command"][-1], url)
        self.assertFalse(any("token" in str(part).lower() or "authorization" in str(part).lower()
                             for part in captured["command"]))

        sums_url = release_all.public_latest_download_url("o/r/", "SHA256SUMS.txt")
        captured.clear()
        text_completed = subprocess.CompletedProcess(["curl"], 0, "ab" * 32 + "  app.apk\n", "")

        def fake_text_run(command, **kwargs):
            captured["command"] = list(command)
            return text_completed

        with patch.dict(os.environ, {"WS2_CURL": ""}), \
                patch.object(release_all.shutil, "which", return_value="curl"), \
                patch.object(release_all.subprocess, "run", side_effect=fake_text_run):
            self.assertEqual(release_all.probe_public_text(sums_url, timeout=5), "ab" * 32 + "  app.apk\n")
        self.assertEqual(captured["command"][0], "curl")
        self.assertIn("-fsSL", captured["command"])
        self.assertIn("--max-filesize", captured["command"])
        self.assertEqual(captured["command"][-1], sums_url)
        self.assertFalse(any("token" in str(part).lower() or "authorization" in str(part).lower()
                             for part in captured["command"]))

    def test_verify_apk_signature_checks_v2_and_release_identity(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            apk = root / "app.apk"
            apk.write_bytes(b"signed apk bytes")
            engine = root / "UE"
            (engine / "Engine" / "Config" / "Android").mkdir(parents=True)
            (engine / "Engine" / "Config" / "Android" / "Android_SDK.json").write_text(
                json.dumps({"build-tools": "36.0.0"}), encoding="utf-8")
            sdk = root / "sdk"
            tools = sdk / "build-tools" / "36.0.0"
            (tools / "lib").mkdir(parents=True)
            (tools / "aapt2.exe").write_bytes(b"aapt2")
            (tools / "lib" / "apksigner.jar").write_bytes(b"apksigner")
            java = root / "jdk"
            (java / "bin").mkdir(parents=True)
            (java / "bin" / "java.exe").write_bytes(b"java")
            captured = {}

            def fake_verify(*args, **kwargs):
                captured["args"] = args
                captured["kwargs"] = kwargs
                return {"sha256": release_all.sha256_file(apk)}

            asset = release_all.Asset("app.apk", apk, release_all.sha256_file(apk),
                                      apk.stat().st_size)
            env = {key: value for key, value in os.environ.items()
                   if key not in ("ANDROID_HOME", "ANDROID_SDK_ROOT")}
            env["ANDROID_HOME"] = str(sdk)
            with patch.dict(os.environ, env, clear=True), \
                    patch.object(package_android, "find_ue_root", return_value=engine), \
                    patch.object(package_android, "find_java_home", return_value=java), \
                    patch.object(package_android, "android_version_contract",
                                 return_value=("1.1.47", "64")), \
                    patch.object(package_android, "android_sdk_contract",
                                 return_value=("26", "36")), \
                    patch.object(package_android, "verify_apk", side_effect=fake_verify):
                verified = release_all.verify_apk_signature(
                    apk, "9.9.9", ue_root=engine, expected_asset=asset,
                    echo=lambda _line: None)
            self.assertEqual(verified["sha256"], asset.sha256)
            self.assertTrue(captured["kwargs"]["require_v2"])
            self.assertEqual(captured["kwargs"]["expected_version"], "9.9.9")
            self.assertIsNone(captured["kwargs"]["expected_version_code"])
            self.assertEqual(captured["kwargs"]["expected_package"],
                             package_android.RELEASE_PACKAGE)
            self.assertEqual(captured["kwargs"]["expected_min_sdk"], "26")
            self.assertEqual(captured["kwargs"]["expected_target_sdk"], "36")
            self.assertEqual(captured["kwargs"]["expected_signer_sha256"],
                             package_android.RELEASE_SIGNER_SHA256)

    def test_publish_pipeline_verifies_draft_before_public_and_keeps_failures_draft(self):
        names, assets = self._release_assets()
        downloads = self._checksum_download(assets, names)

        def run(asset_release, *, corrupt=False):
            state = {"release": dict(asset_release), "uploaded": not asset_release["draft"],
                     "uploads": [], "publishes": [], "latest": []}

            def current_assets():
                if not state["uploaded"]:
                    return []
                return self._asset_dicts(assets)

            def fake_get(repo, tag, policy):
                release = dict(state["release"])
                release["assets"] = current_assets()
                return release

            def fake_ensure(repo, tag, version, policy, **kwargs):
                return fake_get(repo, tag, policy)

            def fake_upload(repo, tag, items, policy, replace, **kwargs):
                state["uploads"].append(list(items))
                state["uploaded"] = True

            def fake_download(repo, tag, name, directory, policy, *, asset=None, echo=print):
                target = downloads(repo, tag, name, directory, policy,
                                   asset=asset, echo=echo)
                if corrupt and name == names["sums"]:
                    target.write_text("%s  %s\n%s  %s\n"
                                      % ("0" * 64, names["windows_zip"],
                                         "0" * 64, names["android_apk"]),
                                      encoding="ascii")
                return target

            def fake_gh(args, policy, timeout=180.0):
                if args[:2] != ["release", "edit"]:
                    raise AssertionError("unexpected gh call: %r" % (args,))
                state["publishes"].append(args[2])
                state["gh_edit"] = list(args)
                state["release"]["draft"] = False
                return ""

            def fake_latest(repo, tag, policy, **kwargs):
                state["latest"].append(tag)
                return {"tag_name": tag, "draft": False, "prerelease": False}

            with patch.object(release_all, "get_release", side_effect=fake_get), \
                    patch.object(release_all, "ensure_release", side_effect=fake_ensure), \
                    patch.object(release_all, "upload_assets", side_effect=fake_upload), \
                    patch.object(release_all, "download_asset", side_effect=fake_download), \
                    patch.object(release_all, "gh", side_effect=fake_gh), \
                    patch.object(release_all, "verify_latest_release", side_effect=fake_latest):
                error = None
                try:
                    release_all.publish_release_assets(
                        "o/r", "v9.9.9", "9.9.9", assets, release_all.RetryPolicy(),
                        apk_verifier=lambda _asset: None, echo=lambda _line: None)
                except release_all.ReleaseError as exc:
                    error = exc
            return error, state

        error, state = run({"tag_name": "v9.9.9", "draft": True, "prerelease": False})
        self.assertIsNone(error)
        self.assertEqual(state["publishes"], ["v9.9.9"])
        self.assertEqual(state["latest"], ["v9.9.9"])
        self.assertEqual(len(state["uploads"]), 1)
        self.assertFalse(state["release"]["draft"])

        error, state = run({"tag_name": "v9.9.9", "draft": True, "prerelease": False},
                           corrupt=True)
        self.assertIsInstance(error, release_all.ReleaseError)
        self.assertEqual(state["publishes"], [])
        self.assertTrue(state["release"]["draft"])
        self.assertEqual(state["latest"], [])

        public = {"tag_name": "v9.9.9", "draft": False, "prerelease": False}
        error, state = run(public)
        self.assertIsNone(error)
        self.assertEqual(state["uploads"], [])
        self.assertEqual(state["publishes"], [])
        self.assertEqual(state["latest"], ["v9.9.9"])

    def test_publish_pipeline_never_mutates_an_incomplete_public_release(self):
        names, assets = self._release_assets()
        downloads = self._checksum_download(assets, names)
        public_missing_alias = {
            "tag_name": "v9.9.9", "draft": False, "prerelease": False,
            "assets": self._asset_dicts(assets,
                                        include=set(names.values()) - {names["android_alias"]}),
        }
        with patch.object(release_all, "get_release", return_value=public_missing_alias), \
                patch.object(release_all, "download_asset", side_effect=downloads), \
                patch.object(release_all, "upload_assets") as upload, \
                patch.object(release_all, "publish_release") as publish:
            with self.assertRaisesRegex(release_all.ReleaseError, "QR alias|missing"):
                release_all.publish_release_assets(
                    "o/r", "v9.9.9", "9.9.9", assets, release_all.RetryPolicy(),
                    apk_verifier=lambda _asset: None, echo=lambda _line: None)
            upload.assert_not_called()
            publish.assert_not_called()

    def test_asset_problems_name_every_difference(self):
        asset = release_all.Asset("a.zip", Path("a.zip"), "ab" * 32, 10)
        good = {"a.zip": {"name": "a.zip", "size": 10, "state": "uploaded",
                          "digest": "sha256:" + "ab" * 32}}
        self.assertEqual(release_all.asset_problems([asset], good), [])
        missing = release_all.asset_problems([asset], {})
        self.assertIn("missing", missing[0])
        no_digest = release_all.asset_problems([asset], {"a.zip": {**good["a.zip"], "digest": None}})
        self.assertTrue(any("no sha256 digest" in problem for problem in no_digest))
        wrong = release_all.asset_problems([asset], {"a.zip": {**good["a.zip"], "size": 11}})
        self.assertTrue(any("size" in problem for problem in wrong))

    def test_draft_release_is_found_through_the_release_list(self):
        draft = {"tag_name": "v9.9.9", "draft": True, "assets": []}
        with patch.object(release_all, "gh", side_effect=[
                release_all.ReleaseError("gh api failed: HTTP 404"),
                json.dumps([draft])]):
            found = release_all.get_release("o/r", "v9.9.9", release_all.RetryPolicy())
        self.assertEqual(found, draft)

    def test_create_uses_a_draft_and_recovers_a_lost_response(self):
        draft = {"tag_name": "v9.9.9", "draft": True, "assets": []}
        calls = []

        def fake_gh(args, policy, timeout=180.0):
            calls.append(list(args))

        with patch.object(release_all, "get_release", side_effect=[None, draft]), \
                patch.object(release_all, "gh", side_effect=fake_gh):
            release = release_all.ensure_release("o/r", "v9.9.9", "9.9.9",
                                                 release_all.RetryPolicy(), echo=lambda _line: None)
        self.assertTrue(release["draft"])
        self.assertIn("--draft", calls[0])

        def lost_response(args, policy, timeout=180.0):
            raise release_all.ReleaseError("release create failed: HTTP 422: already exists")

        with patch.object(release_all, "get_release", side_effect=[None, draft]), \
                patch.object(release_all, "gh", side_effect=lost_response):
            release = release_all.ensure_release("o/r", "v9.9.9", "9.9.9",
                                                 release_all.RetryPolicy(), echo=lambda _line: None)
        self.assertTrue(release["draft"])

    def test_publish_makes_the_draft_public_only_after_full_verification(self):
        names, assets = self._release_assets()
        downloads = self._checksum_download(assets, names)
        calls = []
        state = {"draft": True}

        def fake_get(repo, tag, policy):
            return {"tag_name": tag, "draft": state["draft"], "prerelease": False,
                    "assets": self._asset_dicts(assets)}

        def fake_gh(args, policy, timeout=180.0):
            calls.append(list(args))
            if args[:2] == ["release", "edit"]:
                state["draft"] = False
            return ""

        with patch.object(release_all, "gh", side_effect=fake_gh), \
                patch.object(release_all, "get_release", side_effect=fake_get), \
                patch.object(release_all, "download_asset", side_effect=downloads), \
                patch.object(release_all, "verify_latest_release") as latest:
            published = release_all.publish_release(
                "o/r", "v9.9.9", release_all.RetryPolicy(), expected=assets,
                apk_verifier=lambda _asset: None, echo=lambda _line: None)
        self.assertFalse(published["draft"])
        self.assertEqual(len(calls), 1)
        self.assertIn("--draft=false", calls[0])
        self.assertIn("--latest", calls[0])
        latest.assert_called_once()

        calls.clear()
        state["draft"] = True
        with patch.object(release_all, "gh", side_effect=fake_gh) as gh:
            with self.assertRaisesRegex(release_all.ReleaseError, "without expected assets"):
                release_all.publish_release("o/r", "v9.9.9", release_all.RetryPolicy(),
                                            echo=lambda _line: None)
            gh.assert_not_called()
        for key, name in names.items():
            incomplete = [asset for asset in assets if asset.name != name]
            with patch.object(release_all, "gh") as gh:
                with self.subTest(missing=key):
                    with self.assertRaisesRegex(release_all.ReleaseError,
                                                "required assets are missing"):
                        release_all.publish_release(
                            "o/r", "v9.9.9", release_all.RetryPolicy(), expected=incomplete,
                            apk_verifier=lambda _asset: None, echo=lambda _line: None)
                    gh.assert_not_called()

        def rejection(assets_state, *, verifier=None):
            draft = {"tag_name": "v9.9.9", "draft": True, "prerelease": False,
                     "assets": assets_state}
            with patch.object(release_all, "get_release", return_value=draft), \
                    patch.object(release_all, "download_asset", side_effect=downloads), \
                    patch.object(release_all, "gh") as gh:
                with self.assertRaises(release_all.ReleaseError):
                    release_all.publish_release(
                        "o/r", "v9.9.9", release_all.RetryPolicy(), expected=assets,
                        apk_verifier=verifier or (lambda _asset: None),
                        echo=lambda _line: None)
                gh.assert_not_called()

        for key, name in names.items():
            with self.subTest(bad_api_asset=key):
                omission = [item for item in self._asset_dicts(assets)
                            if item["name"] != name]
                rejection(omission)
                for field, value in (("size", 1), ("digest", "sha256:" + "ff" * 32),
                                     ("state", "starter")):
                    mutated = self._asset_dicts(assets)
                    target = next(item for item in mutated if item["name"] == name)
                    target[field] = value
                    rejection(mutated)
        rejection(self._asset_dicts(assets), verifier=lambda _asset: (_ for _ in ()).throw(
            release_all.ReleaseError("not signed with v2")))
        public = {"tag_name": "v9.9.9", "draft": False, "prerelease": False,
                  "assets": self._asset_dicts(assets)}
        with patch.object(release_all, "get_release", return_value=public), \
                patch.object(release_all, "download_asset", side_effect=downloads), \
                patch.object(release_all, "gh") as gh:
            with self.assertRaisesRegex(release_all.ReleaseError, "not a draft"):
                release_all.publish_release(
                    "o/r", "v9.9.9", release_all.RetryPolicy(), expected=assets,
                    apk_verifier=lambda _asset: None, echo=lambda _line: None)
            gh.assert_not_called()

    def test_upload_skips_matching_assets_and_allows_partial_ones(self):
        asset = release_all.Asset("a.zip", Path("x/a.zip"), "ab" * 32, 10)
        matching = {"assets": [{"name": "a.zip", "size": 10, "state": "uploaded",
                                 "digest": "sha256:" + "ab" * 32}]}
        calls = []
        with patch.object(release_all, "get_release", return_value=matching), \
                patch.object(release_all, "gh", side_effect=lambda *a, **k: calls.append(a)):
            release_all.upload_assets("o/r", "v9.9.9", [asset], release_all.RetryPolicy(),
                                      False, echo=lambda _line: None)
        self.assertEqual(calls, [])

        partial = {"draft": True, "assets": [{"name": "a.zip", "size": 10, "state": "starter",
                                             "digest": ""}]}
        uploads = []

        def fake_upload(args, **kwargs):
            uploads.append(list(args))

        with patch.object(release_all, "get_release", return_value=partial), \
                patch.object(release_all, "run_with_retry", side_effect=fake_upload):
            release_all.upload_assets("o/r", "v9.9.9", [asset], release_all.RetryPolicy(),
                                      False, echo=lambda _line: None)
        self.assertEqual(uploads[0][0], "gh")
        self.assertIn("--clobber", uploads[0])

        complete = {"draft": False, "assets": [{"name": "a.zip", "size": 99, "state": "uploaded",
                                                   "digest": "sha256:" + "cd" * 32}]}
        with patch.object(release_all, "get_release", return_value=complete), \
                patch.object(release_all, "run_with_retry") as upload:
            with self.assertRaisesRegex(release_all.ReleaseError, "--replace"):
                release_all.upload_assets("o/r", "v9.9.9", [asset], release_all.RetryPolicy(),
                                          False, echo=lambda _line: None)
            upload.assert_not_called()
            with self.assertRaisesRegex(release_all.ReleaseError, "immutable"):
                release_all.upload_assets("o/r", "v9.9.9", [asset], release_all.RetryPolicy(),
                                          True, echo=lambda _line: None)
            upload.assert_not_called()

        draft_mismatch = {"draft": True, "assets": [{"name": "a.zip", "size": 99,
                                                       "state": "uploaded",
                                                       "digest": "sha256:" + "cd" * 32}]}
        reruns = []
        with patch.object(release_all, "get_release", return_value=draft_mismatch), \
                patch.object(release_all, "run_with_retry",
                             side_effect=lambda *a, **k: reruns.append(a)):
            release_all.upload_assets("o/r", "v9.9.9", [asset], release_all.RetryPolicy(),
                                      True, echo=lambda _line: None)
        self.assertEqual(len(reruns), 1)

    def test_fail_first_upload_uses_the_dead_proxy_only_once(self):
        assets = [release_all.Asset("a.zip", Path("x/a.zip"), "ab" * 32, 10),
                  release_all.Asset("b.zip", Path("x/b.zip"), "cd" * 32, 11)]
        envs = []

        def fake_upload(command, *, timeout, env=None, **kwargs):
            envs.append(env)
            return subprocess.CompletedProcess(command, 0, "", "")

        def fake_retry(command, **kwargs):
            kwargs["runner"](command)  # failed attempt
            kwargs["runner"](command)  # retry

        with patch.object(release_all, "get_release",
                          return_value={"draft": True, "assets": []}), \
                patch.object(release_all, "run_with_retry", side_effect=fake_retry), \
                patch.object(release_all, "run_upload", side_effect=fake_upload):
            release_all.upload_assets("o/r", "v9.9.9", assets, release_all.RetryPolicy(),
                                      False, fail_first=True, echo=lambda _line: None)
        self.assertEqual(len(envs), 4)
        self.assertEqual(sum(1 for env in envs if env), 1)
        self.assertIn("HTTPS_PROXY", envs[0])
        self.assertTrue(all(env is None for env in envs[1:]))

    def test_github_remote_parsing(self):
        self.assertEqual(release_all.parse_github_slug(
            "https://github.com/chaotiKKK/Wiesbaden-Survivors-2.git"),
            "chaotiKKK/Wiesbaden-Survivors-2")
        self.assertEqual(release_all.parse_github_slug(
            "git@github.com:owner/repo.git"), "owner/repo")
        self.assertIsNone(release_all.parse_github_slug("https://example.com/a/b"))


class DraftOnlySwitchTests(unittest.TestCase):
    """`release_all.py --draft-only`: full draft path, no publish, no GitHub writes."""

    def setUp(self):
        self.names = release_all.network_asset_names("9.9.9")
        self.assets = [release_all.Asset(name, Path(name), ("%02x" % index) * 32, 100 + index)
                       for index, name in enumerate(self.names.values())]
        by_name = {asset.name: asset for asset in self.assets}
        apk = by_name[self.names["android_apk"]]
        by_name[self.names["android_alias"]] = release_all.Asset(
            self.names["android_alias"], Path(self.names["android_alias"]),
            apk.sha256, apk.size)
        self.assets = [by_name[name] for name in self.names.values()]

    def _asset_dicts(self):
        return [{"id": index, "name": asset.name, "size": asset.size,
                 "state": "uploaded", "digest": "sha256:" + asset.sha256}
                for index, asset in enumerate(self.assets)]

    def _run_main(self, argv, *, draft, public_after=False):
        """Run main() with GitHub stubbed; return (rc, state, stderr_text, stdout_text)."""
        state = {"release": {"tag_name": "v9.9.9", "draft": draft, "prerelease": False},
                 "uploads": [], "gh": [], "latest": []}

        def fake_get(repo, tag, policy):
            release = dict(state["release"])
            release["assets"] = self._asset_dicts() if state["uploads"] or not draft else []
            return release

        def fake_ensure(repo, tag, version, policy, **kwargs):
            return fake_get(repo, tag, policy)

        def fake_upload(repo, tag, items, policy, replace, **kwargs):
            state["uploads"].append(list(items))

        def fake_gh(args, policy, timeout=180.0):
            state["gh"].append(list(args))
            if args[:2] == ["release", "edit"]:
                state["release"]["draft"] = False
            return ""

        def fake_latest(repo, tag, policy, **kwargs):
            state["latest"].append(tag)
            return {"tag_name": tag, "draft": False, "prerelease": False}

        out, err = io.StringIO(), io.StringIO()
        with patch.object(release_all, "read_project_version", return_value="9.9.9"), \
                patch.object(release_all, "check_version_contract",
                             return_value=("9.9.9", "1")), \
                patch.object(release_all, "android_versions", return_value=("9.9.9", "1")), \
                patch.object(release_all, "check_store_version", return_value=None), \
                patch.object(release_all, "check_repository_state"), \
                patch.object(release_all, "check_github_access"), \
                patch.object(release_all, "run_live"), \
                patch.object(release_all, "build_release_delta", return_value=None), \
                patch.object(release_all, "stable_tags", return_value=[]), \
                patch.object(release_all, "previous_version", return_value=None), \
                patch.object(release_all, "prepare_upload_assets", return_value=self.assets), \
                patch.object(release_all, "get_release", side_effect=fake_get), \
                patch.object(release_all, "ensure_release", side_effect=fake_ensure), \
                patch.object(release_all, "upload_assets", side_effect=fake_upload), \
                patch.object(release_all, "verify_apk_signature", lambda *a, **k: None), \
                patch.object(release_all, "verify_published",
                             side_effect=lambda *a, **k: state["release"]), \
                patch.object(release_all, "gh", side_effect=fake_gh), \
                patch.object(release_all, "verify_latest_release", side_effect=fake_latest), \
                patch.object(release_all, "ROOT", Path(tempfile.gettempdir())), \
                contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            rc = release_all.main(argv)
        return rc, state, err.getvalue(), out.getvalue()

    def test_draft_only_creates_uploads_verifies_and_skips_publish(self):
        rc, state, err, out = self._run_main(
            ["--version", "9.9.9", "--repo", "o/r", "--draft-only",
             "--skip-build", "--skip-package", "--skip-sim"], draft=True)
        self.assertEqual(rc, 0, err)
        self.assertEqual(len(state["uploads"]), 1)
        self.assertEqual(len(state["uploads"][0]), len(self.assets))
        self.assertFalse([a for a in state["gh"] if a[:2] == ["release", "edit"]],
                         "publish step must not run")
        self.assertEqual(state["latest"], [], "releases/latest must not be checked or changed")
        self.assertTrue(state["release"]["draft"])
        self.assertIn("RELEASE_ALL_DRAFT_OK", out)
        self.assertIn("not published", out)

    def test_draft_only_with_stop_after_sim_is_rejected(self):
        with patch.object(release_all, "gh") as gh, \
                patch.object(release_all, "upload_assets") as upload, \
                contextlib.redirect_stderr(io.StringIO()) as err:
            with self.assertRaises(SystemExit) as caught:
                release_all.main(["--version", "9.9.9", "--repo", "o/r",
                                  "--draft-only", "--stop-after-sim"])
        self.assertEqual(caught.exception.code, 2)
        self.assertIn("cannot be used together", err.getvalue())
        gh.assert_not_called()
        upload.assert_not_called()

    def test_stop_at_draft_never_reaches_publish_release(self):
        """The branch itself: a verified draft returns before publish_release."""
        draft = {"tag_name": "v9.9.9", "draft": True, "prerelease": False}
        with patch.object(release_all, "get_release", return_value=draft), \
                patch.object(release_all, "upload_assets") as upload, \
                patch.object(release_all, "verify_published") as verify, \
                patch.object(release_all, "publish_release",
                             side_effect=AssertionError("publish must not run")) as publish, \
                patch.object(release_all, "verify_latest_release") as latest, \
                patch.object(release_all, "gh") as gh:
            result = release_all.publish_release_assets(
                "o/r", "v9.9.9", "9.9.9", self.assets, release_all.RetryPolicy(),
                apk_verifier=lambda _asset: None, stop_at_draft=True,
                echo=lambda _line: None)
        self.assertIs(result, draft)
        upload.assert_called_once()
        self.assertEqual(verify.call_args.kwargs.get("allow_draft"), True)
        publish.assert_not_called()
        latest.assert_not_called()
        gh.assert_not_called()

    def test_draft_only_refuses_an_already_public_release(self):
        rc, state, err, out = self._run_main(
            ["--version", "9.9.9", "--repo", "o/r", "--draft-only",
             "--skip-build", "--skip-package", "--skip-sim"], draft=False)
        self.assertEqual(rc, 1)
        self.assertIn("RELEASE_ALL_FAILED", err)
        self.assertIn("already public", err)
        self.assertEqual(state["uploads"], [])
        self.assertFalse([a for a in state["gh"] if a[:2] == ["release", "edit"]])
        self.assertEqual(state["latest"], [])
        self.assertNotIn("RELEASE_ALL_DRAFT_OK", out)


class WeaponBalanceGateTests(unittest.TestCase):
    """Run the shipped-data balance caps inside the repository's Python gate.

    This lives here because the CI entry point already collects this module;
    the gate must not introduce a second test framework.
    """

    def test_weapon_balance_cli_passes(self):
        command = [sys.executable, str(TOOLS / "weapon_balance.py"), "--check"]
        result = subprocess.run(
            command, cwd=ROOT, capture_output=True, text=True, timeout=60)
        self.assertEqual(
            result.returncode, 0,
            "weapon_balance.py --check failed:\nstdout:\n%s\nstderr:\n%s"
            % (result.stdout, result.stderr),
        )
        self.assertIn("PASS 48 weapons, 240 tiers", result.stdout)

    def test_weapon_balance_rejects_empty_catalog(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "weapons.json"
            path.write_text("[]", encoding="utf-8")
            errors, rows = weapon_balance.audit(path)
        self.assertEqual(rows, [])
        self.assertTrue(
            any("expected 48 weapons" in error for error in errors), errors)

    def test_weapon_balance_rejects_reduced_catalog(self):
        data = json.loads(
            (ROOT / "Content" / "Data" / "weapons.json").read_text(encoding="utf-8"))
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "weapons.json"
            path.write_text(json.dumps(data[:1]), encoding="utf-8")
            errors, rows = weapon_balance.audit(path)
        self.assertEqual(len(rows), 1)
        self.assertTrue(
            any("expected 48 weapons" in error for error in errors), errors)

    def test_weapon_balance_rejects_tier_band_outliers(self):
        cases = ((0, 0.01, "low"), (0, 1000.0, "high"),
                 (1, 0.01, "low"), (1, 1000.0, "high"),
                 (2, 0.01, "low"), (2, 1000.0, "high"),
                 (3, 0.01, "low"),
                 (4, 0.01, "low"), (4, 1000.0, "high"))
        for index, damage, edge in cases:
            with self.subTest(tier=index, edge=edge):
                data = json.loads(
                    (ROOT / "Content" / "Data" / "weapons.json").read_text(encoding="utf-8"))
                weapon = next(item for item in data if item["id"] == "pistol")
                tier = next(item for item in weapon["tiers"] if int(item["tier"]) == index)
                tier["damage"] = damage
                with tempfile.TemporaryDirectory() as tmp:
                    path = Path(tmp) / "weapons.json"
                    path.write_text(json.dumps(data), encoding="utf-8")
                    errors, _ = weapon_balance.audit(path)
                self.assertTrue(
                    any(f"T{index}: raw DPS" in error and "outside guard" in error
                        for error in errors),
                    errors,
                )

    def test_weapon_balance_rejects_t4_outlier(self):
        data = json.loads(
            (ROOT / "Content" / "Data" / "weapons.json").read_text(encoding="utf-8"))
        weapon = next(item for item in data if item["id"] == "leg_rheingold")
        tier = next(item for item in weapon["tiers"] if int(item["tier"]) == 4)
        tier["damage"] = 400.0
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "weapons.json"
            path.write_text(json.dumps(data), encoding="utf-8")
            errors, _ = weapon_balance.audit(path)
        self.assertTrue(
            any("T4 raw DPS" in error and "cap" in error for error in errors),
            errors,
        )
        self.assertTrue(
            any("T4:" in error and "x T3" in error for error in errors),
            errors,
        )

    def test_weapon_balance_rejects_t4_price_outlier(self):
        data = json.loads(
            (ROOT / "Content" / "Data" / "weapons.json").read_text(encoding="utf-8"))
        weapon = next(item for item in data if item["id"] == "pistol")
        tier = next(item for item in weapon["tiers"] if int(item["tier"]) == 4)
        tier["price"] = 50
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "weapons.json"
            path.write_text(json.dumps(data), encoding="utf-8")
            errors, _ = weapon_balance.audit(path)
        self.assertTrue(
            any("T4: price" in error and "x T3 price" in error for error in errors),
            errors,
        )

    def test_weapon_balance_rejects_t3_outlier(self):
        data = json.loads(
            (ROOT / "Content" / "Data" / "weapons.json").read_text(encoding="utf-8"))
        weapon = next(item for item in data if item["id"] == "leg_rheingold")
        tier = next(item for item in weapon["tiers"] if int(item["tier"]) == 3)
        tier["damage"] = 300.0
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "weapons.json"
            path.write_text(json.dumps(data), encoding="utf-8")
            errors, _ = weapon_balance.audit(path)
        self.assertTrue(
            any("T3 raw DPS" in error and "cap" in error for error in errors),
            errors,
        )


if __name__ == "__main__":
    unittest.main()
