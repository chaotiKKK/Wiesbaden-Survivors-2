#!/usr/bin/env python3
"""Tests for Tools/release_finalize.py and the release-finalize workflow."""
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

from Tools import release_all
from Tools import release_docs
from Tools import release_finalize as finalize

ROOT = Path(__file__).resolve().parent.parent
VERSION = release_docs.default_version(ROOT)
TAG = "v" + VERSION
HEAD = "a" * 40
OTHER = "b" * 40


class FakeEnvironment:
    """In-memory git, gh api, release_all and CI simulation."""

    def __init__(self, **options):
        self.root = ROOT
        self.head = HEAD
        self.clean = options.get("clean", True)
        self.notes_root = options.get("notes_root", ROOT)
        self.tag_local = options.get("tag_local")
        self.tag_remote = options.get("tag_remote")
        self.docs_skip_first = options.get("docs_skip_first", True)
        self.jobs_first_reply = options.get("jobs_first_reply")
        self.jobs_always_empty = options.get("jobs_always_empty", False)
        self.jobs_http_status = options.get("jobs_http_status")
        self.windows_fail = options.get("windows_fail", False)
        self.python_fail = options.get("python_fail", False)
        self.publish_ok = options.get("publish_ok", True)
        self.verify_only = options.get("verify_only", False)
        self.no_runs = options.get("no_runs", False)
        self.release_missing = options.get("release_missing", None)
        self.release_draft = options.get("release_draft", False)
        self.release_not_latest = options.get("release_not_latest", False)
        self.release_body_mismatch = options.get("release_body_mismatch", False)
        self.docs_check_ok = options.get("docs_check_ok", True)
        self.corrupt_sums = options.get("corrupt_sums", False)
        self.corrupt_sidecar = options.get("corrupt_sidecar", False)
        self.missing_asset_id = options.get("missing_asset_id", False)
        self.release_published = options.get("release_published", False)
        self.assets_uploaded = options.get("assets_uploaded", False)
        self.calls: list[list[str]] = []
        self.sleeps: list[float] = []
        self.clock_value = 0.0
        self.windows_polls = 0
        self.python_polls = 0
        self.jobs_polls_after_rerun = 0
        self.rerun_requested = False
        self.tag_created = False
        self.tag_moved = False
        self.tag_pushed = False
        self.release_all_calls = 0
        self.manifest = json.loads((ROOT / "Docs/Release" / f"v{VERSION}" / "manifest.json")
                                   .read_text(encoding="utf-8"))

    # -- helpers ---------------------------------------------------------
    def sleep(self, seconds):
        self.clock_value += seconds
        self.sleeps.append(seconds)

    def clock(self):
        return self.clock_value

    def _release_json(self):
        if not (self.release_published or self.verify_only or self.release_draft):
            return None
        notes = (ROOT / "Docs/Release" / f"v{VERSION}" / "NOTIZEN.md").read_text(encoding="utf-8")
        artifacts = self.manifest["artifacts"]
        names = release_all.network_asset_names(VERSION)
        delta = next(name for name in artifacts if name.endswith("-Windows-x64-delta.zip"))
        entries = {
            names["windows_zip"]: artifacts[f"WiesbadenSurvivors2-{VERSION}-Windows-x64.zip"],
            names["android_apk"]: artifacts[f"WiesbadenSurvivors2-{VERSION}-Android-arm64.apk"],
            names["debug_symbols"]: artifacts[f"WiesbadenSurvivors2-{VERSION}-debug-symbols.zip"],
            names["engine_extras"]: artifacts[f"WiesbadenSurvivors2-{VERSION}-engine-extras.zip"],
            names["sums"]: artifacts["SHA256SUMS.txt"],
            delta: artifacts[delta],
        }
        assets = {}
        for name, entry in entries.items():
            assets[name] = {
                "name": name, "size": entry["bytes"], "state": "uploaded",
                "digest": "sha256:" + entry["sha256"],
            }
        apk = entries[names["android_apk"]]
        assets[names["android_alias"]] = {
            "name": names["android_alias"], "size": apk["bytes"], "state": "uploaded",
            "digest": "sha256:" + apk["sha256"],
        }
        for key, name in (("windows_sha", names["windows_zip"]), ("android_sha", names["android_apk"])):
            digest = hashlib.sha256(("sidecar " + name).encode()).hexdigest()
            assets[names[key]] = {
                "name": names[key], "size": 111 if key == "windows_sha" else 109,
                "state": "uploaded", "digest": "sha256:" + digest,
            }
        if self.release_missing:
            assets.pop(self.release_missing, None)
        for index, asset in enumerate(assets.values(), start=1000):
            asset["id"] = index
        self.asset_contents = {}
        windows = names["windows_zip"]
        sums_text = release_all.sums_text(
            (windows, assets[windows]["digest"].removeprefix("sha256:")),
            (names["android_apk"], assets[names["android_apk"]]["digest"].removeprefix("sha256:")),
        )
        if self.corrupt_sums:
            sums_text = sums_text.replace(assets[windows]["digest"].removeprefix("sha256:"), "0" * 64)
        self.asset_contents[assets[names["sums"]]["id"]] = sums_text
        for key, target in (("windows_sha", windows), ("android_sha", names["android_apk"])):
            sidecar = release_all.sidecar_text(
                target, assets[target]["digest"].removeprefix("sha256:"))
            if self.corrupt_sidecar and key == "windows_sha":
                sidecar = release_all.sidecar_text(target, "1" * 64)
            self.asset_contents[assets[names[key]]["id"]] = sidecar
        if self.missing_asset_id:
            assets[names["sums"]].pop("id", None)
        raw_assets = list(assets.values())
        body = notes
        if self.release_body_mismatch:
            body = notes + "\nZusätzlicher Text\n"
        return {
            "id": 777,
            "tag_name": TAG if not self.release_not_latest else "v1.1.72",
            "name": f"Wiesbaden Survivors 2 {VERSION}",
            "draft": self.release_draft,
            "prerelease": False,
            "body": body,
            "assets": raw_assets,
        }

    def _runs(self, workflow):
        if self.no_runs:
            return {"workflow_runs": []}
        if workflow == finalize.WINDOWS_WORKFLOW:
            self.windows_polls += 1
            if self.windows_polls == 1:
                return {"workflow_runs": [{"id": 501, "head_sha": self.head, "event": "push",
                                           "status": "in_progress", "conclusion": None}]}
            conclusion = "failure" if self.windows_fail else "success"
            return {"workflow_runs": [{"id": 501, "head_sha": self.head, "event": "push",
                                       "status": "completed", "conclusion": conclusion,
                                       "html_url": "https://example.invalid/runs/501"}]}
        self.python_polls += 1
        if self.python_polls == 1:
            return {"workflow_runs": [{"id": 601, "head_sha": self.head, "event": "push",
                                       "status": "queued", "conclusion": None}]}
        conclusion = "failure" if self.python_fail else "success"
        return {"workflow_runs": [{"id": 601, "head_sha": self.head, "event": "push",
                                   "status": "completed", "conclusion": conclusion}]}

    def _preflight_job(self):
        if self.documents_rerun():
            return {
                "id": 9001, "name": "Hosted preflight (tests, version, docs, workflow)",
                "status": "completed", "run_attempt": 2,
                "steps": [{"name": finalize.DOCS_STEP_NAME, "conclusion": "success"}],
            }
        if self.docs_skip_first:
            return {
                "id": 9001, "name": "Hosted preflight (tests, version, docs, workflow)",
                "status": "completed", "run_attempt": 1,
                "steps": [{"name": finalize.DOCS_STEP_NAME, "conclusion": "skipped"}],
            }
        return {
            "id": 9001, "name": "Hosted preflight (tests, version, docs, workflow)",
            "status": "completed", "run_attempt": 1,
            "steps": [{"name": finalize.DOCS_STEP_NAME, "conclusion": "success"}],
        }

    def documents_rerun(self):
        return self.rerun_requested and self.jobs_polls_after_rerun > 0

    def __call__(self, command, timeout=120):
        command = [str(part) for part in command]
        self.calls.append(command)
        joined = " ".join(command)
        if command[0] == "git":
            return self._git(command)
        if command[0] == "gh":
            return self._gh(command)
        if "release_docs.py" in joined:
            if not self.docs_check_ok:
                return 1, "RELEASE_DOCS_FAILED: manifest drift", ""
            return 0, f"RELEASE_DOCS_OK version={VERSION} artifacts=8 documents=5", ""
        if "bump_release.py" in joined:
            store_version = (self.manifest.get("checks") or {}).get("store_version", "")
            return 0, f"VERSION_SYNC_OK {VERSION} ({store_version})\n", ""
        if "release_all.py" in joined:
            self.release_all_calls += 1
            if not self.publish_ok:
                return 1, "RELEASE_ALL_FAILED: upload rejected", ""
            self.release_published = True
            self.assets_uploaded = True
            return 0, f"RELEASE_ALL_OK  {TAG} verified and public (9 assets)\n", ""
        return 127, "", f"unexpected command: {joined}"

    def _git(self, command):
        args = command[3:]
        if args[:2] == ["status", "--porcelain"]:
            return 0, "" if self.clean else " M README.md\n", ""
        if args == ["rev-parse", "HEAD"]:
            return 0, self.head + "\n", ""
        if args[:3] == ["rev-parse", "-q", "--verify"]:
            ref = args[3]
            if ref == f"refs/tags/{TAG}^{{commit}}" and self.tag_local:
                return 0, self.tag_local + "\n", ""
            return 1, "", ""
        if args[:2] == ["ls-remote", "--tags"]:
            if not self.tag_remote:
                return 0, "", ""
            return 0, f"{self.tag_remote}\trefs/tags/{TAG}\n", ""
        if args[0] == "tag":
            force = "-fa" in args
            target = args[-1]
            if force:
                self.tag_moved = True
            self.tag_local = target if len(target) == 40 else self.head
            self.tag_created = True
            return 0, "", ""
        if args[0] == "push":
            if "--force" in args:
                self.tag_pushed = True
            self.tag_remote = self.head
            self.tag_pushed = True
            return 0, "", ""
        if args[0] == "remote":
            return 0, f"https://github.com/example/{self.root.name}.git\n", ""
        return 127, "", f"unexpected git args: {args}"

    def _gh(self, command):
        args = command[1:]
        if args[:1] == ["repo"]:
            return 0, "example/repo\n", ""
        if args[:1] == ["api"]:
            args = args[1:]
        method = "GET"
        while args[:1] in (["--method"], ["-H"]):
            if args[0] == "--method":
                method = args[1]
            args = args[2:]
        endpoint = args[0] if args else ""
        if method == "POST" and "/actions/jobs/9001/rerun" in endpoint:
            if not self.assets_uploaded and not self.verify_only:
                return 1, "", "HTTP 422: release does not exist yet"
            if self.docs_skip_first:
                self.rerun_requested = True
                self.jobs_polls_after_rerun = 0
            return 0, "", ""
        if "/actions/workflows/windows-release.yml/runs" in endpoint:
            return 0, json.dumps(self._runs(finalize.WINDOWS_WORKFLOW)), ""
        if "/actions/workflows/python-tests.yml/runs" in endpoint:
            return 0, json.dumps(self._runs(finalize.PYTHON_WORKFLOW)), ""
        if endpoint.endswith("/actions/runs/501/jobs?per_page=100"):
            if self.rerun_requested:
                self.jobs_polls_after_rerun += 1
                if self.jobs_http_status is not None:
                    return 1, "", f"HTTP {self.jobs_http_status}: simulated error"
                if self.jobs_always_empty:
                    return 0, json.dumps({"total_count": 0, "jobs": []}), ""
                if self.jobs_polls_after_rerun == 1 and self.jobs_first_reply is not None:
                    return 0, json.dumps(self.jobs_first_reply), ""
                if self.jobs_polls_after_rerun == 1:
                    return 0, json.dumps({"jobs": [{
                        "id": 9001, "name": "Hosted preflight (tests, version, docs, workflow)",
                        "status": "in_progress", "run_attempt": 2,
                        "steps": [{"name": finalize.DOCS_STEP_NAME, "conclusion": None}],
                    }]}), ""
            return 0, json.dumps({"jobs": [self._preflight_job()]}), ""
        if endpoint.endswith("/actions/runs/501"):
            return 0, json.dumps({"id": 501, "status": "completed", "conclusion": "success",
                                  "html_url": "https://example.invalid/runs/501"}), ""
        if endpoint.startswith("repos/example/repo/releases/assets/"):
            asset_id = int(endpoint.rsplit("/", 1)[1])
            release = self._release_json()
            if release is None or asset_id not in self.asset_contents:
                return 1, "", "HTTP 404: Not Found"
            return 0, self.asset_contents[asset_id], ""
        if endpoint == f"repos/example/repo/releases/tags/{TAG}":
            release = self._release_json()
            if release is None:
                return 1, "", "HTTP 404: Not Found"
            return 0, json.dumps(release), ""
        if endpoint == "repos/example/repo/releases/latest":
            release = self._release_json()
            if release is None:
                return 1, "", "HTTP 404: Not Found"
            latest = dict(release)
            if self.release_not_latest:
                latest["tag_name"] = "v1.1.72"
            return 0, json.dumps(latest), ""
        return 1, "", f"HTTP 404: unexpected endpoint {endpoint}"


