"""Regression test for the prepared Ordnungsgewehr orientation.

Run: python Mods/Brandmauer/Tools/test_weapon_orientation.py
"""
import unittest
from pathlib import Path

import check_weapon_orientation as check

ROOT = Path(__file__).resolve().parents[3]
MESHY = ROOT / "Mods" / "Brandmauer" / "Assets" / "Meshy"
PREPARED = MESHY / "SM_WS2Starter_brandmauer_ordnungsgewehr.glb"
RAW = MESHY / "brandmauer_ordnungsgewehr.glb"


class WeaponOrientationTest(unittest.TestCase):
    def test_prepared_weapon_points_muzzle_to_plus_x(self):
        errors, info = check.check(check.load_positions(PREPARED))
        self.assertEqual(errors, [])
        self.assertLess(info["tipCross"], info["rearCross"] * 0.6)

    def test_raw_meshy_weapon_is_reversed(self):
        errors, _info = check.check(check.load_positions(RAW))
        self.assertTrue(errors)


if __name__ == "__main__":
    unittest.main()
