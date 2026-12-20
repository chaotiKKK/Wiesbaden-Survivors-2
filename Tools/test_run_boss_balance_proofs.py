"""Unit tests for the trace parsing and helper logic in run_boss_balance_proofs.py."""
import json
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent))
import run_boss_balance_proofs as proofs


def trace_line(payload):
    return "[2026-12-20 11:00:00 pid=1 pkg=test] " + payload


class BlinkSummaryTests(unittest.TestCase):
    def test_paired_landing_metrics_and_skip_exclusion(self):
        lines = [
            "BOSS ABILITY boss=bergbahn phase=3 ability=blink name=PHASENSPRUNG slot=1 "
            "time=10.000 hp=100.0 shield=0.0 maxShield=0.0 from=(0.0,0.0) to=(250.0,0.0) "
            "moved=250.0 landingDistance=270.0 minLanding=250.0",
            "BOSS ABILITY boss=bergbahn phase=3 ability=blink name=PHASENSPRUNG slot=1 "
            "time=15.000 skipped=no_safe_landing from=(0.0,0.0) player=(1.0,1.0)",
            "BOSS ABILITY boss=marktturm phase=2 ability=blink name=PHASENSPRUNG slot=1 "
            "time=20.000 hp=100.0 shield=0.0 maxShield=0.0 from=(0.0,0.0) to=(300.0,0.0) "
            "moved=300.0 landingDistance=300.0 minLanding=232.5",
        ]
        with tempfile.TemporaryDirectory() as tmp:
            trace = Path(tmp) / "blink.trace"
            trace.write_text("\n".join(trace_line(line) for line in lines) + "\n", encoding="utf-8")
            analysis = proofs.analyze_trace(trace)
        summary = proofs.blink_summary({"run": analysis})
        self.assertEqual(summary["casts"], 2)
        self.assertEqual(summary["skipped"], 1)
        self.assertEqual(summary["min_landingDistance"], 270.0)
        self.assertEqual(summary["min_landing_required"], 250.0)
        self.assertEqual(summary["min_margin"], 20.0)
        self.assertEqual(summary["min_required_global"], 232.5)
        self.assertEqual(summary["missing_landing_metric"], 0)
        self.assertEqual(summary["unsafe_landing"], 0)
        self.assertEqual(summary["bergbahn_phase3_casts"], 1)
        self.assertEqual(summary["bergbahn_phase3_min_landingDistance"], 270.0)
        self.assertEqual(summary["bergbahn_phase3_min_landing_required"], 250.0)
        self.assertEqual(summary["bergbahn_phase3_min_margin"], 20.0)


class BulwarkSummaryTests(unittest.TestCase):
    def test_shield_breaks_counted_from_first_cast_and_pool_absorbed(self):
        lines = [
            "RUN OUTCOME run=1 outcome=defeat wave=5 kills=155 level=5 players=1 materials=164",
            "DEATH COACH source=Weber attack=Kontakt damage=0.03 kind=1 cause=Weber",
            "BOSS ABILITY boss=bergbahn phase=1 ability=bulwark name=SCHILDWALL slot=1 "
            "time=128.417 hp=2550.0 shield=561.0 maxShield=714.0 shield=561.0 gained=153.0 maxShield=714.0",
            "BOSS ABILITY boss=bergbahn phase=1 ability=bulwark name=SCHILDWALL slot=1 "
            "time=136.417 hp=2456.2 shield=153.0 maxShield=714.0 shield=153.0 gained=153.0 maxShield=714.0",
            "BOSS ABILITY boss=bergbahn phase=1 ability=bulwark name=SCHILDWALL slot=1 "
            "time=144.517 hp=1936.8 shield=153.0 maxShield=714.0 shield=153.0 gained=153.0 maxShield=714.0",
            "BOSS SHIELD VISUAL life=267 state=break active=0 pct=0.00 break=1.00 time=5.000",
            "BOSS SHIELD VISUAL life=267 state=break active=0 pct=0.00 break=1.00 time=135.450",
            "BOSS SHIELD VISUAL life=267 state=break active=0 pct=0.00 break=1.00 time=138.583",
            "BOSS SHIELD VISUAL life=267 state=break active=0 pct=0.00 break=1.00 time=145.950",
            "PLAYER DAMAGE attacker=weber kind=melee wave=5 taken=10.000",
        ]
        with tempfile.TemporaryDirectory() as tmp:
            trace = Path(tmp) / "bulwark.trace"
            trace.write_text("\n".join(trace_line(line) for line in lines) + "\n", encoding="utf-8")
            analysis = proofs.analyze_trace(trace)
        summary = proofs.summarize_bulwark(analysis)
        self.assertEqual(summary["bulwark_casts"], 3)
        self.assertEqual(summary["bulwark_cast_times"], [128.417, 136.417, 144.517])
        self.assertEqual(summary["shield_initial"], 408.0)
        self.assertEqual(summary["shield_pulse_gained_total"], 459.0)
        self.assertEqual(summary["shield_max"], 714.0)
        self.assertEqual(summary["shield_breaks"], 3)
        self.assertEqual(summary["shield_break_times"], [135.45, 138.583, 145.95])
        self.assertEqual(summary["shield_absorbed"], 867.0)
        self.assertEqual(summary["wave5_damage_total"], 10.0)
        self.assertEqual(summary["wave5_damage_counts"], {"melee": 1})
        self.assertEqual(summary["outcome"]["outcome"], "defeat")
        self.assertEqual(summary["outcome"]["wave"], 5)
        self.assertIsNone(summary["complete"])


