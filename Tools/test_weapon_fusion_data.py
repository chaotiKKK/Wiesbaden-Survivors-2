"""Validate the shipped fusion recipe contract without launching Unreal."""
import json
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]


class FusionRecipeDataTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads((ROOT / 'Content/Data/fusion_recipes.json').read_text(encoding='utf-8'))
        cls.weapons = {w['id'] for w in json.loads((ROOT / 'Content/Data/weapons.json').read_text(encoding='utf-8'))}

    def test_schema_ids_and_runtime_limits(self):
        self.assertEqual(self.data['version'], 1)
        recipes = self.data['recipes']
        self.assertLessEqual(len(recipes), 64)
        ids = [r['id'] for r in recipes]
        self.assertEqual(len(ids), len(set(ids)))
        for r in recipes:
            with self.subTest(recipe=r['id']):
                self.assertTrue(r['name'] and r['description'])
                self.assertIn(r['base'], self.weapons)
                self.assertTrue(1 <= len(r['requires']) <= 3)
                self.assertEqual(len(r['requires']), len(set(r['requires'])))
                self.assertNotIn(r['base'], r['requires'])
                self.assertTrue(set(r['requires']) <= self.weapons)
                self.assertIn(r.get('style', ''), {'', 'ember', 'frost', 'storm'})
                self.assertIn(r.get('element', ''), {'', 'fire', 'ice', 'shock', 'fire_ice'})
                for key, maximum in [('burn', 4), ('slowTime', 1), ('stun', .2)]:
                    self.assertTrue(0 <= r.get(key, 0) <= maximum)

    def test_specific_second_stage_beats_first_stage(self):
        recipes = self.data['recipes']
        matches = [r for r in recipes if r['base'] == 'dart' and set(r['requires']) <= {'flamer', 'frost'}]
        best = max(matches, key=lambda r: len(r['requires']))
        self.assertEqual(best['id'], 'dart_thermoschock')
        self.assertGreater(best['burn'], 0)
        self.assertGreater(best['slowTime'], 0)

    def test_recipe_names_are_unique_and_bounded(self):
        recipes = self.data['recipes']
        names = [r['name'] for r in recipes]
        self.assertEqual(len(names), len(set(names)))
        for r in recipes:
            with self.subTest(recipe=r['id']):
                self.assertLessEqual(len(r['name']), 64)
                self.assertLessEqual(len(r['description']), 256)
                self.assertGreaterEqual(r.get('burn', 0), 0)
                self.assertGreaterEqual(r.get('slowTime', 0), 0)
                self.assertGreaterEqual(r.get('stun', 0), 0)


if __name__ == '__main__':
    unittest.main()
