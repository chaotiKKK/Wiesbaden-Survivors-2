#!/usr/bin/env python3
"""Tests for Tools/release_docs.py (build manifest, sync and --check-docs)."""
from __future__ import annotations

import contextlib
import hashlib
import io
import json
import shutil
import tempfile
import unittest
from pathlib import Path

from Tools import package_windows_release as packaging
from Tools import release_docs

ROOT = Path(__file__).resolve().parent.parent
VERSION = "1.1.73"
PRODUCT = "WiesbadenSurvivors2"


def _sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


class ReleaseDocsFixture(unittest.TestCase):
    def setUp(self):
        self.temp = Path(tempfile.mkdtemp(prefix="ws2-release-docs-"))
        self.root = self.temp
        (self.root / "Config/Android").mkdir(parents=True)
        (self.root / "Config/Android/AndroidEngine.ini").write_text(
            "[/Script/AndroidRuntimeSettings.AndroidRuntimeSettings]\n"
            "StoreVersion=90\n"
            "PackageName=de.wiesbadensurvivors.ws2\n"
            "MinSDKVersion=26\n"
            "TargetSDKVersion=36\n",
            encoding="utf-8",
        )
        self.dist = self.root / "Dist"
        self.dist.mkdir()
        payloads = {
            f"{PRODUCT}-{VERSION}.zip": b"windows-bytes",
            f"{PRODUCT}-{VERSION}-Windows-x64.zip": b"windows-bytes",
            f"{PRODUCT}-{VERSION}-debug-symbols.zip": b"debug-bytes",
            f"{PRODUCT}-{VERSION}-engine-extras.zip": b"engine-bytes",
            f"{PRODUCT}-{VERSION}-Android-arm64.apk": b"apk-bytes",
            f"{PRODUCT}-1.1.72-to-{VERSION}-Windows-x64-delta.zip": b"delta-bytes",
            "SHA256SUMS.txt": b"sums-bytes",
        }
        outer = packaging.outer_sha_text([
            (f"{PRODUCT}-{VERSION}.zip", _sha(payloads[f"{PRODUCT}-{VERSION}.zip"])),
            (f"{PRODUCT}-{VERSION}-debug-symbols.zip",
             _sha(payloads[f"{PRODUCT}-{VERSION}-debug-symbols.zip"])),
            (f"{PRODUCT}-{VERSION}-engine-extras.zip",
             _sha(payloads[f"{PRODUCT}-{VERSION}-engine-extras.zip"])),
        ]).encode("ascii")
        payloads[f"{PRODUCT}-{VERSION}.sha256"] = outer
        for name, data in payloads.items():
            (self.dist / name).write_bytes(data)
        self.payloads = payloads
        (self.root / "Build").mkdir()
        (self.root / "Build" / f"release_all_{VERSION}_local.log").write_text(
            f"PASS  delta {PRODUCT}-1.1.72-to-{VERSION}-Windows-x64-delta.zip "
            "(6 changed, 0 removed, 96.8 MiB)\n"
            "PASS verify sha256 ABCD size 531210754\n"
            "PASS install 30 entries unpacked\n",
            encoding="utf-8",
        )
        (self.root / "Build" / f"unittest_{VERSION}.log").write_text(
            "Ran 372 tests in 12.345s\n\nOK (skipped=1)\n", encoding="utf-8"
        )
        (self.root / "Docs/Release" / f"v{VERSION}").mkdir(parents=True)
        (self.root / "Docs/Release" / f"v{VERSION}" / "NOTIZEN.md").write_text(
            f"# Release {VERSION}\n\nWindows-ZIP: {len(payloads[f'{PRODUCT}-{VERSION}.zip']):,} Bytes, "
            f"SHA-256 `{_sha(payloads[f'{PRODUCT}-{VERSION}.zip'])}`\n"
            f"Android-APK: {len(payloads[f'{PRODUCT}-{VERSION}-Android-arm64.apk']):,} Bytes, "
            f"SHA-256 `{_sha(payloads[f'{PRODUCT}-{VERSION}-Android-arm64.apk'])}`\n"
            f"Debug: {len(payloads[f'{PRODUCT}-{VERSION}-debug-symbols.zip']):,} Bytes\n"
            f"Engine: {len(payloads[f'{PRODUCT}-{VERSION}-engine-extras.zip']):,} Bytes\n"
            f"Delta: {len(payloads[f'{PRODUCT}-1.1.72-to-{VERSION}-Windows-x64-delta.zip']):,} Bytes\n"
            "Simulation: 531,210,754 Bytes, 30 Einträge, 372 Tests OK, Version 1.1.73\n"
            .replace(",", "."),
            encoding="utf-8",
        )
        summary_docs = release_docs.SUMMARY_DOCUMENTS
        for template in summary_docs:
            relative = template.format(version=VERSION)
            path = self.root / relative
            path.parent.mkdir(parents=True, exist_ok=True)
            body = f"# {relative}\n\nIntro.\n\n"
            if template in release_docs.DIST_DOCUMENTS:
                body += (
                    "<!-- DIST_ARTIFACTS:BEGIN -->\n"
                    "```text\nold\n```\n"
                    "<!-- DIST_ARTIFACTS:END -->\n\n"
                )
            body += "<!-- RELEASE_VALUES:BEGIN -->\nold\n<!-- RELEASE_VALUES:END -->\n"
            path.write_text(body, encoding="utf-8")

    def tearDown(self):
        shutil.rmtree(self.temp, ignore_errors=True)

    def build_and_sync(self):
        manifest = release_docs.build_manifest(VERSION, root=self.root)
        release_docs.write_manifest(VERSION, root=self.root, manifest=manifest)
        release_docs.sync(VERSION, root=self.root, manifest=manifest)
        return manifest


