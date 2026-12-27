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

    def test_number_rules_cover_current_docs_and_skip_historic_snapshots(self):
        policy = check_doc_facts.load_policy(ROOT)
        numbers = check_doc_facts.number_documents(ROOT, policy)
        colours = check_doc_facts.colour_documents(ROOT, policy)
        for name in ("README.md", "AGENTS.md", "Docs/Plan-Naechstes-Release.md",
                     "Docs/LAN_VALIDATION_RUNBOOK.md", "Docs/Sehhilfe-Modus-20261211.md",
                     "Docs/SecondaryWeapons-20261218.md", "Docs/Android-Download-Groesse.md"):
            self.assertIn(name, numbers)
        # Historic dated working snapshots stay colour-checked but keep their old totals.
        for name in ("Docs/Balance-Matrix-20261220.md", "Docs/Waffen-Weiterentwicklung.md"):
            self.assertIn(name, colours)
            self.assertNotIn(name, numbers)
        self.assertFalse(any(name.startswith("Docs/Release") for name in numbers))
        self.assertGreater(len(numbers), 60)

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

    def test_colour_copula_and_colour_first_claims_are_detected(self):
        for sentence in ("Die Sehhilfe ist gelb.", "Gelb ist die Markierungsfarbe.",
                         "Der Rahmen wird amber.", "Orange sind die Hinweise."):
            with self.subTest(sentence=sentence):
                violations = self.scan_with(
                    "Docs/Sehhilfe-Modus-20261211.md", f"# Farbe\n\n{sentence}\n")
                self.assertTrue(any("colour claim" in item for item in violations), violations)

    def test_negation_in_another_clause_does_not_hide_wrong_claim(self):
        violations = self.scan_with(
            "Docs/SecondaryWeapons-20261218.md",
            "# HUD\n\nDie Markierung ist gelb, aber das Bild flackert nicht.\n",
        )
        self.assertTrue(any("Die Markierung ist gelb" in item for item in violations), violations)

    def test_trailing_negation_about_another_property_does_not_hide_wrong_claim(self):
        violations = self.scan_with(
            "Docs/SecondaryWeapons-20261218.md",
            "# HUD\n\nDie Markierung ist gelb und nicht gut sichtbar.\n",
        )
        self.assertTrue(any("Markierung ist gelb" in item for item in violations), violations)

    def test_und_nicht_and_sowie_kein_are_flagged(self):
        flagged = (
            "Die Markierung ist gelb und nicht gut sichtbar.",
            "Der Rahmen ist gelb und nicht lesbar.",
            "Die Markierung ist gelb sowie kein guter Kontrast.",
            "Der Hinweis ist amber sowie kein Warnsignal.",
            "Die Markierung ist gelb und nicht entfernt.",
            "Die Markierung ist gelb und wurde nicht entfernt.",
            "Der Rahmen ist gelb und nicht abgelöst.",
            "Die Markierung ist gelb und ohne Entfernung.",
            "Die Markierung ist nicht gut sichtbar und gelb.",
            "Der Rahmen ist nicht stabil und gelb.",
            "Die Markierung ist nicht nur gelb, sondern auch dick.",
            "Der gelbe Rahmen ist nicht entfernt.",
            "Die Markierung ist gelb und nicht mehr vorhanden.",
            "Die Markierung ist gelb und nicht sichtbar.",
            "Die Markierung ist gelb sowie wurde nicht entfernt.",
            "Die Markierung ist gelb und nicht nur sichtbar.",
            "Die Markierung ist gelb, aber nicht abgelöst.",
            "Die Markierung ist gelb und war früher rot.",
            "Die Markierung ist gelb und wurde nie entfernt.",
            "Der Rahmen ist gelb und wurde nicht umgestellt.",
            "Früher war die Markierung rot, heute ist sie gelb.",
            "Gelb ist nicht entfernt.",
            "Gelb ist nicht abgelöst.",
            "Gelb ist nicht umgestellt.",
            "Gelb ist nicht mehr entfernt.",
            "The HUD is yellow.",
            "The marker is yellow.",
            "The marker is yellow and not removed.",
            "Yellow is not removed.",
            "The HUD is yellow and isn't removed.",
            "Yellow isn't removed.",
            "Yellow wasn't removed.",
            "Gelb ist der Rahmen nicht entfernt.",
            "Gelb ist der Rahmen nicht mehr entfernt.",
            "Der Rahmen ist noch gelb.",
            "Der Rahmen ist gelb noch amber.",
            "The HUD isn't yellow, it is amber.",
            "Yellow is not only bright.",
            "Yellow is not just a marker colour.",
            "Gelb ist nicht lediglich hell.",
            "Gelb ist nicht bloß hell.",
            "Yellow is not yet removed.",
            "Yellow is not fully removed.",
            "Yellow is not completely removed.",
            "Gelb ist nicht ganz entfernt.",
            "Gelb ist nicht vollständig abgelöst.",
            "Historisch war der Rahmen gelb und heute ist er amber.",
            "Früher war der Rahmen gelb und der Ring ist amber.",
            "Formerly the HUD was yellow and now the ring is amber.",
            "Yellow won't be removed.",
            "Yellow can't be removed.",
            "Yellow shouldn't be removed.",
            "Yellow will not be removed.",
            "Yellow is never removed.",
            "Yellow is not usually removed.",
            "The HUD will be yellow.",
            "The HUD should be yellow.",
            "The HUD can be yellow.",
            "It is yellow.",
            "Not only yellow is visible.",
            "Not just yellow, but also amber is visible.",
            "Gelb ist der Rahmen lediglich am Rand.",
            "Gelb ist der Rahmen bloß am Rand.",
            "Gelb ist der Rahmen erst seit gestern.",
            "Gelb ist der Rahmen noch.",
            "Gelb ist der Rahmen ganz.",
            "Gelb ist der Rahmen vollständig.",
            "Gelb ist der Rahmen teilweise.",
            "Gelb ist der Rahmen nicht lediglich am Rand.",
            "Gelb ist der Rahmen nicht bloß am Rand.",
            "Gelb ist der Rahmen nicht erst seit gestern.",
            "Gelb ist der Rahmen nicht vollständig entfernt.",
            "Der Rahmen ist nicht erst seit heute gelb.",
            "Der Rahmen ist nicht lediglich hell, sondern gelb.",
            "Kein Rahmen ist gelb, aber der Ring ist amber.",
            "Kein Rahmen ist gelb, und der Ring ist amber.",
            "Weder Rahmen noch Ring sind gelb, aber der Marker ist amber.",
            "Neither the frame nor the ring is yellow, but the marker is amber.",
            "Never is the frame yellow, but the ring is amber.",
            "Historisch war der Rahmen gelb; heute ist der Ring amber.",
            "Historisch war der Rahmen gelb, heute ist der Ring amber.",
            "Historisch war der Rahmen gelb, aber der Ring ist amber.",
            "Historisch war der Rahmen gelb, und der Ring ist amber.",
            "Formerly the HUD was yellow, and the marker is amber.",
            "Früher war der Rahmen gelb sowie der Ring ist amber.",
            "Heute ist der Rahmen gelb, früher war er blau.",
            "Der Rahmen ist gelb, früher war er blau.",
            "Der Rahmen ist gelb, historisch war er blau.",
            "Der Rahmen ist gelb, aber früher war er blau.",
            "Der Rahmen ist gelb und früher war er blau.",
            "Yellow has not been removed.",
            "Yellow has never been removed.",
            "Yellow hasn't been removed.",
            "Yellow may not be removed.",
            "Yellow might not be removed.",
            "Never has the HUD been yellow, but the ring is amber.",
            "Weder ist der Rahmen gelb, aber der Ring ist amber.",
            "Gelb ist der Rahmen nicht im Geringsten entfernt.",
            "Der Rahmen ist gelb, früher war der Ring amber.",
        )
        for sentence in flagged:
            with self.subTest(sentence=sentence):
                violations = self.scan_with(
                    "Docs/SecondaryWeapons-20261218.md", f"# HUD\n\n{sentence}\n")
                self.assertTrue(any("colour claim" in item for item in violations), violations)

    def test_real_negation_and_history_sentences_stay_clean(self):
        allowed = (
            "Die Markierung ist nicht gelb.",
            "Historisch war die Markierung gelb.",
            "Früher war der Rahmen orange; heute ist er lavendel.",
            "Gelb ist nicht die Markierungsfarbe.",
            "Historisch war die Markierung gelb und heute ist sie lavendel.",
            "Die Markierung ist nicht mehr gelb.",
            "Die Markierung war früher gelb.",
            "Die Markierung ist nicht gelb und nicht sauber.",
            "Die Markierung ist nicht gelb, sondern blau.",
            "Die Markierung ist gelb und entfernt.",
            "Die Markierung ist gelb und wurde früher entfernt.",
            "Die Palette ist ohne Gelb, Gold oder Amber.",
            "Der gelbe Rahmen wurde entfernt.",
            "Die gelbe Markierung wurde entfernt.",
            "Goldene Bodenkreise wurden entfernt.",
            "The palette has no yellow/gold/amber entries (removed previously).",
            "The marker is not yellow.",
            "The HUD isn't yellow.",
            "HUD markers aren't yellow.",
            "No HUD element is yellow.",
            "No marker is yellow.",
            "None of the markers is yellow.",
            "Yellow isn't the marker colour.",
            "Yellow isn't visible.",
            "The HUD is not yellow, nor is it amber.",
            "The HUD is not yellow, nor is the marker amber.",
            "No HUD element is yellow, nor is the marker amber.",
            "No HUD element is yellow, nor is it amber.",
            "The HUD is neither yellow nor amber.",
            "Gelb ist nicht die Markierungsfarbe.",
            "Gelb ist der Rahmen nicht.",
            "Gelb ist der Rahmen nicht mehr.",
            "Gelb ist der Rahmen nicht, sondern blau.",
            "Gelb ist der Rahmen nicht und nicht sauber.",
            "Der Rahmen ist weder gelb noch amber.",
            "Der Rahmen ist weder gelb noch sauber.",
            "Der Rahmen ist weder sauber noch gelb.",
            "The HUD is neither clear nor yellow.",
            "No HUD element is yellow, and no marker is amber.",
            "No HUD element is yellow and no marker is amber.",
            "Kein Rahmen ist gelb.",
            "Kein Rahmen ist gelb, und kein Ring ist amber.",
            "Keine Markierung ist gelb.",
            "Gelb ist nicht ganz sichtbar.",
            "Yellow is not yet visible.",
            "Die Palette ist ohne Gelb und Amber.",
            "Die Palette ist ohne Gelb oder Amber.",
            "The HUD will not be yellow.",
            "The HUD won't be yellow.",
            "The HUD can't be yellow.",
            "The HUD shouldn't be yellow.",
            "The HUD doesn't look yellow.",
            "The marker must not be yellow.",
            "The HUD could never be yellow.",
            "The HUD is not always yellow.",
            "Yellow won't be visible.",
            "Yellow can't be visible.",
            "Yellow is never visible.",
            "Yellow is not always visible.",
            "It is not yellow.",
            "It isn't yellow.",
            "Gelb ist der Rahmen noch nicht.",
            "Gelb ist der Rahmen nicht ganz.",
            "Gelb ist der Rahmen nicht vollständig.",
            "Gelb ist der Rahmen nicht teilweise.",
            "Gelb ist der Rahmen ganz und gar nicht.",
            "Der Rahmen ist nicht ganz gelb.",
            "Der Rahmen ist nicht vollständig gelb.",
            "Weder Rahmen noch Ring sind gelb.",
            "Weder der Rahmen noch der Ring ist gelb.",
            "Neither HUD element is yellow.",
            "Neither the frame nor the ring is yellow.",
            "Never is the HUD yellow.",
            "Nowhere is the HUD yellow.",
            "The HUD is nowhere yellow.",
            "Nowhere is yellow used on the HUD.",
            "Nowhere is the marker amber.",
            "Der Rahmen war früher gelb und der Ring ist nicht amber.",
            "Der Rahmen war gelb früher.",
            "The HUD was yellow formerly.",
            "The HUD is no longer yellow.",
            "The HUD has not been yellow.",
            "The HUD hasn't been yellow.",
            "The HUD has never been yellow.",
            "The HUD doesn't appear to be yellow.",
            "Formerly, the HUD was yellow.",
            "Never has the HUD been yellow.",
            "Der Rahmen ist nirgends gelb.",
            "Der Rahmen ist nirgendwo gelb.",
            "Niemals ist der Rahmen gelb.",
            "Weder ist der Rahmen gelb noch der Ring amber.",
            "Gelb ist der Rahmen nicht im Geringsten.",
            "Neither is the HUD yellow.",
            "Der Rahmen war gelb, historisch betrachtet.",
            "The HUD was yellow (formerly).",
            "Yellow has been removed.",
            "Yellow may be removed.",
            "Yellow might be removed.",
            "Yellow hasn't been visible.",
        )
        for sentence in allowed:
            with self.subTest(sentence=sentence):
                violations = self.scan_with(
                    "Docs/SecondaryWeapons-20261218.md", f"# HUD\n\n{sentence}\n")
                self.assertEqual(violations, [])

    def test_weapon_compound_sentence_stays_clean(self):
        violations = self.scan_with(
            "Docs/Android-Download-Groesse.md", "# Größe\n\n15 Waffen-Texturen auf 1024.\n")
        self.assertEqual(violations, [])

    def test_wrong_hud_colour_claim_is_detected(self):
        violations = self.scan_with(
            "Docs/SecondaryWeapons-20261218.md",
            "# Secondary\n\nDer Fortschrittsbalken ist gelb und der Rahmen orange.\n",
        )
        self.assertTrue(any("colour claim" in item for item in violations), violations)

    def test_negated_or_historic_colour_claims_are_allowed(self):
        allowed = (
            "# Farbe\n\nGelb und Amber kommen im Markierungssystem nicht vor "
            "(früher goldene Bodenkreise wurden entfernt).\n\n"
            "Bei den Helden entfallen die goldenen Bodenkreise; sie sind entfernt.\n\n"
            "Die Markierung ist nicht gelb, sondern lavendel.\n\n"
            "Gelb ist nicht die Markierungsfarbe.\n\n"
            "Goldene Bodenkreise wurden entfernt.\n\n"
            "The palette has no yellow/gold/amber entries (removed previously).\n"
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

    def test_wrong_totals_in_any_current_doc_are_detected(self):
        violations = self.scan_with(
            "Docs/Plan-Naechstes-Release.md",
            "# Plan\n\nDie Matrix prüft 7 Arenen und 40 Waffen.\n",
        )
        joined = "\n".join(violations)
        self.assertIn("Docs/Plan-Naechstes-Release.md:3: arenas says 7, data has 8", joined)
        self.assertIn("weapons says 40, data has 48", joined)

    def test_historic_snapshot_totals_are_not_flagged(self):
        violations = self.scan_with(
            "Docs/Balance-Matrix-20261220.md",
            "# Alt\n\n- 7 Arenen, 7 Helden, 45 Waffen.\n",
        )
        self.assertEqual(violations, [])

    def test_weapon_compound_nouns_are_not_counted_as_totals(self):
        violations = self.scan_with(
            "Docs/Android-Download-Groesse.md",
            "# Größe\n\n15 Waffen-Texturen auf 1024, 12 Waffen-Skins.\n",
        )
        self.assertEqual(violations, [])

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
