#!/usr/bin/env python3
"""Tests for Tools/check_doc_facts.py and Config/WS2DocFactsPolicy.json."""
from __future__ import annotations

import contextlib
import io
import unittest
from pathlib import Path

from Tools import check_doc_facts

ROOT = Path(__file__).resolve().parent.parent


class DocFactsRepositoryTests(unittest.TestCase):
    def test_current_documents_are_clean(self):
        self.assertEqual(check_doc_facts.scan(ROOT), [])

    def test_policy_covers_real_data_counts(self):
        policy = check_doc_facts.load_policy(ROOT)
        counts = check_doc_facts.expected_counts(ROOT, policy)
        self.assertEqual(counts["weapons"], 48)
        self.assertEqual(counts["tiers"], 240)
        self.assertEqual(counts["heroes"], 21)
        self.assertEqual(counts["items"], 44)
        self.assertEqual(counts["bosses"], 8)
        self.assertEqual(counts["arenas"], 8)
        self.assertEqual(counts["enemies"], 28)

    def test_historical_release_notes_are_excluded(self):
        policy = check_doc_facts.load_policy(ROOT)
        documents = check_doc_facts.colour_documents(ROOT, policy)
        self.assertIn("README.md", documents)
        self.assertIn("AGENTS.md", documents)
        self.assertIn("Docs/Sehhilfe-Modus-20261211.md", documents)
        self.assertFalse(any(name.startswith("Docs/Release-") for name in documents))
        self.assertFalse(any(name.startswith("Docs/Release/") for name in documents))
        self.assertFalse(any(name.startswith("Docs/evidence/") for name in documents))
        self.assertNotIn("HANDOFF.md", documents)

    def test_agents_totals_match_readme(self):
        text = (ROOT / "AGENTS.md").read_text(encoding="utf-8")
        self.assertIn("48\nweapons/240 tiers", text)
        self.assertIn("8 arenas", text)
        self.assertIn("21 heroes", text)
        self.assertNotIn("40 weapons", text)
        self.assertNotIn("160 tiers", text)
        readme = (ROOT / "README.md").read_text(encoding="utf-8")
        self.assertIn("48 Waffen", readme)


class DocFactsInjectionTests(unittest.TestCase):
    def scan_with(self, override_file: str, text: str) -> list[str]:
        return check_doc_facts.scan(ROOT, overrides={override_file: text})

    def test_wrong_colour_claim_is_detected(self):
        violations = self.scan_with(
            "Docs/Sehhilfe-Modus-20261211.md",
            "# Sehhilfe\n\nDie Sehhilfe zeigt eine goldene Markierung am Boden.\n",
        )
        self.assertTrue(any("Docs/Sehhilfe-Modus-20261211.md:3: colour claim" in item
                            for item in violations), violations)

    def test_wrong_hud_colour_claim_is_detected(self):
        violations = self.scan_with(
            "Docs/SecondaryWeapons-20261218.md",
            "# Secondary\n\nDer Fortschrittsbalken ist gelb und der Rahmen orange.\n",
        )
        self.assertTrue(any("colour claim" in item for item in violations), violations)

    def test_negated_or_historic_colour_claims_are_allowed(self):
        allowed = (
            "# Farbe\n\nGelb und Amber kommen im Markierungssystem nicht vor "
            "(früher goldene Bodenkreise wurden entfernt).\n"
        )
        violations = self.scan_with("Docs/Sehhilfe-Modus-20261211.md", allowed)
        self.assertEqual(violations, [])

    def test_wrong_weapon_total_is_detected(self):
        violations = self.scan_with("README.md", "# README\n\nDas Spiel hat 40 Waffen.\n")
        self.assertTrue(any("weapons says 40, data has 48" in item for item in violations),
                        violations)

    def test_wrong_arena_and_tier_totals_are_detected(self):
        violations = self.scan_with(
            "Docs/Naechste-Schritte-20261218.md",
            "# Plan\n\n7 Arenen, 160 Tiers, 20 Helden.\n",
        )
        joined = "\n".join(violations)
        self.assertIn("arenas says 7, data has 8", joined)
        self.assertIn("tiers says 160, data has 240", joined)
        self.assertIn("heroes says 20, data has 21", joined)

    def test_correct_and_historic_numbers_are_allowed(self):
        text = (
            "# Zahlen\n\n48 Waffen, 240 Tiers, 21 Helden, 44 Items, 8 Arenen, "
            "28 Gegnertypen, 8 Bosse.\n\n"
            "Das Spiel wächst von 40 Waffen auf 48 Waffen.\n"
        )
        violations = self.scan_with("README.md", text)
        self.assertEqual(violations, [])

    def test_cli_reports_violation(self):
        # The repository itself is clean; a direct CLI run must say so.
        out = io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(out):
            code = check_doc_facts.main(["--root", str(ROOT)])
        self.assertEqual(code, 0, out.getvalue())
        self.assertIn("DOC_FACTS_OK", out.getvalue())


if __name__ == "__main__":
    unittest.main()