class ReleaseDocsTests(ReleaseDocsFixture):
    def test_build_manifest_contains_artifacts_and_checks(self):
        manifest = self.build_and_sync()
        self.assertEqual(manifest["version"], VERSION)
        self.assertEqual(len(manifest["artifacts"]), 8)
        apk = manifest["artifacts"][f"{PRODUCT}-{VERSION}-Android-arm64.apk"]
        self.assertEqual(apk["sha256"], _sha(b"apk-bytes"))
        checks = manifest["checks"]
        self.assertEqual(checks["store_version"], "90")
        self.assertEqual(checks["package"], "de.wiesbadensurvivors.ws2")
        self.assertEqual(checks["min_sdk"], 26)
        self.assertEqual(checks["target_sdk"], 36)
        self.assertEqual(checks["assets"], 9)
        self.assertEqual(checks["python_tests_ok"], 372)
        self.assertEqual(checks["python_tests_skipped"], 1)
        self.assertEqual(checks["delta_from"], "1.1.72")
        self.assertEqual(checks["delta_changed"], 6)
        self.assertEqual(checks["delta_removed"], 0)
        self.assertEqual(checks["simulation_bytes"], 531210754)
        self.assertEqual(checks["simulation_entries"], 30)
        self.assertEqual(checks["delta_bytes"], len(b"delta-bytes"))

    def test_sync_and_check_docs_pass_after_render(self):
        self.build_and_sync()
        self.assertEqual(release_docs.check_docs(VERSION, root=self.root), [])
        readme = (self.root / "README.md").read_text(encoding="utf-8")
        self.assertIn(_sha(b"apk-bytes"), readme)
        self.assertIn("Python-Tests 372 OK (1 Skip)", readme)
        self.assertNotIn("\nold\n", readme)
        self.assertIn("<!-- DIST_ARTIFACTS:BEGIN -->", readme)

    def test_check_docs_accepts_published_release_asset_manifest(self):
        self.build_and_sync()
        manifest = json.loads((self.root / "Docs/Release" / f"v{VERSION}" / "manifest.json")
                              .read_text(encoding="utf-8"))
        assets = {}
        for name, entry in manifest["artifacts"].items():
            if name == f"{PRODUCT}-{VERSION}.zip":
                assets[f"{PRODUCT}-{VERSION}-Windows-x64.zip"] = {
                    "sha256": entry["sha256"], "size": entry["bytes"]}
            elif name == f"{PRODUCT}-{VERSION}.sha256":
                assets[f"{PRODUCT}-{VERSION}-Windows-x64.sha256"] = {
                    "sha256": "0" * 64, "size": 111}
            else:
                assets[name] = {"sha256": entry["sha256"], "size": entry["bytes"]}
        assets[f"{PRODUCT}-Android-arm64.apk"] = assets[f"{PRODUCT}-{VERSION}-Android-arm64.apk"]
        assets[f"{PRODUCT}-{VERSION}-Android-arm64.sha256"] = {
            "sha256": "1" * 64, "size": 109}
        self.assertEqual(len(assets), 9)
        asset_file = self.temp / "assets.json"
        asset_file.write_text(json.dumps(assets), encoding="utf-8")
        self.assertEqual(
            release_docs.check_docs(VERSION, root=self.root, asset_manifest=asset_file), []
        )
        # Without Dist (as on a hosted runner), the asset manifest is enough.
        shutil.rmtree(self.dist)
        self.assertEqual(
            release_docs.check_docs(VERSION, root=self.root, asset_manifest=asset_file), []
        )

    def test_check_docs_detects_changed_dist_file(self):
        self.build_and_sync()
        with (self.dist / f"{PRODUCT}-{VERSION}-Android-arm64.apk").open("ab") as stream:
            stream.write(b"!")
        problems = release_docs.check_docs(VERSION, root=self.root)
        self.assertTrue(any("byte size mismatch" in problem for problem in problems), problems)

    def test_check_docs_detects_stale_generated_block(self):
        self.build_and_sync()
        path = self.root / "AGENTS.md"
        text = path.read_text(encoding="utf-8")
        text = text.replace("Python-Tests 372 OK (1 Skip)", "Python-Tests 999 OK (0 Skip)")
        path.write_text(text, encoding="utf-8")
        problems = release_docs.check_docs(VERSION, root=self.root)
        self.assertTrue(any("AGENTS.md: RELEASE_VALUES block differs" in problem
                            for problem in problems), problems)

    def test_check_docs_requires_value_markers(self):
        self.build_and_sync()
        path = self.root / "HANDOFF.md"
        path.write_text("# HANDOFF\n\nno markers\n", encoding="utf-8")
        problems = release_docs.check_docs(VERSION, root=self.root)
        self.assertTrue(any("HANDOFF.md: expected exactly one" in problem
                            for problem in problems), problems)

    def test_check_docs_detects_release_notes_with_wrong_hash(self):
        self.build_and_sync()
        path = self.root / "Docs/Release" / f"v{VERSION}" / "NOTIZEN.md"
        text = path.read_text(encoding="utf-8")
        text = text.replace("372 Tests OK", "371 Tests OK")
        path.write_text(text, encoding="utf-8")
        problems = release_docs.check_docs(VERSION, root=self.root)
        self.assertTrue(any("Python test count 372" in problem for problem in problems), problems)

    def test_check_docs_detects_missing_manifest(self):
        manifest = self.root / "Docs/Release" / f"v{VERSION}" / "manifest.json"
        manifest.unlink(missing_ok=True)
        problems = release_docs.check_docs(VERSION, root=self.root)
        self.assertTrue(any("cannot read build manifest" in problem for problem in problems), problems)

    def test_cli_check_docs_and_sync_exit_codes(self):
        out = io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(out):
            code = release_docs.main(["--root", str(self.root), "--version", VERSION,
                                      "--build-manifest"])
        self.assertEqual(code, 0, out.getvalue())
        out = io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(out):
            code = release_docs.main(["--root", str(self.root), "--version", VERSION,
                                      "--check-docs"])
        self.assertEqual(code, 1, "markers are still empty before --sync")
        out = io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(out):
            code = release_docs.main(["--root", str(self.root), "--version", VERSION, "--sync"])
        self.assertEqual(code, 0, out.getvalue())
        self.assertIn("RELEASE_DOCS_SYNCED", out.getvalue())
        out = io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(out):
            code = release_docs.main(["--root", str(self.root), "--version", VERSION,
                                      "--check-docs"])
        self.assertEqual(code, 0, out.getvalue())
        self.assertIn("RELEASE_DOCS_OK", out.getvalue())


