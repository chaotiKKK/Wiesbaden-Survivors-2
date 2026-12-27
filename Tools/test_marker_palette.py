"""Automated guard for the shared ground-marker palette (WS2GroundMarkers).

All file lists, scan rules and detector thresholds come from one manifest:
``Config/WS2MarkerPalettePolicy.json``.  The UE automation test
``WS2.Visual.GroundMarkers.NoYellowAmber`` reads the same manifest, so the two
guards cannot drift apart.

Every source file below ``Source`` is scanned completely for yellow/amber
colour literals; only the intentional negative fixtures inside
``WS2GroundMarkerPaletteTest.cpp`` are excluded.  ``FLinearColor`` values are
treated as raw RGB (0..1), ``FColor`` bytes as byte/255 and hex strings as
sRGB bytes, matching ``WS2GroundMarkers::IsYellowAmber`` in C++.
"""
from __future__ import annotations

import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
POLICY_PATH = ROOT / "Config/WS2MarkerPalettePolicy.json"
POLICY = json.loads(POLICY_PATH.read_text(encoding="utf-8-sig"))


def hsv_of(rgb):
    red, green, blue = rgb
    high = max(rgb)
    low = min(rgb)
    delta = high - low
    if delta <= 1e-6:
        return 0.0, 0.0, high
    saturation = delta / high if high > 0.0 else 0.0
    if high == red:
        hue = 60.0 * (((green - blue) / delta) % 6.0)
    elif high == green:
        hue = 60.0 * (((blue - red) / delta) + 2.0)
    else:
        hue = 60.0 * (((red - green) / delta) + 4.0)
    if hue < 0.0:
        hue += 360.0
    return hue, saturation, high


def is_yellow_amber(rgb, policy=None):
    """Mirror WS2GroundMarkers::IsYellowAmber using the manifest thresholds."""
    detector = (policy or POLICY)["detector"]
    hue, saturation, value = hsv_of(rgb)
    return (
        value >= detector["min_value"]
        and saturation >= detector["min_saturation"]
        and detector["hue_min_degrees"] <= hue <= detector["hue_max_degrees"]
    )


def _rgb_from_linear_match(match):
    return tuple(float(match.group(index)) for index in (1, 2, 3))


def _rgb_from_byte_match(match):
    return tuple(int(match.group(index)) / 255.0 for index in (1, 2, 3))


def _rgb_from_hex_match(match):
    value = match.group(1)
    return tuple(int(value[index:index + 2], 16) / 255.0 for index in (0, 2, 4))


def _named_rgb(match, detector):
    name = match.group(1)
    values = detector["named_colors"].get(name)
    if values is None:
        return (1.0, 1.0, 0.0)
    return tuple(float(item) for item in values)


def yellow_literals(text, policy=None):
    """Return (offset, literal, hue, saturation, value) for yellow/amber literals."""
    active = policy or POLICY
    detector = active["detector"]
    patterns = (
        (detector["linear_pattern"], _rgb_from_linear_match),
        (detector["byte_pattern"], _rgb_from_byte_match),
        (detector["hex_pattern"], _rgb_from_hex_match),
        (detector["named_pattern"], lambda match: _named_rgb(match, detector)),
    )
    hits = []
    for pattern, converter in patterns:
        for match in re.finditer(pattern, text):
            rgb = converter(match)
            if is_yellow_amber(rgb, active):
                hue, saturation, value = hsv_of(rgb)
                hits.append((match.start(), match.group(0), hue, saturation, value))
    hits.sort(key=lambda item: item[0])
    return hits


def line_number(text, offset):
    return text.count("\n", 0, offset) + 1


def describe_hits(relative, text, hits):
    details = []
    for offset, literal, hue, saturation, value in hits:
        details.append("%s:%d %s (hue=%.1f sat=%.2f value=%.2f)" % (
            relative, line_number(text, offset), literal, hue, saturation, value))
    return "\n".join(details)


def read_source(relative, overrides=None):
    if overrides and relative in overrides:
        return overrides[relative]
    path = ROOT / relative
    return path.read_text(encoding="utf-8-sig", errors="replace")


