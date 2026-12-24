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
                self.assertIn(r.get('style', ''), {
                    'brass', 'scatter', 'slug', 'water', 'sonic', 'notes', 'directive',
                    'steel', 'storm', 'rail', 'plasma', 'ember', 'frost', 'toxin', 'gravity'})
                self.assertIn(r.get('element', ''), {'', 'fire', 'ice', 'shock', 'fire_ice'})
                for key, maximum in [('burn', 4), ('slowTime', 1), ('stun', .2)]:
                    self.assertTrue(0 <= r.get(key, 0) <= maximum)
                # One data source for presentation: colour, projectile look and mesh.
                tint = r.get('tint', '')
                self.assertRegex(tint, r'^#[0-9A-Fa-f]{6}$', r['id'])
                self.assertTrue(r.get('look', ''), r['id'])
                mesh = r.get('mesh', '')
                self.assertTrue(mesh.startswith('/Game/Art/Weapons/Fused/'), r['id'])
                asset = ROOT / 'Content' / mesh[len('/Game/'):].replace('.model', '.uasset')
                self.assertTrue(asset.is_file(), asset)

    def test_recipe_tints_are_clearly_distinct(self):
        def rgb(desc):
            value = desc['tint'].lstrip('#')
            return tuple(int(value[i:i + 2], 16) / 255.0 for i in (0, 2, 4))
        recipes = self.data['recipes']
        for i, a in enumerate(recipes):
            ca = rgb(a)
            self.assertGreater(max(ca) - min(ca), 0.2, a['id'])
            for b in recipes[i + 1:]:
                cb = rgb(b)
                distance = sum((x - y) ** 2 for x, y in zip(ca, cb)) ** 0.5
                self.assertGreater(distance, 0.25, f'{a["id"]} vs {b["id"]}')
        by_id = {r['id']: r for r in recipes}
        self.assertNotEqual(by_id['dart_frost']['tint'], by_id['schrot_frost']['tint'])

    def test_presentation_and_renderer_have_no_duplicated_recipe_ids(self):
        # Style, tint, look, mesh and fusion accents must come from the recipe
        # data, not from hard-coded recipe-id branches in presentation code.
        ids = [r['id'] for r in self.data['recipes']]
        guarded = [
            'Source/WS2Gameplay/Private/WS2WeaponVisualProfile.cpp',
            'Source/WS2Gameplay/Private/WS2WeaponEffects.cpp',
            'Source/WS2Gameplay/Private/WS2FriendlyProjectileRender.cpp',
            'Source/WS2Gameplay/Private/Proof/WS2WeaponMuzzleProof.cpp',
            'Source/WS2Gameplay/Private/WS2HeldWeapon.cpp',
            'Source/WS2Core/Private/WS2UpgradeFeel.cpp',
        ]
        for relative in guarded:
            text = (ROOT / relative).read_text(encoding='utf-8')
            for recipe_id in ids:
                self.assertNotIn(recipe_id, text, f'{recipe_id} hard-coded in {relative}')
        profile = (ROOT / 'Source/WS2Gameplay/Private/WS2WeaponVisualProfile.cpp').read_text(encoding='utf-8')
        for family in ['brass', 'scatter', 'slug', 'water', 'sonic', 'notes', 'directive',
                       'steel', 'storm', 'rail', 'plasma', 'ember', 'frost', 'toxin', 'gravity']:
            self.assertIn(f'TEXT("{family}"), TEXT("', profile)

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
