"""Automated guard for the shared ground-marker palette (WS2GroundMarkers).

The tests fail when a yellow, gold or amber tone appears in the palette or in a
marker, line, ring or cue source.  They also fail when a marker source stops
reading its colours from WS2GroundMarkers instead of keeping local literals.

``FLinearColor`` values are treated as raw RGB (0..1) and ``FColor`` bytes as
byte/255; this matches ``WS2GroundMarkers::IsYellowAmber`` in C++.  Hex tints
are checked as sRGB bytes.
"""
from __future__ import annotations

import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PALETTE_HEADER = ROOT / 'Source/WS2Core/Public/WS2GroundMarkers.h'
PALETTE_SOURCE = ROOT / 'Source/WS2Core/Private/WS2GroundMarkers.cpp'

LINEAR_RE = re.compile(
    r'FLinearColor\s*\(\s*([-+]?(?:\d+\.?\d*|\.\d+))f?\s*,\s*'
    r'([-+]?(?:\d+\.?\d*|\.\d+))f?\s*,\s*'
    r'([-+]?(?:\d+\.?\d*|\.\d+))f?')
BYTE_RE = re.compile(r'\bFColor\s*\(\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)')
HEX_RE = re.compile(r'#([0-9A-Fa-f]{6})\b')
NAMED_RE = re.compile(r'\b(FLinearColor|FColor)::(Yellow|Orange|Gold)\b')


def _rgb_from_named_match(match):
    name = match.group(2)
    if name == 'Yellow':
        return (1.0, 1.0, 0.0)
    if name == 'Orange':
        return (1.0, 165.0 / 255.0, 0.0)
    return (1.0, 0.843137, 0.0)

# Files that belong to the ground/target marker system and must contain no
# yellow/amber colour literal at all.  The palette source itself is included so
# the table is checked too.
STRICT_MARKER_FILES = (
    'Source/WS2Core/Private/WS2GroundMarkers.cpp',
    'Source/WS2Core/Private/WS2CombatFeel.cpp',
    'Source/WS2Core/Private/WS2DangerLanguage.cpp',
    'Source/WS2Core/Private/WS2CoopSignals.cpp',
    'Source/WS2Core/Private/WS2UpgradeFeel.cpp',
    'Source/WS2Core/Private/WS2BossSignatures.cpp',
    'Source/WS2Core/Private/WS2FlowFeel.cpp',
    'Source/WS2Gameplay/Private/WS2EnemyRoleMarker.cpp',
    'Source/WS2Gameplay/Private/WS2StageOneFeelTest.cpp',
    'Source/WS2Gameplay/Private/WS2HeroAbility.cpp',
    'Source/WS2Gameplay/Private/WS2PlayerEvade.cpp',
    'Source/WS2Gameplay/Private/WS2DangerRender.cpp',
    'Source/WS2Gameplay/Private/WS2EnemyMeleeRender.cpp',
    'Content/Data/fusion_recipes.json',
)

# Sources that also hold deliberate non-marker colours (enemy thermal skin,
# boss fallback material, hit sparks, hero body colour, menu highlight and
# boss defeat VFX fragments).  The marker block/functions are scanned strictly
# and every remaining line with a marker keyword must stay free of yellow.
CONTEXT_FILES = {
    'Source/WS2Gameplay/Private/WS2Crowd.cpp': (
        r'(?i)(marker|ring|bresche|status|glyph|spark|shield|danger|telegraph|'
        r'warning|target|aura|cue|signal|emblem|zone|arrow|upgrade|flow|role|'
        r'corewhite|shotcore)'),
    'Source/WS2Gameplay/Private/WS2PlayerPawn.cpp': (
        r'(?i)(marker|ring|bresche|status|glyph|spark|shield|danger|telegraph|'
        r'warning|target|aura|cue|signal|emblem|zone|arrow|upgrade|flow|role|'
        r'corewhite|shotcore)'),
    'Source/WS2Gameplay/Private/WS2BossDefeatRender.cpp': r'(?i)(ring|marker|bresche|status|glyph|shield|target|aura)',
}