class RepositoryReleaseDocsTests(unittest.TestCase):
    def test_repository_manifest_and_documents_are_consistent(self):
        version = release_docs.default_version(ROOT)
        manifest = release_docs.load_manifest(version, ROOT)
        dist = ROOT / "Dist"
        if dist.is_dir():
            problems = release_docs.check_docs(version, root=ROOT)
        else:
            # A hosted checkout has no Dist binaries. Verify the manifest,
            # generated blocks and release notes against a project-local asset
            # manifest; the tag preflight checks the published release assets.
            assets = {
                name: {"sha256": entry["sha256"], "size": entry["bytes"]}
                for name, entry in release_docs.artifact_entries(manifest).items()
            }
            with tempfile.TemporaryDirectory(prefix="ws2-release-assets-") as temp:
                asset_file = Path(temp) / "assets.json"
                asset_file.write_text(json.dumps(assets), encoding="utf-8")
                problems = release_docs.check_docs(
                    version, root=ROOT, asset_manifest=asset_file)
        self.assertEqual(problems, [])

    def test_repository_sync_is_idempotent(self):
        version = release_docs.default_version(ROOT)
        manifest = release_docs.load_manifest(version, ROOT)
        for template in release_docs.SUMMARY_DOCUMENTS:
            relative = template.format(version=version)
            path = ROOT / relative
            self.assertEqual(
                release_docs.render_document(relative, version, manifest, ROOT),
                path.read_text(encoding="utf-8"),
                relative,
            )


if __name__ == "__main__":
    unittest.main()