class OverrideTests(unittest.TestCase):
    def test_override_restores_bytes_and_records_clean_git_check(self):
        original = {
            "bosses": [
                {"id": "bergbahn", "phases": [
                    {"ability": "rally"}, {"ability": "mend"}, {"ability": "blink"}
                ]},
                {"id": "other", "phases": [{"ability": "bulwark"}]},
            ]
        }
        original_bytes = (json.dumps(original, indent=2) + "\n").encode("utf-8")
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            bosses = tmp_path / "bosses.json"
            bosses.write_bytes(original_bytes)
            with mock.patch.object(proofs, "BOSSES_JSON", bosses), \
                    mock.patch.object(proofs, "git_path_clean", return_value=True):
                with proofs.override_bergbahn_abilities(tmp_path, ["bulwark", "none", "none"], "only"):
                    changed = json.loads(bosses.read_text(encoding="utf-8"))
                    abilities = [p["ability"] for p in changed["bosses"][0]["phases"]]
                    self.assertEqual(abilities, ["bulwark", "none", "none"])
                    self.assertEqual(changed["bosses"][1]["phases"][0]["ability"], "bulwark")
            self.assertEqual(bosses.read_bytes(), original_bytes)
            restore = (tmp_path / "bulwark_ablation" / "restore_only.txt").read_text(encoding="utf-8")
            self.assertIn("restored_identical=1", restore)
            self.assertIn("git_diff_clean=clean", restore)

    def test_override_rejects_dirty_bosses_json_before_editing(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            bosses = tmp_path / "bosses.json"
            bosses.write_bytes(b"{}")
            with mock.patch.object(proofs, "BOSSES_JSON", bosses), \
                    mock.patch.object(proofs, "git_path_clean", return_value=False):
                with self.assertRaises(RuntimeError):
                    with proofs.override_bergbahn_abilities(tmp_path, ["bulwark", "none", "none"], "x"):
                        pass
            self.assertEqual(bosses.read_bytes(), b"{}")


class AutomationParseTests(unittest.TestCase):
    def test_parse_named_tests_and_queue_count(self):
        log = "\n".join([
            "LogAutomationController: Display: Test Completed. Result={Success} Name={StorageSpace} "
            "Path={WS2.Update.StorageSpace}",
            "LogAutomationController: Display: Test Completed. Result={Fail} Name={Other} "
            "Path={WS2.Update.Other}",
            "LogAutomationCommandLine: Display: ...Automation Test Queue Empty 2 tests performed.",
        ])
        parsed = proofs.parse_automation_log(log)
        self.assertEqual(parsed["completed"], 2)
        self.assertEqual(parsed["success"], 1)
        self.assertEqual(parsed["performed"], 2)
        self.assertEqual(parsed["tests"]["WS2.Update.StorageSpace"], "Success")
        self.assertEqual(parsed["tests"]["WS2.Update.Other"], "Fail")
        self.assertEqual(parsed["failures"], ["WS2.Update.Other"])


if __name__ == "__main__":
    unittest.main()
