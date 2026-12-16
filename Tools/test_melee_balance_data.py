"""Check the melee balance catalogue without requiring Unreal."""
import json
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]


class MeleeBalanceDataTest(unittest.TestCase):
    def test_all_melee_have_bounded_reach_and_progressing_tiers(self):
        rows = json.loads((ROOT / 'Content/Data/weapons.json').read_text(encoding='utf-8'))
        melee = {r['id']: r for r in rows if r.get('type') == 'melee'}
        self.assertEqual(set(melee), {'knife', 'spear', 'hammer', 'wrench', 'chopper', 'nunchaku', 'kettensaege', 'brandmauer_schildstoss'})
        for weapon in melee.values():
            with self.subTest(weapon=weapon['id']):
                self.assertTrue(60 <= weapon['meleeRange'] <= 180)
                damage = [tier['damage'] for tier in weapon['tiers']]
                self.assertEqual(len(damage), 4)
                self.assertTrue(all(x > 0 for x in damage))
                self.assertEqual(damage, sorted(damage))
        self.assertLess(melee['knife']['meleeRange'], melee['spear']['meleeRange'])
        self.assertEqual(melee['knife']['tiers'][0]['damage'], 7.06)
        self.assertEqual(melee['hammer']['tiers'][0]['damage'], 20.99)
        self.assertEqual(melee['kettensaege']['tiers'][0]['damage'], 4.99)
        self.assertTrue(all('meleeRange' not in r for r in rows if r.get('type') != 'melee'))


if __name__ == '__main__':
    unittest.main()