# Non-gameplay Slate menu highlight inside PlayerController.cpp.  The whole
# controller is scanned strictly except for this one Slate border brush.
PLAYER_CONTROLLER = 'Source/WS2Gameplay/Private/WS2PlayerController.cpp'
PLAYER_CONTROLLER_EXEMPT_CONTEXT = 'BorderBackgroundColor_Lambda'

# Deliberate non-marker colours (UI themes, menus, arena lamps, weapon skins,
# enemy thermal skin, defeat VFX fragments, data fallback and the Slate menu
# highlight).  Every other source file must stay free of yellow/amber literals,
# so a new gameplay file cannot bring a yellow marker tone back unnoticed.
NON_MARKER_SOURCE_ALLOWLIST = {
    'Source/WS2Core/Private/WS2ArenaAtmosphere.cpp',
    'Source/WS2Core/Private/WS2Data.cpp',
    'Source/WS2Gameplay/Private/WS2Arena.cpp',
    'Source/WS2Gameplay/Private/WS2ArenaBrandmauer.cpp',
    'Source/WS2Gameplay/Private/WS2BossDefeatRender.cpp',
    'Source/WS2Gameplay/Private/WS2BrandmauerFactions.cpp',
    'Source/WS2Gameplay/Private/WS2BrandmauerScreen.cpp',
    'Source/WS2Gameplay/Private/WS2Crowd.cpp',
    'Source/WS2Gameplay/Private/WS2FriendlyProjectileRender.cpp',
    'Source/WS2Gameplay/Private/WS2PlayerController.cpp',
    'Source/WS2Gameplay/Private/WS2PlayerPawn.cpp',
    'Source/WS2Gameplay/Private/WS2TitleInvasionAlpha.cpp',
    'Source/WS2Gameplay/Private/WS2TitleMenu.cpp',
    'Source/WS2Gameplay/Private/WS2WeaponVisualProfile.cpp',
    'Source/WS2UI/Private/SWS2FocusButton.cpp',
    'Source/WS2UI/Private/WS2Hud.cpp',
    'Source/WS2UI/Private/WS2InterfaceStyle.cpp',
}


def read_source(relative):
    path = ROOT / relative
    return path.read_text(encoding='utf-8-sig', errors='replace')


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


def is_yellow_amber(rgb):
    """Mirror WS2GroundMarkers::IsYellowAmber: value>=0.40, sat>=0.25, hue 18..70."""
    hue, saturation, value = hsv_of(rgb)
    return value >= 0.40 and saturation >= 0.25 and 18.0 <= hue <= 70.0


def _rgb_from_linear_match(match):
    return tuple(float(match.group(index)) for index in (1, 2, 3))


def _rgb_from_byte_match(match):
    return tuple(int(match.group(index)) / 255.0 for index in (1, 2, 3))


def _rgb_from_hex_match(match):
    value = match.group(1)
    return tuple(int(value[index:index + 2], 16) / 255.0 for index in (0, 2, 4))


def yellow_literals(text):
    """Return (offset, literal, hue, saturation, value) for yellow/amber literals."""
    hits = []
    for pattern, converter in (
        (LINEAR_RE, _rgb_from_linear_match),
        (BYTE_RE, _rgb_from_byte_match),
        (HEX_RE, _rgb_from_hex_match),
        (NAMED_RE, _rgb_from_named_match),
    ):
        for match in pattern.finditer(text):
            rgb = converter(match)
            if is_yellow_amber(rgb):
                hue, saturation, value = hsv_of(rgb)
                hits.append((match.start(), match.group(0), hue, saturation, value))
    hits.sort(key=lambda item: item[0])
    return hits


def line_number(text, offset):
    return text.count('\n', 0, offset) + 1


def describe_hits(relative, text, hits):
    details = []
    for offset, literal, hue, saturation, value in hits:
        details.append('%s:%d %s (hue=%.1f sat=%.2f value=%.2f)' % (
            relative, line_number(text, offset), literal, hue, saturation, value))
    return '\n'.join(details)


def matching_brace_end(text, open_index):
    depth = 0
    for index in range(open_index, len(text)):
        char = text[index]
        if char == '{':
            depth += 1
        elif char == '}':
            depth -= 1
            if depth == 0:
                return index
    raise AssertionError('unbalanced braces in marker function block')


