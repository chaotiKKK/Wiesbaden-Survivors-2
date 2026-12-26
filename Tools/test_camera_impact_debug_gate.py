"""Checks that the camera-impact evidence fixtures stay debug-only.

Run with:
  python -m unittest test_camera_impact_debug_gate -v   (from Tools/)

The kind fixture is evidence tooling. It must only be reached from the
non-shipping branch of the net-verify tick and only when the kind flag is set.
"""
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GAMEMODE = ROOT / "Source" / "WS2Gameplay" / "Private" / "WS2GameMode.cpp"
FIXTURE = ROOT / "Source" / "WS2Gameplay" / "Private" / "Proof" / "WS2CameraImpactProof.cpp"


class CameraImpactDebugGateTest(unittest.TestCase):
    def test_kind_fixture_is_called_only_outside_shipping(self):
        text = GAMEMODE.read_text(encoding="utf-8")
        start = text.index("#if !UE_BUILD_SHIPPING\n\tCrowd->TickCameraImpactProof(T);")
        end = text.index("#endif", start)
        block = text[start:end]
        self.assertIn("Crowd->TickCameraImpactKindProof(T);", block)
        self.assertEqual(text.count("Crowd->TickCameraImpactKindProof(T);"), 1)

    def test_kind_flag_is_validated_before_use(self):
        text = FIXTURE.read_text(encoding="utf-8")
        self.assertIn('TEXT("ws2cameraimpactkind=")', text)
        # Only the two known kinds may reach the fixture; anything else is ignored.
        self.assertIn('Value.Equals(TEXT("kill"), ESearchCase::IgnoreCase)', text)
        self.assertIn('Value.Equals(TEXT("elitehit"), ESearchCase::IgnoreCase)', text)
        self.assertIn("return FString();", text)

    def test_boss_fixture_is_flag_gated_and_called_only_outside_shipping(self):
        game_mode = GAMEMODE.read_text(encoding="utf-8")
        start = game_mode.index("#if !UE_BUILD_SHIPPING\n\tCrowd->TickCameraImpactProof(T);")
        end = game_mode.index("#endif", start)
        self.assertIn("Crowd->TickCameraImpactProof(T);", game_mode[start:end])
        self.assertNotIn("Crowd->TickCameraImpactProof(T);", game_mode[:start] + game_mode[end:])

        text = FIXTURE.read_text(encoding="utf-8")
        # The command-line flag must gate the whole fixture before any boss work runs.
        self.assertIn('TEXT("ws2cameraimpactproof=")', text)
        self.assertIn("if (!bRequested || !HasAuthority()", text)
        # Both boss-only changes must stay behind the boss case.
        self.assertIn("if (bBoss && FVector2D::Distance(", text)
        self.assertIn("if (bBoss)\n\t{\n\t\tEnemies[Strong].Phase", text)
        self.assertNotIn("TMPDBG", text)

    def test_no_search_probe_lines_remain(self):
        text = FIXTURE.read_text(encoding="utf-8")
        self.assertNotIn("KIND PROOF GATE", text)
        self.assertNotIn("reason=unknown_kind", text)
        self.assertNotIn("reason=no_pawn", text)


if __name__ == "__main__":
    unittest.main()
