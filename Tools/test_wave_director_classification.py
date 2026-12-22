"""Regression guard for the shared ranged/support enemy classification.

COMBAT ROSTER in WS2WaveDirector.cpp must use the WS2ArenaEvents predicates
instead of keeping a second inline enemy-id list.
"""
import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EVENTS_HEADER = ROOT / 'Source/WS2Core/Public/WS2ArenaEvents.h'
WAVE_DIRECTOR = ROOT / 'Source/WS2Gameplay/Private/WS2WaveDirector.cpp'
ENEMIES_JSON = ROOT / 'Content/Data/enemies.json'

RANGED_IDS = {'shooter', 'spitter', 'mortar', 'sentinel', 'siren', 'bomber', 'spinner'}
SUPPORT_IDS = {'healer', 'shielder', 'summoner', 'weaver'}


def predicate_ids(header_text, name):
    match = re.search(
        r'inline bool\s+%s\s*\(const FString& Id\)\s*\{(.*?)\n\t\}' % name,
        header_text, re.S)
    if not match:
        raise AssertionError('predicate %s not found' % name)
    return set(re.findall(r'Id\s*==\s*TEXT\("([^"]+)"\)', match.group(1)))


class WaveDirectorClassificationTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.header = EVENTS_HEADER.read_text(encoding='utf-8')
        cls.director = WAVE_DIRECTOR.read_text(encoding='utf-8')
        cls.enemy_ids = {row['id'] for row in json.loads(ENEMIES_JSON.read_text(encoding='utf-8'))}

    def combat_trace_block(self):
        marker = 'FParse::Param(FCommandLine::Get(), TEXT("ws2combattrace"))'
        start = self.director.index(marker)
        end = self.director.index('if (GameMode)', start)
        return self.director[start:end]

    def test_wave_director_uses_shared_predicates(self):
        block = self.combat_trace_block()
        self.assertIn('WS2ArenaEvents::IsRangedEnemy(Def.Id)', block)
        self.assertIn('WS2ArenaEvents::IsSupportEnemy(Def.Id)', block)
        self.assertNotIn('Def.Id == TEXT(', block,
                         'COMBAT ROSTER must not keep an inline enemy-id list')
        self.assertIn(
            'if (bRanged) ++Ranged; else if (bSupport) ++Support; else ++Melee;', block)

    def test_shared_predicates_cover_and_separate_the_rosters(self):
        ranged = predicate_ids(self.header, 'IsRangedEnemy')
        support = predicate_ids(self.header, 'IsSupportEnemy')
        self.assertEqual(ranged, RANGED_IDS)
        self.assertEqual(support, SUPPORT_IDS)
        self.assertFalse(ranged & support, 'ranged and support must be disjoint')
        self.assertTrue(ranged <= self.enemy_ids, 'ranged predicate has unknown enemy ids')
        self.assertTrue(support <= self.enemy_ids, 'support predicate has unknown enemy ids')



if __name__ == '__main__':
    unittest.main()
