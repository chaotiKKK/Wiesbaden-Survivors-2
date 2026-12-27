"""Tests for the split Android package/tooling fingerprint.

Schema 2 of ``android-build-fingerprint.json`` keeps two checksums:

* ``code_sha256`` hashes only runtime/package inputs (Config except
  tooling-only files, Source, Plugins, the .uproject).
* ``support_sha256`` hashes tools, tests, docs, CI workflows and tooling-only
  Config files such as ``Config/WS2MarkerPalettePolicy.json``.

A change to the palette policy (or tools/docs) must therefore never require a
new APK/ZIP build; a runtime change must still block ``--skip-build``.
"""
from __future__ import annotations

import json
import sys
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
if str(TOOLS) not in sys.path:
    sys.path.insert(0, str(TOOLS))

import package_android  # noqa: E402

POLICY = "Config/WS2MarkerPalettePolicy.json"


def make_project(root: Path) -> Path:
    files = {
        "Config/DefaultGame.ini": "[/Script/EngineSettings.GeneralProjectSettings]\nProjectVersion=1.2.3\n",
        "Config/Android/AndroidEngine.ini": (
            "[/Script/AndroidRuntimeSettings.AndroidRuntimeSettings]\n"
            "PackageName=de.wiesbadensurvivors.ws2\nVersionDisplayName=1.2.3\nStoreVersion=10\n"
        ),
        POLICY: '{"schema": 1, "palette": {"entry_count": 74}}\n',
        "Source/WS2Core/Private/Runtime.cpp": "int RuntimeValue() { return 1; }\n",
        "Tools/test_runtime.py": "import unittest\n",
        "Tools/release_all.py": "print('tool')\n",
        "Docs/Design.md": "# Design\n\n48 Waffen/240 Tiers.\n",
        "README.md": "# Game\n",
        "AGENTS.md": "# Agents\n",
        "HANDOFF.md": "# Handoff\n",
        ".github/workflows/windows-release.yml": "name: Release\n",
        "Content/Data/weapons.json": "[]\n",
    }
    for relative, text in files.items():
        path = root / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")
    project = root / "WiesbadenSurvivors2.uproject"
    project.write_text('{"FileVersion": 3}\n', encoding="utf-8")
    return project


def fingerprint(project: Path):
    root = project.parent
    return package_android.android_input_fingerprint(
        project, "arm64", "1.2.3", "10", "de.wiesbadensurvivors.ws2", "ETC2",
        "Shipping", root / "Engine", root / "Sdk", root / "Ndk", root / "Jdk",
    )


