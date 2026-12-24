#!/usr/bin/env python3
"""Read-only consistency check for the committed character evidence.

Run from the project root:

  python Tools/check_character_evidence.py

The check does not import Unreal and does not change files. It derives the
expected measurements from the test source and the import documentation, then
compares them with the import report, the automation report, the raw log, the
trace files, the screenshots and the documented hashes. The verifier therefore
does not hold a fourth copy of the measurements.
"""
from __future__ import annotations

import hashlib
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FAILURES: list[str] = []


def check(condition: bool, message: str) -> None:
    if not condition:
        FAILURES.append(message)


def read(relative: str) -> str:
    return (ROOT / relative).read_text(encoding="utf-8", errors="replace")


def number(value: float) -> str:
    return ("%.1f" % value).replace(".", ",")


def german_integer(value: int) -> str:
    return f"{value:,}".replace(",", ".")


def test_block(source: str, name: str) -> str:
    marker = f'TEXT("{name}"), TEXT("/Game/'
    start = source.find(marker)
    if start < 0:
        return ""
    next_block = source.find("\n\t\t{", start + 1)
    end = next_block if next_block >= 0 else source.find("\n\t};", start + 1)
    return source[start:end if end >= 0 else len(source)]


def test_expectations(source: str) -> dict[str, tuple[int, float, float, list[int]]]:
    result = {}
    for name in ("Jasmin", "Ulrike", "Henry"):
        block = test_block(source, name)
        bones = re.search(r"\),\s*(\d+),\s*TEXT\(\"[^\"]+\"\)", block)
        height = re.search(r"\},\s*\d+,\s*([\d.]+)f,\s*([\d.]+)f", block)
        lods = re.search(r"\{ (\d+), (\d+), (\d+) \}", block)
        if not (bones and height and lods):
            FAILURES.append(f"{name}: cannot derive test expectations")
            continue
        result[name] = (
            int(bones.group(1)),
            float(height.group(1)),
            float(height.group(2)),
            [int(lods.group(1)), int(lods.group(2)), int(lods.group(3))],
        )
    return result


CAST_ROWS = (("Sylvia", "Sylvia"), ("Denise McKay", "oe"), ("Marleen", "marleen"))
CLIP_LENGTH = 3.8333


def documented_cast(import_doc: str) -> dict[str, tuple[int, float, list[int]]]:
    """Read the three extra Meshy cast rows (Sylvia, Ö/oe, Marleen) from the doc."""
    result = {}
    for doc_name, key in CAST_ROWS:
        match = re.search(
            r"\|\s*" + re.escape(doc_name) + r"\s*\|\s*(\d+)\s*\|\s*([\d,]+) uu\s*\|\s*"
            r"([\d.]+) / ([\d.]+) / ([\d.]+)\s*\|",
            import_doc)
        if match:
            result[key] = (
                int(match.group(1)),
                float(match.group(2).replace(",", ".")),
                [int(value.replace(".", "")) for value in match.groups()[2:]],
            )
    return result


def documented_hash(import_doc: str, filename: str) -> tuple[str, str] | None:
    for occurrence in re.finditer(re.escape(filename), import_doc):
        window = import_doc[occurrence.end():occurrence.end() + 180]
        match = re.search(r"`([0-9a-f]{8})…([0-9a-f]{4,5})`", window)
        if match:
            return (match.group(1), match.group(2))
    return None


