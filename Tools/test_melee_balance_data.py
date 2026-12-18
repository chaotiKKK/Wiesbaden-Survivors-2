"""Check the melee balance catalogue without requiring Unreal."""
import json
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]


class MeleeBalanceDataTest(unittest.TestCase):
    def test_all_melee_have_bounded_reach_and_progressing_tiers(self):
        rows = json.loads((ROOT / 'Content/Data/weapons.json').read_text(encoding='utf-8'))
        melee = {r['id']: r for r in rows if r.get('type') == 'melee'}
        self.assertEqual(set(melee), {'knife', 'spear', 'hammer', 'wrench', 'chopper', 'nunchaku', 'kettensaege', 'brandmauer_schildstoss', 'petra_ruestungsbrecher'})
        for weapon in melee.values():
            with self.subTest(weapon=weapon['id']):
                self.assertTrue(60 <= weapon['meleeRange'] <= 180)
                damage = [tier['damage'] for tier in weapon['tiers']]
                self.assertEqual(len(damage), 5)
                self.assertTrue(all(x > 0 for x in damage))
                self.assertEqual(damage, sorted(damage))
                prices = [tier['price'] for tier in weapon['tiers']]
                self.assertTrue(all(x > 0 for x in prices))
                self.assertEqual(prices, sorted(prices))
        self.assertLess(melee['knife']['meleeRange'], melee['spear']['meleeRange'])
        self.assertEqual(melee['knife']['tiers'][0]['damage'], 7.06)
        self.assertEqual(melee['hammer']['tiers'][0]['damage'], 20.99)
        self.assertEqual(melee['kettensaege']['tiers'][0]['damage'], 4.99)
        schild = melee['brandmauer_schildstoss']
        self.assertEqual(len(schild['tiers']), 5)
        self.assertEqual(schild['tiers'][0]['damage'], 13.99)
        self.assertEqual(schild['tiers'][-1]['damage'], 47.19)
        for key in ('arc', 'stun', 'knock'):
            values = [tier['extras'][key] for tier in schild['tiers']]
            self.assertEqual(values, sorted(values))
            self.assertTrue(all(value > 0 for value in values))
        self.assertEqual([tier['extras']['knock'] for tier in schild['tiers']],
                         [240, 280, 320, 370, 370])
        self.assertEqual([tier['extras']['stun'] for tier in schild['tiers']],
                         [0.5, 0.6, 0.7, 0.8, 0.8])
        brecher = melee['petra_ruestungsbrecher']
        self.assertEqual(brecher['requiredHero'], 'petra')
        self.assertTrue(140 <= brecher['meleeRange'] <= 160)
        self.assertEqual([tier['damage'] for tier in brecher['tiers']],
                         [18.0, 26.5, 38.5, 56.5, 72.0])
        for key in ('arc', 'armorPierce', 'stun', 'knock'):
            values = [tier['extras'][key] for tier in brecher['tiers']]
            self.assertEqual(values, sorted(values))
            self.assertTrue(all(value > 0 for value in values))
        self.assertEqual([tier['extras']['armorPierce'] for tier in brecher['tiers']],
                         [0.35, 0.4, 0.45, 0.5, 0.5])
        self.assertTrue(all('meleeRange' not in r for r in rows if r.get('type') != 'melee'))


if __name__ == '__main__':
    unittest.main()
