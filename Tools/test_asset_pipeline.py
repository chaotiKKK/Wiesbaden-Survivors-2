"""Tests for the format/path/unit rules used by the headless UE importer.

Run with:
  python -m unittest Tools.test_asset_pipeline -v

The GLB fixture is written by `write_minimal_glb`, so every test that needs a
real glTF file works on an actual binary glTF 2.0 container, not a stub.
"""
import hashlib
import json
import os
import struct
import tempfile
import time
import unittest
import zipfile
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
ROOT = TOOLS.parent
import sys  # noqa: E402

if str(TOOLS) not in sys.path:
    sys.path.insert(0, str(TOOLS))

import asset_pipeline as pipeline  # noqa: E402
import package_windows_release as packaging  # noqa: E402

GLB_MAGIC = 0x46546C67
GLB_JSON_CHUNK = 0x4E4F534A
GLB_BIN_CHUNK = 0x004E4942


def write_minimal_glb(path, size=1.0, name="SM_WS2GLBProbe"):
    """Write a one-triangle binary glTF 2.0 file with metre-sized positions."""
    positions = [(0.0, 0.0, 0.0), (size, 0.0, 0.0), (0.0, size, 0.0)]
    indices = (0, 1, 2)
    position_bytes = b"".join(struct.pack("<3f", *position) for position in positions)
    index_bytes = struct.pack("<3H", *indices)
    binary = position_bytes + index_bytes
    binary_padded = binary + b"\x00" * (-len(binary) % 4)

    document = {
        "asset": {"version": "2.0", "generator": "WS2 asset pipeline test"},
        "scene": 0,
        "scenes": [{"nodes": [0]}],
        "nodes": [{"mesh": 0, "name": name}],
        "meshes": [{"name": name, "primitives": [
            {"attributes": {"POSITION": 0}, "indices": 1}]}],
        "accessors": [
            {"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC3",
             "min": [0.0, 0.0, 0.0], "max": [size, size, 0.0]},
            {"bufferView": 1, "componentType": 5123, "count": 3, "type": "SCALAR"},
        ],
        "bufferViews": [
            {"buffer": 0, "byteOffset": 0, "byteLength": len(position_bytes)},
            {"buffer": 0, "byteOffset": len(position_bytes), "byteLength": len(index_bytes)},
        ],
        "buffers": [{"byteLength": len(binary_padded)}],
    }

    json_bytes = json.dumps(document, separators=(",", ":")).encode("utf-8")
    json_padded = json_bytes + b" " * (-len(json_bytes) % 4)
    total = 12 + 8 + len(json_padded) + 8 + len(binary_padded)
    blob = b"".join([
        struct.pack("<III", GLB_MAGIC, 2, total),
        struct.pack("<II", len(json_padded), GLB_JSON_CHUNK), json_padded,
        struct.pack("<II", len(binary_padded), GLB_BIN_CHUNK), binary_padded,
    ])
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    Path(path).write_bytes(blob)
    return Path(path)


def read_glb_header(path):
    data = Path(path).read_bytes()
    magic, version, length = struct.unpack("<III", data[:12])
    return {"magic": magic, "version": version, "length": length, "size": len(data)}


