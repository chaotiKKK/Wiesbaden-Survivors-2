#!/usr/bin/env python3
"""Read-only consistency check for the committed character evidence.

Run from the project root:

  python Tools/check_character_evidence.py

The check does not import Unreal and does not change files. It verifies the
import report, the exact assertions in the candidate test, the automation
report, the trace counts, the screenshot files and the repository-local import
paths. It also proves that the startup smoke-test diagnostics in the raw UE log
occur before the CandidateAssets test starts.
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


EXPECTED = {
    "Jasmin": (170.0, 126.0, [15408, 5208, 2946]),
    "Ulrike": (170.0, 120.0, [15480, 5203, 2998]),
    "Henry": (58.6, 58.6, [12559, 4393, 2527]),
}

HASHES = {
    "Art/Export/Invasion/Meshy/Jasmin_Candidate_v2.fbx":
        "99dd4fa741b83bb69b5d762b60c1dbd1573f83539b23265fecb178d391a4715b",
    "Art/Export/Invasion/Meshy/Ulrike_Candidate_v2.fbx":
        "2f3fc0277ace17754973ac6b62bcd464e58d2a39955ea3ead52d0d7f1a97a87c",
    "Art/Export/Invasion/Meshy/Henry_Candidate_v2.fbx":
        "5998bb05cfcc642f90dbe981f3655b6b1b65c77cfacf4af6c7267915411324a8",
    "Art/Export/Invasion/Meshy/Jasmin_Idle_v3.fbx":
        "3d05ec9848d19f8d660a6a8ae0883ce30544c2f947a51325e6c8b8f98e6bd21f",
    "Art/Export/Invasion/Meshy/Ulrike_Idle_v3.fbx":
        "e6543cecc5dab29c0a3acd0cfed7359bb8ec73f073763d3a228a7d93eea638ea",
}

IMPORT_FILES = [
    "Tools/import_characters_candidate.py",
    "Tools/import_character_idle.py",
    "Tools/bake_character_idle.py",
    "Saved/WS2/character_import.json",
    "Docs/Charakter-Import-20261210.md",
]


def main() -> int:
    # 1. Repository-local import report.
    report_path = ROOT / "Saved/WS2/character_import.json"
    check(report_path.is_file(), "missing Saved/WS2/character_import.json")
    report = json.loads(report_path.read_text(encoding="utf-8"))
    check(report.get("staging") == "Art/Export/Invasion/Meshy",
          "import staging is not the repository Meshy folder")
    check(report.get("failed") == [], "import report contains failed entries")
    characters = {entry["name"]: entry for entry in report.get("characters", [])}
    check(set(characters) == set(EXPECTED), "import report character set differs")
    for name, (height, runtime_height, lods) in EXPECTED.items():
        entry = characters.get(name, {})
        check(entry.get("height_cm") == height,
              f"{name}: height_cm is not the asset height {height}")
        check(entry.get("runtime_height_cm") == runtime_height,
              f"{name}: runtime_height_cm differs")
        check(entry.get("lods") == lods, f"{name}: LOD vertex counts differ")
        check(entry.get("bones") == (66 if name == "Henry" else 29),
              f"{name}: bone count in import report differs")
        source = entry.get("source", "")
        check(bool(source) and not Path(source).is_absolute(),
              f"{name}: import source is absolute")
        check((ROOT / source).is_file(), f"{name}: repository source is missing")
        check(Path(source).as_posix() == source and ".." not in Path(source).parts,
              f"{name}: import source is not a normalized repository path")
        bounds = entry.get("bounds", {}).get("box_extent", [])
        check(len(bounds) == 3 and abs(bounds[2] * 2.0 - height) < 1e-6,
              f"{name}: bounds height and height_cm disagree")
        check(isinstance(entry.get("imported"), list) and entry["imported"],
              f"{name}: import report has no imported assets")

    # 2. The test still contains the exact, strict assertions.
    test_source = read("Source/WS2Gameplay/Private/WS2CharacterAssetTest.cpp")
    for needle in [
        '29, TEXT("hand_r")',
        '66, TEXT("head")',
        "170.f, 1.f",
        "58.6f, 0.5f",
        "{ 15408, 5208, 2946 }",
        "{ 15480, 5203, 2998 }",
        "{ 12559, 4393, 2527 }",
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

    # 3. The documentation carries the same measured values and the 0.01 s rule.
    import_doc = read("Docs/Charakter-Import-20261210.md")
    for needle in [
        "0,01 s",
        "15.408 / 5.208 / 2.946",
        "15.480 / 5.203 / 2.998",
        "12.559 / 4.393 / 2.527",
        "170/170/58,6",
        "runtime_height_cm",
        "genau fünf `HENRY PROOF clip=… rig=1`",
        "blender -b --python Tools/bake_character_idle.py",
    ]:
        check(needle in import_doc, f"import documentation missing: {needle}")

    # 4. No drive-letter paths in the import chain. Other release tooling may
    # contain machine-specific engine/install paths; character sources may not.
    for relative in IMPORT_FILES:
        content = read(relative)
        check(not re.search(r"[A-Za-z]:[\\/]", content),
              f"absolute drive path remains in {relative}")
    for path in (ROOT / "Tools").glob("*"):
        if path.suffix.lower() not in {".py", ".ps1", ".json", ".md"}:
            continue
        content = path.read_text(encoding="utf-8", errors="replace")
        if re.search(r"[A-Za-z]:[\\/].*(Staging|Candidate_v2|Idle_v3|WS2-Charakter)",
                     content):
            FAILURES.append(f"character staging path remains in {path.relative_to(ROOT)}")

    # 5. The source and baked FBX files match the documented SHA-256 values.
    for relative, digest in HASHES.items():
        path = ROOT / relative
        check(path.is_file(), f"missing FBX: {relative}")
        if path.is_file():
            check(hashlib.sha256(path.read_bytes()).hexdigest() == digest,
                  f"SHA-256 differs: {relative}")

    # 6. The log has exactly one CandidateAssets start/completion pair. The
    # 16 startup smoke diagnostics must all precede the test start.
    log = read("Evidence/character_asset_test_final.log")
    start_marker = ("LogAutomationController: Display: Test Started. "
                    "Name={CandidateAssets} Path={WS2.Characters.CandidateAssets}")
    complete_marker = ("LogAutomationController: Display: Test Completed. "
                       "Result={Success} Name={CandidateAssets} "
                       "Path={WS2.Characters.CandidateAssets}")
    lines = log.splitlines()
    starts = [index for index, line in enumerate(lines) if start_marker in line]
    completes = [index for index, line in enumerate(lines) if complete_marker in line]
    check(len(starts) == 1, f"expected one CandidateAssets start, found {len(starts)}")
    check(len(completes) == 1, f"expected one CandidateAssets completion, found {len(completes)}")
    if starts and completes:
        check(starts[0] < completes[0], "CandidateAssets completion precedes start")
    startup_errors = [index for index, line in enumerate(lines)
                      if "LogAutomationTest: Error: Condition failed" in line]
    check(len(startup_errors) == 16,
          f"expected 16 startup smoke diagnostics, found {len(startup_errors)}")
    if starts and startup_errors:
        check(max(startup_errors) < starts[0],
              "a startup diagnostic occurs after CandidateAssets started")
        check(not any(index > starts[0] for index in startup_errors),
              "a bare Condition failed occurs inside CandidateAssets")
    check("LogEngine: Initializing Engine..." in log,
          "engine initialization marker missing from log")

    # 7. The exported automation report contains only the green candidate test.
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

    # 8. Build and trace counts from one run per file.
    check("Result: Succeeded" in read("Evidence/build_final.log"),
          "build evidence does not report Result: Succeeded")
    for view in ("jasmin_front", "jasmin_quarter", "ulrike_front", "ulrike_quarter"):
        trace = read(f"Evidence/{view}_trace.log")
        check(trace.count("HERO RIG") == 1, f"{view}: expected one HERO RIG line")
        check("source=meshy" in trace, f"{view}: source=meshy missing")
        screenshot = ROOT / f"Evidence/{view}_Final.png"
        check(screenshot.is_file() and screenshot.stat().st_size > 100_000,
              f"{view}: proof screenshot is missing or too small")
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
        evidence_shot = ROOT / f"Evidence/Henry_{clip}.png"
        saved_shot = ROOT / f"Saved/Screenshots/Characters/Henry_{clip}.png"
        check(evidence_shot.is_file() and evidence_shot.stat().st_size > 100_000,
              f"Henry {clip} screenshot is missing or too small")
        check(saved_shot.is_file() and saved_shot.stat().st_size > 100_000,
              f"Henry {clip} saved screenshot is missing or too small")

    if FAILURES:
        print("FAIL")
        for failure in FAILURES:
            print(" -", failure)
        return 1
    print("PASS: character import, assertions, evidence, paths and traces agree")
    print(f"startup smoke diagnostics: {len(startup_errors)} (all before CandidateAssets)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