class MarkerPaletteTest(unittest.TestCase):
    def test_palette_table_has_no_yellow_amber_tone(self):
        header = read_source('Source/WS2Core/Public/WS2GroundMarkers.h')
        enum_match = re.search(r'enum class EColor\s*:\s*uint8\s*\{(.*?)\};', header, re.S)
        self.assertIsNotNone(enum_match, 'WS2GroundMarkers::EColor enum is missing')
        names = []
        for raw_line in enum_match.group(1).splitlines():
            name = raw_line.split('//', 1)[0].strip().rstrip(',').strip()
            if name:
                names.append(name)
        self.assertEqual(names[-1], 'Count', 'EColor::Count must close the enum')
        color_names = names[:-1]
        self.assertEqual(len(color_names), 74, 'palette enum must keep all 74 entries')

        source = read_source('Source/WS2Core/Private/WS2GroundMarkers.cpp')
        entries = LINEAR_RE.findall(source)
        self.assertEqual(len(entries), len(color_names),
                         'WS2GroundMarkers palette array must match EColor order and count')
        hits = yellow_literals(source)
        self.assertEqual(hits, [], 'yellow/amber tone in WS2GroundMarkers palette:\n'
                         + describe_hits('Source/WS2Core/Private/WS2GroundMarkers.cpp', source, hits))

    def test_detector_flags_old_marker_colours_and_accepts_new_ones(self):
        old_markers = (
            ('old stun ring', (1.00, 0.74, 0.06)),
            ('old stun spark', (1.00, 0.97, 0.66)),
            ('old Bresche fill', (1.00, 0.70, 0.22)),
            ('old Bresche pulse', (1.00, 0.94, 0.70)),
            ('old shooter role', (1.00, 0.72, 0.20)),
            ('old gold tier 4', (1.00, 0.74, 0.26)),
            ('old gold flow stage 3', (1.00, 0.86, 0.36)),
            ('old amber flow stage 2', (1.00, 0.62, 0.22)),
            ('old amber Kurhaus', (1.00, 0.72, 0.22)),
            ('old gold Thermalquelle', (1.00, 0.86, 0.38)),
        )
        for label, rgb in old_markers:
            with self.subTest(label=label):
                self.assertTrue(is_yellow_amber(rgb), '%s must be rejected' % label)

        accepted = (
            ('new stun ring', (0.35, 0.90, 1.00)),
            ('new Bresche fill', (0.93, 0.97, 1.00)),
            ('new shooter role', (0.48, 0.78, 1.00)),
            ('new EnemyAttack', (0.30, 1.00, 0.40)),
            ('burn ring orange-red', (1.00, 0.24, 0.03)),
            ('burn spark', (1.00, 0.48, 0.30)),
            ('burn glyph', (1.00, 0.52, 0.36)),
            ('mortar orange-red', (1.00, 0.32, 0.22)),
        )
        for label, rgb in accepted:
            with self.subTest(label=label):
                self.assertFalse(is_yellow_amber(rgb), '%s must be accepted' % label)
        self.assertTrue(yellow_literals('FLinearColor::Yellow'), 'named Yellow must be detected')
        self.assertTrue(yellow_literals('FColor::Orange'), 'named Orange must be detected')
        self.assertTrue(yellow_literals('FLinearColor::Gold'), 'named Gold must be detected')

    def test_marker_sources_have_no_yellow_amber_literal(self):
        for relative in STRICT_MARKER_FILES:
            with self.subTest(file=relative):
                text = read_source(relative)
                hits = yellow_literals(text)
                self.assertEqual(
                    hits, [],
                    'yellow/amber marker colour literal found:\n' + describe_hits(relative, text, hits))

    def test_crowd_marker_block_reads_only_from_palette(self):
        relative = 'Source/WS2Gameplay/Private/WS2Crowd.cpp'
        text = read_source(relative)
        for old_name in ('RingColors', 'SparkColors', 'GlyphColors'):
            self.assertNotIn(old_name, text,
                             'legacy local marker colour array %s must stay removed' % old_name)
        token = 'void AWS2Crowd::EnsureEnemyStatusMeshes()'
        start = text.find(token)
        self.assertNotEqual(start, -1, 'EnsureEnemyStatusMeshes is missing')
        open_brace = text.find('{', start)
        close_brace = matching_brace_end(text, open_brace)
        block = text[open_brace:close_brace + 1]
        hits = yellow_literals(block)
        self.assertEqual(hits, [], 'yellow/amber literal in EnsureEnemyStatusMeshes:\n'
                         + describe_hits(relative, text, hits))
        for needle in (
            'WS2GroundMarkers::StatusRing(Type)',
            'WS2GroundMarkers::StatusSpark(Type)',
            'WS2GroundMarkers::StatusGlyph(Type)',
            'WS2GroundMarkers::EColor::BrescheTrack',
            'WS2GroundMarkers::EColor::BrescheFill',
            'WS2GroundMarkers::EColor::BreschePulse',
            'WS2GroundMarkers::EColor::BossShieldDark',
            'WS2GroundMarkers::EColor::BossShieldSpark',
        ):
            self.assertIn(needle, block, 'Crowd marker block must read %s' % needle)

    def test_context_sources_only_keep_non_marker_colours(self):
        for relative, keyword_pattern in CONTEXT_FILES.items():
            text = read_source(relative)
            keyword_re = re.compile(keyword_pattern)
            lines = text.splitlines()
            hits = yellow_literals(text)
            for offset, literal, hue, saturation, value in hits:
                number = line_number(text, offset)
                line = lines[number - 1]
                if relative == 'Source/WS2Gameplay/Private/WS2Crowd.cpp':
                    token = 'void AWS2Crowd::EnsureEnemyStatusMeshes()'
                    start = text.find(token)
                    open_brace = text.find('{', start)
                    close_brace = matching_brace_end(text, open_brace)
                    if open_brace <= offset <= close_brace:
                        self.fail('yellow/amber literal in EnsureEnemyStatusMeshes: '
                                  '%s:%d %s' % (relative, number, literal))
                self.assertIsNone(
                    keyword_re.search(line),
                    'yellow/amber marker keyword colour in %s:%d: %s (%s)' % (
                        relative, number, line.strip(), literal))

    def test_player_controller_has_no_yellow_marker_or_cue_literal(self):
        text = read_source(PLAYER_CONTROLLER)
        lines = text.splitlines()
        hits = yellow_literals(text)
        unexpected = []
        for offset, literal, hue, saturation, value in hits:
            number = line_number(text, offset)
            line = lines[number - 1]
            context = '\n'.join(lines[max(0, number - 4):number])
            if 'FLinearColor::Transparent' in line and PLAYER_CONTROLLER_EXEMPT_CONTEXT in context:
                continue
            unexpected.append('%s:%d %s' % (PLAYER_CONTROLLER, number, literal))
        self.assertEqual(
            unexpected, [],
            'yellow/amber marker or cue literal in PlayerController: ' + ', '.join(unexpected))

    def test_marker_sources_read_the_shared_palette(self):
        expectations = {
            'Source/WS2Gameplay/Private/WS2Crowd.cpp': (
                'WS2GroundMarkers.h', 'WS2GroundMarkers::StatusRing',
                'WS2GroundMarkers::StatusSpark', 'WS2GroundMarkers::StatusGlyph',
                'WS2GroundMarkers::EColor::BrescheFill',
                'WS2GroundMarkers::EColor::CoreWhite'),
            'Source/WS2Gameplay/Private/WS2EnemyRoleMarker.cpp': (
                'WS2GroundMarkers.h', 'EColor::RoleShooter', 'EColor::RoleSpitter',
                'EColor::RoleMortar', 'EColor::RoleHealer', 'EColor::RoleSummoner'),
            'Source/WS2Gameplay/Private/WS2StageOneFeelTest.cpp': (
                'WS2GroundMarkers.h', 'EColor::FlowStage1', 'EColor::FlowStage2',
                'EColor::FlowStage3'),
            'Source/WS2Core/Private/WS2CombatFeel.cpp': (
                'WS2GroundMarkers.h', 'EColor::EliteAura', 'EColor::EnemyAttack',
                'EColor::BossAttack', 'EColor::StatusStunRing', 'EColor::BrescheFill',
                'EColor::RefHazardPoison'),
            'Source/WS2Core/Private/WS2DangerLanguage.cpp': (
                'WS2GroundMarkers.h', 'EColor::EnemyAttack', 'EColor::BossAttack'),
            'Source/WS2Gameplay/Private/WS2DangerRender.cpp': (
                'WS2GroundMarkers.h', 'EColor::CoreWhite'),
            'Source/WS2Gameplay/Private/WS2EnemyMeleeRender.cpp': (
                'WS2GroundMarkers.h', 'EColor::CoreWhite'),
            'Source/WS2Gameplay/Private/WS2BossDefeatRender.cpp': (
                'WS2GroundMarkers.h', 'EColor::CoreWhite'),
            'Source/WS2Core/Private/WS2CoopSignals.cpp': (
                'WS2GroundMarkers.h', 'EColor::CoopDown', 'EColor::CoopRevive',
                'EColor::CoopReady', 'EColor::CoopSlap', 'EColor::CoopAbility',
                'EColor::CoopZugabeReady', 'EColor::CoopZugabe', 'EColor::CoopEvade',
                'EColor::CoopSlot1', 'EColor::CoopSlot4'),
            'Source/WS2Core/Private/WS2UpgradeFeel.cpp': (
                'WS2GroundMarkers.h', 'EColor::UpgradeTier1', 'EColor::UpgradeTier4',
                'EColor::UpgradeTier5', 'EColor::UpgradeFusionFallback'),
            'Source/WS2Core/Private/WS2BossSignatures.cpp': (
                'WS2GroundMarkers.h', 'EColor::BossSigKurhaus', 'EColor::BossSigNerobahn',
                'EColor::BossSigKochbrunnen', 'EColor::BossSigRogueki',
                'EColor::BossSigBergbahn', 'EColor::BossSigSirenkollektiv',
                'EColor::BossSigThermalquelle', 'EColor::BossSigMarktturm'),
            'Source/WS2Core/Private/WS2FlowFeel.cpp': (
                'WS2GroundMarkers.h', 'EColor::FlowStage1', 'EColor::FlowStage2',
                'EColor::FlowStage3'),
            'Source/WS2Gameplay/Private/WS2PlayerController.cpp': (
                'WS2GroundMarkers.h', 'EColor::RefProjectile',
                'EColor::StatusPoisonSpark', 'EColor::CoreWhite', 'EColor::CoopEvade'),
        }
        for relative, needles in expectations.items():
            text = read_source(relative)
            for needle in needles:
                with self.subTest(file=relative, needle=needle):
                    self.assertIn(needle, text)

    def test_only_allowlisted_non_marker_sources_keep_warm_literals(self):
        offenders = []
        for path in sorted((ROOT / 'Source').rglob('*')):
            if path.suffix.lower() not in ('.cpp', '.h', '.hpp', '.inl'):
                continue
            relative = path.relative_to(ROOT).as_posix()
            if relative == 'Source/WS2Gameplay/Private/WS2GroundMarkerPaletteTest.cpp':
                continue  # intentional negative fixtures that prove the detector rejects amber
            if relative in NON_MARKER_SOURCE_ALLOWLIST:
                continue
            text = path.read_text(encoding='utf-8-sig', errors='replace')
            hits = yellow_literals(text)
            if hits:
                offenders.append(describe_hits(relative, text, hits))
        self.assertEqual(
            offenders, [],
            'yellow/amber literal outside the non-marker allowlist:\n' + '\n'.join(offenders))

    def test_allowlist_does_not_hide_strict_marker_files(self):
        overlap = sorted(set(STRICT_MARKER_FILES) & NON_MARKER_SOURCE_ALLOWLIST)
        self.assertEqual(overlap, [], 'strict marker files must not be allowlisted')

    def test_fusion_recipe_tints_have_no_yellow_amber(self):
        relative = 'Content/Data/fusion_recipes.json'
        text = read_source(relative)
        hits = yellow_literals(text)
        self.assertEqual(hits, [], 'yellow/amber fusion tint found:\n'
                         + describe_hits(relative, text, hits))


if __name__ == '__main__':
    unittest.main()
