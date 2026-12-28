#!/usr/bin/env python3
"""Tests for the release runner fallback (RELEASE_RUNNER_LABELS).

The tag workflow runs on the self-hosted UE 5.9 runner. If that runner is
offline, a second runner with the same labels can take the job by setting the
repository variable RELEASE_RUNNER_LABELS. These tests check the parser that
the preflight uses, and that the real workflow file keeps the fallback valid.
"""
from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "Tools"))

import check_release_workflow as preflight  # noqa: E402

DEFAULT = '${{ fromJSON(vars.RELEASE_RUNNER_LABELS || \'["self-hosted","windows","x64","unreal-5.9"]\') }}'


class RunnerLabelTests(unittest.TestCase):
    def test_literal_list_is_returned_as_is(self):
        self.assertEqual(preflight.runs_on_default_labels(["self-hosted", "unreal-5.9"]),
                         ["self-hosted", "unreal-5.9"])

    def test_fallback_expression_default_is_parsed(self):
        self.assertEqual(preflight.runs_on_default_labels(DEFAULT),
                         ["self-hosted", "windows", "x64", "unreal-5.9"])

    def test_override_with_other_labels_still_parses_the_default(self):
        # The default is what the file ships with; the variable only changes runtime.
        self.assertIn("unreal-5.9", preflight.runs_on_default_labels(DEFAULT))

    def test_unknown_expression_is_rejected(self):
        for bad in ("${{ vars.OTHER }}", "${{ fromJSON(vars.RELEASE_RUNNER_LABELS) }}",
                    "${{ fromJSON(vars.RELEASE_RUNNER_LABELS || '[\"self-hosted\"') }}"):
            with self.subTest(bad=bad), self.assertRaises(preflight.PreflightError):
                preflight.runs_on_default_labels(bad)

    def test_default_must_not_be_the_retired_runner(self):
        labels = preflight.runs_on_default_labels(
            DEFAULT.replace("unreal-5.9", "unreal-5.8"))
        self.assertIn("unreal-5.8", labels)
        self.assertNotIn("unreal-5.9", labels)

    def test_shipped_workflow_keeps_a_valid_fallback(self):
        import yaml
        workflow = yaml.safe_load(preflight.WORKFLOW_PATH.read_text(encoding="utf-8"))
        labels = preflight.runs_on_default_labels(workflow["jobs"]["build"]["runs-on"])
        for needed in ("self-hosted", "windows", "x64", "unreal-5.9"):
            self.assertIn(needed, labels)
        self.assertNotIn("unreal-5.8", labels)

    def test_shipped_workflow_skips_windows_job_when_runner_is_offline(self):
        import yaml
        workflow = yaml.safe_load(preflight.WORKFLOW_PATH.read_text(encoding="utf-8"))
        jobs = workflow["jobs"]
        self.assertIn("preflight", jobs)
        self.assertEqual(jobs["preflight"]["runs-on"], "windows-latest")
        self.assertIn("preflight", jobs["build"].get("needs", []))
        self.assertIn("needs.preflight.outputs.runner_available == 'true'",
                      jobs["build"].get("if", ""))
        self.assertEqual(
            jobs["preflight"]["outputs"]["runner_available"],
            "${{ steps.runner.outputs.runner_available }}",
        )
        commands = "\n".join(str(step.get("run", "")) for step in jobs["preflight"]["steps"])
        for needle in ("Tools.test_marker_palette", "Tools/bump_release.py --check",
                       "Tools/package_windows_release.py --check-docs",
                       "Tools/check_release_workflow.py", "/actions/runners",
                       "RELEASE_RUNNER_LABELS", "runner_available=false",
                       "GITHUB_STEP_SUMMARY", "Docs/Runner-Ersatz.md"):
            self.assertIn(needle, commands)

    def test_shipped_runner_guide_documents_selection_and_local_rescue(self):
        guide = (ROOT / "Docs" / "Runner-Ersatz.md").read_text(encoding="utf-8")
        for needle in ("RELEASE_RUNNER_LABELS", "ws2-backup", "config.cmd",
                       "run.cmd", "git tag -a", "gh variable set",
                       "gh variable delete", "gh run rerun", "--stop-after-sim",
                       "Tools/release_finalize.py", "--verify-only",
                       "Tools/release_all.py", "lokal"):
            self.assertIn(needle, guide)

    def test_python_tests_workflow_also_runs_for_tags(self):
        import yaml
        path = ROOT / ".github" / "workflows" / "python-tests.yml"
        workflow = yaml.safe_load(path.read_text(encoding="utf-8"))
        push = workflow.get("on", workflow.get(True))["push"]
        self.assertIn("v*", push.get("tags", []))


if __name__ == "__main__":
    unittest.main()
