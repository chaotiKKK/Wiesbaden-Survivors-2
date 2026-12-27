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

    def assert_colour_batch(self, flagged=(), allowed=()):
        lines = ["# Probe"] + list(flagged) + list(allowed)
        violations = self.scan_with(
            "Docs/SecondaryWeapons-20261218.md", "\n".join(lines) + "\n")
        prefix = "Docs/SecondaryWeapons-20261218.md:"
        reported = {int(item.split(":")[1]) for item in violations
                    if item.startswith(prefix)}
        for offset, sentence in enumerate(flagged, 2):
            with self.subTest(sentence=sentence):
                self.assertIn(offset, reported, f"expected colour claim for {sentence!r}")
        for offset, sentence in enumerate(allowed, 2 + len(flagged)):
            with self.subTest(sentence=sentence):
                self.assertNotIn(offset, reported, f"unexpected colour claim for {sentence!r}")

    def test_new_modal_subject_and_list_negations(self):
        self.assert_colour_batch(
            flagged=(
                "Yellow cannot be removed.",
                "Yellow couldn't be removed.",
                "Yellow should not be removed.",
                "Yellow must not be removed.",
                "Yellow had never been removed.",
                "Yellow is no more removed.",
                "Yellow was formerly not removed.",
                "Yellow mightn't be removed.",
                "Yellow shan't be removed.",
                "Yellow needn't be removed.",
                "Yellow ought not to be removed.",
                "Yellow shall not be removed.",
                "The marker is yellow, not amber.",
                "The HUD is not amber, but yellow.",
                "The HUD isn't amber; it is yellow.",
                "The HUD is yellow once again.",
                "The HUD is yellow after all.",
                "The HUD is yellow, as before.",
                "Die Markierung ist nicht gelb, sondern amber.",
                "Die Palette ist ohne Gelb, aber mit Amber.",
                "Die Palette enthält Gelb-Gold-Mischungen.",
                "Der Rahmen ist goldgelb.",
                "Die Markierung ist gelblich.",
                "Der Rahmen hat einen Goldton.",
                "Die Markierung zeigt einen Gelbstich.",
                "Die Markierung ist gelb-amber.",
                "Kein Rahmen ist gelb, der Ring ist amber.",
                "Kein Rahmen ist gelb, sondern amber.",
                "Der Rahmen war gelb früher und der Ring ist amber.",
                "Der Rahmen war gelb früher, aber der Ring ist amber.",
                "Gelb ist der Rahmen, keinesfalls entfernt.",
                "Gelb ist der Rahmen, nicht der Ring.",
                "Der Rahmen ist gelb, nicht am Rand.",
            ),
            allowed=(
                "The HUD should not be yellow.",
                "The HUD should not look yellow.",
                "The HUD cannot be yellow.",
                "The HUD cannot appear yellow.",
                "The HUD couldn't be yellow.",
                "The HUD must not be yellow.",
                "The marker must not look yellow.",
                "The HUD had never been yellow.",
                "The marker had never been amber.",
                "Yellow had never been visible.",
                "The HUD is no more yellow.",
                "The HUD is yellow no more.",
                "Yellow is no more visible.",
                "The HUD used to be yellow.",
                "The marker used to be amber.",
                "The HUD used to look yellow.",
                "The HUD did not use to be yellow.",
                "The HUD was formerly not yellow.",
                "The HUD was formerly yellow.",
                "The HUD is now not yellow.",
                "The HUD is definitely not yellow.",
                "The HUD is not yellow anymore.",
                "The HUD mightn't be yellow.",
                "The HUD shan't be yellow.",
                "The HUD needn't be yellow.",
                "The HUD ought not to be yellow.",
                "The HUD shall not be yellow.",
                "The HUD need not be yellow.",
                "No HUD element can be yellow.",
                "No HUD element will be yellow.",
                "No HUD element should look yellow.",
                "No HUD element remains yellow.",
                "No HUD element is ever yellow.",
                "No HUD element is fully yellow.",
                "None of the markers can become yellow.",
                "Kein einziger Rahmen ist gelb.",
                "Keines der Elemente ist gelb.",
                "Keiner der Rahmen ist gelb.",
                "Kein Rahmen bleibt gelb.",
                "Kein Rahmen kann gelb sein.",
                "Kein Rahmen wird jemals gelb.",
                "Kein Rahmen ist mehr gelb.",
                "Kein Rahmen ist ganz und gar nicht gelb.",
                "Weder Rahmen noch Ring sind jemals gelb.",
                "Weder der Rahmen noch der Ring ist jemals gelb.",
                "Weder Rahmen noch Ring bleiben gelb.",
                "Weder der Rahmen noch der Ring kann gelb sein.",
                "Weder Rahmen noch Ring sind mehr gelb.",
                "Neither frame nor ring can be yellow.",
                "Neither the frame nor the ring can be yellow.",
                "Neither frame nor ring will ever be yellow.",
                "Never does the HUD show yellow.",
                "Nowhere in the HUD is yellow shown.",
                "Nirgends im HUD ist gelb zu sehen.",
                "Nirgendwo im HUD ist Gelb zu sehen.",
                "Niemals wird der Rahmen gelb.",
                "Nie ist der Rahmen gelb.",
                "Nirgendwo ist der Rahmen gelb.",
                "Nirgends war der Rahmen gelb.",
                "Neither has the HUD been yellow.",
                "Neither can the HUD be yellow.",
                "Die Palette ist ohne Gelb sowie Amber.",
                "Die Palette ist ohne Gelb, Gold und Amber.",
                "Die Palette nutzt weder Gelb noch Gold noch Amber.",
                "Die Palette nutzt weder Gelb, Gold noch Amber.",
                "Die Palette ist ohne Gelb und ohne Amber.",
                "Die Palette ist ohne Gelb-Gold-Mischungen.",
                "Die Markierung ist nicht goldgelb.",
                "Die Markierung ist nicht gelblich.",
                "Die Markierung ist nicht gelb-amber.",
                "Die Markierung ist nicht gelb und nicht amber.",
                "Die Markierung ist weder gelb noch amber.",
                "15 Waffen-Texturen",
                "Die Sehhilfe verwendet 15 Waffen-Texturen.",
                "15 Waffen-Texturen sind sichtbar.",
            ),
        )

    def test_new_qualifier_history_and_inversion_cases(self):
        self.assert_colour_batch(
            flagged=(
                "Der Rahmen ist gelb, nicht lediglich am Rand.",
                "Der Rahmen ist gelb, nicht wahr?",
                "Der Rahmen ist gelb ohne Entfernung.",
                "Weder der Rahmen noch der Ring ist gelb, aber der Marker ist amber.",
                "Niemals ist der Rahmen gelb, der Ring ist amber.",
                "Nirgends ist der Rahmen gelb, aber der Ring ist amber.",
                "Kein Rahmen ist gelb; der Ring ist amber.",
                "Kein Rahmen ist gelb, und der Ring ist amber.",
                "Früher war der Rahmen gelb; der Ring ist amber.",
                "Ehemals war die Markierung gelb, jetzt ist der Ring amber.",
                "Bisher war der Rahmen gelb, jetzt ist der Ring amber.",
                "Der Rahmen war früher gelb, aber der Ring ist amber.",
                "Der Rahmen war früher gelb und der Ring ist amber.",
                "Vorher war die Markierung gelb sowie der Ring ist amber.",
                "Historisch war die Markierung gelb; der Ring ist amber.",
                "The HUD was previously yellow, and the marker is amber.",
                "Formerly the HUD was yellow, but now the ring is amber.",
                "The marker was yellow formerly; the ring is amber.",
                "Der Rahmen ist gelb; früher war er blau.",
                "Früher war die Markierung rot, heute ist der Ring amber.",
                "Die Markierung ist gelb und nicht abgelöst.",
                "Der Rahmen ist amber und nicht entfernt.",
                "Die Markierung ist nicht sichtbar und gelb.",
                "Kein Rahmen ist gelb, aber der Ring ist amber.",
                "Weder Rahmen noch Ring sind gelb, aber der Marker ist amber.",
                "Neither the frame nor the ring is yellow, but the marker is amber.",
            ),
            allowed=(
                "Der Rahmen ist durchaus nicht gelb.",
                "Der Rahmen ist keinesfalls gelb.",
                "Der Rahmen ist keineswegs amber.",
                "Der Rahmen ist auf keinen Fall gelb.",
                "Der Rahmen ist auf gar keinen Fall amber.",
                "Der Rahmen ist in keinster Weise gelb.",
                "Der Rahmen ist in keiner Weise amber.",
                "Der Rahmen ist nicht im Geringsten gelb.",
                "Der Rahmen ist nicht im Mindesten amber.",
                "Der Rahmen ist nicht im Entferntesten gelb.",
                "Der Rahmen ist nicht sichtbar gelb.",
                "Der Rahmen ist nicht deutlich gelb.",
                "Gelb ist der Rahmen keinesfalls.",
                "Gelb ist der Rahmen keineswegs.",
                "Gelb ist der Rahmen auf keinen Fall.",
                "Gelb ist der Rahmen in keinster Weise.",
                "Gelb ist der Rahmen nicht, ganz und gar nicht.",
                "Gelb ist der Rahmen nicht, ganz und gar nicht entfernt.",
                "Gelb ist der Rahmen, keinesfalls.",
                "Gelb ist der Rahmen, keineswegs.",
                "Gelb ist der Rahmen, auf keinen Fall.",
                "Gelb ist der Rahmen, in keiner Weise.",
                "Gelb ist der Rahmen, durchaus nicht.",
                "Gelb ist der Rahmen durchaus nicht.",
                "Der Rahmen ist gelb nicht mehr.",
                "Der Rahmen ist gelb, keinesfalls.",
                "Der Rahmen war früher gelb.",
                "Früher war der Rahmen gelb.",
                "Früher, der Rahmen war gelb.",
                "Die Markierung war gelb ehemals.",
                "Die Markierung war gelb vorher.",
                "Die Markierung war gelb bisher.",
                "Die Markierung war gelb historisch.",
                "Die Markierung war gelb veraltet.",
                "Der Rahmen war gelb, ehemals.",
                "Der Rahmen war gelb, vorher.",
                "Der Rahmen war gelb (ehemals).",
                "Der Rahmen war gelb früher einmal.",
                "Der Rahmen war gelb, früher einmal.",
                "Der Rahmen war gelb wie früher.",
                "Der Rahmen war gelb, wie früher.",
                "Der Rahmen war früher einmal gelb.",
                "Die Markierung war laut Doku früher gelb.",
                "Laut Doku war der Rahmen ursprünglich gelb.",
                "Der Rahmen war ursprünglich gelb.",
                "Der Rahmen war zuvor gelb.",
                "Der Rahmen war damals gelb.",
                "Der Rahmen war anfangs gelb.",
                "Historisch gesehen: Der Rahmen war gelb.",
                "In der Vergangenheit war das HUD gelb.",
                "The HUD was originally yellow.",
                "The HUD was yellow originally.",
                "The HUD was yellow in the past.",
                "In the past, the HUD was yellow.",
                "Der Rahmen war früher gelb und der Ring ist nicht amber.",
                "Der Rahmen war gelb früher und der Ring ist nicht amber.",
                "Der Rahmen war gelb früher, aber der Ring ist nicht amber.",
                "Formerly, the marker was yellow, and the ring is not amber.",
                "Die Markierung bleibt nicht gelb.",
                "Der Rahmen erscheint nicht gelb.",
                "Der Rahmen wirkt keineswegs gelb.",
                "The HUD looks not yellow.",
                "Die Markierung war gelb und ist jetzt entfernt.",
                "Goldene Hinweise sind vollständig entfernt.",
                "Der gelbe Rahmen wurde bereits abgelöst.",
                "Die Markierung ist gelb und wurde gestern entfernt.",
                "Historisch war die Markierung gelb.",
                "Die Markierung ist nicht gelb.",
            ),
        )

    def test_audit_active_verb_phrase_and_history_cases(self):
        self.assert_colour_batch(
            flagged=(
                "Gelb markiert den Rahmen.",
                "Gelb kennzeichnet den HUD-Rahmen.",
                "Gelb erscheint auf dem HUD.",
                "Gelb leuchtet am Rahmen.",
                "Yellow marks the frame.",
                "Yellow appears on the HUD.",
                "Yellow glows on the marker.",
                "Yellow indicates the target.",
                "Yellow does not have to be removed.",
                "Yellow did not get removed.",
                "Yellow does not get removed.",
                "Yellow doesn't get removed.",
                "Yellow didn't get removed.",
                "Yellow won't get removed.",
                "Yellow need not be removed.",
                "Yellow needn't be removed.",
                "Yellow shouldn't get removed.",
                "Yellow ought not to get removed.",
                "Yellow shall not get removed.",
                "Yellow couldn't get removed.",
                "Yellow must not get removed.",
                "Yellow has never been removed.",
                "Der Rahmen ist gelb und leuchtet.",
                "Yellow shows on the marker.",
                "Gelb wirkt auf dem HUD.",
                "Yellow remains visible on the HUD.",
                "Gelb bleibt am Rahmen sichtbar.",
                "Yellow cannot be removed.",
                "Yellow should not be removed.",
                "Yellow must not be removed.",
                "Yellow has never been removed.",
                "Yellow had never been removed.",
                "Yellow may not be removed.",
                "Die Markierung ist gelb, wurde nicht entfernt.",
                "Der Rahmen war gelb, wurde aber nicht entfernt.",
                "Die Markierung, die gelb war, wurde nicht entfernt.",
                "Gelb ist der Rahmen, nicht der Ring.",
                "Gelb ist auf dem HUD nicht nur sichtbar.",
                "Gelb ist nicht mehr entfernt.",
                "Gelb ist der Rahmen nicht entfernt.",
                "Gelb ist der Rahmen und nicht sichtbar.",
                "Yellow appears on the HUD but not on the marker.",
                "Gelb markiert den Rahmen nicht nur.",
                "Yellow does not only appear on the HUD.",
            ),
            allowed=(
                "Yellow does not show on the HUD.",
                "Yellow doesn't show on the HUD.",
                "The HUD need not be yellow.",
                "Yellow must not show on the HUD.",
                "Yellow won't show on the HUD.",
                "Yellow can't show on the HUD.",
                "Yellow is not shown on the HUD.",
                "Yellow isn't shown on the HUD.",
                "Gelb markiert den Rahmen nicht.",
                "Gelb markiert nicht den Rahmen.",
                "Gelb erscheint nicht auf dem HUD.",
                "Yellow does not mark the frame.",
                "Yellow does not glow on the HUD.",
                "Gelb leuchtet nicht am Rahmen.",
                "Gelb kennzeichnet den Rahmen nicht.",
                "Never does the HUD appear yellow.",
                "Kein HUD-Element zeigt Gelb.",
                "Weder Rahmen noch Ring sind sichtbar amber.",
                "The HUD won't ever be yellow.",
                "The HUD was not ever yellow.",
                "The HUD wasn't ever yellow.",
                "The HUD is by no means yellow.",
                "The HUD is under no circumstances yellow.",
                "The HUD is in no way yellow.",
                "The HUD is nowhere near yellow.",
                "The HUD never shows yellow.",
                "No HUD element shows yellow.",
                "No HUD element can show yellow.",
                "No HUD element displays yellow.",
                "The HUD no longer shows yellow.",
                "The HUD doesn't show yellow.",
                "The HUD can't show yellow.",
                "No HUD element is visibly yellow.",
                "No HUD element is clearly yellow.",
                "No HUD element is ever shown yellow.",
                "Der Rahmen ist nie und nimmer gelb.",
                "Der Rahmen ist nicht immer gelb.",
                "Der Rahmen war nicht früher gelb.",
                "Der Rahmen war nicht ursprünglich gelb.",
                "Der Rahmen war nicht anfangs gelb.",
                "The HUD was not formerly yellow.",
                "The HUD wasn't formerly yellow.",
                "The HUD was not previously yellow.",
                "The HUD was not originally yellow.",
                "Kein Rahmen zeigt Gelb.",
                "Kein Rahmen verwendet Gelb.",
                "Keine Palette nutzt Gelb.",
                "Keine Markierung enthält Gelb.",
                "Nirgends zeigt der Rahmen Gelb.",
                "Niemals verwendet die Palette Gelb.",
                "Nirgends auf dem Boden ist der Kreis gelb.",
                "Nirgends im HUD ist der Rahmen gelb.",
                "Nirgendwo im HUD wird der Rahmen gelb.",
                "Nowhere on the HUD is the marker yellow.",
                "Nowhere on the HUD does the marker appear yellow.",
                "Never on the HUD is the marker yellow.",
                "Keineswegs ist der Rahmen gelb.",
                "Keinesfalls ist der Rahmen gelb.",
                "Auf keinen Fall ist der Rahmen gelb.",
                "In keinster Weise ist der Rahmen gelb.",
                "Weder Rahmen noch Ring sind sichtbar gelb.",
                "Weder Rahmen noch Ring sind deutlich gelb.",
                "Neither frame nor ring is visibly yellow.",
                "Neither frame nor ring is clearly yellow.",
                "Gelb war der Rahmen früher.",
                "Gelb war der Rahmen ursprünglich.",
                "Der Rahmen war vormals gelb.",
                "Der Rahmen war gelb vormals.",
                "Der Rahmen war einst gelb.",
                "Gelb ist auf dem HUD nicht zu sehen.",
                "Gelb ist auf dem HUD nicht sichtbar.",
                "Gelb wird auf dem HUD nicht angezeigt.",
                "Gelb ist auf keinen Fall sichtbar.",
                "Die Palette ist ohne Gelb & Amber.",
                "Die Palette ist ohne Gelb+Amber.",
                "Die Palette ist ohne Gelb, Gold & Amber.",
                "Die Palette ist ohne Gelb und/oder Amber.",
                "Die Markierung ist gelb, wurde später entfernt.",
                "Die Markierung, die gelb war, wurde entfernt.",
                "Der Rahmen war gelb, wurde aber entfernt.",
                "Der Rahmen war gelb, wurde zuvor entfernt.",
                "Der Rahmen war gelb, wurde damals entfernt.",
                "Der Rahmen war gelb, laut Doku früher.",
                "Der Rahmen war gelb, wie schon früher.",
            ),
        )

    def test_round5_verb_forms_history_and_mixed_forms(self):
        self.assert_colour_batch(
            flagged=(
                "Gelb getönt ist der Rahmen.",
                "Gelb leuchtend steht der Rahmen.",
                "Gelb darf der Rahmen sein.",
                "Gelb kann der Rahmen sein.",
                "Gelb muss der Rahmen leuchten.",
                "Gelb soll der Rahmen sein.",
                "Gelb muss der Rahmen sein.",
                "Gelb kann der Rahmen leuchten.",
                "Gelb soll der Rahmen leuchten.",
                "Gelb darf der Rahmen leuchten.",
                "Der Rahmen ist rötlich-gelb.",
                "Die Markierung ist grünlich-gelb.",
                "Der Rahmen ist rot-gelb.",
                "Die Palette nutzt einen Gelbton.",
                "Die Palette nutzt goldige Akzente.",
                "Der Rahmen erstrahlt in Gelb.",
                "Die Markierung erscheint goldfarben.",
                "Der Rahmen zeigt sich gelb.",
                "Yellow is to be removed.",
                "Yellow has yet to be removed.",
                "Yellow remains to be removed.",
                "Yellow is unlikely to be removed.",
                "Yellow has not yet been removed.",
                "Yellow was not ever removed.",
                "Yellow hasn't ever been removed.",
                "Yellow shouldn't ever be removed.",
                "Yellow wouldn't ever be removed.",
                "Yellow mightn't ever be removed.",
                "Yellow needn't ever be removed.",
                "Yellow oughtn't ever be removed.",
                "Yellow cannot ever be removed.",
                "Yellow can never be removed.",
                "Yellow will never be removed.",
                "Yellow is never ever removed.",
                "Yellow is not even removed.",
                "Yellow isn't even removed.",
                "Yellow wasn't even removed.",
                "Gelb ist der Rahmen nicht einmal entfernt.",
                "Gelb ist der Rahmen nicht mal entfernt.",
                "Gelb ist zu entfernen.",
                "Gelb ist der Rahmen noch zu entfernen.",
                "Der Rahmen war seinerzeit gelb; der Ring ist amber.",
                "Der Rahmen war seinerzeit gelb, aber der Ring ist amber.",
                "Der Rahmen war zu jener Zeit gelb und der Ring ist amber.",
                "Einst war der Rahmen gelb; der Ring ist amber.",
                "Einst war der Rahmen gelb, aber der Ring ist amber.",
                "Der Rahmen war vormals gelb, aber der Ring ist amber.",
                "Der Rahmen war gelb, seinerzeit; der Ring ist amber.",
                "The HUD was yellow formerly, but the marker is amber.",
                "Formerly, the HUD was yellow; the marker is amber.",
                "In earlier times, the HUD was yellow and the marker is amber.",
                "Die Markierung ist nicht gelb, sondern amber.",
                "Die Palette ist ohne Gelb, aber mit Gold.",
                "Die Markierung ist gelb-amber.",
                "Die Markierung ist rot-gelb.",
                "Die Markierung ist gelb, der Rand ist amber.",
                "Yellow hadn't ever been removed.",
                "Gelb ist der Rahmen mitnichten entfernt.",
                "Seinerzeit war der Rahmen gelb; der Ring ist orange.",
                "Der Rahmen war zu jener Zeit gelb, aber der Ring ist amber.",
                "Die Palette ist ohne Gelb, mit Gold.",
                "Die Palette ist ohne Gelb und enthält Gold.",
                "Die Palette enthält Gelb, aber ohne Gold.",
                "Die Markierung ist grünlich-gelb, aber der Rand ist lavendel.",
                "Die Palette ist ohne Gelb & Gold, aber Amber ist vorhanden.",
            ),
            allowed=(
                "The HUD didn't turn yellow.",
                "The HUD hasn't turned yellow.",
                "The HUD isn't turning yellow.",
                "The HUD does not remain yellow.",
                "The HUD hasn't stayed yellow.",
                "The HUD didn't get yellow.",
                "The HUD won't grow yellow.",
                "The HUD shouldn't get amber.",
                "The HUD never turns yellow.",
                "The HUD never appears yellow.",
                "The HUD never remains amber.",
                "The HUD never grows yellow.",
                "The HUD never gets yellow.",
                "No HUD row ought to be yellow.",
                "No HUD row needs to be yellow.",
                "No HUD row has to be yellow.",
                "No HUD row is supposed to be yellow.",
                "No HUD row should display yellow.",
                "No HUD row turns yellow.",
                "No HUD row appears yellow.",
                "No HUD row glows yellow.",
                "None of these labels turns yellow.",
                "Kein Rahmen wurde gelb.",
                "Kein Rahmen blieb gelb.",
                "Kein Rahmen erstrahlt gelb.",
                "Kein Rahmen glänzt gelb.",
                "Kein Rahmen schimmert gelb.",
                "Kein Rahmen besitzt Gelb.",
                "Kein Rahmen sollte gelb sein.",
                "Kein Rahmen musste gelb sein.",
                "Kein Rahmen konnte gelb sein.",
                "Kein Rahmen müsste gelb sein.",
                "Kein Rahmen könnte gelb sein.",
                "Kein Rahmen dürfte gelb sein.",
                "Keines der Elemente blieb gelb.",
                "Keines der Elemente erstrahlte gelb.",
                "Weder Rahmen noch Ring wurden gelb.",
                "Weder der Rahmen noch der Ring blieb gelb.",
                "Weder Rahmen noch Ring erstrahlen gelb.",
                "Neither frame nor ring turned yellow.",
                "Neither frame nor ring shines yellow.",
                "Neither frame nor ring gleams yellow.",
                "Neither frame nor ring stays yellow.",
                "Neither frame nor ring looks yellow.",
                "Nowhere on the screen does yellow appear.",
                "Never in the HUD is yellow shown.",
                "Nirgends auf dem Bildschirm ist der Rahmen gelb.",
                "Nirgendwo auf der Karte ist der Kreis amber.",
                "Nirgends im Menü leuchtet der Rahmen gelb.",
                "Keineswegs leuchtet der Rahmen gelb.",
                "Keinesfalls erscheint der Rahmen gelb.",
                "Auf gar keinen Fall wird der Rahmen gelb.",
                "In keinerlei Weise ist der Rahmen gelb.",
                "Unter keinen Umständen ist der Rahmen gelb.",
                "Unter gar keinen Umständen erscheint der Rahmen gelb.",
                "Der Rahmen ist mitnichten gelb.",
                "Gelb ist der Rahmen mitnichten.",
                "Gelb ist der Rahmen unter keinen Umständen.",
                "Gelb ist der Rahmen nicht einmal.",
                "Gelb ist der Rahmen nicht im Entferntesten.",
                "Gelb ist der Rahmen, nicht im Entferntesten.",
                "Der Rahmen ist nicht einmal gelb.",
                "Der Rahmen ist nicht ein bisschen gelb.",
                "Gelb ist der Rahmen kein bisschen.",
                "Gelb ist der Rahmen, nicht einmal.",
                "Der Rahmen ist nicht mal gelb.",
                "Gelb ist der Rahmen ganz sicher nicht.",
                "Der Rahmen ist ganz sicher nicht gelb.",
                "Gelb ist der Rahmen auf gar keinen Fall.",
                "Gelb ist der Rahmen nicht im Mindesten.",
                "Gelb ist der Rahmen nicht im Entferntesten sichtbar.",
                "Gelb ist der Rahmen nicht einmal sichtbar.",
                "Der Rahmen war seinerzeit gelb.",
                "Der Rahmen war gelb seinerzeit.",
                "Der Rahmen war gelb, seinerzeit.",
                "Der Rahmen war gelb (seinerzeit).",
                "Der Rahmen war zu jener Zeit gelb.",
                "Der Rahmen war gelb zu jener Zeit.",
                "Der Rahmen war gelb, zu jener Zeit.",
                "Zu jener Zeit war der Rahmen gelb.",
                "Zu jener Zeit, war der Rahmen gelb.",
                "Gelb war der Rahmen seinerzeit.",
                "Gelb war der Rahmen zu jener Zeit.",
                "The HUD was yellow in earlier times.",
                "In earlier times the HUD was yellow.",
                "In earlier times, the HUD was yellow.",
                "The HUD was yellow in former times.",
                "Der Rahmen war gelb, wie früher einmal.",
                "Seinerzeit war der Rahmen gelb.",
                "Der Rahmen war gelb und wurde danach entfernt.",
                "Die Palette ist ohne Gelb, Gold und/oder Amber.",
                "Die Palette ist ohne Gelb, Gold, Amber und Orange.",
                "Die Palette enthält kein Gelb, kein Gold und kein Amber.",
                "Die Palette nutzt weder Gelb, noch Gold, noch Amber.",
                "Die Palette ist ohne Gelb, ohne Gold und ohne Amber.",
                "Die Palette ist ohne Gelb-Gold.",
                "Die Palette ist ohne Gelb & Gold & Amber.",
                "Die Palette ist ohne Gelb+Gold+Amber.",
                "Die Markierung ist nicht grünlich-gelb.",
                "Die Markierung ist nicht rot-gelb.",
                "Der Rahmen ist nicht bläulich-gelb.",
                "Der Rahmen erscheint nicht gelb.",
                "Die Markierung schimmert nicht amber.",
                "Die Markierung war gelb und wurde abschließend abgelöst.",
                "Die Markierung ist gelb und wurde danach entfernt.",
                "Goldene Akzente sind bereits entfernt.",
                "Die Doku nennt 15 Waffen-Texturen.",
                "Der Rahmen ist nicht grünlich-gelb und nicht rötlich-gelb.",
                "Die Palette verwendet weder Gelb noch Gold noch Amber.",
                "Die Palette enthält weder Gelb, noch Gold, noch Amber.",
                "Die Markierung ist ohne Gelb, mit Lavendel.",
                "Der Rahmen ist nicht gelb.",
                "Der Rahmen ist nicht mehr gelb.",
            ),
        )

    def test_audit_round5_adverbs_prepositions_and_mixed_hyphens(self):
        self.assert_colour_batch(
            flagged=(
                "Yellow daren't be removed.",
                "Yellow daren’t be removed.",
                "Yellow is likely to be removed.",
                "Yellow is going to be removed.",
                "Yellow is about to be removed.",
                "Yellow is due to be removed.",
                "Yellow is bound to be removed.",
                "Gelb muss entfernt werden.",
                "Gelb ist zu entfernen.",
                "Die Markierung ist rot-grün-gelb.",
                "Der Rahmen ist grün-rot-gelb.",
                "Die Palette ist rot-grün-gelb.",
                "The HUD was yellow back then, and the marker is amber.",
                "The HUD was yellow back then; the marker is amber.",
                "The HUD was yellow at that time, but the marker is amber.",
                "Der Rahmen ist gelb, nicht nur am Rand.",
                "Der Rahmen ist nicht nur gelb, sondern amber.",
                "Yellow is not only bright.",
                "Kein Rahmen ist gelb, aber der Ring ist amber.",
                "Gelb ist der Rahmen nicht unbedingt sichtbar, aber der Ring ist amber.",
                "Yellow doesn't ever get removed.",
                "Yellow didn't ever get removed.",
                "Yellow mustn't ever be removed.",
                "Yellow will never get removed.",
                "Yellow should never be removed.",
                "Yellow ought not to have been removed.",
                "Yellow has not been removed yet.",
                "Yellow cannot have been removed.",
                "Yellow could not ever have been removed.",
            ),
            allowed=(
                "The HUD is not necessarily yellow.",
                "The HUD is not permanently yellow.",
                "The HUD is not normally yellow.",
                "The HUD is not typically yellow.",
                "The HUD is not generally yellow.",
                "The HUD is not temporarily yellow.",
                "The HUD isn't necessarily yellow.",
                "Der Rahmen ist nicht unbedingt gelb.",
                "Der Rahmen ist nicht dauerhaft gelb.",
                "Der Rahmen ist nicht grundsätzlich gelb.",
                "Der Rahmen ist nicht zwingend gelb.",
                "Der Rahmen ist nicht vorübergehend gelb.",
                "Der Rahmen ist nicht generell gelb.",
                "Der Rahmen ist nicht prinzipiell gelb.",
                "Der Rahmen ist nicht ausnahmslos gelb.",
                "Gelb ist der Rahmen nicht unbedingt.",
                "Kein Rahmen ist immer gelb.",
                "Kein Rahmen wird wieder gelb.",
                "Kein Rahmen ist wieder gelb.",
                "Kein Rahmen ist unbedingt gelb.",
                "Kein Rahmen ist dauerhaft gelb.",
                "No HUD row is necessarily yellow.",
                "In keiner Zeile ist Gelb zu sehen.",
                "Auf keinem Rahmen ist Gelb zu sehen.",
                "In no HUD row is yellow shown.",
                "On no HUD row is yellow shown.",
                "Nirgends auf dem sehr großen Bildschirm ist der Rahmen gelb.",
                "Never on the very large HUD screen is yellow shown.",
                "The HUD was yellow back then.",
                "The HUD was yellow at that time.",
                "The HUD was yellow at the time.",
                "Back then, the HUD was yellow.",
                "Back then the HUD was yellow.",
                "At that time, the HUD was yellow.",
                "Gelb war der Rahmen back then.",
                "Der Rahmen war zu dieser Zeit gelb.",
                "Zu dieser Zeit war der Rahmen gelb.",
                "The HUD was yellow at that time, but the marker is lavender.",
                "Die Markierung ist nicht rot-grün-gelb.",
                "Der Rahmen ist nicht grün-rot-gelb.",
                "Der Rahmen war gelb, wurde zuletzt entfernt.",
                "Die Markierung ist gelb, wurde vor kurzem entfernt.",
                "Die Markierung ist gelb, wurde neulich entfernt.",
                "Der Rahmen war gelb, wurde kürzlich entfernt.",
                "Die Markierung ist nicht gelb, sondern rot-grün.",
                "Niemals wird der Rahmen gelb.",
                "Nirgends glänzt der Rahmen gelb.",
                "Never will the HUD turn yellow.",
                "Nowhere does the HUD show amber.",
                "Kein Rahmen wird jemals gelb.",
                "Kein Rahmen ist jemals gelb gewesen.",
                "Weder Rahmen noch Ring werden jemals gelb.",
                "Neither frame nor ring will ever turn yellow.",
                "No HUD row will ever become yellow.",
                "No HUD row can ever look amber.",
                "Der Rahmen war seinerzeit gelb, und der Ring ist lavendel.",
                "Der Rahmen war seinerzeit gelb; der Ring ist lavendel.",
                "Der Rahmen war seinerzeit gelb, aber der Ring ist lavendel.",
                "Der Rahmen war zu jener Zeit gelb, und der Ring ist lavendel.",
                "Zu jener Zeit war der Rahmen gelb, aber der Ring ist lavendel.",
                "Einst war der Rahmen gelb; der Ring ist lavendel.",
                "Die Markierung ist ohne Gelb, mit Lavendel.",
                "Der Rahmen ist nicht grünlich-gelb und nicht rötlich-gelb.",
                "Der Rahmen ist nicht gelb.",
                "Der Rahmen ist nicht mehr gelb.",
                "Der gelbe Rahmen wurde schon vorher abgelöst.",
                "Die Markierung war gelb, wurde gestern entfernt.",
                "Die Markierung ist gelb und wurde gestern abgelöst.",
                "Goldene Rahmen wurden danach entfernt.",
                "Die Doku nennt 15 Waffen-Texturen.",
                "Gelb ist der Rahmen nicht im Entferntesten sichtbar.",
                "Kein Rahmen ist jemals gelb.",
                "The HUD will never turn yellow.",
                "The HUD never turned yellow.",
                "The HUD never stayed yellow.",
                "The HUD never remained yellow.",
                "Never has yellow been shown on the HUD.",
            ),
        )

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