def scan_project(policy=None, overrides=None):
    """Scan every configured root and strict file; return violation strings."""
    active = policy or POLICY
    scan = active["scan"]
    excluded = set(scan["excluded_files"])
    extensions = tuple(scan["extensions"])
    seen = set()
    violations = []

    def check(relative):
        if relative in excluded or relative in seen:
            return
        seen.add(relative)
        text = read_source(relative, overrides)
        hits = yellow_literals(text, active)
        if hits:
            violations.append(describe_hits(relative, text, hits))

    for root in scan["roots"]:
        for path in sorted((ROOT / root).rglob("*")):
            if path.suffix.lower() not in extensions or not path.is_file():
                continue
            check(path.relative_to(ROOT).as_posix())
    for relative in scan["strict_files"]:
        check(relative)
    return sorted(violations)


def matching_brace_end(text, open_index):
    depth = 0
    for index in range(open_index, len(text)):
        char = text[index]
        if char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
            if depth == 0:
                return index
    raise AssertionError("unbalanced braces in marker function block")


class MarkerPaletteTest(unittest.TestCase):
    def test_policy_declares_only_the_negative_fixture_exclusion(self):
        scan = POLICY["scan"]
        test_file = POLICY["palette"]["test_file"]
        self.assertEqual(
            scan["excluded_files"], [test_file],
            "only the palette test negative fixtures may be excluded",
        )
        self.assertTrue((ROOT / test_file).is_file(), "palette test file must exist")
        self.assertNotIn("allowlist", scan)
        self.assertNotIn("non_marker_allowlist", scan)
        self.assertNotIn("context_files", scan)

    def test_scan_extensions_cover_every_source_file(self):
        scan = POLICY["scan"]
        extensions = set(scan["extensions"])
        excluded = set(scan["excluded_files"])
        uncovered = sorted(
            path.relative_to(ROOT).as_posix()
            for path in (ROOT / "Source").rglob("*")
            if path.is_file()
            and path.suffix.lower() not in extensions
            and path.relative_to(ROOT).as_posix() not in excluded
        )
        self.assertEqual(
            uncovered, [],
            "policy extensions must cover every file below Source: %s" % uncovered,
        )

    def test_palette_table_has_no_yellow_amber_tone(self):
        palette = POLICY["palette"]
        header = read_source(palette["header"])
        enum_match = re.search(r"enum class EColor\s*:\s*uint8\s*\{(.*?)\};", header, re.S)
        self.assertIsNotNone(enum_match, "WS2GroundMarkers::EColor enum is missing")
        names = []
        for raw_line in enum_match.group(1).splitlines():
            name = raw_line.split("//", 1)[0].strip().rstrip(",").strip()
            if name:
                names.append(name)
        self.assertEqual(names[-1], "Count", "EColor::Count must close the enum")
        color_names = names[:-1]
        self.assertEqual(len(color_names), palette["entry_count"],
                         "palette enum must keep all configured entries")

        source = read_source(palette["source"])
        linear = re.compile(POLICY["detector"]["linear_pattern"])
        entries = linear.findall(source)
        self.assertEqual(len(entries), len(color_names),
                         "WS2GroundMarkers palette array must match EColor order and count")
        hits = yellow_literals(source)
        self.assertEqual(hits, [], "yellow/amber tone in WS2GroundMarkers palette:\n"
                         + describe_hits(palette["source"], source, hits))

    def test_detector_flags_old_marker_colours_and_accepts_new_ones(self):
        old_markers = (
            ("old stun ring", (1.00, 0.74, 0.06)),
            ("old stun spark", (1.00, 0.97, 0.66)),
            ("old Bresche fill", (1.00, 0.70, 0.22)),
            ("old Bresche pulse", (1.00, 0.94, 0.70)),
            ("old shooter role", (1.00, 0.72, 0.20)),
            ("old gold tier 4", (1.00, 0.74, 0.26)),
            ("old gold flow stage 3", (1.00, 0.86, 0.36)),
            ("old amber flow stage 2", (1.00, 0.62, 0.22)),
            ("old amber Kurhaus", (1.00, 0.72, 0.22)),
            ("old gold Thermalquelle", (1.00, 0.86, 0.38)),
        )
        for label, rgb in old_markers:
            with self.subTest(label=label):
                self.assertTrue(is_yellow_amber(rgb), "%s must be rejected" % label)

        accepted = (
            ("new stun ring", (0.35, 0.90, 1.00)),
            ("new Bresche fill", (0.93, 0.97, 1.00)),
            ("new shooter role", (0.48, 0.78, 1.00)),
            ("new EnemyAttack", (0.30, 1.00, 0.40)),
            ("burn ring orange-red", (1.00, 0.24, 0.03)),
            ("burn spark", (1.00, 0.48, 0.30)),
            ("burn glyph", (1.00, 0.52, 0.36)),
            ("mortar orange-red", (1.00, 0.32, 0.22)),
        )
        for label, rgb in accepted:
            with self.subTest(label=label):
                self.assertFalse(is_yellow_amber(rgb), "%s must be accepted" % label)

    def test_negative_probes_trigger_both_named_colours_and_literal_forms(self):
        probes = POLICY["negative_probes"]
        for probe in probes["named"]:
            with self.subTest(probe=probe):
                hits = yellow_literals(probe)
                self.assertTrue(hits, "named colour %s must be detected" % probe)
                self.assertIn(probe, hits[0][1])
        for key in ("linear", "byte", "hex"):
            with self.subTest(key=key):
                hits = yellow_literals(probes[key])
                self.assertTrue(hits, "%s probe must be detected" % key)
                self.assertIn(hits[0][1], probes[key])

    def test_formerly_exempt_file_and_helper_negative_fixture_turns_scan_red(self):
        probes = POLICY["negative_probes"]
        self.assertEqual(scan_project(), [], "clean project scan must be green")
        for relative in probes["formerly_exempt_files"]:
            with self.subTest(file=relative):
                self.assertEqual(yellow_literals(read_source(relative)), [])
                injected = read_source(relative) + "\n" + probes["helper"] + "\n"
                violations = scan_project(overrides={relative: injected})
                self.assertTrue(
                    any(item.startswith(relative + ":") for item in violations),
                    "injected helper yellow literal in %s was not rejected:\n%s"
                    % (relative, "\n".join(violations)))
                self.assertTrue(
                    "WS2MarkerPolicyProbe" in probes["helper"]
                    and "FLinearColor(1.00f, 0.85f, 0.25f, 1.f)" in probes["helper"])

    def test_named_colour_injection_turns_scan_red(self):
        probes = POLICY["negative_probes"]
        target = probes["formerly_exempt_files"][0]
        for probe in probes["named"]:
            with self.subTest(probe=probe):
                injected = read_source(target) + "\nstatic const auto WS2NamedProbe = %s;\n" % probe
                violations = scan_project(overrides={target: injected})
                self.assertTrue(
                    any(item.startswith(target + ":") for item in violations),
                    "injected %s in %s was not rejected:\n%s"
                    % (probe, target, "\n".join(violations)))

    def test_extension_probe_files_turn_scan_red(self):
        probes = POLICY["negative_probes"]
        for suffix, wrapper in ((".cs", "// %s\n"), (".xml", "<!-- %s -->\n")):
            candidates = sorted(
                path for path in (ROOT / "Source").rglob("*")
                if path.is_file() and path.suffix.lower() == suffix)
            self.assertTrue(candidates, "no Source %s file found" % suffix)
            target = candidates[0].relative_to(ROOT).as_posix()
            injected = read_source(target) + "\n" + (wrapper % probes["hex"])
            violations = scan_project(overrides={target: injected})
            self.assertTrue(
                any(item.startswith(target + ":") for item in violations),
                "injected hex probe in %s was not rejected:\n%s"
                % (target, "\n".join(violations)))

    def test_all_source_files_have_no_yellow_amber_literal(self):
        violations = scan_project()
        self.assertEqual(
            violations, [],
            "yellow/amber literal in scanned source files:\n" + "\n".join(violations))

    def test_crowd_marker_block_reads_only_from_palette(self):
        scan = POLICY["scan"]
        relative = scan["crowd_file"]
        text = read_source(relative)
        for old_name in scan["crowd_removed_tokens"]:
            self.assertNotIn(old_name, text,
                             "legacy local marker colour array %s must stay removed" % old_name)
        token = scan["crowd_marker_function"]
        start = text.find(token)
        self.assertNotEqual(start, -1, "EnsureEnemyStatusMeshes is missing")
        open_brace = text.find("{", start)
        close_brace = matching_brace_end(text, open_brace)
        block = text[open_brace:close_brace + 1]
        hits = yellow_literals(block)
        self.assertEqual(hits, [], "yellow/amber literal in EnsureEnemyStatusMeshes:\n"
                         + describe_hits(relative, text, hits))
        for needle in scan["crowd_required_needles"]:
            self.assertIn(needle, block, "Crowd marker block must read %s" % needle)

    def test_marker_sources_read_the_shared_palette(self):
        expectations = POLICY["scan"]["palette_expectations"]
        for relative, needles in expectations.items():
            text = read_source(relative)
            for needle in needles:
                with self.subTest(file=relative, needle=needle):
                    self.assertIn(needle, text)



if __name__ == "__main__":
    unittest.main()
