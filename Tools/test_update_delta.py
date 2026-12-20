"""Tests for the Windows delta builder and the shipped PowerShell applier."""

import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
ROOT = TOOLS.parent
sys.path.insert(0, str(TOOLS))
import package_windows_delta as delta  # noqa: E402

SCRIPT_HEADER = ROOT / "Source" / "WS2Gameplay" / "Private" / "WS2UpdateApplyScript.h"


def extract_apply_script():
    text = SCRIPT_HEADER.read_text(encoding="utf-8")
    chunks = re.findall(r'TEXT\(R"WS2APPLY\((.*?)\)WS2APPLY"\)', text, re.S)
    if not chunks:
        raise AssertionError("apply script raw string not found in header")
    return "".join(chunks)


def windows_powershell_env():
    """Start Windows PowerShell like the game's cmd launcher does.

    A parent PowerShell 7 (for example the GitHub Actions pwsh shell) exports
    its own PSModulePath; Windows PowerShell 5.1 then loads incompatible
    modules from it and cannot auto-load Get-FileHash.
    """
    env = dict(os.environ)
    for key in list(env):
        if key.lower() == "psmodulepath":
            del env[key]
    return env


def powershell_available():
    if sys.platform != "win32":
        return False
    try:
        result = subprocess.run(["powershell.exe", "-NoProfile", "-Command", "exit 0"],
                                capture_output=True, timeout=30, env=windows_powershell_env())
        return result.returncode == 0
    except (OSError, subprocess.TimeoutExpired):
        return False


def write_release(root, files):
    for name, data in files.items():
        path = Path(root) / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)


class DeltaBuilderTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        self.base = self.root / "Release-1.1.0"
        self.target = self.root / "Release-1.2.0"
        self.base_files = {
            "Windows/Game.exe": b"old-exe" * 1000,
            "Windows/unchanged.dll": b"same" * 500,
            "Windows/old.txt": b"to-be-removed",
            "LAN_Play.ps1": b"helper",
        }
        self.target_files = {
            "Windows/Game.exe": b"new-exe" * 1100,
            "Windows/unchanged.dll": b"same" * 500,
            "Windows/new.txt": b"brand-new",
            "LAN_Play.ps1": b"helper",
        }
        write_release(self.base, self.base_files)
        write_release(self.target, self.target_files)

    def tearDown(self):
        self.tmp.cleanup()

    def test_delta_contains_only_changed_new_and_removed_files(self):
        output = self.root / delta.delta_asset_name("1.1.0", "1.2.0")
        result = delta.build_delta(self.base, self.target, "1.1.0", "1.2.0", output)
        self.assertEqual(result["files"], 3)  # Game.exe, new.txt and SHA256SUMS.txt
        self.assertEqual(result["removed"], 1)  # old.txt
        with zipfile.ZipFile(output) as archive:
            names = archive.namelist()
            manifest = json.loads(archive.read("WS2_DELTA.json"))
        self.assertEqual(names, ["SHA256SUMS.txt", "WS2_DELTA.json", "Windows/Game.exe", "Windows/new.txt"])
        self.assertNotIn("Windows/unchanged.dll", names)
        self.assertNotIn("Windows/old.txt", names)
        self.assertEqual(manifest["format"], "ws2-delta-1")
        self.assertEqual(manifest["base_version"], "1.1.0")
        self.assertEqual(manifest["target_version"], "1.2.0")
        self.assertEqual(manifest["asset_name"], "WiesbadenSurvivors2-1.1.0-to-1.2.0-Windows-x64-delta.zip")
        changed = {entry["path"]: entry for entry in manifest["files"]}
        self.assertEqual(changed["Windows/Game.exe"]["base_sha256"], delta.sha256_bytes(self.base_files["Windows/Game.exe"]))
        self.assertEqual(changed["Windows/Game.exe"]["sha256"], delta.sha256_bytes(self.target_files["Windows/Game.exe"]))
        self.assertIsNone(changed["Windows/new.txt"]["base_sha256"])
        self.assertEqual(manifest["removed"], [{
            "path": "Windows/old.txt",
            "sha256": delta.sha256_bytes(self.base_files["Windows/old.txt"]),
            "size": len(self.base_files["Windows/old.txt"]),
        }])

    def test_delta_is_reproducible(self):
        first = self.root / "one.zip"
        second = self.root / "two.zip"
        delta.build_delta(self.base, self.target, "1.1.0", "1.2.0", first)
        delta.build_delta(self.base, self.target, "1.1.0", "1.2.0", second)
        self.assertEqual(first.read_bytes(), second.read_bytes())
        self.assertTrue(first.stat().st_size < sum(len(data) for data in self.target_files.values()))

    def test_identical_payloads_and_bad_versions_are_rejected(self):
        with self.assertRaises(SystemExit):
            delta.build_delta(self.base, self.base, "1.1.0", "1.2.0", self.root / "empty.zip")
        with self.assertRaises(SystemExit):
            delta.build_delta(self.base, self.target, "1.1.0", "1.1.0", self.root / "same.zip")
        with self.assertRaises(SystemExit):
            delta.build_delta(self.base, self.target, "../1.1.0", "1.2.0", self.root / "bad.zip")

    def test_release_flow_builds_delta_from_previous_release_folder(self):
        import release_all
        result = release_all.build_release_delta("1.2.0", "1.1.0", self.root, echo=lambda line: None)
        self.assertIsNotNone(result)
        self.assertEqual(result["path"].name, "WiesbadenSurvivors2-1.1.0-to-1.2.0-Windows-x64-delta.zip")
        self.assertTrue(result["path"].is_file())
        self.assertEqual(result["files"], 3)

    def test_runtime_only_base_with_debug_manifest_is_supported(self):
        manifest = self.base / "Windows" / "Manifest_DebugFiles_Win64.txt"
        manifest.write_text(
            "WiesbadenSurvivors2/Binaries/Win64/Game.pdb\tdebug\n", encoding="utf-8")
        files = delta.runtime_files(self.base)
        self.assertIn("Windows/Manifest_DebugFiles_Win64.txt", files)
        self.assertIn("Windows/Game.exe", files)
        self.assertNotIn("Windows/WiesbadenSurvivors2/Binaries/Win64/Game.pdb", files)
        output = self.root / "runtime-base-delta.zip"
        result = delta.build_delta(self.base, self.target, "1.1.0", "1.2.0", output)
        self.assertTrue(output.is_file())
        self.assertGreater(result["files"], 0)

    def test_cli_reports_asset_name_and_writes_archive(self):
        output = self.root / "out.zip"
        result = subprocess.run(
            [sys.executable, str(TOOLS / "package_windows_delta.py"),
             "--base", str(self.base), "--target", str(self.target),
             "--from", "1.1.0", "--to", "1.2.0", "--output", str(output)],
            capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("DELTA_WRITTEN", result.stdout)
        self.assertIn("WiesbadenSurvivors2-1.1.0-to-1.2.0-Windows-x64-delta.zip", result.stdout)
        self.assertTrue(output.is_file())


@unittest.skipUnless(powershell_available(), "Windows PowerShell is required for the applier test")
class ApplyScriptTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        self.base = self.root / "base"
        self.target = self.root / "target"
        write_release(self.base, {
            "Windows/Game.exe": b"old-exe",
            "Windows/unchanged.dll": b"same",
            "Windows/old.txt": b"remove-me",
        })
        write_release(self.target, {
            "Windows/Game.exe": b"new-exe",
            "Windows/unchanged.dll": b"same",
            "Windows/new.txt": b"new-file",
        })
        self.delta_zip = self.root / delta.delta_asset_name("1.1.0", "1.2.0")
        delta.build_delta(self.base, self.target, "1.1.0", "1.2.0", self.delta_zip)
        self.script = self.root / "Apply-WS2Update.ps1"
        self.script.write_text(extract_apply_script(), encoding="utf-8")
        self.install = self.root / "install"
        shutil.copytree(self.base, self.install)
        (self.install / "SHA256SUMS.txt").write_bytes(delta.manifest_bytes(self.base, delta.runtime_files(self.base)))

    def tearDown(self):
        self.tmp.cleanup()

    def run_script(self, install=None):
        return subprocess.run(
            ["powershell.exe", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", str(self.script),
             "-DeltaZip", str(self.delta_zip), "-InstallDir", str(install or self.install)],
            capture_output=True, text=True, timeout=120, env=windows_powershell_env())

    def test_applies_delta_and_is_idempotent(self):
        result = self.run_script()
        self.assertEqual(result.returncode, 0, result.stdout + "\n" + result.stderr)
        self.assertIn("WS2_DELTA_APPLIED target=1.2.0 files=3 removed=1", result.stdout)
        self.assertEqual((self.install / "Windows/Game.exe").read_bytes(), b"new-exe")
        self.assertEqual((self.install / "Windows/unchanged.dll").read_bytes(), b"same")
        self.assertEqual((self.install / "Windows/new.txt").read_bytes(), b"new-file")
        self.assertFalse((self.install / "Windows/old.txt").exists())
        expected_manifest = delta.manifest_bytes(self.target, delta.runtime_files(self.target))
        self.assertEqual((self.install / "SHA256SUMS.txt").read_bytes(), expected_manifest)
        again = self.run_script()
        self.assertEqual(again.returncode, 0, again.stdout)
        self.assertIn("WS2_DELTA_ALREADY_APPLIED target=1.2.0", again.stdout)

    def test_changed_base_file_aborts_without_touching_install(self):
        (self.install / "Windows/Game.exe").write_bytes(b"tampered")
        result = self.run_script()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("WS2_DELTA_FAILED", result.stdout)
        self.assertIn("base_changed:Windows/Game.exe", result.stdout)
        self.assertEqual((self.install / "Windows/Game.exe").read_bytes(), b"tampered")
        self.assertFalse((self.install / "Windows/new.txt").exists())
        self.assertTrue((self.install / "Windows/old.txt").exists())

    def test_existing_unknown_target_file_is_not_overwritten(self):
        (self.install / "Windows/Game.exe").write_bytes(b"new-exe"[:0] + b"old-exe")
        # Remove the new file from base install so the base hash matches, but
        # pre-create the new target path with unknown content.
        (self.install / "Windows/new.txt").write_bytes(b"user-file")
        result = self.run_script()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("target_exists:Windows/new.txt", result.stdout)
        self.assertEqual((self.install / "Windows/new.txt").read_bytes(), b"user-file")
        self.assertEqual((self.install / "Windows/Game.exe").read_bytes(), b"old-exe")
        self.assertTrue((self.install / "Windows/old.txt").exists())

    def test_unsafe_manifest_path_is_rejected(self):
        bad_zip = self.root / "bad.zip"
        with zipfile.ZipFile(bad_zip, "w") as archive:
            archive.writestr("WS2_DELTA.json", json.dumps({
                "format": "ws2-delta-1", "base_version": "1.1.0", "target_version": "1.2.0",
                "files": [{"path": "../escape.txt", "base_sha256": None,
                           "sha256": delta.sha256_bytes(b"x"), "size": 1}],
                "removed": [],
            }))
        self.delta_zip = bad_zip
        result = self.run_script()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("WS2_DELTA_FAILED", result.stdout)
        self.assertFalse((self.root / "escape.txt").exists())


if __name__ == "__main__":
    unittest.main(verbosity=2)