class FinalizeTests(unittest.TestCase):
    def setUp(self):
        self.temp = Path(tempfile.mkdtemp(prefix="ws2-finalize-"))
        self.output = io.StringIO()

    def tearDown(self):
        shutil.rmtree(self.temp, ignore_errors=True)

    def run_finalize(self, env: FakeEnvironment, **kwargs):
        defaults = dict(
            version=VERSION, repo="example/repo", root=env.notes_root, runner=env,
            sleep=env.sleep, clock=env.clock, echo=lambda text="": self.output.write(str(text) + "\n"),
            timeout=60.0, poll=5.0,
        )
        defaults.update(kwargs)
        return finalize.finalize(**defaults)

    def test_full_run_creates_tag_publishes_waits_ci_and_reruns_skipped_preflight(self):
        env = FakeEnvironment(docs_skip_first=True)
        code, report = self.run_finalize(env)
        self.assertEqual(code, 0, self.output.getvalue())
        self.assertEqual(report["verdict"], finalize.VERDICT_OK)
        self.assertEqual(env.tag_local, HEAD)
        self.assertEqual(env.tag_remote, HEAD)
        self.assertEqual(env.release_all_calls, 1)
        self.assertTrue(env.rerun_requested)
        self.assertEqual(report["ci"]["windows_run"], 501)
        self.assertEqual(report["ci"]["python_run"], 601)
        self.assertEqual(report["ci"]["docs_step"], "success")
        self.assertTrue(report["ci"]["preflight_rerun"])
        self.assertEqual(report["release"]["assets"], 9)
        self.assertTrue(report["release"]["latest"])
        text = self.output.getvalue()
        self.assertIn("PASS notes:", text)
        self.assertIn("PASS tree:", text)
        self.assertIn("PASS tag: created annotated tag", text)
        self.assertIn("PASS publish:", text)
        self.assertIn("RETRY preflight job 9001", text)
        self.assertIn("PASS ci-docs:", text)
        self.assertIn("PASS release:", text)
        self.assertIn(finalize.VERDICT_OK, text)
        # The tag was pushed before release_all ran.
        push_index = next(i for i, cmd in enumerate(env.calls)
                          if cmd[0] == "git" and "push" in cmd)
        publish_index = next(i for i, cmd in enumerate(env.calls)
                             if "release_all.py" in " ".join(cmd))
        self.assertLess(push_index, publish_index)
        publish_command = env.calls[publish_index]
        for flag in ("--version", VERSION, "--skip-build", "--skip-package", "--skip-sim"):
            self.assertIn(flag, publish_command)

    def test_preflight_rerun_retries_empty_job_list_once(self):
        env = FakeEnvironment(docs_skip_first=True,
                              jobs_first_reply={"total_count": 0, "jobs": []})
        code, report = self.run_finalize(env)
        self.assertEqual(code, 0, self.output.getvalue())
        self.assertEqual(report["verdict"], finalize.VERDICT_OK)
        self.assertTrue(report["ci"]["preflight_rerun"])
        self.assertEqual(report["ci"]["docs_step"], "success")
        self.assertEqual(env.jobs_polls_after_rerun, 2)
        self.assertIn(finalize.PREFLIGHT_JOB_RETRY_DELAY, env.sleeps)
        text = self.output.getvalue()
        self.assertIn("WAIT preflight: run 501 has 0 hosted preflight jobs", text)
        self.assertIn("retrying in", text)
        self.assertIn("PASS ci-docs:", text)

    def test_preflight_rerun_retries_malformed_job_list(self):
        env = FakeEnvironment(docs_skip_first=True,
                              jobs_first_reply={"jobs": "not-a-list"})
        code, report = self.run_finalize(env)
        self.assertEqual(code, 0, self.output.getvalue())
        self.assertEqual(report["verdict"], finalize.VERDICT_OK)
        self.assertEqual(env.jobs_polls_after_rerun, 2)
        self.assertIn("returned no jobs list", self.output.getvalue())

    def test_preflight_rerun_permanent_http_error_fails_fast_without_retry(self):
        env = FakeEnvironment(verify_only=True, tag_remote=HEAD, docs_skip_first=True,
                              assets_uploaded=True, jobs_http_status=404)
        code, report = self.run_finalize(env, verify_only=True)
        self.assertEqual(code, 1)
        self.assertEqual(report["verdict"], finalize.VERDICT_FAILED)
        self.assertEqual(env.jobs_polls_after_rerun, 1)
        self.assertIn("HTTP 404", report["error"])
        self.assertIn("not retried", report["error"])
        self.assertNotIn("WAIT preflight:", self.output.getvalue())

    def test_preflight_rerun_empty_job_list_stops_after_bounded_attempts(self):
        env = FakeEnvironment(verify_only=True, tag_remote=HEAD, docs_skip_first=True,
                              assets_uploaded=True, jobs_always_empty=True)
        code, report = self.run_finalize(env, verify_only=True)
        self.assertEqual(code, 1)
        self.assertEqual(report["verdict"], finalize.VERDICT_FAILED)
        self.assertEqual(env.jobs_polls_after_rerun, finalize.PREFLIGHT_JOB_MAX_ATTEMPTS)
        error = report["error"]
        self.assertIn("has 0 hosted preflight jobs, expected exactly one", error)
        self.assertIn(f"after {finalize.PREFLIGHT_JOB_MAX_ATTEMPTS} attempts", error)
        self.assertIn("--verify-only", error)
        self.assertEqual(self.output.getvalue().count("WAIT preflight:"),
                         finalize.PREFLIGHT_JOB_MAX_ATTEMPTS - 1)

    def test_preflight_docs_step_success_does_not_rerun(self):
        env = FakeEnvironment(docs_skip_first=False)
        code, report = self.run_finalize(env)
        self.assertEqual(code, 0, self.output.getvalue())
        self.assertEqual(report["verdict"], finalize.VERDICT_OK)
        self.assertFalse(env.rerun_requested)
        self.assertFalse(report["ci"]["preflight_rerun"])

    def test_dry_run_plans_without_changing_anything(self):
        env = FakeEnvironment()
        code, report = self.run_finalize(env, dry_run=True)
        self.assertEqual(code, 0, self.output.getvalue())
        self.assertEqual(report["verdict"], finalize.VERDICT_DRY_RUN)
        self.assertIsNone(env.tag_local)
        self.assertIsNone(env.tag_remote)
        self.assertEqual(env.release_all_calls, 0)
        self.assertFalse(any("gh" == cmd[0] for cmd in env.calls))
        text = self.output.getvalue()
        self.assertIn("DRY_RUN would create annotated tag", text)
        self.assertIn("DRY_RUN would run Tools/release_all.py", text)
        self.assertIn(finalize.VERDICT_DRY_RUN, text)

    def test_dirty_tree_fails_before_tagging(self):
        env = FakeEnvironment(clean=False)
        code, report = self.run_finalize(env)
        self.assertEqual(code, 1)
        self.assertEqual(report["verdict"], finalize.VERDICT_FAILED)
        self.assertIn("working tree is not clean", report["error"])
        self.assertIsNone(env.tag_local)
        self.assertEqual(env.release_all_calls, 0)

    def test_missing_notes_fails(self):
        temp_root = self.temp
        (temp_root / "Docs/Release" / f"v{VERSION}").mkdir(parents=True)
        (temp_root / "Docs/Release" / f"v{VERSION}" / "manifest.json").write_text(
            json.dumps(json.loads((ROOT / "Docs/Release" / f"v{VERSION}" / "manifest.json")
                                  .read_text(encoding="utf-8"))), encoding="utf-8")
        env = FakeEnvironment(notes_root=temp_root)
        code, report = self.run_finalize(env)
        self.assertEqual(code, 1)
        self.assertIn("release notes are missing", report["error"])
        self.assertEqual(env.release_all_calls, 0)

    def test_docs_check_failure_stops_before_tag(self):
        env = FakeEnvironment(docs_check_ok=False)
        code, report = self.run_finalize(env)
        self.assertEqual(code, 1)
        self.assertIn("release docs check failed", report["error"])
        self.assertIsNone(env.tag_local)

    def test_existing_tag_at_other_commit_requires_move_tag(self):
        env = FakeEnvironment(tag_local=OTHER, tag_remote=OTHER)
        code, report = self.run_finalize(env)
        self.assertEqual(code, 1)
        self.assertIn("--move-tag", report["error"])
        env = FakeEnvironment(tag_local=OTHER, tag_remote=OTHER)
        code, report = self.run_finalize(env, move_tag=True)
        self.assertEqual(code, 0, self.output.getvalue())
        self.assertTrue(env.tag_moved)
        self.assertTrue(env.tag_pushed)
        self.assertEqual(env.tag_remote, HEAD)

    def test_existing_remote_tag_at_other_commit_requires_move_tag(self):
        env = FakeEnvironment(tag_local=None, tag_remote=OTHER)
        code, report = self.run_finalize(env)
        self.assertEqual(code, 1)
        self.assertIn("--move-tag", report["error"])

    def test_failed_windows_ci_stops_before_release_check(self):
        env = FakeEnvironment(docs_skip_first=False, windows_fail=True)
        code, report = self.run_finalize(env)
        self.assertEqual(code, 1)
        self.assertEqual(report["verdict"], finalize.VERDICT_FAILED)
        self.assertIn("ended with 'failure'", report["error"])
        self.assertEqual(report["ci"], None)

    def test_failed_python_ci_stops_release_check(self):
        env = FakeEnvironment(docs_skip_first=False, python_fail=True)
        code, report = self.run_finalize(env)
        self.assertEqual(code, 1)
        self.assertIn("python-tests.yml", report["error"])
        self.assertIn("failure", report["error"])

    def test_timeout_when_no_runs_appear(self):
        env = FakeEnvironment(no_runs=True)
        code, report = self.run_finalize(env, timeout=12.0, poll=5.0)
        self.assertEqual(code, 1)
        self.assertIn("timed out waiting for a windows-release.yml run", report["error"])
        self.assertLessEqual(len(env.sleeps), 4)

    def test_publish_failure_reports_error(self):
        env = FakeEnvironment(publish_ok=False)
        code, report = self.run_finalize(env)
        self.assertEqual(code, 1)
        self.assertIn("release_all.py publish failed", report["error"])

    def test_release_verification_detects_missing_asset(self):
        env = FakeEnvironment(docs_skip_first=False)
        missing = next(name for name in env.manifest["artifacts"]
                       if name.endswith("-Windows-x64-delta.zip"))
        env.release_missing = missing
        code, report = self.run_finalize(env)
        self.assertEqual(code, 1)
        self.assertIn(missing, report["error"])
        self.assertIn("expected 9 release assets", report["error"])

    def test_release_verification_detects_corrupt_checksum_files(self):
        env = FakeEnvironment(docs_skip_first=False, corrupt_sums=True)
        code, report = self.run_finalize(env)
        self.assertEqual(code, 1)
        self.assertIn("SHA256SUMS.txt: checksum content differs", report["error"])
        env = FakeEnvironment(docs_skip_first=False, corrupt_sidecar=True)
        code, report = self.run_finalize(env)
        self.assertEqual(code, 1)
        self.assertIn(".sha256: checksum content differs", report["error"])
        env = FakeEnvironment(docs_skip_first=False, missing_asset_id=True)
        code, report = self.run_finalize(env)
        self.assertEqual(code, 1)
        self.assertIn("release asset has no id", report["error"])

    def test_release_verification_detects_draft_and_notes_drift(self):
        env = FakeEnvironment(docs_skip_first=False, release_draft=True)
        code, report = self.run_finalize(env)
        self.assertEqual(code, 1)
        self.assertIn("still a draft", report["error"])
        env = FakeEnvironment(docs_skip_first=False, release_body_mismatch=True)
        code, report = self.run_finalize(env)
        self.assertEqual(code, 1)
        self.assertIn("release body differs", report["error"])

    def test_verify_only_needs_no_tag_or_publish_and_reruns_skipped_preflight(self):
        env = FakeEnvironment(verify_only=True, tag_remote=HEAD, docs_skip_first=True,
                              assets_uploaded=True)
        code, report = self.run_finalize(env, verify_only=True)
        self.assertEqual(code, 0, self.output.getvalue())
        self.assertEqual(report["verdict"], finalize.VERDICT_OK)
        self.assertEqual(env.release_all_calls, 0)
        self.assertFalse(any(cmd[0] == "git" and cmd[3] in ("tag", "push") for cmd in env.calls))
        self.assertTrue(env.rerun_requested)
        self.assertEqual(report["release"]["assets"], 9)

    def test_verify_only_accepts_existing_green_docs_step(self):
        env = FakeEnvironment(verify_only=True, tag_local=HEAD, tag_remote=HEAD,
                              docs_skip_first=False)
        code, report = self.run_finalize(env, verify_only=True)
        self.assertEqual(code, 0, self.output.getvalue())
        self.assertFalse(env.rerun_requested)
        self.assertFalse(report["ci"]["preflight_rerun"])

    def test_verify_only_requires_tag_on_remote(self):
        env = FakeEnvironment(verify_only=True, tag_local=HEAD, tag_remote=None,
                              docs_skip_first=False)
        code, report = self.run_finalize(env, verify_only=True)
        self.assertEqual(code, 1)
        self.assertIn("is not on origin", report["error"])
        env = FakeEnvironment(verify_only=True, tag_local=HEAD, tag_remote=OTHER,
                              docs_skip_first=False)
        code, report = self.run_finalize(env, verify_only=True)
        self.assertEqual(code, 1)
        self.assertIn("local tag is", report["error"])

    def test_verify_only_without_tag_fails(self):
        env = FakeEnvironment(verify_only=True)
        code, report = self.run_finalize(env, verify_only=True)
        self.assertEqual(code, 1)
        self.assertIn("does not exist locally or on", report["error"])

    def test_cli_help_and_defaults(self):
        parser_out = io.StringIO()
        with contextlib.redirect_stdout(parser_out), self.assertRaises(SystemExit) as context:
            finalize.main(["--help"])
        self.assertEqual(context.exception.code, 0)
        self.assertIn("--verify-only", parser_out.getvalue())
        self.assertIn("--dry-run", parser_out.getvalue())

    def test_release_finalize_workflow_is_hosted_verify_only(self):
        path = ROOT / ".github/workflows/release-finalize.yml"
        text = path.read_text(encoding="utf-8")
        self.assertIn("workflow_dispatch:", text)
        self.assertIn("runs-on: windows-latest", text)
        self.assertIn("actions: write", text)
        self.assertIn("contents: read", text)
        self.assertIn("Tools/release_finalize.py --version $version --verify-only", text)
        lowered = text.lower()
        for forbidden in ("gh release create", "gh release upload", "gh release edit",
                          "draft: false", "prerelease: false", "--draft=false"):
            self.assertNotIn(forbidden, lowered)


if __name__ == "__main__":
    unittest.main()
