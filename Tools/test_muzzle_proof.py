"""Parser and CLI tests for Tools/check_muzzle_proof.py."""

from __future__ import annotations

import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
if str(TOOLS) not in sys.path:
    sys.path.insert(0, str(TOOLS))

import check_muzzle_proof as proof  # noqa: E402


def make_valid_log() -> str:
    lines = [
        "MUZZLE PROOF START real=0.000 arena=kurpark hero=david world=1 weapons=48",
    ]
    for index in range(48):
        lines.append(
            f"MUZZLE PROOF WEAPON idx={index} id=w{index} kind=projectile flash=1 fired=1 "
            "rendered_set=1 forward=1 zero_emitter=0 axis_error=0.0000 "
            "emitter_rendered_delta=0.0000 fire_rendered_delta=0.0000"
        )
    for chain in ("blitzableiter", "tesla", "leg_neroberg"):
        lines.append(
            f"MUZZLE PROOF CHAIN id={chain} fired=1 links=3 live_rendered_set=1 "
            "cue_fire_rendered_delta=0.0000 live_tip_delta=0.0000 muzzle_fx=1 "
            "flash_muzzle_delta=0.0000 link0_muzzle_delta=0.0000"
        )
    for recipe in ("dart_thermoschock", "dart_glut", "dart_frost", "wasser_tesla", "schrot_frost"):
        if recipe in ("wasser_tesla", "schrot_frost"):
            extra = (" stream=1 stream_tip_delta=0.4809" if recipe == "wasser_tesla" else "")
            lines.append(
                f"MUZZLE PROOF FUSED recipe={recipe} fired=1 rendered_set=1 fire_rendered_set=1 "
                f"fire_rendered_delta=0.0000 fire_emitter_tip_delta=0.0000 rendered_tip_delta=0.0000{extra}"
            )
        else:
            lines.append(
                f"MUZZLE PROOF FUSED recipe={recipe} fired=1 rendered_set=0 "
                "fire_rendered_delta=-1.0000 fire_emitter_tip_delta=-1.0000 rendered_tip_delta=-1.0000"
            )
    lines.extend([
        "MUZZLE PROOF ABILITY FIRE hits=0 game_time=1.000 real=1.000",
        "MUZZLE PROOF ABILITY stream=1 emitter_rendered_delta=0.0000 "
        "emitter_tip_delta=0.0000 rendered_tip_delta=0.0000",
        "MUZZLE PROOF STREAM COUNT tag=pulse1 count=2 total_fx=2",
        "MUZZLE PROOF STREAM COUNT tag=pulse2 count=2 total_fx=2",
        "MUZZLE PROOF STREAM COUNT tag=ingame count=2 total_fx=3",
        "MUZZLE PROOF LIVE tag=run sample=1 t=1.0 streams=2 alive=4 switched=0 start_delta=0.5 tip_delta=0.000",
        "MUZZLE PROOF LIVE SWITCH slot=1 from=loeschwasser to=pistol real=2.500",
        "MUZZLE PROOF LIVE tag=run sample=8 t=2.8 streams=1 alive=4 switched=1 start_delta=0.1 tip_delta=0.000",
        "MUZZLE PROOF LIVE RESULT samples=11 max_streams=2 max_start_delta=1.715 max_tip_delta=0.000 switched=1",
    ])
    shot_names = [f"weapon-{index:02d}-w{index}" for index in range(48)]
    shot_names += ["weapon-40-dart-held", "weapon-41-getraenkekisten-held"]
    shot_names += list(proof.RING_SHOT_NAMES)
    shot_names += [proof.INGAME_SHOT_NAME]
    shot_names += [f"chain-{chain}" for chain in proof.CHAIN_IDS]
    shot_names += [f"fused-{recipe}" for recipe in proof.FUSED_RECIPES]
    shot_names += [f"fused-held-{recipe}" for recipe in proof.FUSED_RECIPES]
    shot_names += [proof.ABILITY_SHOT_NAME, proof.LIVE_SHOT_NAME]
    assert len(shot_names) == 70, len(shot_names)
    for name in shot_names:
        lines.append(f"MUZZLE PROOF SHOT name={name} requested=1")
    lines.extend([
        "MUZZLE PROOF RESULT weapons=48 chains=3 fused=5 shots_requested=70 shots_verified=70 "
        "live_samples=11 live_max_streams=2 live_max_start_delta=1.715 live_max_tip_delta=0.000 real=29.808",
    ])
    return "\n".join(lines) + "\n"


