"""Tests for the runtime-trace parity comparison used by the canonical proof run."""
import sys
import tempfile
import unittest
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TOOLS = ROOT / 'Tools'
if str(TOOLS) not in sys.path:
    sys.path.insert(0, str(TOOLS))
import check_runtime_trace_parity as parity  # noqa: E402
import check_wave_balance as cwb  # noqa: E402

GUARD = ('petra_melee_2026', 'kurpark', 2026, 'guard.trace')
BOSS_WAVES = {5, 10, 15, 20}


def synthetic_trace_lines():
    contract_errors = []
    cadence = (ROOT / 'Source/WS2Gameplay/Private/WS2WaveCadence.cpp').read_text(encoding='utf-8')
    roster = cwb.read_roster_config(cadence, contract_errors)
    enemies = cwb.read_enemy_defs()
    contract = cwb.read_pattern_contract(
        (ROOT / 'Source/WS2Core/Public/WS2ArenaEvents.h').read_text(encoding='utf-8'),
        contract_errors)
    if contract_errors:
        raise AssertionError(contract_errors)
    rosters, _, _, info = cwb.simulate_pattern_rosters(
        enemies, BOSS_WAVES, roster, 'kurpark', 0, contract)
    lines = ['RUN START players=1 full=1 arena=kurpark hero=Petra run=00000000000007EA']
    for wave in range(1, 21):
        queue = rosters[wave]
        types = Counter(queue)
        types_text = ','.join('%s:%d@1.0' % item for item in sorted(types.items()))
        lines.append('COMBAT ROSTER wave=%d total=%d melee=0 ranged=0 support=0 types=%s' % (
            wave, len(queue), types_text))
        wave_info = info[wave]
        if wave in BOSS_WAVES:
            continue
        lines.append('ARENA EVENT wave=%d event=%s pattern=%s elitePack=%d' % (
            wave, parity.EVENT_KEYS[wave_info['event']],
            parity.PATTERN_DISPLAY[wave_info['pattern']],
            1 if wave_info['event'] == 1 else 0))
        if cwb.is_pattern_wave(wave, contract):
            lines.append(
                'ARENA PATTERN wave=%d pattern=%s sharePermille=%d classEntries=%d total=%d mask=%d' % (
                    wave, parity.PATTERN_DISPLAY[wave_info['pattern']], wave_info['share'],
                    wave_info['class_entries'], wave_info['total'], wave_info['mask']))
    return lines


class RuntimeTraceParityTest(unittest.TestCase):
    def test_matching_trace_reports_all_counts(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            trace = tmp / GUARD[3]
            trace.write_text('\n'.join(synthetic_trace_lines()) + '\n', encoding='utf-8')
            report = tmp / 'runtime_trace_parity.md'
            result = parity.compare_runtime_traces(tmp, guards=[GUARD], report_path=report)
            self.assertTrue(result['ok'], result['errors'])
            self.assertEqual(result['roster_matches'], 20)
            self.assertEqual(result['expected_rosters'], 20)
            self.assertEqual(result['event_matches'], 16)
            self.assertEqual(result['expected_events'], 16)
            self.assertEqual(result['pattern_matches'], 8)
            self.assertEqual(result['expected_patterns'], 8)
            self.assertRegex(result['ranged_share_label'], r'^\d+\.\d%-\d+\.\d%$')
            self.assertIn('COMBAT ROSTER bitgleich: 20/20', report.read_text(encoding='utf-8'))

    def test_missing_trace_wrong_identity_and_duplicates_fail(self):
        base = synthetic_trace_lines()
        with tempfile.TemporaryDirectory() as tmp:
            result = parity.compare_runtime_traces(Path(tmp), guards=[GUARD])
            self.assertFalse(result['ok'])
            self.assertTrue(any('trace fehlt' in error for error in result['errors']))
        variants = {
            'arena': [line.replace('arena=kurpark', 'arena=labor', 1)
                      if line.startswith('RUN START ') else line for line in base],
            'seed': [line.replace('00000000000007EA', '00000000000007EB', 1)
                     if line.startswith('RUN START ') else line for line in base],
            'duplicate_event': base + ['ARENA EVENT wave=2 event=sturm pattern=GEMISCHT elitePack=0'],
            'duplicate_pattern': base + [line for line in base
                                        if line.startswith('ARENA PATTERN wave=2 ')][:1],
        }
        for name, lines in variants.items():
            with self.subTest(variant=name), tempfile.TemporaryDirectory() as tmp:
                tmp = Path(tmp)
                (tmp / GUARD[3]).write_text('\n'.join(lines) + '\n', encoding='utf-8')
                result = parity.compare_runtime_traces(tmp, guards=[GUARD])
                self.assertFalse(result['ok'], name)
                if name in ('arena', 'seed'):
                    self.assertTrue(any('RUN START' in error for error in result['errors']), name)
                else:
                    self.assertTrue(any('mehrfach' in error for error in result['errors']), name)

    def test_each_mismatch_fails_the_parity_result(self):
        base = synthetic_trace_lines()
        mutations = {
            'roster': lambda lines: [line.replace('COMBAT ROSTER wave=1 total=',
                                                  'COMBAT ROSTER wave=1 total=999 ', 1)
                                     if line.startswith('COMBAT ROSTER wave=1 ') else line
                                     for line in lines],
            'event': lambda lines: [line.replace('ARENA EVENT wave=2 event=',
                                                 'ARENA EVENT wave=2 event=none pattern=GEMISCHT elitePack=0 X=',
                                                 1) if line.startswith('ARENA EVENT wave=2 ') else line
                                    for line in lines],
            'missing_pattern': lambda lines: [line for line in lines
                                               if not line.startswith('ARENA PATTERN wave=3 ')],
        }
        for name, mutate in mutations.items():
            with self.subTest(mutation=name), tempfile.TemporaryDirectory() as tmp:
                tmp = Path(tmp)
                (tmp / GUARD[3]).write_text('\n'.join(mutate(list(base))) + '\n', encoding='utf-8')
                result = parity.compare_runtime_traces(tmp, guards=[GUARD])
                self.assertFalse(result['ok'], name)
                self.assertTrue(result['errors'], name)
                self.assertLess(
                    (result['roster_matches'], result['event_matches'], result['pattern_matches']),
                    (20, 16, 8))


if __name__ == '__main__':
    unittest.main()
