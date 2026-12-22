"""Unit tests for the trace parsing and helper logic in run_boss_balance_proofs.py."""
import json
import shutil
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
            "CAMPAIGN PROOF WAVE START wave=6 time=174.050 hp=47.48 maxhp=145.00",
            "BOSS SHIELD VISUAL life=2987 state=break active=0 pct=0.00 break=1.00 time=707.300",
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


class RangedStaleTests(unittest.TestCase):
    def test_ranged_proofs_remove_stale_traces_before_running(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp)
            ranged = out / "ranged"
            ranged.mkdir()
            (ranged / "shooter.trace").write_text("stale shooter\n", encoding="utf-8")
            (ranged / "cover_clean.trace").write_text(
                "stale ENEMY COVER PROOF CASE name=old result=PASS\n", encoding="utf-8")
            (ranged / "shooter-backup-2026.01.01-00.00.00.log").write_text(
                "stale backup\n", encoding="utf-8")

            def fake_run(command, stdout, timeout, commands_log):
                trace_arg = next(arg for arg in command if arg.startswith("-ws2trace="))
                trace = Path(trace_arg.split("=", 1)[1])
                self.assertFalse(trace.exists(), "stale trace must be removed before run")
                if trace.name == "shooter.trace":
                    lines = ["SHOOTER PROOF SUMMARY cases=5 result=PASS"]
                    lines += ["SHOOTER PROOF CASE name=c%d result=PASS" % i for i in range(5)]
                else:
                    lines = [
                        "ENEMY AIM PROOF RESULT result=PASS",
                        "ENEMY COVER PROOF RESULT result=PASS",
                    ]
                    lines += ["ENEMY COVER PROOF CASE name=c%d result=PASS" % i for i in range(9)]
                trace.write_text("\n".join(lines) + "\n", encoding="utf-8")
                return {"returncode": 0, "timed_out": False, "elapsed_s": 0.1}

            with mock.patch.object(proofs, "run_command", side_effect=fake_run):
                result = proofs.run_ranged_proofs(Path("D:/UE"), out, out / "commands.log")
        self.assertTrue(result["ok"])
        self.assertTrue(result["shooter"]["ok"])
        self.assertTrue(result["cover"]["ok"])
        self.assertEqual(result["cover"]["cases"], 9)
        self.assertEqual(result["cover"]["passed"], 9)
        self.assertFalse((ranged / "shooter-backup-2026.01.01-00.00.00.log").exists())


class BulwarkAssertionTests(unittest.TestCase):
    def summaries(self):
        only = {
            "outcome": {"outcome": "victory", "wave": 20},
            "bergbahn_phases": [{"phase": 2, "time": 150.75}],
            "bulwark_casts": 3, "shield_breaks": 3, "shield_absorbed": 867.0,
            "wave5_damage_total": 106.063,
        }
        control = {
            "outcome": {"outcome": "victory", "wave": 20},
            "bergbahn_phases": [{"phase": 2, "time": 139.7}],
            "bulwark_casts": 0, "wave5_damage_total": 20.237,
        }
        return only, control

    def test_positive_ablation_meets_every_threshold(self):
        result = proofs.evaluate_bulwark_ablation(*self.summaries())
        self.assertTrue(result["only_ok"])
        self.assertTrue(result["control_ok"])
        self.assertEqual(result["comparison"], {
            "damage_delta": 85.826, "damage_ratio": 5.241,
            "only_phase2_time": 150.75, "control_phase2_time": 139.7,
            "phase2_delay_s": 11.05,
        })

    def test_each_threshold_violation_is_rejected(self):
        mutations = {
            "too_few_casts": ("only", "bulwark_casts", 2),
            "too_few_breaks": ("only", "shield_breaks", 2),
            "no_absorb": ("only", "shield_absorbed", 0.0),
            "small_delta": ("only", "wave5_damage_total", 69.9),
            "low_ratio": ("only", "wave5_damage_total", 190.0),
            "slow_phase2": ("only", "bergbahn_phases", [{"phase": 2, "time": 143.0}]),
            "control_cast": ("control", "bulwark_casts", 1),
        }
        for name, (side, key, value) in mutations.items():
            only, control = self.summaries()
            if name == "low_ratio":
                control["wave5_damage_total"] = 100.0
            elif name == "small_delta":
                control["wave5_damage_total"] = 40.0
            (only if side == "only" else control)[key] = value
            result = proofs.evaluate_bulwark_ablation(only, control)
            if side == "control":
                self.assertFalse(result["control_ok"], name)
            else:
                self.assertFalse(result["only_ok"], name)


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