def main() -> int:
    # 1. Derive the expected numbers from the test source, not from a fourth copy.
    test_source = read("Source/WS2Gameplay/Private/WS2CharacterAssetTest.cpp")
    expected = test_expectations(test_source)
    if set(expected) != {"Jasmin", "Ulrike", "Henry"}:
        print("FAIL: could not parse the test expectations")
        return 1

    # 2. Repository-local import report.
    report_path = ROOT / "Saved/WS2/character_import.json"
    check(report_path.is_file(), "missing Saved/WS2/character_import.json")
    report = json.loads(report_path.read_text(encoding="utf-8"))
    check(report.get("staging") == "Art/Export/Invasion/Meshy",
          "import staging is not the repository Meshy folder")
    check(report.get("failed") == [], "import report contains failed entries")
    import_doc = read("Docs/Charakter-Import-20261210.md")
    cast = documented_cast(import_doc)
    check(set(cast) == {"Sylvia", "oe", "marleen"},
          "cast table is missing a documented row (Sylvia/Ö/Marleen)")
    characters = {entry["name"]: entry for entry in report.get("characters", [])}
    check(set(characters) == set(expected) | set(cast),
          "import report character set differs")
    for name, (bones, height, tolerance, lods) in expected.items():
        entry = characters.get(name, {})
        check(entry.get("bones") == bones, f"{name}: bone count in report differs")
        check(abs(entry.get("height_cm", 0.0) - height) <= tolerance,
              f"{name}: height_cm is not the tested asset height")
        check(entry.get("lods") == lods, f"{name}: LOD vertex counts differ")
        source = entry.get("source", "")
        check(bool(source) and not Path(source).is_absolute(),
              f"{name}: import source is absolute")
        check(Path(source).as_posix() == source and ".." not in Path(source).parts,
              f"{name}: import source is not a normalized repository path")
        check((ROOT / source).is_file(), f"{name}: repository source is missing")
        bounds = entry.get("bounds", {}).get("box_extent", [])
        check(len(bounds) == 3 and abs(bounds[2] * 2.0 - height) < 1e-6,
              f"{name}: bounds height and height_cm disagree")
        check(isinstance(entry.get("imported"), list) and entry["imported"],
              f"{name}: import report has no imported assets")
    for name, (bones, height, lods) in cast.items():
        entry = characters.get(name, {})
        check(entry.get("bones") == bones, f"{name}: bone count in report differs")
        check(height == 170.0, f"{name}: documented cast height is not 170 uu")
        check(abs(entry.get("height_cm", 0.0) - height) <= 0.5,
              f"{name}: height_cm is not the documented asset height")
        check(entry.get("lods") == lods, f"{name}: LOD vertex counts differ")
        source = entry.get("source", "")
        check(source == f"Art/Export/Invasion/Meshy/{name}/SK_{name}.fbx",
              f"{name}: cast source is not the Meshy FBX path")
        check(bool(source) and not Path(source).is_absolute(),
              f"{name}: import source is absolute")
        check(Path(source).as_posix() == source and ".." not in Path(source).parts,
              f"{name}: import source is not a normalized repository path")
        check((ROOT / source).is_file(), f"{name}: repository source is missing")
        bounds = entry.get("bounds", {}).get("box_extent", [])
        check(len(bounds) == 3 and abs(bounds[2] * 2.0 - height) < 1e-6,
              f"{name}: bounds height and height_cm disagree")
        check(isinstance(entry.get("imported"), list) and entry["imported"],
              f"{name}: import report has no imported assets")
    for name in sorted({"Jasmin", "Ulrike"} | set(cast)):
        timeline = characters.get(name, {}).get("clips", {}).get("timeline", {})
        check(timeline.get("asset") == f"/Game/Art/Invasion/Meshy/{name}/SK_{name}_Anim",
              f"{name}: 93-frame timeline clip is not recorded")
        check(abs(timeline.get("length", 0.0) - CLIP_LENGTH) < 0.001,
              f"{name}: timeline length is not 3.8333 s")

    # 3. The test still contains the strict assertions and the hard bone check.
    for needle in [
        "GetRefBonePose",
        "upperarm_r",
        "ArmBone != INDEX_NONE",
        "!Pose.GetRotation().Equals(Ref.GetRotation(), 0.01f)",
        "GetNumVertices(), Character.LODVertices[LOD]",
        "GetPlayLength() > 0.01f",
    ]:
        check(needle in test_source, f"test assertion/search missing: {needle}")
    check("if (ArmBone != INDEX_NONE)" not in test_source,
          "old silent upperarm_r guard is still present")

    # 4. The documentation carries the same values, the 0.01 s rule and the
    # runtime heights that are not part of the test source.
    check("0,01 s" in import_doc, "import documentation missing the 0.01 s rule")
    check("runtime_height_cm" in import_doc, "runtime_height_cm is not documented")
    check("genau fünf `HENRY PROOF clip=… rig=1`" in import_doc,
          "Henry proof count is not documented")
    check("blender -b --python Tools/bake_character_idle.py" in import_doc,
          "Blender reproduction command is not documented")
    runtime = re.search(r"Jasmin (\d+), Ulrike (\d+), Henry ([\d,]+)", import_doc)
    check(runtime is not None, "runtime heights are not documented")
    runtime_values = ({runtime.group(1), runtime.group(2), runtime.group(3)}
                      if runtime else set())
    check(runtime_values == {"126", "120", "58,6"},
          "documented runtime heights differ from 126/120/58,6")
    for name, (_, height, _, lods) in expected.items():
        check(number(height) in import_doc, f"{name}: asset height is not documented")
        table_row = " / ".join(german_integer(value) for value in lods)
        check(table_row in import_doc, f"{name}: LOD table row is not documented")

    # 5. No drive-letter paths in the import chain. Other release tooling may
    # contain machine-specific engine/install paths; character sources may not.
    for relative in [
        "Tools/import_characters_candidate.py",
        "Tools/import_character_idle.py",
        "Tools/bake_character_idle.py",
        "Saved/WS2/character_import.json",
        "Docs/Charakter-Import-20261210.md",
    ]:
        check(not re.search(r"[A-Za-z]:[\\/]", read(relative)),
              f"absolute drive path remains in {relative}")
    for path in (ROOT / "Tools").glob("*"):
        if path.suffix.lower() not in {".py", ".ps1", ".json", ".md"}:
            continue
        content = path.read_text(encoding="utf-8", errors="replace")
        if re.search(r"[A-Za-z]:[\\/].*(Staging|Candidate_v2|Idle_v3|WS2-Charakter)",
                     content):
            FAILURES.append(f"character staging path remains in {path.relative_to(ROOT)}")

    # 6. The FBX files match the hashes documented in the import documentation.
    for filename in (
        "Jasmin_Candidate_v2.fbx", "Ulrike_Candidate_v2.fbx",
        "Henry_Candidate_v2.fbx", "Jasmin_Idle_v3.fbx", "Ulrike_Idle_v3.fbx",
    ):
        path = ROOT / "Art/Export/Invasion/Meshy" / filename
        check(path.is_file(), f"missing FBX: {filename}")
        if not path.is_file():
            continue
        documented = documented_hash(import_doc, filename)
        check(documented is not None, f"{filename}: no documented SHA-256")
        if documented:
            actual = hashlib.sha256(path.read_bytes()).hexdigest()
            check(actual.startswith(documented[0]) and actual.endswith(documented[1]),
                  f"{filename}: SHA-256 differs from documentation")

    # 7. One CandidateAssets start/completion pair. Every startup smoke
    # diagnostic must predate both the test start and engine initialization.
    log = read("Evidence/character_asset_test_final.log")
    start_marker = ("LogAutomationController: Display: Test Started. "
                    "Name={CandidateAssets} Path={WS2.Characters.CandidateAssets}")
    complete_marker = ("LogAutomationController: Display: Test Completed. "
                       "Result={Success} Name={CandidateAssets} "
                       "Path={WS2.Characters.CandidateAssets}")
    lines = log.splitlines()
    starts = [index for index, line in enumerate(lines) if start_marker in line]
    completes = [index for index, line in enumerate(lines) if complete_marker in line]
    engine_init = [index for index, line in enumerate(lines)
                   if "LogEngine: Initializing Engine..." in line]
    check(len(starts) == 1, f"expected one CandidateAssets start, found {len(starts)}")
    check(len(completes) == 1,
          f"expected one CandidateAssets completion, found {len(completes)}")
    if starts and completes:
        check(starts[0] < completes[0], "CandidateAssets completion precedes start")
    check(bool(engine_init), "engine initialization marker missing from log")
    startup_errors = [index for index, line in enumerate(lines)
                      if "LogAutomationTest: Error: Condition failed" in line]
    check(len(startup_errors) == 16,
          f"expected 16 startup smoke diagnostics, found {len(startup_errors)}")
    if starts and startup_errors:
        check(max(startup_errors) < starts[0],
              "a startup diagnostic occurs after CandidateAssets started")
    if engine_init and startup_errors:
        check(max(startup_errors) < engine_init[0],
              "a startup diagnostic occurs after engine initialization")
    check(not any("Condition failed" in line for line in lines[starts[0]:]),
          "a bare Condition failed occurs inside CandidateAssets")

    # 8. The exported automation report contains only the green candidate test.
    automation = json.loads((ROOT / "Evidence/AutomationFinal/index.json").read_text(
        encoding="utf-8-sig"))
    check(automation.get("succeeded") == 1, "automation succeeded count is not 1")
    check(automation.get("failed") == 0, "automation failed count is not 0")
    tests = automation.get("tests", [])
    check(len(tests) == 1, f"automation report has {len(tests)} tests, expected 1")
    if tests:
        test = tests[0]
        check(test.get("fullTestPath") == "WS2.Characters.CandidateAssets",
              "automation report names a different test")
        check(test.get("state") == "Success", "automation test state is not Success")
        check(test.get("warnings") == 0, "automation test has warnings")
        check(test.get("errors") == 0, "automation test has errors")

    # 9. Build and trace counts from one run per file.
    check("Result: Succeeded" in read("Evidence/build_final.log"),
          "build evidence does not report Result: Succeeded")
    heroes = {
        "jasmin_front": "Jasmin_Front.png",
        "jasmin_quarter": "Jasmin_Quarter.png",
        "ulrike_front": "Ulrike_Front.png",
        "ulrike_quarter": "Ulrike_Quarter.png",
    }
    for view, saved_name in heroes.items():
        trace = read(f"Evidence/{view}_trace.log")
        check(trace.count("HERO RIG") == 1, f"{view}: expected one HERO RIG line")
        check("source=meshy" in trace, f"{view}: source=meshy missing")
        for relative in (f"Evidence/{view}_Final.png",
                         f"Saved/Screenshots/Characters/{saved_name}"):
            path = ROOT / relative
            check(path.is_file() and path.stat().st_size > 100_000,
                  f"{view}: screenshot missing or too small: {relative}")
    henry = read("Evidence/Henry_close_trace.log")
    check(henry.count("HENRY RIG") == 1, "Henry: expected one HENRY RIG line")
    check("bones=66" in henry, "Henry: bones=66 missing")
    check(henry.count("HENRY PROOF clip=") == 5,
          "Henry: expected five HENRY PROOF clip lines")
    check(henry.count("HENRY PROOF") == 5,
          "Henry: HENRY PROOF occurs outside the five clip lines")
    check(henry.count("HENRY SHOT") == 5,
          "Henry: expected five separate HENRY SHOT lines")
    for clip in ("Idle", "Walk", "Run", "Growl", "Lunge"):
        for relative in (f"Evidence/Henry_{clip}.png",
                         f"Saved/Screenshots/Characters/Henry_{clip}.png"):
            path = ROOT / relative
            check(path.is_file() and path.stat().st_size > 100_000,
                  f"Henry {clip}: screenshot missing or too small: {relative}")

    if FAILURES:
        print("FAIL")
        for failure in FAILURES:
            print(" -", failure)
        return 1
    print("PASS: character import, assertions, evidence, paths and traces agree")
    print(f"startup smoke diagnostics: {len(startup_errors)} "
          "(all before engine init and CandidateAssets)")
    print("measurements derived from the test source; hashes from the import doc")
    return 0


if __name__ == "__main__":
    sys.exit(main())
