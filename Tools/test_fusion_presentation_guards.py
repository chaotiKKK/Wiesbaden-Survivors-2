"""Source-level guards for the fused weapon presentation cache.

These checks do not replace an Unreal build or automation run. They fail if the
two cache regressions return: an id-only comparison in the held emitter and an
id-only cache in the carried slot ring.
"""
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'Source/WS2Gameplay/Private/WS2HeldWeapon.cpp'


class FusionPresentationGuardTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.text = SOURCE.read_text(encoding='utf-8')

    def test_held_emitter_accepts_fused_cache_key(self):
        self.assertIn('Look.StartsWith(Id + TEXT("|"))', self.text,
                      'the rendered emitter must accept the id|recipe cache key')
        self.assertIn('FusedEmitterLocal', self.text,
                      'the emitter must resolve the fused mesh tip')

    def test_carried_slot_cache_uses_recipe_too(self):
        self.assertIn('RecipeId != LoadedCarriedFusionRecipeIds[Slot]', self.text,
                      'the carried slot cache must reload when the recipe changes')
        self.assertIn('LoadedCarriedFusionRecipeIds[Slot] = RecipeId', self.text,
                      'the carried slot cache must store the recipe it loaded')

    def test_held_slot_uses_preferred_slot_mapping(self):
        self.assertIn('ResolveWeaponSlot(Id, WeaponFireView.WeaponSlot)', self.text,
                      'duplicate or late-replicated ids must resolve through the preferred slot')


if __name__ == '__main__':
    unittest.main()