class PackageFingerprintTests(unittest.TestCase):
    def setUp(self):
        self._temp = tempfile.TemporaryDirectory()
        self.root = Path(self._temp.name)
        self.project = make_project(self.root)
        self.output = self.root / "out"
        self.output.mkdir()

    def tearDown(self):
        self._temp.cleanup()

    def test_schema_two_records_runtime_and_support_checksums(self):
        data = fingerprint(self.project)
        self.assertEqual(data["fingerprint_schema"], 2)
        self.assertRegex(data["code_sha256"], r"^[0-9a-f]{64}$")
        self.assertRegex(data["support_sha256"], r"^[0-9a-f]{64}$")
        self.assertNotEqual(data["code_sha256"], data["support_sha256"])
        self.assertNotIn(POLICY, [path.relative_to(self.root).as_posix()
                                  for path in package_android.runtime_code_files(self.root)])
        self.assertIn(POLICY, [path.relative_to(self.root).as_posix()
                               for path in package_android.support_source_files(self.root)])

    def test_policy_change_is_tooling_only_and_requires_no_rebuild(self):
        first = fingerprint(self.project)
        package_android.write_fingerprint(self.output, first)
        policy = self.root / POLICY
        policy.write_text(policy.read_text(encoding="utf-8") + "\n", encoding="utf-8")
        second = fingerprint(self.project)

        self.assertEqual(first["code_sha256"], second["code_sha256"],
                         "policy edit must not change the runtime/package hash")
        self.assertNotEqual(first["support_sha256"], second["support_sha256"],
                            "policy edit must change the support hash")
        drift = package_android.compare_fingerprints(first, second, project=self.project)
        self.assertEqual(drift["runtime"], [])
        self.assertEqual([key for key, _, _ in drift["support"]], ["support_sha256"])
        self.assertFalse(drift["legacy"])
        self.assertEqual(package_android.fingerprint_problems(self.output, second,
                                                              project=self.project), [],
                         "a tooling-only drift must not block --skip-build")
        recorded_drift = package_android.fingerprint_drift(self.output, second,
                                                           project=self.project)
        self.assertEqual(recorded_drift["runtime"], [])
        self.assertEqual([key for key, _, _ in recorded_drift["support"]], ["support_sha256"])

    def test_tool_doc_and_workflow_changes_are_tooling_only(self):
        first = fingerprint(self.project)
        for relative in ("Tools/test_runtime.py", "Docs/Design.md", "README.md",
                         ".github/workflows/windows-release.yml"):
            path = self.root / relative
            path.write_text(path.read_text(encoding="utf-8") + "\n", encoding="utf-8")
        second = fingerprint(self.project)
        self.assertEqual(first["code_sha256"], second["code_sha256"])
        self.assertNotEqual(first["support_sha256"], second["support_sha256"])
        drift = package_android.compare_fingerprints(first, second, project=self.project)
        self.assertEqual(drift["runtime"], [])

    def test_source_change_still_requires_a_rebuild(self):
        first = fingerprint(self.project)
        package_android.write_fingerprint(self.output, first)
        source = self.root / "Source/WS2Core/Private/Runtime.cpp"
        source.write_text("int RuntimeValue() { return 2; }\n", encoding="utf-8")
        second = fingerprint(self.project)
        self.assertNotEqual(first["code_sha256"], second["code_sha256"])
        drift = package_android.compare_fingerprints(first, second, project=self.project)
        self.assertEqual([key for key, _, _ in drift["runtime"]], ["code_sha256"])
        problems = package_android.fingerprint_problems(self.output, second,
                                                        project=self.project)
        self.assertTrue(any("code_sha256" in problem for problem in problems))

    def test_runtime_config_change_requires_a_rebuild(self):
        first = fingerprint(self.project)
        game = self.root / "Config/DefaultGame.ini"
        game.write_text(game.read_text(encoding="utf-8") + "\n", encoding="utf-8")
        second = fingerprint(self.project)
        self.assertNotEqual(first["code_sha256"], second["code_sha256"])
        drift = package_android.compare_fingerprints(first, second, project=self.project)
        self.assertEqual([key for key, _, _ in drift["runtime"]], ["code_sha256"])

    def test_legacy_schema_one_fingerprint_still_verifies(self):
        first = fingerprint(self.project)
        legacy = {key: value for key, value in first.items()
                  if key not in ("fingerprint_schema", "support_sha256")}
        legacy["code_sha256"] = package_android.legacy_code_sha256(self.project)
        package_android.write_fingerprint(self.output, legacy)
        self.assertEqual(package_android.fingerprint_problems(self.output, first,
                                                              project=self.project), [])
        drift = package_android.compare_fingerprints(legacy, first, project=self.project)
        self.assertTrue(drift["legacy"])
        self.assertEqual(drift["runtime"], [])
        self.assertEqual(drift["support"], [])

        # A legacy fingerprint still detects runtime changes and policy edits
        # that change the old full hash (the old behaviour stays exact).
        policy = self.root / POLICY
        policy.write_text(policy.read_text(encoding="utf-8") + "\n", encoding="utf-8")
        edited = fingerprint(self.project)
        legacy_drift = package_android.compare_fingerprints(legacy, edited, project=self.project)
        self.assertEqual([key for key, _, _ in legacy_drift["runtime"]], ["code_sha256"])

    def test_missing_and_invalid_fingerprints_report_problems(self):
        data = fingerprint(self.project)
        self.assertTrue(any("missing" in problem
                            for problem in package_android.fingerprint_problems(
                                self.output, data, project=self.project)))
        (self.output / package_android.FINGERPRINT).write_text("{broken", encoding="utf-8")
        self.assertTrue(any("invalid" in problem
                            for problem in package_android.fingerprint_problems(
                                self.output, data, project=self.project)))
        self.assertIsNone(package_android.fingerprint_drift(self.output, data,
                                                            project=self.project))

    def test_written_fingerprint_is_valid_json_with_new_schema(self):
        data = fingerprint(self.project)
        path = package_android.write_fingerprint(self.output, data)
        loaded = json.loads(path.read_text(encoding="utf-8"))
        self.assertEqual(loaded["fingerprint_schema"], 2)
        self.assertEqual(loaded["support_sha256"], data["support_sha256"])


if __name__ == "__main__":
    unittest.main()