class MuzzleProofParserTest(unittest.TestCase):
    def test_valid_log_passes(self) -> None:
        self.assertEqual(proof.check_log_text(make_valid_log()), [])

    def test_missing_stream_count_fails(self) -> None:
        text = make_valid_log().replace("tag=pulse2 count=2", "tag=pulse2 count=1")
        errors = proof.check_log_text(text)
        self.assertTrue(any("pulse2" in error for error in errors), errors)

    def test_missing_shot_fails(self) -> None:
        text = "\n".join(line for line in make_valid_log().splitlines()
                         if line != "MUZZLE PROOF SHOT name=weapon-00-w0 requested=1") + "\n"
        errors = proof.check_log_text(text)
        self.assertTrue(any("shots" in error for error in errors), errors)

    def test_missing_weapon_fails(self) -> None:
        text = "\n".join(line for line in make_valid_log().splitlines()
                         if not line.startswith("MUZZLE PROOF WEAPON idx=0 ")) + "\n"
        errors = proof.check_log_text(text)
        self.assertTrue(any("weapons" in error for error in errors), errors)

    def test_missing_chain_and_fusion_fail(self) -> None:
        text = "\n".join(line for line in make_valid_log().splitlines()
                         if not line.startswith("MUZZLE PROOF CHAIN id=tesla ")
                         and not line.startswith("MUZZLE PROOF FUSED recipe=dart_glut ")) + "\n"
        errors = proof.check_log_text(text)
        self.assertTrue(any("chain tesla" in error for error in errors), errors)
        self.assertTrue(any("fusion dart_glut" in error for error in errors), errors)

    def test_large_live_tip_delta_fails(self) -> None:
        text = make_valid_log().replace(
            "MUZZLE PROOF LIVE RESULT samples=11 max_streams=2 max_start_delta=1.715 max_tip_delta=0.000 switched=1",
            "MUZZLE PROOF LIVE RESULT samples=11 max_streams=2 max_start_delta=1.715 max_tip_delta=0.250 switched=1",
        )
        errors = proof.check_log_text(text)
        self.assertTrue(any("max_tip_delta" in error for error in errors), errors)

    def test_live_streams_and_switch_fail(self) -> None:
        text = make_valid_log().replace(
            "MUZZLE PROOF LIVE RESULT samples=11 max_streams=2 max_start_delta=1.715 max_tip_delta=0.000 switched=1",
            "MUZZLE PROOF LIVE RESULT samples=11 max_streams=1 max_start_delta=1.715 max_tip_delta=0.000 switched=0",
        )
        errors = proof.check_log_text(text)
        self.assertTrue(any("max_streams" in error for error in errors), errors)
        self.assertTrue(any("switched" in error for error in errors), errors)

    def test_weapon_delta_fails(self) -> None:
        text = make_valid_log().replace(
            "MUZZLE PROOF WEAPON idx=3 id=w3 kind=projectile flash=1 fired=1 rendered_set=1 "
            "forward=1 zero_emitter=0 axis_error=0.0000 "
            "emitter_rendered_delta=0.0000 fire_rendered_delta=0.0000",
            "MUZZLE PROOF WEAPON idx=3 id=w3 kind=projectile flash=1 fired=1 rendered_set=1 "
            "forward=1 zero_emitter=0 axis_error=0.0000 "
            "emitter_rendered_delta=0.0000 fire_rendered_delta=0.5000",
        )
        errors = proof.check_log_text(text)
        self.assertTrue(any("weapon 3" in error for error in errors), errors)

    def test_ranged_weapon_missing_flash_fails(self) -> None:
        text = make_valid_log().replace(
            "MUZZLE PROOF WEAPON idx=3 id=w3 kind=projectile flash=1 fired=1 rendered_set=1 "
            "forward=1 zero_emitter=0 axis_error=0.0000 "
            "emitter_rendered_delta=0.0000 fire_rendered_delta=0.0000",
            "MUZZLE PROOF WEAPON idx=3 id=w3 kind=hitscan flash=0 fired=1 rendered_set=1 "
            "forward=1 zero_emitter=0 axis_error=0.0000 "
            "emitter_rendered_delta=0.0000 fire_rendered_delta=0.0000",
        )
        errors = proof.check_log_text(text)
        self.assertTrue(any("flash=0 expected 1" in error for error in errors), errors)

    def test_missing_kind_and_flash_fails(self) -> None:
        text = make_valid_log().replace(
            "MUZZLE PROOF WEAPON idx=3 id=w3 kind=projectile flash=1 fired=1 rendered_set=1 "
            "forward=1 zero_emitter=0 axis_error=0.0000 "
            "emitter_rendered_delta=0.0000 fire_rendered_delta=0.0000",
            "MUZZLE PROOF WEAPON idx=3 id=w3 fired=1 rendered_set=1 "
            "forward=1 zero_emitter=0 axis_error=0.0000 "
            "emitter_rendered_delta=0.0000 fire_rendered_delta=0.0000",
        )
        errors = proof.check_log_text(text)
        self.assertTrue(any("missing kind" in error for error in errors), errors)
        self.assertTrue(any("missing flash" in error for error in errors), errors)

    def test_missing_flash_key_fails(self) -> None:
        text = make_valid_log().replace(
            "MUZZLE PROOF WEAPON idx=3 id=w3 kind=projectile flash=1 fired=1 rendered_set=1 "
            "forward=1 zero_emitter=0 axis_error=0.0000 "
            "emitter_rendered_delta=0.0000 fire_rendered_delta=0.0000",
            "MUZZLE PROOF WEAPON idx=3 id=w3 kind=projectile fired=1 rendered_set=1 "
            "forward=1 zero_emitter=0 axis_error=0.0000 "
            "emitter_rendered_delta=0.0000 fire_rendered_delta=0.0000",
        )
        errors = proof.check_log_text(text)
        self.assertTrue(any("missing flash" in error for error in errors), errors)

    def test_non_melee_zero_emitter_bypass_fails(self) -> None:
        text = make_valid_log().replace(
            "MUZZLE PROOF WEAPON idx=3 id=w3 kind=projectile flash=1 fired=1 rendered_set=1 "
            "forward=1 zero_emitter=0 axis_error=0.0000 "
            "emitter_rendered_delta=0.0000 fire_rendered_delta=0.0000",
            "MUZZLE PROOF WEAPON idx=3 id=w3 kind=projectile flash=1 fired=1 rendered_set=1 "
            "forward=1 zero_emitter=1 axis_error=0.5000 "
            "emitter_rendered_delta=0.0000 fire_rendered_delta=0.0000",
        )
        errors = proof.check_log_text(text)
        self.assertTrue(any("zero_emitter=1 is only allowed for melee" in error for error in errors), errors)
        self.assertTrue(any("axis_error" in error for error in errors), errors)

    def test_weapon_missing_rendered_emitter_fails(self) -> None:
        text = make_valid_log().replace(
            "MUZZLE PROOF WEAPON idx=3 id=w3 kind=projectile flash=1 fired=1 rendered_set=1 "
            "forward=1 zero_emitter=0 axis_error=0.0000 "
            "emitter_rendered_delta=0.0000 fire_rendered_delta=0.0000",
            "MUZZLE PROOF WEAPON idx=3 id=w3 kind=projectile flash=1 fired=1 rendered_set=0 "
            "forward=1 zero_emitter=0 axis_error=0.0000 "
            "emitter_rendered_delta=0.0000 fire_rendered_delta=0.0000",
        )
        errors = proof.check_log_text(text)
        self.assertTrue(any("rendered_set=0 expected 1" in error for error in errors), errors)

    def test_weapon_axis_error_fails(self) -> None:
        text = make_valid_log().replace(
            "MUZZLE PROOF WEAPON idx=3 id=w3 kind=projectile flash=1 fired=1 rendered_set=1 "
            "forward=1 zero_emitter=0 axis_error=0.0000 "
            "emitter_rendered_delta=0.0000 fire_rendered_delta=0.0000",
            "MUZZLE PROOF WEAPON idx=3 id=w3 kind=projectile flash=1 fired=1 rendered_set=1 "
            "forward=1 zero_emitter=0 axis_error=0.5000 "
            "emitter_rendered_delta=0.0000 fire_rendered_delta=0.0000",
        )
        errors = proof.check_log_text(text)
        self.assertTrue(any("axis_error" in error for error in errors), errors)

    def test_live_start_delta_fails(self) -> None:
        text = make_valid_log().replace(
            "live_max_start_delta=1.715",
            "live_max_start_delta=3.500",
        )
        errors = proof.check_log_text(text)
        self.assertTrue(any("live_max_start_delta" in error for error in errors), errors)

    def test_missing_held_shot_fails(self) -> None:
        text = make_valid_log().replace(
            "MUZZLE PROOF SHOT name=weapon-40-dart-held requested=1",
            "MUZZLE PROOF SHOT name=weapon-40-dart requested=1",
        )
        errors = proof.check_log_text(text)
        self.assertTrue(any("held shots" in error for error in errors), errors)

    def test_missing_category_shot_fails(self) -> None:
        text = make_valid_log().replace(
            "MUZZLE PROOF SHOT name=ability-water-stream requested=1",
            "MUZZLE PROOF SHOT name=extra-shot requested=1",
        )
        errors = proof.check_log_text(text)
        self.assertTrue(any("ability=0 expected 1" in error for error in errors), errors)

    def test_missing_screenshot_marker_fails(self) -> None:
        text = make_valid_log().replace(
            "MUZZLE PROOF SHOT name=weapon-01-w1 requested=1",
            "MUZZLE PROOF SHOT missing=weapon-01-w1.png real=3.000\nMUZZLE PROOF SHOT name=weapon-01-w1 requested=1",
        )
        errors = proof.check_log_text(text)
        self.assertTrue(any("missing" in error for error in errors), errors)

    def test_missing_result_fails(self) -> None:
        text = "\n".join(line for line in make_valid_log().splitlines()
                         if not line.startswith("MUZZLE PROOF RESULT ")) + "\n"
        errors = proof.check_log_text(text)
        self.assertTrue(any("result" in error for error in errors), errors)

    def test_ranged_fusion_missing_rendered_set_fails(self) -> None:
        text = make_valid_log().replace(
            "MUZZLE PROOF FUSED recipe=wasser_tesla fired=1 rendered_set=1 fire_rendered_set=1 ",
            "MUZZLE PROOF FUSED recipe=wasser_tesla fired=1 rendered_set=0 fire_rendered_set=1 ",
        )
        errors = proof.check_log_text(text)
        self.assertTrue(any("wasser_tesla" in error and "rendered_set=0 expected 1" in error
                            for error in errors), errors)

    def test_meshless_weapon_invalid_rendered_set_fails(self) -> None:
        text = make_valid_log().replace(
            "MUZZLE PROOF WEAPON idx=0 id=w0 kind=projectile flash=1 fired=1 rendered_set=1 ",
            "MUZZLE PROOF WEAPON idx=0 id=knife kind=projectile flash=1 fired=1 rendered_set=2 ",
        )
        errors = proof.check_log_text(text)
        self.assertTrue(any("knife" in error and "rendered_set=2 expected 0" in error
                            for error in errors), errors)

    def test_warp_command_uses_offscreen_software_rendering(self) -> None:
        command = proof._proof_command(
            Path("UE"), Path("project.uproject"), 640, 360,
            Path("run.log"), Path("trace.log"), warp=True,
        )
        for flag in ("-RenderOffscreen", "-dx12", "-sm6", "-WARP",
                     "-AllowSoftwareRendering", "-NoVSync", "-ForceRes",
                     "-ResX=640", "-ResY=360", "-unattended"):
            self.assertIn(flag, command)
        self.assertNotIn("-windowed", command)
        self.assertIn("-ws2quit=3000", command)

    def test_resolution_defaults_and_override(self) -> None:
        self.assertEqual(proof._proof_resolution(False, None, None), (1280, 720))
        self.assertEqual(proof._proof_resolution(True, None, None), (640, 360))
        self.assertEqual(proof._proof_resolution(True, 1024, None), (1024, 360))

    def test_cli_warp_passes_flag_and_optional_resolution(self) -> None:
        from unittest import mock
        with mock.patch.object(proof, "run_proof", return_value=(None, "stop")) as run:
            exit_code = proof.main(["--warp"])
        self.assertEqual(exit_code, 1)
        run.assert_called_once_with(
            proof.DEFAULT_UE_ROOT, proof.DEFAULT_UPROJECT, None, None, 180, warp=True,
        )

    def test_cli_passes_with_log_and_fails_with_bad_log(self) -> None:
        with tempfile.TemporaryDirectory() as temp:
            good = Path(temp) / "good.log"
            good.write_text(make_valid_log(), encoding="utf-8")
            ok = subprocess.run(
                [sys.executable, str(TOOLS / "check_muzzle_proof.py"), "--log", str(good)],
                capture_output=True, text=True, check=False,
            )
            self.assertEqual(ok.returncode, 0, ok.stdout + ok.stderr)
            self.assertIn("MUZZLE_PROOF_OK", ok.stdout)

            bad = Path(temp) / "bad.log"
            bad.write_text(make_valid_log().replace("tag=ingame count=2", "tag=ingame count=1"), encoding="utf-8")
            failed = subprocess.run(
                [sys.executable, str(TOOLS / "check_muzzle_proof.py"), "--log", str(bad)],
                capture_output=True, text=True, check=False,
            )
            self.assertEqual(failed.returncode, 1, failed.stdout + failed.stderr)
            self.assertIn("MUZZLE_PROOF_FAIL", failed.stdout)
            self.assertIn("ingame", failed.stdout)


if __name__ == "__main__":
    unittest.main()