class GlbFixtureTests(unittest.TestCase):
    def test_fixture_is_a_valid_binary_gltf_container(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = write_minimal_glb(Path(tmp) / "SM_Test.glb")
            header = read_glb_header(path)
            self.assertEqual(header["magic"], GLB_MAGIC)
            self.assertEqual(header["version"], 2)
            self.assertEqual(header["length"], header["size"])
            document = json.loads(path.read_bytes()[20:20 + struct.unpack("<I", path.read_bytes()[12:16])[0]])
            self.assertEqual(document["asset"]["version"], "2.0")
            self.assertEqual(len(document["meshes"]), 1)


class FormatTests(unittest.TestCase):
    def test_glb_is_accepted_as_gltf(self):
        self.assertEqual(pipeline.source_format("SM_Meshy_Crate.glb"), "gltf")

    def test_uppercase_extension_is_accepted(self):
        self.assertEqual(pipeline.source_format("SM_Meshy_Crate.GLB"), "gltf")

    def test_gltf_is_accepted(self):
        self.assertEqual(pipeline.source_format("Art/Export/Props/SM_Crate.gltf"), "gltf")

    def test_fbx_is_still_accepted(self):
        self.assertEqual(pipeline.source_format("SM_Kurpark_Bench.fbx"), "fbx")

    def test_other_files_are_rejected(self):
        for name in ("notes.txt", "sheet.png", "SM_Crate.obj", "SM_Crate", "arch.zip"):
            self.assertIsNone(pipeline.source_format(name), name)

    def test_supported_extensions_cover_both_formats(self):
        self.assertEqual(pipeline.supported_extensions(), [".fbx", ".glb", ".gltf"])


class ScaleTests(unittest.TestCase):
    def test_gltf_is_scaled_from_metres_to_centimetres(self):
        self.assertEqual(pipeline.import_scale("SM_Meshy.glb"), 100.0)
        self.assertEqual(pipeline.import_scale("SM_Meshy.gltf"), 100.0)

    def test_fbx_keeps_its_authored_scale(self):
        self.assertEqual(pipeline.import_scale("SM_Kurpark_Bench.fbx"), 1.0)

    def test_metre_sized_gltf_import_is_flagged(self):
        warnings = pipeline.scale_warnings("gltf", [1.0, 1.0, 0.0])
        self.assertEqual(len(warnings), 1)
        self.assertIn("metre -> centimetre", warnings[0])

    def test_correctly_scaled_gltf_import_is_not_flagged(self):
        self.assertEqual(pipeline.scale_warnings("gltf", [100.0, 100.0, 0.0]), [])

    def test_fbx_extent_is_never_flagged(self):
        self.assertEqual(pipeline.scale_warnings("fbx", [1.0, 1.0, 1.0]), [])


class NamingTests(unittest.TestCase):
    def test_lod_file_splits_into_base_and_level(self):
        self.assertEqual(pipeline.split_name("SM_Kurpark_Bench_LOD3.fbx"),
                         ("SM_Kurpark_Bench", 3))
        self.assertTrue(pipeline.is_lod_file("SM_Kurpark_Bench_LOD3.fbx"))

    def test_base_file_has_level_zero(self):
        self.assertEqual(pipeline.split_name("SM_Kurpark_Bench.fbx"),
                         ("SM_Kurpark_Bench", 0))
        self.assertFalse(pipeline.is_lod_file("SM_Kurpark_Bench.fbx"))

    def test_glb_lod_is_recognised_too(self):
        self.assertEqual(pipeline.split_name("SM_Meshy_Crate_lod2.glb"),
                         ("SM_Meshy_Crate", 2))

    def test_names_without_prefix_are_flagged(self):
        self.assertTrue(pipeline.name_warnings("Crate.glb"))

    def test_conforming_name_has_no_warning(self):
        self.assertEqual(pipeline.name_warnings("SM_Meshy_Crate_LOD1.glb"), [])


class TreeTests(unittest.TestCase):
    def test_destination_maps_export_tree_into_game_art(self):
        self.assertEqual(pipeline.destination_for("Props/Meshy"), "/Game/Art/Props/Meshy")
        self.assertEqual(pipeline.destination_for("Props\\Meshy"), "/Game/Art/Props/Meshy")
        self.assertEqual(pipeline.destination_for(""), "/Game/Art")

    def test_iter_importable_finds_fbx_and_glb_and_skips_other_files(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            write_minimal_glb(root / "Props" / "Meshy" / "SM_Meshy_Crate.glb")
            (root / "Enemies" / "Slice").mkdir(parents=True)
            (root / "Enemies" / "Slice" / "SM_Rat.fbx").write_bytes(b"fbx")
            (root / "Enemies" / "Slice" / "SM_Rat_LOD1.fbx").write_bytes(b"fbx")
            (root / "Props" / "sheet.png").write_bytes(b"png")

            entries = pipeline.iter_importable(str(root))
            names = [entry["relative"] for entry in entries]
            self.assertEqual(names, [
                "Enemies/Slice/SM_Rat.fbx",
                "Enemies/Slice/SM_Rat_LOD1.fbx",
                "Props/Meshy/SM_Meshy_Crate.glb",
            ])
            glb = entries[-1]
            self.assertEqual(glb["format"], "gltf")
            self.assertEqual(glb["destination"], "/Game/Art/Props/Meshy")
            self.assertEqual(glb["importScale"], 100.0)
            self.assertEqual(glb["assetName"], "SM_Meshy_Crate")

    def test_lod_only_and_base_only_filters(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "Heroes").mkdir()
            (root / "Heroes" / "SM_Leonidas.fbx").write_bytes(b"fbx")
            (root / "Heroes" / "SM_Leonidas_LOD1.fbx").write_bytes(b"fbx")

            lods = pipeline.iter_importable(str(root), lod_only=True)
            bases = pipeline.iter_importable(str(root), base_only=True)
            self.assertEqual([entry["relative"] for entry in lods],
                             ["Heroes/SM_Leonidas_LOD1.fbx"])
            self.assertEqual([entry["relative"] for entry in bases],
                             ["Heroes/SM_Leonidas.fbx"])

    def test_importer_uses_the_shared_rules(self):
        entry = (TOOLS / "import_assets.py").read_text(encoding="utf-8")
        helper = (TOOLS / "ue_import.py").read_text(encoding="utf-8")
        self.assertIn("import asset_pipeline as pipeline", entry)
        self.assertIn("import ue_import", entry)
        self.assertIn("pipeline.iter_importable", entry)
        # No extension check anywhere: the format comes from the shared table.
        self.assertNotIn('endswith(".fbx")', entry)
        self.assertNotIn('endswith(".glb")', entry)
        self.assertIn("pipeline.source_format", helper)
        self.assertIn("FbxImportUI", helper)
        self.assertIn("flatten_gltf", helper)

    def test_lod_import_and_attachment_accept_glb(self):
        for name in ("import_lods.py", "attach_asset_lods.py"):
            source = (TOOLS / name).read_text(encoding="utf-8")
            self.assertNotIn('endswith(".fbx")', source, name)
            self.assertIn("pipeline.", source, name)


class DeterministicPackagingTests(unittest.TestCase):
    """The release archives must depend only on payload names and content."""

    @staticmethod
    def _release_tree(root):
        (root / "Windows" / "WiesbadenSurvivors2" / "Content" / "Paks").mkdir(parents=True)
        (root / "Windows" / "WiesbadenSurvivors2.exe").write_bytes(b"launcher-bytes")
        (root / "Windows" / "WiesbadenSurvivors2" / "Content" / "Paks" / "global.utoc").write_bytes(b"pak-bytes")
        for name in packaging.RUNTIME_HELPERS:
            (root / name).write_bytes(b"helper: " + name.encode("ascii"))
        return sorted(path.relative_to(root).as_posix()
                      for path in root.rglob("*") if path.is_file())

    def test_archive_bytes_ignore_mtime_mode_and_input_order(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp) / "release"
            root.mkdir()
            files = self._release_tree(root)
            manifest = packaging.manifest_text(root, files)
            first = Path(tmp) / "first.zip"
            second = Path(tmp) / "second.zip"
            packaging.write_archive(first, root, files, packaging.RUNTIME_MANIFEST, manifest)

            # A fresh checkout/copy changes mtimes; that must not change the ZIP.
            time.sleep(0.05)
            for path in root.rglob("*"):
                if path.is_file():
                    os.utime(path, (1000000000, 1000000000))
            packaging.write_archive(second, root, list(reversed(files)),
                                    packaging.RUNTIME_MANIFEST, manifest)

            self.assertEqual(hashlib.sha256(first.read_bytes()).hexdigest(),
                             hashlib.sha256(second.read_bytes()).hexdigest())
            with zipfile.ZipFile(first) as one, zipfile.ZipFile(second) as two:
                self.assertEqual([info.filename for info in one.infolist()],
                                 [info.filename for info in two.infolist()])
                for info in one.infolist():
                    self.assertEqual(info.date_time, (1980, 1, 1, 0, 0, 0), info.filename)
                    self.assertEqual(info.create_system, 3, info.filename)
                    if info.filename.endswith("/"):
                        self.assertEqual(info.external_attr, (0o40755 << 16) | 0x10)
                    else:
                        self.assertEqual(info.external_attr, 0o100644 << 16)

    def test_staged_manifest_must_cover_every_payload_file(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp) / "release"
            root.mkdir()
            files = self._release_tree(root)
            (root / packaging.RUNTIME_MANIFEST).write_text(
                packaging.manifest_text(root, files), encoding="utf-8")
            self.assertEqual(packaging.verify_staged_manifest(root), len(files))

            lines = (root / packaging.RUNTIME_MANIFEST).read_text(encoding="utf-8").splitlines()
            (root / packaging.RUNTIME_MANIFEST).write_text(
                "\n".join(lines[:-1]) + "\n", encoding="utf-8")
            with self.assertRaises(SystemExit):
                packaging.verify_staged_manifest(root)

    def test_documented_artifacts_must_match_dist_files(self):
        with tempfile.TemporaryDirectory() as tmp:
            dist = Path(tmp) / "Dist"
            dist.mkdir()
            names = [item.name for item in packaging.archive_paths(dist)]
            names.append("WiesbadenSurvivors2-%s.sha256" % packaging.VERSION)
            rows = []
            for index, name in enumerate(names):
                artifact = dist / name
                artifact.write_bytes(b"artifact-%d" % index)
                rows.append("%s  %d  %s" % (
                    hashlib.sha256(artifact.read_bytes()).hexdigest().upper(),
                    artifact.stat().st_size, name))
            # The documented outer .sha256 is derived from the three archive
            # digests; mirror that on the fake Dist fixture.
            outer_lines = []
            for row, name in zip(rows[:3], names[:3]):
                outer_lines.append("%s *%s" % (row.split()[0], name))
            outer_raw = ("\n".join(outer_lines) + "\n").encode("ascii")
            (dist / names[-1]).write_bytes(outer_raw)
            rows[-1] = "%s  %d  %s" % (
                hashlib.sha256(outer_raw).hexdigest().upper(), len(outer_raw), names[-1])
            body = ("<!-- DIST_ARTIFACTS:BEGIN -->\n```text\n" + "\n".join(rows)
                    + "\n```\n<!-- DIST_ARTIFACTS:END -->\n")
            document = Path(tmp) / "README.md"
            document.write_text(body, encoding="utf-8")
            self.assertEqual(
                packaging.check_documented_artifacts(documents=[document], dist=dist), [])

            inline = [
                "- `Dist/%s` \u2014 %s bytes, SHA-256 `%s`" % (
                    name, format(int(row.split()[1]), ","), row.split()[0])
                for name, row in zip(names, rows)
            ]
            document.write_text(body + "\n" + "\n".join(inline) + "\n", encoding="utf-8")
            self.assertEqual(
                packaging.check_documented_artifacts(documents=[document], dist=dist), [])
            self.assertEqual(len(packaging.documented_inline_claims(document)), len(names))

            tampered_inline_hash = inline[0].replace(rows[0].split()[0], "1" * 64)
            document.write_text(body + "\n" + "\n".join([tampered_inline_hash] + inline[1:]) + "\n",
                                encoding="utf-8")
            problems = packaging.check_documented_artifacts(documents=[document], dist=dist)
            self.assertTrue(any("inline hash mismatch" in item for item in problems), problems)
            self.assertTrue(any(names[0] in item for item in problems), problems)

            size = int(rows[0].split()[1])
            wrong_inline_size = inline[0].replace(format(size, ","), format(size + 1, ","))
            document.write_text(body + "\n" + "\n".join([wrong_inline_size] + inline[1:]) + "\n",
                                encoding="utf-8")
            problems = packaging.check_documented_artifacts(documents=[document], dist=dist)
            self.assertTrue(any("inline byte size mismatch" in item for item in problems), problems)

            outside = body + "\n- `Dist/not-in-block.zip` \u2014 3 bytes, SHA-256 `%s`\n" % ("2" * 64)
            document.write_text(outside, encoding="utf-8")
            problems = packaging.check_documented_artifacts(documents=[document], dist=dist)
            self.assertTrue(any("not in the DIST_ARTIFACTS block" in item for item in problems),
                            problems)

            conflicting = outside + "- `Dist/not-in-block.zip` \u2014 3 bytes, SHA-256 `%s`\n" % ("3" * 64)
            document.write_text(conflicting, encoding="utf-8")
            with self.assertRaises(ValueError):
                packaging.documented_inline_claims(document)

            tampered_hash = body.replace(rows[0].split()[0], "0" * 64)
            document.write_text(tampered_hash, encoding="utf-8")
            problems = packaging.check_documented_artifacts(documents=[document], dist=dist)
            self.assertTrue(problems)
            self.assertIn(names[0], problems[0])
            self.assertIn("hash mismatch", problems[0])

            parts = rows[0].split()
            wrong_row = "%s  %d  %s" % (parts[0], int(parts[1]) + 1, parts[2])
            wrong_size = body.replace(rows[0], wrong_row)
            document.write_text(wrong_size, encoding="utf-8")
            problems = packaging.check_documented_artifacts(documents=[document], dist=dist)
            self.assertTrue(any("byte size mismatch" in item for item in problems), problems)

            # Release asset metadata can replace the local Dist files for the
            # hosted tag gate.  The outer .sha256 is reconstructed from the
            # three archive digests, just like the published files.
            document.write_text(body, encoding="utf-8")
            version = packaging.VERSION
            release_assets = [
                {"name": "WiesbadenSurvivors2-%s-Windows-x64.zip" % version,
                 "size": int(next(r for r in rows if r.endswith("WiesbadenSurvivors2-%s.zip" % version)).split()[1]),
                 "digest": "sha256:" + next(r for r in rows if r.endswith("WiesbadenSurvivors2-%s.zip" % version)).split()[0].lower()},
                {"name": "WiesbadenSurvivors2-%s-debug-symbols.zip" % version,
                 "size": int(next(r for r in rows if r.endswith("-debug-symbols.zip")).split()[1]),
                 "digest": "sha256:" + next(r for r in rows if r.endswith("-debug-symbols.zip")).split()[0].lower()},
                {"name": "WiesbadenSurvivors2-%s-engine-extras.zip" % version,
                 "size": int(next(r for r in rows if r.endswith("-engine-extras.zip")).split()[1]),
                 "digest": "sha256:" + next(r for r in rows if r.endswith("-engine-extras.zip")).split()[0].lower()},
            ]
            manifest = Path(tmp) / "release-assets.json"
            manifest.write_text(json.dumps({"assets": release_assets}), encoding="utf-8-sig")
            self.assertEqual(
                packaging.check_documented_artifacts(documents=[document], dist=dist,
                                                     asset_manifest=manifest), [])
            tampered = json.loads(manifest.read_text(encoding="utf-8-sig"))
            tampered["assets"][1]["size"] += 1
            manifest.write_text(json.dumps(tampered), encoding="utf-8-sig")
            problems = packaging.check_documented_artifacts(documents=[document], dist=dist,
                                                            asset_manifest=manifest)
            self.assertTrue(any("byte size mismatch" in item for item in problems), problems)
            missing_manifest = Path(tmp) / "missing.json"
            missing_manifest.write_text(json.dumps({"assets": release_assets[:1]}), encoding="utf-8-sig")
            problems = packaging.check_documented_artifacts(documents=[document], dist=dist,
                                                            asset_manifest=missing_manifest)
            self.assertTrue(any("missing in release manifest" in item for item in problems), problems)

    def test_manifest_and_outer_checksum_are_stable(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp) / "release"
            root.mkdir()
            files = self._release_tree(root)
            self.assertEqual(packaging.manifest_text(root, files),
                             packaging.manifest_text(root, list(reversed(files))))

            dist = Path(tmp) / "dist"
            dist.mkdir()
            archives = packaging.archive_paths(dist)
            for archive, payload, name in zip(
                    archives,
                    ([files[0]], [files[1]], [files[2]]),
                    (packaging.RUNTIME_MANIFEST, packaging.DEBUG_MANIFEST,
                     packaging.ENGINE_MANIFEST)):
                packaging.write_archive(
                    archive, root, payload, name,
                    packaging.manifest_text(root, payload))
            sidecar = dist / "outer.sha256"
            packaging.write_outer_sha(sidecar, archives)
            first = sidecar.read_bytes()
            packaging.write_outer_sha(sidecar, archives)
            self.assertEqual(first, sidecar.read_bytes())
            self.assertIn(archives[0].name.encode("ascii"), first)
            packaging.verify_outer_sha(sidecar, archives)


if __name__ == "__main__":
    unittest.main()