class RunCommandTests(unittest.TestCase):
    def test_oserror_returns_failure_and_writes_log(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp_path = Path(tmp)
            with mock.patch.object(proofs.subprocess, "run", side_effect=OSError("missing")):
                result = proofs.run_command(
                    ["missing"], tmp_path / "out.log", 5, tmp_path / "commands.log")
            self.assertEqual(result["returncode"], -1)
            self.assertFalse(result["timed_out"])
            self.assertIn(
                "OSERROR: missing",
                (tmp_path / "out.log").read_text(encoding="utf-8"))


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


def make_trace(path, hero="bollwerk", arena="kurpark", strategy="ranged", threat=0,
               outcome="victory", wave=20, include_threat=True, include_join=True,
               run_start_hero=None, players=1, full=1):
    option, threat_name = proofs.THREAT_OPTIONS.get(threat, ("?", "?"))
    if run_start_hero is None:
        run_start_hero = proofs.load_catalog()["heroes"].get(hero, {}).get(
            "name", "ProofHero")
    lines = []
    if include_join:
        lines.append(trace_line(
            "PLAYER JOIN slot=0 name=WS2PlayerController_0 hero=%s pawn=WS2PlayerPawn_0 "
            "players=1 mod=0" % hero))
    lines.append(trace_line(
        "RUN START players=%d full=%d arena=%s hero=%s run=ABC serial=1"
        % (players, full, arena, run_start_hero)))
    if include_threat:
        lines.append(trace_line(
            "RUN THREAT tier=%d name=%s hp=1.00 dmg=1.00 speed=1.00 xp=+0%% material=+0%%"
            % (threat, threat_name)))
    lines.append(trace_line(
        "CAMPAIGN PROOF LOADOUT weapon=test tier=0 fixed=0 deterministic=1 strategy=%s"
        % strategy))
    lines.append(trace_line(
        "RUN OUTCOME run=1 outcome=%s wave=%d kills=10 level=2 players=1 materials=3"
        % (outcome, wave)))
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def make_spec(**overrides):
    values = dict(
        key="valid_key", label="valid_label", hero="leonidas", strategy="ranged",
        seed=123, arena="kurpark", threat=0, expected_outcome="victory",
        expected_wave=20, min_wave=20,
    )
    values.update(overrides)
    return proofs.CampaignSpec(**values)


class MatrixTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.catalog = proofs.load_catalog()

    def test_default_matrix_is_valid_and_covers_rosters(self):
        specs = proofs.DEFAULT_MATRIX
        self.assertEqual(proofs.validate_campaign_specs(specs, self.catalog), [])
        coverage = proofs.matrix_coverage(specs)
        self.assertEqual(set(coverage["arenas"]), set(self.catalog["arenas"]))
        self.assertEqual(coverage["threats"], [0, 1, 2, 3])
        self.assertEqual(coverage["threat_names"], ["NORMAL", "SCHWER", "ALBTRAUM", "MEISTER"])
        self.assertGreaterEqual(len(coverage["heroes"]), 7)
        self.assertGreaterEqual(len(coverage["seeds"]), 7)
        self.assertGreaterEqual(coverage["campaigns"], 18)
        self.assertGreaterEqual(coverage["victory_guards"], 8)
        self.assertGreaterEqual(coverage["probes"], 10)
        guard_arenas = {
            spec.arena for spec in specs if spec.expected_outcome == "victory"
        }
        self.assertEqual(guard_arenas, set(self.catalog["arenas"]))
        guard_heroes = {
            spec.hero for spec in specs if spec.expected_outcome == "victory"
        }
        self.assertGreaterEqual(len(guard_heroes), 4)
        for tier in (1, 2, 3):
            tier_specs = [spec for spec in specs if spec.threat == tier]
            self.assertTrue(tier_specs, "tier %d is missing" % tier)
            self.assertTrue(
                any(spec.arena != "kurpark" for spec in tier_specs),
                "tier %d needs a probe outside kurpark" % tier)
            self.assertTrue(
                any(spec.hero not in ("bollwerk", "petra") for spec in tier_specs),
                "tier %d needs a hero beyond the baseline duo" % tier)
        higher = [spec for spec in specs if spec.threat > 0]
        self.assertGreaterEqual(len({spec.arena for spec in higher}), 3)
        self.assertGreaterEqual(
            len({spec.hero for spec in higher} - {"bollwerk", "petra"}), 2)
        self.assertEqual(
            sum(coverage["threat_counts"].values()), coverage["campaigns"])
        for hero in coverage["heroes"]:
            self.assertNotIn("mod", self.catalog["heroes"][hero])
        self.assertEqual(
            len(coverage["hero_counts"]), len(coverage["heroes"]))
        self.assertEqual(
            len(coverage["arena_counts"]), len(coverage["arenas"]))

    def test_baseline_runs_keep_their_published_definition(self):
        specs = {spec.key: spec for spec in proofs.DEFAULT_MATRIX}
        bollwerk = specs["bollwerk_ranged_81201"]
        self.assertEqual(
            (bollwerk.label, bollwerk.hero, bollwerk.strategy, bollwerk.seed,
             bollwerk.arena, bollwerk.threat, bollwerk.expected_outcome, bollwerk.expected_wave),
            ("r_bollwerk_81201", "bollwerk", "ranged", 81201, "kurpark", 0, "victory", 20),
        )
        petra = specs["petra_melee_2026"]
        self.assertEqual(
            (petra.label, petra.hero, petra.strategy, petra.seed,
             petra.arena, petra.threat, petra.expected_outcome, petra.expected_wave),
            ("s_petra_2026", "petra", "melee", 2026, "kurpark", 0, "victory", 20),
        )
        selected = proofs.select_campaign_specs(baseline_only=True)
        self.assertEqual([spec.key for spec in selected], list(proofs.BASELINE_KEYS))
        self.assertEqual(len(proofs.select_campaign_specs(False)), len(proofs.DEFAULT_MATRIX))

    def test_matrix_rejects_invalid_specs(self):
        cases = (
            ("unknown hero", dict(hero="missing_hero")),
            ("unknown arena", dict(arena="missing_arena")),
            ("themed hero", dict(hero="brandmauer_afd")),
            ("unknown strategy", dict(strategy="tank")),
            ("zero seed", dict(seed=0)),
            ("negative seed", dict(seed=-4)),
            ("unknown threat", dict(threat=4)),
            ("unknown outcome", dict(expected_outcome="win")),
            ("any with exact wave", dict(expected_outcome="any", expected_wave=20, min_wave=5)),
            ("any without floor", dict(expected_outcome="any", expected_wave=0, min_wave=0)),
            ("min above expected", dict(min_wave=21)),
            ("unsafe label", dict(label="../escape")),
            ("empty key", dict(key="")),
        )
        for label, overrides in cases:
            with self.subTest(label=label):
                errors = proofs.validate_campaign_specs([make_spec(**overrides)], self.catalog)
                self.assertTrue(errors, "%s should be rejected" % label)
        self.assertEqual(proofs.validate_campaign_specs([], self.catalog), ["matrix is empty"])
        probe = make_spec(expected_outcome="any", expected_wave=0, min_wave=5)
        self.assertEqual(proofs.validate_campaign_specs([probe], self.catalog), [])

    def test_matrix_rejects_duplicate_key_or_label(self):
        duplicate_key = [make_spec(key="same", label="one"), make_spec(key="same", label="two")]
        errors = proofs.validate_campaign_specs(duplicate_key, self.catalog)
        self.assertTrue(any("duplicate key" in error for error in errors), errors)
        duplicate_label = [make_spec(key="one", label="same"), make_spec(key="two", label="same")]
        errors = proofs.validate_campaign_specs(duplicate_label, self.catalog)
        self.assertTrue(any("duplicate label" in error for error in errors), errors)


class CampaignArgsTests(unittest.TestCase):
    def test_campaign_args_carry_hero_arena_and_threat(self):
        with tempfile.TemporaryDirectory() as tmp:
            out_dir = Path(tmp)
            command, log, trace, stdout = proofs.campaign_args(
                "scharfschuetze", "ranged", 1103, "m_ranger", out_dir, "suffix",
                arena="warmerdamm", threat=2,
            )
            self.assertIn(
                "L_Arena?autostart=1?arena=warmerdamm?hero=scharfschuetze", command)
            for arg in (
                "-ws2hero=scharfschuetze", "-ws2arena=warmerdamm", "-ws2threat=2",
                "-ws2campaignproofrunseed=1103", "-ws2campaignproofstrategy=ranged",
                "-ws2campaignproofwaves=20", "-saveddirsuffix=suffix",
            ):
                self.assertIn(arg, command)
            self.assertNotIn("-ws2prooforbitang=2.0", command)
            self.assertEqual(trace, out_dir / "m_ranger.trace")
            self.assertEqual(log, out_dir / "m_ranger.log")
            self.assertEqual(stdout, out_dir / "m_ranger.stdout.log")

    def test_defaults_and_melee_orbit_arguments(self):
        with tempfile.TemporaryDirectory() as tmp:
            out_dir = Path(tmp)
            command, _, _, _ = proofs.campaign_args(
                "petra", "melee", 2026, "s_petra", out_dir, "suffix")
            self.assertIn("L_Arena?autostart=1?arena=kurpark?hero=petra", command)
            self.assertIn("-ws2threat=0", command)
            self.assertIn("-ws2prooforbitang=2.0", command)
            self.assertIn("-ws2prooforbitradius=220", command)
            self.assertIn("-ws2proofbossorbitang=2.0", command)


class CampaignIdentityTests(unittest.TestCase):
    def _analysis(self, tmp, **kwargs):
        trace = Path(tmp) / "campaign.trace"
        make_trace(trace, **kwargs)
        return proofs.analyze_trace(trace)

    def test_trace_confirms_requested_hero_arena_strategy_and_threat(self):
        spec = proofs.DEFAULT_MATRIX[0]
        with tempfile.TemporaryDirectory() as tmp:
            analysis = self._analysis(
                tmp, hero="bollwerk", arena="kurpark", strategy="ranged", threat=0)
        self.assertTrue(proofs.campaign_identity_ok(spec, analysis))
        self.assertEqual(analysis["joined_hero"], "bollwerk")
        self.assertEqual(analysis["run_start"]["hero"], "T.Boehmer")
        self.assertEqual(analysis["run_start"]["players"], 1)
        self.assertEqual(analysis["run_start"]["full"], 1)
        self.assertEqual(analysis["run_start"]["arena"], "kurpark")
        self.assertEqual(analysis["strategy"], "ranged")
        self.assertEqual(analysis["threat"], {"tier": 0, "name": "NORMAL"})

    def test_identity_rejects_each_wrong_or_missing_marker(self):
        spec = proofs.DEFAULT_MATRIX[0]
        variants = (
            dict(hero="petra"),
            dict(arena="labor"),
            dict(strategy="melee"),
            dict(threat=1),
            dict(include_threat=False),
            dict(include_join=False),
            dict(run_start_hero="WRONG_HERO"),
            dict(players=2),
            dict(full=0),
        )
        for kwargs in variants:
            with self.subTest(variant=kwargs), tempfile.TemporaryDirectory() as tmp:
                values = dict(hero="bollwerk", arena="kurpark", strategy="ranged", threat=0)
                values.update(kwargs)
                analysis = self._analysis(tmp, **values)
                self.assertFalse(proofs.campaign_identity_ok(spec, analysis))
        self.assertFalse(proofs.campaign_identity_ok(spec, None))

    def test_expectation_rules_for_guards_and_probes(self):
        guard = proofs.DEFAULT_MATRIX[0]
        self.assertTrue(proofs.campaign_expectation_ok(guard, {"outcome": "victory", "wave": 20}))
        self.assertFalse(proofs.campaign_expectation_ok(guard, {"outcome": "defeat", "wave": 20}))
        self.assertFalse(proofs.campaign_expectation_ok(guard, {"outcome": "victory", "wave": 19}))
        self.assertFalse(proofs.campaign_expectation_ok(guard, None))
        probe = make_spec(expected_outcome="any", expected_wave=0, min_wave=5)
        self.assertTrue(proofs.campaign_expectation_ok(probe, {"outcome": "defeat", "wave": 5}))
        self.assertFalse(proofs.campaign_expectation_ok(probe, {"outcome": "defeat", "wave": 4}))
        self.assertTrue(proofs.campaign_expectation_ok(probe, {"outcome": "victory", "wave": 20}))
        for bad_outcome in ("bogus", "", "Victory"):
            self.assertFalse(proofs.campaign_expectation_ok(
                probe, {"outcome": bad_outcome, "wave": 5}))
            self.assertFalse(proofs.campaign_expectation_ok(
                guard, {"outcome": bad_outcome, "wave": 20}))
        for bad_wave in (0, 21, -1, None):
            self.assertFalse(proofs.campaign_expectation_ok(
                probe, {"outcome": "defeat", "wave": bad_wave}))

    def test_campaign_ok_requires_clean_run_identity_and_expectation(self):
        spec = proofs.DEFAULT_MATRIX[0]
        with tempfile.TemporaryDirectory() as tmp:
            analysis = self._analysis(
                tmp, hero="bollwerk", arena="kurpark", strategy="ranged", threat=0)
        good_run = {"returncode": 0, "timed_out": False}
        self.assertTrue(proofs.campaign_ok(spec, good_run, analysis, True))
        self.assertFalse(proofs.campaign_ok(spec, good_run, analysis, False))
        self.assertFalse(proofs.campaign_ok(
            spec, {"returncode": 1, "timed_out": False}, analysis, True))
        self.assertFalse(proofs.campaign_ok(
            spec, {"returncode": 0, "timed_out": True}, analysis, True))
        self.assertFalse(proofs.campaign_ok(spec, good_run, None, True))

    def test_run_campaign_validates_the_written_trace(self):
        spec = proofs.CampaignSpec(
            "petra_probe", "petra_probe", "petra", "melee", 2026, "kurpark", 0)
        with tempfile.TemporaryDirectory() as tmp:
            out_dir = Path(tmp)

            def fake_run(command, log_path, timeout, commands_log):
                trace_arg = next(arg for arg in command if arg.startswith("-ws2trace="))
                make_trace(Path(trace_arg.split("=", 1)[1]), hero="petra", arena="kurpark",
                           strategy="melee", threat=0, outcome="victory", wave=20)
                return {"returncode": 0, "timed_out": False, "elapsed_s": 0.1}

            with mock.patch.object(proofs, "run_command", side_effect=fake_run):
                result = proofs.run_campaign(Path("D:/fake-ue"), out_dir, spec, out_dir / "commands.log")
            self.assertTrue(result["ok"])
            self.assertTrue(result["identity_ok"])
            self.assertTrue(result["expectation_ok"])
            self.assertEqual(result["hero"], "petra")
            self.assertEqual(result["arena"], "kurpark")

            def mismatched_run(command, log_path, timeout, commands_log):
                trace_arg = next(arg for arg in command if arg.startswith("-ws2trace="))
                make_trace(Path(trace_arg.split("=", 1)[1]), hero="leonidas", arena="kurpark",
                           strategy="melee", threat=0, outcome="victory", wave=20)
                return {"returncode": 0, "timed_out": False, "elapsed_s": 0.1}

            with mock.patch.object(proofs, "run_command", side_effect=mismatched_run):
                result = proofs.run_campaign(Path("D:/fake-ue"), out_dir, spec, out_dir / "commands.log")
            self.assertFalse(result["ok"])
            self.assertFalse(result["identity_ok"])

    def test_run_campaign_removes_stale_files_and_cleans_saved_dir(self):
        spec = proofs.CampaignSpec(
            "cleanup_probe", "cleanup_probe", "petra", "melee", 2026, "kurpark", 0)
        with tempfile.TemporaryDirectory() as tmp:
            out_dir = Path(tmp)
            stale_log = out_dir / "cleanup_probe.log"
            stale_stdout = out_dir / "cleanup_probe.stdout.log"
            stale_trace = out_dir / "cleanup_probe.trace"
            stale_log.write_text("old log", encoding="utf-8")
            stale_stdout.write_text("old stdout", encoding="utf-8")
            stale_trace.write_text("old trace", encoding="utf-8")
            saved_dirs = []

            def fake_run(command, log_path, timeout, commands_log):
                trace_arg = next(arg for arg in command if arg.startswith("-ws2trace="))
                make_trace(Path(trace_arg.split("=", 1)[1]), hero="petra", arena="kurpark",
                           strategy="melee", threat=0, outcome="victory", wave=20)
                suffix = next(arg.split("=", 1)[1] for arg in command
                              if arg.startswith("-saveddirsuffix="))
                saved = proofs.ROOT / ("Saved_%s" % suffix)
                (saved / "Logs").mkdir(parents=True, exist_ok=True)
                saved_dirs.append(saved)
                return {"returncode": 0, "timed_out": False, "elapsed_s": 0.1}

            try:
                with mock.patch.object(proofs, "run_command", side_effect=fake_run):
                    result = proofs.run_campaign(
                        Path("D:/fake-ue"), out_dir, spec, out_dir / "commands.log")
            finally:
                for saved in saved_dirs:
                    if saved.exists():
                        shutil.rmtree(saved, ignore_errors=True)
            self.assertTrue(result["ok"])
            self.assertTrue(result["saved_dir_removed"])
            self.assertEqual(len(saved_dirs), 1)
            self.assertFalse(saved_dirs[0].exists())
            self.assertFalse(stale_log.exists())
            self.assertFalse(stale_stdout.exists())
            self.assertIn("RUN OUTCOME", stale_trace.read_text(encoding="utf-8"))


class EvidenceTests(unittest.TestCase):
    def _results(self, specs):
        campaigns = {}
        for spec in specs:
            probe = spec.expected_outcome == "any"
            campaigns[spec.key] = {
                "ok": True,
                "outcome": {
                    "outcome": "defeat" if probe else "victory",
                    "wave": max(spec.min_wave, 5) if probe else 20,
                    "kills": 100, "level": 3, "materials": 50,
                },
                "identity_ok": True,
                "trace": spec.label + ".trace",
                "log": spec.label + ".log",
            }
        blink = {
            "casts": 2, "skipped": 0, "min_moved": 250.0,
            "min_landingDistance": 270.0, "min_landing_required": 250.0,
            "min_margin": 20.0, "min_required_global": 232.5,
            "unsafe_landing": 0, "missing_landing_metric": 0,
            "bergbahn_phase3_casts": 1,
            "bergbahn_phase3_min_landingDistance": 270.0,
            "bergbahn_phase3_min_landing_required": 250.0,
            "bergbahn_phase3_min_margin": 20.0,
        }
        only_summary = {
            "outcome": {"outcome": "victory", "wave": 20, "kills": 3196, "level": 22, "materials": 3578},
            "bergbahn_phases": [{"phase": 2, "time": 150.75}, {"phase": 3, "time": 159.967}],
            "bulwark_casts": 3, "bulwark_cast_times": [1.0, 2.0, 3.0],
            "shield_initial": 408.0, "shield_pulse_gained_total": 459.0,
            "shield_max": 714.0, "shield_breaks": 3, "shield_absorbed": 867.0,
            "wave5_damage_total": 106.063, "wave5_damage": {"melee": 106.063},
            "wave5_damage_counts": {"melee": 1}, "projectile_hits": 0,
        }
        control_summary = {
            "outcome": {"outcome": "victory", "wave": 20, "kills": 3198, "level": 22, "materials": 3428},
            "bergbahn_phases": [{"phase": 2, "time": 139.7}, {"phase": 3, "time": 150.75}],
            "complete": {"hp": 283.38, "time": 1053.117}, "bulwark_casts": 0,
            "wave5_damage_total": 20.237, "wave5_damage": {}, "wave5_damage_counts": {},
        }
        return {
            "matrix": {"coverage": proofs.matrix_coverage(specs)},
            "build": {"ok": True, "succeeded": True},
            "campaigns": campaigns,
            "blink": {"ok": True, "summary": blink},
            "analysis_ok": True,
            "ranged": {"ok": True, "shooter": {"summary": "PASS"},
                      "cover": {"summary": "PASS", "aim": "PASS", "cases": 9, "passed": 9}},
            "automation": {
                "update": {"ok": True, "parsed": {"performed": 1, "success": 1, "failures": [],
                                                 "missing_required": []}, "log": "u.log"},
                "boss": {"ok": True, "parsed": {"performed": 1, "success": 1, "failures": [],
                                               "missing_required": []}, "log": "b.log"},
            },
            "checks": {
                "cpp_balance": {"ok": True, "balanced": True, "run": {"returncode": 0}, "log": "c.log"},
                "wave_balance": {"ok": True, "balanced": None, "run": {"returncode": 0}, "log": "w.log"},
                "progression": {"ok": True, "balanced": None, "run": {"returncode": 0}, "log": "p.log"},
            },
            "runtime_trace": {
                "ok": True, "roster_matches": 160, "expected_rosters": 160,
                "event_matches": 128, "expected_events": 128,
                "pattern_matches": 64, "expected_patterns": 64,
                "ranged_waves": 21, "ranged_share_label": "51.7%-52.3%",
                "report": "runtime_trace_parity.md", "errors": [],
            },
            "bulwark_ablation": {
                "ok": True, "restore_ok": True, "bosses_json_clean": True,
                "comparison": {"damage_delta": 85.826, "damage_ratio": 5.241,
                               "only_phase2_time": 150.75, "control_phase2_time": 139.7,
                               "phase2_delay_s": 11.05},
                "only_bulwark": {"ok": True, "summary": only_summary, "trace": "a.trace"},
                "control": {"ok": True, "summary": control_summary, "trace": "c.trace"},
            },
        }

    def test_evidence_lists_every_matrix_campaign_and_coverage(self):
        specs = proofs.DEFAULT_MATRIX
        results = self._results(specs)
        with tempfile.TemporaryDirectory() as tmp:
            out_dir = Path(tmp)
            proofs.build_evidence(out_dir, results, "abc123", True, specs)
            text = (out_dir / "EVIDENCE.txt").read_text(encoding="utf-8")
        self.assertIn("overall=PASS", text)
        self.assertIn("matrix: campaigns=%d passed=%d" % (len(specs), len(specs)), text)
        self.assertIn("threats=NORMAL,SCHWER,ALBTRAUM,MEISTER", text)
        self.assertIn("victory_guards=", text)
        for spec in specs:
            self.assertIn("campaign %s: ok=1" % spec.key, text)
            self.assertIn("hero=%s strategy=%s seed=%d arena=%s" % (
                spec.hero, spec.strategy, spec.seed, spec.arena), text)
        probe = next(spec for spec in specs if spec.expected_outcome == "any")
        self.assertIn("expected=any(min_wave=%d)" % probe.min_wave, text)
        self.assertIn(
            "runtime trace parity: ok=1 rosters=160/160 events=128/128 patterns=64/64", text)


class RuntimeParityIntegrationTests(unittest.TestCase):
    def test_runtime_parity_uses_only_active_guard_specs(self):
        calls = []

        def fake_compare(trace_dir, guards=None, report_path=None):
            calls.append((Path(trace_dir), list(guards), Path(report_path)))
            return {"ok": True}

        with tempfile.TemporaryDirectory() as tmp, mock.patch.object(
                proofs.runtime_trace_parity, "compare_runtime_traces", side_effect=fake_compare):
            proofs.run_runtime_trace_parity(Path(tmp), proofs.DEFAULT_MATRIX)
            self.assertEqual(len(calls[-1][1]), 8)
            self.assertEqual(calls[-1][2].name, "runtime_trace_parity.md")
            proofs.run_runtime_trace_parity(Path(tmp), proofs.select_campaign_specs(True))
            self.assertEqual(len(calls[-1][1]), 2)
            self.assertEqual({guard[0] for guard in calls[-1][1]}, set(proofs.BASELINE_KEYS))

    def test_overall_gate_requires_runtime_trace_parity(self):
        results = EvidenceTests()._results(proofs.DEFAULT_MATRIX)
        self.assertTrue(all(proofs.overall_step_ok(results)))
        results["runtime_trace"]["ok"] = False
        self.assertFalse(all(proofs.overall_step_ok(results)))


if __name__ == "__main__":
    unittest.main()
