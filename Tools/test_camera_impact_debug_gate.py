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

    def test_boss_fixture_is_absent_from_shipping_binary(self):
        shipping = ROOT / "Binaries" / "Win64" / "WiesbadenSurvivors2-Win64-Shipping.exe"
        development = ROOT / "Binaries" / "Win64" / "WiesbadenSurvivors2.exe"
        if not shipping.exists() or not development.exists():
            self.skipTest("Shipping and Development binaries not built")
        # The Shipping binary must be newer than the fixture source, or the check proves nothing.
        self.assertGreater(shipping.stat().st_mtime, FIXTURE.stat().st_mtime,
                           "Shipping binary is older than the fixture source; rebuild Shipping first")
        # Unreal stores string literals as UTF-16LE in the binary, so search both encodings.
        markers = ["ws2cameraimpactproof=", "CAMERA IMPACT FIXTURE kind="]
        needles = []
        for marker in markers:
            needles.append(marker.encode("ascii"))
            needles.append(marker.encode("utf-16-le"))
        shipping_bytes = shipping.read_bytes()
        development_bytes = development.read_bytes()
        # Control: the Development binary must contain the fixture, so the search is able to find it.
        self.assertTrue(any(n in development_bytes for n in needles),
                        "fixture strings not found in Development binary; search is not reliable")
        for needle in needles:
            self.assertNotIn(needle, shipping_bytes,
                             f"fixture string {needle!r} found in Shipping binary")

    def test_no_search_probe_lines_remain(self):
        text = FIXTURE.read_text(encoding="utf-8")
        self.assertNotIn("KIND PROOF GATE", text)
        self.assertNotIn("reason=unknown_kind", text)
        self.assertNotIn("reason=no_pawn", text)


if __name__ == "__main__":
    unittest.main()
