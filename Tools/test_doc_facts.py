#!/usr/bin/env python3
"""Tests for Tools/check_doc_facts.py and Config/WS2DocFactsPolicy.json."""
from __future__ import annotations

import contextlib
import copy
import io
import json
import re
import tempfile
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

    def test_colour_grammar_lists_have_single_source(self):
        raw = json.loads((ROOT / check_doc_facts.POLICY_PATH).read_text(encoding="utf-8"))
        self.assertEqual(raw["schema"], 4)
        colour = raw["colour"]
        self.assertNotIn("negation_words", colour)
        grammar = check_doc_facts.colour_grammar(raw)
        fragments = check_doc_facts.colour_fragments(raw)
        words = grammar["colour_words"]
        word_keys = [form["key"] for form in words["forms"]]
        by_key = {form["key"]: form for form in words["forms"]}
        expected_colour_word = (
            f"(?:{words['compound_prefix']})*(?:"
            + "|".join(form.get("pattern", form["key"]) for form in words["forms"])
            + f")(?:{'|'.join(words['suffixes'])})?"
        )
        expected_capitalised = "|".join(
            by_key[key]["key"][:1].upper() + by_key[key]["key"][1:]
            for key in words["capitalised_order"]
        )
        expected_capitalised_word = (
            f"(?:{words['compound_prefix']})*(?:{expected_capitalised})"
        )
        red = grammar["red_colour_word"]
        red_prefixes = "|".join(red["prefixes"])
        red_suffixes = "|".join(red["suffixes"])
        red_alternatives = [
            rf"(?:{red_prefixes})?{red['inflected_forms'][0]}(?:{red_suffixes})?"
        ]
        red_alternatives.extend(
            rf"{form}(?:{red_suffixes})?" for form in red["inflected_forms"][1:]
        )
        red_alternatives.extend(red["fixed_forms"])
        expected_red = "(?:(?:" + "|".join(red_alternatives) + "))"
        expected_claim_nouns = "|".join(
            grammar["colour_nouns"] + grammar["colour_claim_nouns"])
        expected_modifiers = "|".join(grammar["colour_modifiers"])
        connectives = grammar["connectives"]
        expected_clause_splitters = (
            r"[.,;:!?()]|\b(?:"
            + "|".join(connectives["clause_break"] + connectives["clause_extra"])
            + r")\b"
        )
        expected_postfix_splitters = (
            r"[.,;:!?()]|\b(?:" + "|".join(connectives["clause_break"]) + r")\b"
        )
        self.assertEqual(fragments["COLOUR_WORD"], expected_colour_word)
        self.assertEqual(fragments["CAPITALISED_COLOUR_WORD"], expected_capitalised_word)
        self.assertEqual(fragments["COLOUR_NOUNS"], "|".join(grammar["colour_nouns"]))
        self.assertEqual(fragments["COLOUR_CLAIM_NOUNS"], expected_claim_nouns)
        self.assertEqual(fragments["COLOUR_MODIFIERS"], expected_modifiers)
        self.assertEqual(fragments["DOUBLE_ABSENCE_HEDGES"],
                         "|".join(grammar["double_absence_hedges"]))
        self.assertEqual(fragments["RED_COLOUR_WORD"], expected_red)
        self.assertEqual(fragments["CLAUSE_SPLITTERS"], expected_clause_splitters)
        self.assertEqual(fragments["POSTFIX_SPLITTERS"], expected_postfix_splitters)

        # Pattern templates use grammar placeholders, never copied regex fragments.
        self.assertEqual(len(colour["patterns"]), 5)
        self.assertIn("{COLOUR_WORD}", colour["patterns"][0])
        self.assertIn("{COLOUR_CLAIM_NOUNS}", colour["patterns"][0])
        self.assertNotIn("{COLOUR_NOUNS}", colour["patterns"][0])
        self.assertIn("{COLOUR_NOUNS}", colour["patterns"][1])
        self.assertIn("{COLOUR_WORD}", colour["patterns"][1])
        self.assertIn("{CAPITALISED_COLOUR_WORD}", colour["patterns"][2])
        self.assertIn("{COLOUR_MODIFIERS}", colour["patterns"][3])
        for index in (3, 4):
            self.assertIn("{NEGATED_COPULAS}", colour["patterns"][index])
            self.assertIn("{COLOUR_VERBS}", colour["patterns"][index])
            self.assertIn("{COLOUR_WORD}", colour["patterns"][index])
            self.assertNotIn("isn['’]t", colour["patterns"][index])
        negation_words = grammar["negation"]["words"]
        self.assertEqual(negation_words.count("{NEGATED_COPULAS}"), 1)
        self.assertNotIn("isn['’]t", negation_words)
        for index, pattern in enumerate(colour["patterns"]):
            if index not in (3, 4):
                self.assertNotIn("{NEGATED_COPULAS}", pattern)
                self.assertNotIn("{COLOUR_VERBS}", pattern)
            if index != 1:
                self.assertNotIn("{COLOUR_NOUNS}", pattern)
            if index != 0:
                self.assertNotIn("{COLOUR_CLAIM_NOUNS}", pattern)
            if index != 3:
                self.assertNotIn("{COLOUR_MODIFIERS}", pattern)
            if index != 2:
                self.assertNotIn("{CAPITALISED_COLOUR_WORD}", pattern)

        # No colour-word/noun regex is repeated in policy templates or tool source.
        literals = ("goldgelb", "markierung|marker", "Gelb|Gold", "[a-zäöüß]+-",
                    "dunkel|hell", "unbedingt")
        for pattern in colour["patterns"]:
            for fragment in fragments.values():
                self.assertNotIn(fragment, pattern)
            for literal in literals:
                self.assertNotIn(literal, pattern)
        source = Path(check_doc_facts.__file__).read_text(encoding="utf-8")
        for fragment in fragments.values():
            self.assertNotIn(fragment, source)
        for literal in ("goldgelb\\w*", "markierung|marker|ring",
                        "(?:[a-zäöüß]+-)*(?:", "Gelb|Gold|Yellow",
                        "unbedingt|notwendigerweise", "betrachtet|gesehen",
                        "(?:ohne|without)", "weiteres|weiteren|weiterem|weiterer",
                        "getönt|gefärbt", "geringsten|mindesten|entferntesten",
                        "nur|lediglich|bloß|only|just|merely|solely|erst",
                        "weder|neither", "noch|nor", "und/oder|and/or",
                        "war|waren|ist|sind|wurde|wurden|wird|werden"):
            self.assertNotIn(literal, source)

        # Verb, filler, history and colour regex entries are unique and disjoint.
        verbs = grammar["verbs"]
        for name in ("copula_claim", "copula_only", "finite_only", "negated_copula_patterns"):
            self.assertEqual(len(verbs[name]), len(set(verbs[name])), name)
        self.assertFalse(set(verbs["copula_claim"]) & set(verbs["copula_only"]))
        self.assertFalse((set(verbs["copula_claim"]) | set(verbs["copula_only"]))
                         & set(verbs["finite_only"]))
        fillers = grammar["fillers"]
        seen_fillers: set[str] = set()
        for name, tokens in fillers.items():
            self.assertEqual(len(tokens), len(set(tokens)), name)
            self.assertFalse(seen_fillers & set(tokens), name)
            seen_fillers |= set(tokens)
        history = [entry["text"] for entry in grammar["history"]]
        history_fillers = [entry["text"] for entry in grammar["history"] if entry.get("filler")]
        self.assertEqual(len(history), len(set(history)))
        self.assertTrue(history_fillers)
        self.assertFalse(set(history_fillers) - set(history))
        self.assertEqual(len(word_keys), len(set(word_keys)))
        self.assertEqual(len(words["capitalised_order"]), len(set(words["capitalised_order"])))
        self.assertTrue(set(words["capitalised_order"]) <= set(word_keys))
        self.assertTrue(words["compound_prefix"])
        self.assertTrue(words["suffixes"])
        self.assertEqual(len(grammar["colour_nouns"]), len(set(grammar["colour_nouns"])))
        hedges = grammar["double_absence_hedges"]
        self.assertEqual(len(hedges), len(set(hedges)))
        for field in ("prefixes", "suffixes", "inflected_forms", "fixed_forms"):
            self.assertEqual(len(red[field]), len(set(red[field])), field)
        self.assertTrue(red["prefixes"] and red["suffixes"] and red["inflected_forms"])
        for field in ("colour_claim_nouns", "colour_modifiers"):
            self.assertEqual(len(grammar[field]), len(set(grammar[field])), field)
        self.assertTrue(grammar["colour_claim_nouns"] and grammar["colour_modifiers"])

        history_markers = grammar["history_markers"]
        self.assertEqual(set(history_markers), {"prefixes", "postfixes"})
        self.assertEqual(len(history_markers["prefixes"]),
                         len(set(history_markers["prefixes"])))
        marker_texts = [entry["text"] for entry in history_markers["postfixes"]]
        self.assertEqual(len(marker_texts), len(set(marker_texts)))
        self.assertTrue(marker_texts)
        for entry in history_markers["postfixes"]:
            self.assertTrue(entry["text"])
            self.assertTrue(set(entry) <= {"text", "intro"})
            if "intro" in entry:
                self.assertIsInstance(entry["intro"], bool)

        negation = grammar["negation"]
        self.assertEqual(set(negation), {
            "words", "absence", "prepositions", "quantifiers", "inversion", "pair",
            "continuation", "trailing_degree_prefix", "trailing_degree",
            "trailing_conjunction", "blocked_followers", "late_excluded",
            "late_absence_words", "absence_followup",
        })
        for field in ("absence", "prepositions", "quantifiers", "inversion",
                      "trailing_degree_prefix", "trailing_degree",
                      "trailing_conjunction", "blocked_followers", "late_excluded",
                      "late_absence_words", "absence_followup"):
            self.assertEqual(len(negation[field]), len(set(negation[field])), field)
        for nested, fields in (("pair", ("start", "end")),
                               ("continuation", ("connectors", "copulas"))):
            self.assertEqual(set(negation[nested]), set(fields))
            for field in fields:
                values = negation[nested][field]
                self.assertEqual(len(values), len(set(values)), f"{nested}.{field}")
                self.assertTrue(values)
        removal = grammar["removal"]
        self.assertEqual(set(removal), {"pending_prefixes", "pending_verbs", "pending_to",
                                        "pending_german", "passive_verbs",
                                        "comma_auxiliaries"})
        for field, values in removal.items():
            self.assertEqual(len(values), len(set(values)), field)
            self.assertTrue(values)
        for field in ("tail_contrast", "tail_split", "late_scope", "list_gap",
                      "list_previous", "list_next", "clause_break", "clause_extra"):
            values = connectives[field]
            self.assertEqual(len(values), len(set(values)), field)
            self.assertTrue(values)
        bridge = connectives["absence_bridge"]
        self.assertEqual(set(bridge), {"connectors", "particle"})
        self.assertEqual(len(bridge["connectors"]), len(set(bridge["connectors"])))
        self.assertTrue(bridge["connectors"] and bridge["particle"])

        # Policy history terms are added from grammar, never listed twice.
        exemption_lower = {item.lower() for item in colour["exemptions"]}
        self.assertFalse(exemption_lower & {item.lower() for item in history})
        resolved = check_doc_facts.load_policy(ROOT)
        self.assertEqual(resolved["colour"]["exemptions"],
                         colour["exemptions"] + [item.lower() for item in history])
        placeholders = {
            "COLOUR_WORD": expected_colour_word,
            "CAPITALISED_COLOUR_WORD": expected_capitalised_word,
            "COLOUR_NOUNS": "|".join(grammar["colour_nouns"]),
            "COLOUR_CLAIM_NOUNS": expected_claim_nouns,
            "COLOUR_MODIFIERS": expected_modifiers,
            "RED_COLOUR_WORD": expected_red,
            "DOUBLE_ABSENCE_HEDGES": "|".join(grammar["double_absence_hedges"]),
            "NEGATED_COPULAS": "|".join(verbs["negated_copula_patterns"]),
            "COLOUR_VERBS": "|".join(verbs["copula_claim"]),
            "CLAUSE_SPLITTERS": expected_clause_splitters,
            "POSTFIX_SPLITTERS": expected_postfix_splitters,
        }
        placeholder = re.compile(r"\{([A-Z][A-Z_]*)\}")

        def expand(template: str) -> str:
            return placeholder.sub(lambda match: placeholders[match.group(1)], template)

        self.assertEqual(len(resolved["colour"]["patterns"]), len(colour["patterns"]))
        self.assertEqual(resolved["colour"]["patterns"],
                         [expand(pattern) for pattern in colour["patterns"]])
        self.assertEqual(resolved["colour"]["clause_splitters"], expected_clause_splitters)
        self.assertEqual(resolved["colour"]["postfix_splitters"], expected_postfix_splitters)
        resolved_negation_words: list[str] = []
        for word in negation["words"]:
            if word == "{NEGATED_COPULAS}":
                resolved_negation_words.extend(verbs["negated_copula_patterns"])
            else:
                resolved_negation_words.append(expand(word))
        self.assertEqual(resolved["colour"]["negation_words"], resolved_negation_words)
        for pattern in resolved["colour"]["patterns"]:
            self.assertIsNone(placeholder.search(pattern))
        for value in (resolved["colour"]["clause_splitters"],
                      resolved["colour"]["postfix_splitters"]):
            self.assertIsNone(placeholder.search(value))
        for word in resolved["colour"]["negation_words"]:
            self.assertIsNone(placeholder.search(word))
        self.assertTrue(set(resolved["colour"]["negation_words"])
                        >= set(verbs["negated_copula_patterns"]))
        for token in verbs["negated_copula_patterns"]:
            self.assertIn(token, resolved["colour"]["negation_words"])
        self.assertEqual(check_doc_facts.DEFAULT_RULES.absence_words,
                         frozenset(negation["absence"]))
        self.assertFalse(hasattr(check_doc_facts.DEFAULT_RULES, "subject_negation"))
        self.assertFalse(hasattr(check_doc_facts.DEFAULT_RULES, "prepositional_negation"))

        # Derived module tables come from the same grammar source.
        self.assertIsNotNone(check_doc_facts.DEFAULT_RULES.colour_word.search(
            "Der Rahmen ist gelb."))
        self.assertIsNotNone(check_doc_facts.DEFAULT_RULES.double_absence_hedges.search(
            "nicht unbedingt"))
        self.assertEqual(set(check_doc_facts.FINITE_VERBS.split("|")),
                         set(verbs["copula_claim"]) | set(verbs["copula_only"])
                         | set(verbs["finite_only"]))
        self.assertEqual(set(check_doc_facts.COPULA_VERBS),
                         set(verbs["copula_claim"]) | set(verbs["copula_only"]))
        self.assertEqual(set(check_doc_facts.NEGATION_FILLER_PREPOSITIONS.split("|")),
                         set(fillers["prepositions"]))
        self.assertEqual(set(check_doc_facts.TRAILING_NEGATION_QUALIFIERS.split("|")),
                         set(fillers["qualifiers"]))
        self.assertEqual(
            set(check_doc_facts.SUBJECT_FILLERS.split("|")),
            set(fillers["prepositions"]) | set(fillers["qualifiers"]) | set(fillers["common"])
            | set(fillers["subject_negation"]) | set(fillers["subject_direct"])
            | set(fillers["subject_only"]),
        )
        self.assertEqual(
            set(check_doc_facts.NEGATION_FILLERS.split("|")),
            set(fillers["prepositions"]) | set(fillers["qualifiers"]) | set(fillers["common"])
            | set(fillers["subject_negation"]) | set(fillers["negation_direct"])
            | set(fillers["negation_only"]),
        )
        raw_direct = check_doc_facts.DIRECT_FILLERS
        prefix, suffix = "(?:(?:", r")\s+){0,6}"
        self.assertTrue(raw_direct.startswith(prefix) and raw_direct.endswith(suffix))
        direct_tokens = set(raw_direct[len(prefix):-len(suffix)].split("|"))
        self.assertEqual(
            direct_tokens,
            set(fillers["prepositions"]) | set(fillers["qualifiers"]) | set(fillers["common"])
            | set(fillers["subject_direct"]) | set(fillers["negation_direct"])
            | set(fillers["direct_only"]) | set(history_fillers),
        )

    def _write_policy_root(self, directory: str, raw: dict) -> Path:
        root = Path(directory)
        (root / "Config").mkdir(parents=True, exist_ok=True)
        (root / check_doc_facts.POLICY_PATH).write_text(
            json.dumps(raw, ensure_ascii=False, indent=2), encoding="utf-8")
        return root

    def test_scan_uses_grammar_from_requested_root(self):
        raw = json.loads((ROOT / check_doc_facts.POLICY_PATH).read_text(encoding="utf-8"))
        raw["colour"]["grammar"]["history"].append({"text": "gestern"})
        raw["colour"]["grammar"]["colour_words"]["forms"].append({"key": "gruen"})
        raw["colour"]["grammar"]["double_absence_hedges"].remove("unbedingt")
        raw["documents"]["colour_files"] = ["Doc.md"]
        raw["documents"]["colour_roots"] = []
        raw["documents"]["colour_exclude"] = []
        raw["documents"]["number_exclude"] = []
        raw["numbers"]["rules"] = []
        text = ("# Farbe\n\nDer Rahmen war gelb gestern.\n\nDer Rahmen war gruen.\n\n"
                "Der Rahmen ist nicht unbedingt ohne Rot.\n")
        with tempfile.TemporaryDirectory() as directory:
            root = self._write_policy_root(directory, raw)
            (root / "Doc.md").write_text(text, encoding="utf-8")
            violations = check_doc_facts.scan(root)
        self.assertEqual(len(violations), 2, violations)
        self.assertTrue(any("gruen" in item for item in violations), violations)
        self.assertTrue(any("ohne Rot" in item for item in violations), violations)
        self.assertNotIn("gestern", check_doc_facts.HISTORY_WORDS)
        self.assertIsNone(check_doc_facts.DEFAULT_RULES.colour_word.search(
            "Der Rahmen war gruen."))
        default = check_doc_facts.scan(
            ROOT, overrides={"Docs/Sehhilfe-Modus-20261211.md": text})
        self.assertEqual(len(default), 1, default)
        self.assertIn("gelb", default[0])

    def test_scan_uses_negation_modifier_and_marker_grammar_per_root(self):
        raw = json.loads((ROOT / check_doc_facts.POLICY_PATH).read_text(encoding="utf-8"))
        grammar = raw["colour"]["grammar"]
        grammar["negation"]["words"].append("quark")
        grammar["colour_modifiers"].append("quarkend")
        grammar["history_markers"]["postfixes"].append({"text": "quark"})
        raw["documents"]["colour_files"] = ["Doc.md"]
        raw["documents"]["colour_roots"] = []
        raw["documents"]["colour_exclude"] = []
        raw["documents"]["number_exclude"] = []
        raw["numbers"]["rules"] = []
        text = ("# Test\n\n"
                "Der Rahmen ist quark gelb.\n\n"
                "Der Rahmen war gelb quarkend ist.\n\n"
                "Der Rahmen war gelb historisch quark.\n")
        with tempfile.TemporaryDirectory() as directory:
            root = self._write_policy_root(directory, raw)
            (root / "Doc.md").write_text(text, encoding="utf-8")
            violations = check_doc_facts.scan(root)
            resolved = check_doc_facts.load_policy(root)
        self.assertEqual(len(violations), 1, violations)
        self.assertIn("gelb quarkend ist", violations[0])
        self.assertIn("quark", resolved["colour"]["negation_words"])
        self.assertIn("quarkend", check_doc_facts.colour_fragments(raw)["COLOUR_MODIFIERS"])
        default = check_doc_facts.scan(
            ROOT, overrides={"Docs/Sehhilfe-Modus-20261211.md": text})
        self.assertEqual(len(default), 3, default)
        self.assertTrue(any("quark gelb" in item for item in default), default)
        self.assertTrue(any("gelb quarkend ist" in item for item in default), default)
        self.assertTrue(any("historisch quark" in item for item in default), default)

    def test_custom_grammar_alternations_and_absence_order_are_safe(self):
        raw = json.loads((ROOT / check_doc_facts.POLICY_PATH).read_text(encoding="utf-8"))
        grammar = raw["colour"]["grammar"]
        grammar["negation"]["absence"].reverse()
        grammar["removal"]["pending_to"].append("in")
        grammar["negation"]["trailing_degree_prefix"].append("am")
        grammar["negation"]["trailing_conjunction"].append("oder")
        resolved = copy.deepcopy(raw)
        check_doc_facts._resolve_colour_policy(resolved)
        rules = check_doc_facts.compile_colour_rules(resolved)
        self.assertIn("(?:to|in)", rules.pending_removal.pattern)
        self.assertTrue(rules.pending_removal.search(" in be "))
        self.assertIn("ohne", rules.late_followers.pattern)
        self.assertNotIn("without", rules.late_followers.pattern)
        self.assertTrue(rules.trailing_negation.search("nicht am geringsten."))
        self.assertTrue(rules.subject_final_negation.search(
            " ist der rahmen nicht oder keinerlei hell"))

    def test_malformed_policy_reports_doc_facts_error(self):
        raw = json.loads((ROOT / check_doc_facts.POLICY_PATH).read_text(encoding="utf-8"))
        cases: dict[str, dict] = {}
        missing = copy.deepcopy(raw)
        del missing["colour"]["grammar"]["fillers"]["negation_only"]
        cases["missing filler group"] = missing
        missing_words = copy.deepcopy(raw)
        del missing_words["colour"]["grammar"]["colour_words"]
        cases["missing colour words"] = missing_words
        old_schema = copy.deepcopy(raw)
        old_schema["schema"] = 3
        cases["old schema"] = old_schema
        missing_negation = copy.deepcopy(raw)
        del missing_negation["colour"]["grammar"]["negation"]
        cases["missing negation grammar"] = missing_negation
        missing_markers = copy.deepcopy(raw)
        del missing_markers["colour"]["grammar"]["history_markers"]
        cases["missing history markers"] = missing_markers
        duplicate_modifiers = copy.deepcopy(raw)
        duplicate_modifiers["colour"]["grammar"]["colour_modifiers"].append("getönt")
        cases["duplicate colour modifiers"] = duplicate_modifiers
        bad_marker = copy.deepcopy(raw)
        bad_marker["colour"]["grammar"]["history_markers"]["postfixes"][0]["intro"] = "yes"
        cases["bad history marker"] = bad_marker
        bad_negation_field = copy.deepcopy(raw)
        bad_negation_field["colour"]["grammar"]["negation"]["unexpected"] = []
        cases["unknown negation field"] = bad_negation_field
        bad_bridge = copy.deepcopy(raw)
        del bad_bridge["colour"]["grammar"]["connectives"]["absence_bridge"]["particle"]
        cases["missing bridge particle"] = bad_bridge
        bad_grammar_regex = copy.deepcopy(raw)
        bad_grammar_regex["colour"]["grammar"]["history_markers"]["prefixes"][0] = "("
        cases["bad grammar regex"] = bad_grammar_regex
        missing_late_absence = copy.deepcopy(raw)
        del missing_late_absence["colour"]["grammar"]["negation"]["late_absence_words"]
        cases["missing late absence words"] = missing_late_absence
        unknown_grammar = copy.deepcopy(raw)
        unknown_grammar["colour"]["grammar"]["unexpected"] = []
        cases["unknown grammar field"] = unknown_grammar
        bad_regex = copy.deepcopy(raw)
        bad_regex["colour"]["patterns"][0] = "("
        cases["bad regex"] = bad_regex
        bad_red = copy.deepcopy(raw)
        bad_red["colour"]["grammar"]["red_colour_word"]["fixed_forms"][0] = "("
        cases["bad red regex"] = bad_red
        unknown = copy.deepcopy(raw)
        unknown["colour"]["patterns"][3] += "{UNKNOWN}"
        cases["unknown placeholder"] = unknown
        for label, policy in cases.items():
            with self.subTest(label=label), tempfile.TemporaryDirectory() as directory:
                root = self._write_policy_root(directory, policy)
                with self.assertRaises(check_doc_facts.DocFactsError):
                    check_doc_facts.scan(root)
                out = io.StringIO()
                with contextlib.redirect_stdout(out), contextlib.redirect_stderr(out):
                    code = check_doc_facts.main(["--root", str(root)])
                self.assertEqual(code, 1)
                self.assertIn("DOC_FACTS_FAILED", out.getvalue())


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

    def test_round6_pending_get_subjunctive_prepositions_and_fillers(self):
        self.assert_colour_batch(
            flagged=(
                "Yellow is going to get removed.",
                "Yellow has to get removed.",
                "Yellow is likely to get removed.",
                "Yellow is about to get removed.",
                "Yellow is still to get removed.",
                "Yellow was bound to get removed.",
                "Yellow has yet to get removed.",
                "Yellow shouldn't've been removed.",
                "Yellow couldn't've been removed.",
                "Yellow is in yellow.",
                "The HUD is shown in yellow.",
                "Yellow is missing, but the marker is amber.",
                "Yellow is not missing, but the marker is amber.",
                "Gelb wäre der Rahmen.",
                "Gelb hätte der Rahmen leuchten können.",
                "Gelb wäre der Rahmen nicht, aber der Ring ist amber.",
                "Gelb getönt ist der Rahmen nicht, aber der Ring ist amber.",
                "Der Rahmen ist nicht sehr gelb, aber der Ring ist amber.",
                "Kein Rahmen ist derzeit gelb, aber der Ring ist amber.",
                "In der Liste ist ein Rahmen trotz keiner Zeile gelb.",
                "Der Rahmen war gelb, wurde später entfernt werden.",
                "Der Rahmen war gelb, danach wurde er nicht entfernt.",
                "Der Rahmen war gelb, entfernt wurde er nicht.",
                "Der Rahmen war gelb, fehlt nicht.",
                "Der Rahmen war gelb, wurde letzte Woche nicht entfernt.",
                "Die gelbe Markierung fehlt nicht.",
                "Die gelbe Markierung fehlt keineswegs.",
                "Die gelben Rahmen fehlen nicht.",
                "Die gelben Rahmen fehlen im Menü nicht.",
                "In der Liste ist eine Markierung gelb.",
            ),
            allowed=(
                "Yellow may get removed.",
                "Yellow may already be removed.",
                "Yellow should get removed.",
                "Yellow could get removed.",
                "Yellow might get removed later.",
                "Yellow is not very yellow.",
                "Yellow is not particularly yellow.",
                "Yellow is not especially yellow.",
                "Yellow is not anywhere near yellow.",
                "Yellow is not nearly as yellow.",
                "Yellow is not that yellow.",
                "Yellow is not in yellow.",
                "The HUD isn't shown in yellow.",
                "The HUD was never displayed in yellow.",
                "The HUD shouldn't ever be yellow.",
                "No HUD row is currently yellow.",
                "No HUD row is particularly yellow.",
                "No HUD row is in yellow.",
                "No HUD row appears in yellow.",
                "No HUD row looks very yellow.",
                "No HUD row becomes noticeably amber.",
                "No HUD row will ever indicate amber.",
                "In the HUD no row is yellow.",
                "On the HUD no bar is amber.",
                "In der Liste ist keine Markierung gelb.",
                "Auf dem Bildschirm ist kein Rahmen gelb.",
                "Im Menü leuchtet kein Rahmen gelb.",
                "In keinem Menü ist der Rahmen gelb.",
                "Auf keinem Bildschirm ist der Rahmen amber.",
                "An keiner Stelle ist der Rahmen gelb.",
                "Über keinem Rahmen ist Gelb zu sehen.",
                "Unter keinem Menüpunkt ist Gelb sichtbar.",
                "Vor keinem Rahmen ist Gelb zu sehen.",
                "Hinter keinem Menü ist Gelb versteckt.",
                "In no HUD row is the marker yellow.",
                "On no HUD screen is the marker yellow.",
                "On no HUD row is the marker amber.",
                "Neither frame nor ring will ever appear yellow.",
                "Neither frame nor ring can ever become amber.",
                "Neither frame nor ring should ever stay yellow.",
                "Neither frame nor ring is in yellow.",
                "Weder Rahmen noch Ring sind derzeit gelb.",
                "Weder Rahmen noch Ring werden jemals in Gelb getaucht.",
                "Weder der Rahmen noch der Ring ist in Gelb.",
                "Kein Rahmen leuchtet in Gelb.",
                "Kein Rahmen erstrahlt in Gelb.",
                "Kein Rahmen ist in Gelb getaucht.",
                "Kein Rahmen bleibt in Gelb.",
                "Kein Rahmen zeigt derzeit Gelb.",
                "Kein Rahmen leuchtet derzeit gelb.",
                "Kein Rahmen ist mehr ganz so leuchtend gelb.",
                "Nirgendwo auf dem sehr großen Bildschirm ist der Rahmen gelb.",
                "Nie im Leben ist der Rahmen gelb.",
                "Keinesfalls leuchtet der Rahmen in Gelb.",
                "Unter keinen Umständen wird der Rahmen in Gelb getaucht.",
                "Der Rahmen ist nicht sehr gelb.",
                "Der Rahmen ist nicht allzu gelb.",
                "Der Rahmen ist nicht derzeit gelb.",
                "Der Rahmen ist nicht leuchtend gelb.",
                "Der Rahmen ist nicht extrem gelb.",
                "Der Rahmen ist nicht mehr ganz so sehr gelb.",
                "Gelb getönt ist der Rahmen nicht.",
                "Gelb getönt ist der Rahmen nie gewesen.",
                "Gelb wäre der Rahmen nie.",
                "Gelb hätte der Rahmen niemals sein dürfen.",
                "Gelb ist der Rahmen nicht in Gelb getaucht.",
                "Der Rahmen ist nicht in Gelb.",
                "Keines der Elemente leuchtet derzeit gelb.",
                "Keines der vielen Elemente ist derzeit amber.",
                "Nowhere on the large HUD is yellow shown.",
                "Nowhere on the huge screen is amber shown.",
                "Im Handbuch stehen 15 Waffen-Texturen.",
                "Der Rahmen ist nicht in leuchtendem Gelb.",
                "Kein Rahmen ist in leuchtendem Gelb.",
                "Der Rahmen ist nicht in hellem Gelb.",
                "Kein Rahmen ist in hellem Gelb.",
                "Kein Rahmen ist in einem Gelbton.",
                "Kein Rahmen ist in einem leuchtenden Gelbton.",
                "The HUD is not in bright yellow.",
                "Der Rahmen war gelb, wurde letzte Woche entfernt.",
                "Der Rahmen war gelb, wurde neuerdings entfernt.",
                "Der Rahmen war gelb, wurde heute Morgen entfernt.",
                "Der Rahmen war gelb, wurde im Menü entfernt.",
            ),
        )

    def test_round6_history_lists_long_postfix_and_removal_synonyms(self):
        self.assert_colour_batch(
            flagged=(
                "Die Palette ist ohne Gelb, aber Amber ist vorhanden.",
                "Die Palette ist ohne Gelb&Gold, aber mit Amber.",
                "Der Rahmen ist in Gelb getaucht.",
                "Der Rahmen war anno dazumal gelb; der Ring ist orange.",
                "Der Rahmen war in früheren Zeiten gelb, sowie der Ring amber ist.",
                "Vor Zeiten war der Rahmen gelb; der Ring ist amber.",
                "Der Rahmen war vor Zeiten gelb, aber der Ring ist amber.",
                "Der Rahmen war gelb, anno dazumal; der Ring ist amber.",
                "Der Rahmen war gelb, seinerzeit, aber der Ring ist amber.",
                "Der Rahmen war gelb, wie einst; der Ring ist amber.",
                "Der Rahmen war gelb auf dem sehr großen Bildschirm früher, aber der Ring ist amber.",
                "The HUD was yellow long ago; the marker is amber now.",
                "Long ago, the HUD was yellow; the marker is amber now.",
                "The HUD was yellow on the large screen back then, and the marker is amber.",
                "Der Rahmen war zu jener Zeit gelb, und der Ring ist amber.",
                "Gelb war der Rahmen früher, aber der Ring ist amber.",
                "Damals war der Ring amber, aber der Rahmen war gelb.",
                "Kein Rahmen leuchtet gelb, aber der Ring leuchtet amber.",
                "Weder Rahmen noch Ring sind gelb, aber der Marker leuchtet amber.",
                "Der Rahmen war gelb, und wurde später nicht entfernt.",
            ),
            allowed=(
                "Die Palette ist ohne Gelb/Gold/Amber.",
                "Die Palette ist ohne Gelb&Gold&Amber.",
                "Die Palette ist ohne Gelb / Gold / Amber.",
                "Die Palette ist ohne Gelb – Gold – Amber.",
                "Die Palette ist ohne Gelb—Gold—Amber.",
                "Die Palette ist ohne Gelb & Amber & Gold.",
                "Die Palette ist ohne Gelb, noch Gold, noch Amber.",
                "Die Palette verwendet keine Gelbtöne, keine Goldtöne und keine Ambertöne.",
                "Die Palette enthält kein Gelb, kein Gold, kein Amber und kein Orange.",
                "Die Palette nutzt weder Gelb noch Gold noch Amber noch Orange.",
                "Die Palette ist ohne Gelb-Gold-Amber.",
                "Die Palette ist ohne Gelb und/oder Gold und/oder Amber.",
                "Die Markierung ist weder gelb noch amber, sondern lavendel.",
                "Die Markierung ist nicht grünlich-gelb, sondern lavendel.",
                "Die Markierung ist nicht rot-grün-orange-gelb.",
                "Der Rahmen war anno dazumal gelb.",
                "Der Rahmen war vor Zeiten gelb.",
                "Der Rahmen war in früheren Zeiten gelb.",
                "Der Rahmen war zu früheren Zeiten gelb.",
                "Der Rahmen war in alten Zeiten gelb.",
                "Der Rahmen war vor Jahren gelb.",
                "Der Rahmen war vor langer Zeit gelb.",
                "Der Rahmen war gelb, anno dazumal.",
                "Der Rahmen war gelb, vor Zeiten.",
                "Anno dazumal war der Rahmen gelb.",
                "Anno dazumal, war der Rahmen gelb.",
                "Vor Zeiten, war der Rahmen gelb.",
                "In früheren Zeiten war der Rahmen gelb.",
                "Der Rahmen war gelb, seinerzeit, aber der Ring ist lavendel.",
                "Der Rahmen war gelb, wie einst; der Ring ist lavendel.",
                "Der Rahmen war gelb, anno dazumal; der Ring ist lavendel.",
                "Der Rahmen war anno dazumal gelb; der Ring ist lavendel.",
                "Vor Zeiten war der Rahmen gelb, und der Ring ist lavendel.",
                "Der Rahmen war gelb auf dem sehr großen Bildschirm früher.",
                "Gelb war der Rahmen auf dem sehr großen Bildschirm früher.",
                "Gelb war der Rahmen vor Zeiten.",
                "Der Rahmen war gelb auf dem sehr großen Bildschirm früher, und der Ring ist lavendel.",
                "The HUD was yellow long ago.",
                "The HUD was yellow years ago.",
                "The HUD was yellow ages ago.",
                "Long ago the HUD was yellow.",
                "Long ago, the HUD was yellow.",
                "Years ago, the HUD was yellow.",
                "The HUD was yellow on the large screen back then.",
                "Yellow was visible on the very large HUD formerly.",
                "Yellow was shown on the HUD formerly.",
                "Long ago the HUD was yellow, and the marker is lavender.",
                "The HUD was yellow years ago, but the marker is lavender.",
                "Yellow is gone.",
                "Die gelbe Markierung ist verschwunden.",
                "Die gelbe Markierung wurde gelöscht.",
                "Die gelbe Markierung fehlt.",
                "Die gelbe Markierung wurde beseitigt.",
                "The yellow marker is deleted.",
                "Yellow is absent.",
                "The yellow marker is missing.",
                "Der Rahmen war gelb, danach wurde er entfernt.",
                "Der Rahmen war gelb, später wurde er abgelöst.",
                "Der Rahmen war gelb, wurde rechtzeitig entfernt.",
                "Der Rahmen war gelb, wurde zwischenzeitlich entfernt.",
                "Der Rahmen war gelb, wurde komplett und endgültig entfernt.",
                "Der Rahmen war gelb, und wurde später entfernt.",
                "Der Rahmen war gelb, wurde fristgerecht entfernt.",
                "Der Rahmen war gelb, wurde umgehend abgelöst.",
            ),
        )

    def test_round7_comma_modifiers_fehlt_and_perfect_negations(self):
        self.assert_colour_batch(
            flagged=(
                "Der Rahmen war gelb, wurde am Montagvormittag nicht entfernt.",
                "Der Rahmen war gelb, wurde nach dem Update nicht entfernt.",
                "Der Rahmen war gelb, wurde im Rahmen des Updates nie entfernt.",
                "Die Markierung war gelb, wurde vor dem Startschuss nicht abgelöst.",
                "Der Rahmen war gelb, wurde mitten in der Nacht nicht entfernt.",
                "Der Rahmen war gelb, wurde kurzerhand nicht entfernt.",
                "Die Markierung war gelb, wurde vom Team nicht entfernt.",
                "Der Rahmen war gelb, wurde erst nach dem Update entfernt werden.",
                "Der Rahmen war gelb, wurde absichtlich entfernt werden müssen.",
                "Der Rahmen war gelb, wurde erfolgreich zu entfernen versucht.",
                "Der Rahmen war gelb, wurde ohne Verzögerung nicht entfernt.",
                "Der Rahmen war gelb, wurde gestern Abend noch entfernt werden sollen.",
                "Der Rahmen war gelb, wurde gestern Abend noch zu entfernen.",
                "Der Rahmen war gelb, wurde gestern Abend noch nicht entfernt werden.",
                "Der Rahmen war gelb, wurde trotz vieler Änderungen nicht entfernt.",
                "Der Rahmen war gelb, wurde mitten in der Nacht entfernt werden.",
                "Der Rahmen war gelb, fehlt aber nicht.",
                "Der Rahmen war gelb, fehlt aber nicht mehr.",
                "Der Rahmen war gelb, fehlt nicht mehr.",
                "Der gelbe Rahmen fehlt aber nicht.",
                "Der gelbe Rahmen fehlt aber auch nicht.",
                "Der gelbe Rahmen fehlt – aber nicht.",
                "Der gelbe Rahmen fehlt, aber nicht.",
                "Der gelbe Rahmen fehlt, aber nicht mehr.",
                "Der Rahmen war gelb, fehlt aber auch nicht.",
                "Der Rahmen war gelb, fehlt aber keineswegs.",
                "Der gelbe Rahmen fehlt keineswegs.",
                "Der gelbe Rahmen fehlt nie.",
                "Der gelbe Rahmen fehlt niemals.",
                "Der gelbe Rahmen fehlt nirgends.",
                "Der gelbe Rahmen fehlt nirgendwo.",
                "Der gelbe Rahmen fehlt auf keinen Fall.",
                "Der gelbe Rahmen fehlt auf gar keinen Fall.",
                "Der gelbe Rahmen fehlt keinesfalls.",
                "Der gelbe Rahmen fehlt mitnichten.",
                "Der gelbe Rahmen fehlt durchaus nicht.",
                "Der gelbe Rahmen fehlt nicht mehr.",
                "Der gelbe Rahmen fehlt nicht unbedingt.",
                "Der gelbe Rahmen fehlt nicht immer.",
                "Der gelbe Rahmen fehlt nicht ganz.",
                "Der gelbe Rahmen fehlt unter keinen Umständen.",
                "Der gelbe Rahmen fehlt in keiner Weise.",
                "Der gelbe Hinweis fehlt nicht.",
                "Der gelbe Hinweis fehlt keineswegs.",
                "Der gelbe Balken fehlt nicht.",
                "Der gelbe Balken fehlt nie.",
                "Die gelbe Leiste fehlt nicht.",
                "Die gelbe Markierung fehlt nicht mehr.",
                "Die gelbe Markierung fehlt nicht ganz.",
                "Die gelbe Markierung fehlt nicht einfach.",
                "Die gelbe Markierung fehlte nicht.",
                "Die gelbe Markierung fehlte keineswegs.",
                "Die gelbe Markierung fehlte niemals.",
                "Die gelbe Leiste fehlte nie.",
                "Der gelbe Balken fehlte nicht mehr.",
                "Die gelben Rahmen fehlten nicht.",
                "Die gelben Balken fehlten nicht.",
                "Yellow doesn't have to be removed from the HUD.",
                "Yellow won't be getting removed from the HUD.",
                "Yellow isn't getting removed from the HUD.",
                "Yellow can never get removed from the HUD.",
                "Yellow must never get removed from the HUD.",
                "Yellow wouldn't have gotten removed.",
                "Yellow shouldn't have gotten removed.",
                "Yellow couldn't have gotten removed.",
                "Yellow mustn't have gotten removed.",
                "Yellow mightn't have been removed.",
                "Yellow needn't have been removed.",
                "Yellow oughtn't to have been removed.",
                "Yellow wasn't ever going to be removed.",
                "Yellow isn't ever going to be removed.",
                "Yellow can't ever have been removed.",
                "Yellow will not have been removed.",
                "Yellow shall not have been removed.",
                "Yellow shan't have been removed.",
                "Yellow doesn't get removed from the HUD.",
                "Yellow has never been removed from the HUD.",
                "Yellow hasn't been removed from the HUD.",
                "Yellow wasn't removed from the HUD.",
                "Yellow hadn't been removed from the HUD.",
                "Yellow isn't being removed from the HUD.",
                "Yellow won't get removed from the HUD.",
                "Yellow wasn't getting removed from the HUD.",
                "Yellow shouldn't've been removed from the HUD.",
                "Yellow mustn't've been removed from the HUD.",
                "Yellow couldn't've been removed from the HUD.",
                "Yellow mightn't've been removed from the HUD.",
                "Yellow needn't've been removed from the HUD.",
                "Yellow oughtn't've been removed from the HUD.",
                "Yellow wouldn't've been removed from the HUD.",
                "Yellow shouldn't've gotten removed from the HUD.",
            ),
            allowed=(
                "Der Rahmen war gelb, wurde am Montagvormittag entfernt.",
                "Der Rahmen war gelb, wurde nach dem Update entfernt.",
                "Die Markierung war gelb, wurde vor dem Startschuss abgelöst.",
                "Der Rahmen war gelb, wurde mitten in der Nacht entfernt.",
                "Der Rahmen war gelb, wurde kurzerhand entfernt.",
                "Die Markierung war gelb, wurde vom Team entfernt.",
                "Der Rahmen war gelb, wurde erst nach dem Update entfernt.",
                "Der Rahmen war gelb, wurde absichtlich entfernt.",
                "Der Rahmen war gelb, wurde erfolgreich abgelöst.",
                "Der Rahmen war gelb, wurde übrigens entfernt.",
                "Der Rahmen war gelb, wurde zwischen beiden Updates entfernt.",
                "Der Rahmen war gelb, wurde komplett neu gebaut und entfernt.",
                "Die Markierung war gelb, wurde vor Ort abgelöst.",
                "Der Rahmen war gelb, wurde am Rand entfernt.",
                "Der Rahmen war gelb, wurde letztendlich entfernt.",
                "Der Rahmen war gelb, wurde schließlich und endgültig entfernt.",
                "Der Rahmen war gelb, wurde trotz vieler Änderungen entfernt.",
                "Der Rahmen war gelb, wurde ohne Verzögerung entfernt.",
                "Der Rahmen war gelb, wurde ohne Probleme abgelöst.",
                "Der Rahmen war gelb, wurde ohne Diskussion entfernt.",
                "Der Rahmen war gelb, wurde ohne weiteren Hinweis entfernt.",
                "Der Rahmen war gelb, wurde am Montag entfernt und ist nicht mehr sichtbar.",
                "Die Markierung ist gelb, fehlt aber seit gestern.",
                "Die Markierung ist gelb, fehlt aber leider.",
                "Der Rahmen war gelb, wurde im Rahmen des Updates entfernt.",
                "Der Rahmen war gelb, wurde am späten Abend entfernt.",
                "Der Rahmen war gelb, wurde kurz vor dem Start entfernt.",
                "Der Rahmen war gelb, wurde direkt nach dem Update abgelöst.",
                "Der Rahmen war gelb, wurde wegen des Fehlers entfernt.",
                "Der Rahmen war gelb, wurde aufgrund des Hinweises entfernt.",
                "Der Rahmen war gelb, wurde nach kurzer Zeit entfernt.",
                "Der Rahmen war gelb, wurde vor einigen Tagen entfernt.",
                "Der Rahmen war gelb, wurde in der Nacht entfernt.",
                "Die Markierung ist gelb, fehlt aber.",
                "Der Rahmen war gelb, wurde ohne Grund entfernt.",
                "Yellow was removed without delay.",
                "Yellow was removed without any problem.",
                "Yellow is missing without doubt.",
                "Yellow was removed without a trace.",
                "Yellow was removed without notice.",
                "Der gelbe Rahmen fehlt.",
                "Der gelbe Rahmen fehlt seit gestern.",
                "Der gelbe Rahmen fehlt schon lange.",
                "Der gelbe Rahmen fehlt mittlerweile.",
                "Der gelbe Rahmen fehlt inzwischen.",
                "Der gelbe Rahmen fehlt übrigens.",
                "Der gelbe Rahmen fehlt leider.",
                "Der gelbe Rahmen fehlt hier.",
                "Der gelbe Rahmen fehlt überall.",
                "Der gelbe Rahmen fehlte.",
                "Der gelbe Rahmen fehlte gestern.",
                "Der gelbe Rahmen fehlte bereits.",
                "Die gelben Balken fehlten.",
                "Die gelbe Leiste fehlte.",
                "Der gelbe Hinweis fehlte.",
                "Gelbe Rahmen fehlen.",
                "Gelbe Balken fehlen im Menü.",
                "Der gelbe Rahmen fehlt ohne Grund.",
                "Der gelbe Rahmen fehlt ohne Zweifel.",
                "Der gelbe Rahmen fehlt ohne Frage.",
                "Der gelbe Rahmen fehlt ohne Erklärung.",
                "Der gelbe Rahmen fehlt ohne sichtbaren Grund.",
                "Der gelbe Rahmen fehlt, aber das ist nicht schlimm.",
                "Der gelbe Rahmen fehlt, aber der Ring ist nicht sichtbar.",
                "Der gelbe Rahmen fehlt, aber ohne Grund.",
                "Der Rahmen war gelb, wurde entfernt und ist nicht mehr sichtbar.",
                "Der Rahmen war gelb, fehlt und ist nicht mehr sichtbar.",
                "The HUD has not been yellow since the update.",
                "The HUD hasn't been yellow since the update.",
                "The HUD hadn't been yellow before the update.",
                "The HUD wouldn't have been yellow.",
                "The HUD couldn't have been amber.",
                "The HUD mustn't have been yellow.",
                "The HUD mightn't have been amber.",
                "The HUD needn't have been yellow.",
                "The HUD oughtn't to have been amber.",
                "The HUD can't ever have been yellow.",
                "The HUD won't ever have been amber.",
                "The HUD shouldn't ever have been yellow.",
                "The HUD doesn't ever appear yellow.",
                "The HUD didn't use to be yellow.",
                "The HUD used not to be yellow.",
                "The HUD was never yellow at any point.",
                "The HUD will never be yellow again.",
            ),
        )

    def test_round7_prepositions_lists_history_and_count_forms(self):
        self.assert_colour_batch(
            flagged=(
                "Der Rahmen ist auf hellem Gelb sichtbar.",
                "Der Rahmen ist in einem hellen Gelb.",
                "Der Rahmen ist von hellem Gelb umgeben.",
                "Der Rahmen ist bei hellem Gelb sichtbar.",
                "Der Rahmen ist nach hellem Gelb benannt.",
                "Kein Rahmen ist in einem hellen Gelb, aber der Ring ist amber.",
                "Kein Rahmen ist in einem hellen Gelb; der Ring ist amber.",
                "Der Rahmen ist in leuchtendem Amber.",
                "Der Rahmen ist in einem leuchtenden Gelb.",
                "Auf hellem Gelb ist der Rahmen sichtbar.",
                "Keines der Felder ist in hellem Gelb, aber der Ring ist amber.",
                "Kein Rahmen ist auf hellem Gelb, aber der Ring ist amber.",
                "Kein Rahmen ist von hellem Gelb umgeben, und der Ring ist amber.",
                "Keines der alten Menüs ist gelb, aber der Ring ist amber.",
                "Keines der alten Menüs ist gelb; der Ring leuchtet amber.",
                "Keines der neuen Felder zeigt Gelb, aber der Ring leuchtet amber.",
                "Weder Rahmen noch Ring sind gelb, aber der Balken leuchtet orange.",
                "Weder Rahmen noch Ring sind in hellem Gelb, aber der Balken ist amber.",
                "Nowhere in the HUD is the marker yellow, but the ring is amber.",
                "Nowhere on the screen is the frame yellow, and the ring is amber.",
                "Keines der alten Menüs ist gelb, während der Ring amber leuchtet.",
                "Der Rahmen ist nicht in hellem Gelb, sondern amber.",
                "Von einem der Rahmen geht Gelb aus.",
                "Ohne Gelb ist der Rahmen Amber.",
                "Ohne Gelb und Gold ist der Rahmen Amber.",
                "Ohne Gelb—Gold—Amber ist der Rahmen Amber.",
                "Mit Gelb—Gold—Amber bleibt die Palette.",
                "Der Rahmen war vor Zeiten gelb, aber der Ring ist orange.",
                "Der Rahmen war in früheren Zeiten gelb; der Ring ist orange.",
                "In alten Zeiten war der Rahmen gelb, und der Ring ist orange.",
                "Vor Jahren war der Rahmen gelb, sowie der Ring amber ist.",
                "Der Rahmen war vor langer Zeit gelb; der Ring ist orange.",
                "Der Rahmen war gelb vor Jahren, aber der Ring ist orange.",
                "Gelb war der Rahmen vor Jahren; der Ring ist orange.",
                "Der Rahmen war gelb, anno dazumal, und der Ring ist orange.",
                "In früheren Zeiten leuchtete der Rahmen gelb; der Ring ist orange.",
                "Anno dazumal leuchtete der Rahmen gelb, aber der Ring ist amber.",
                "The HUD was yellow ages ago, but the marker is amber.",
                "Ages ago the HUD was yellow, and the ring is amber.",
                "Years ago, the HUD was yellow, and the ring is amber.",
                "The HUD was yellow long ago, but the marker is amber.",
                "In bygone days the HUD was yellow, but the ring is amber.",
                "The HUD was yellow in bygone days, and the ring is amber.",
                "Yellow might have been visible on the HUD.",
                "Yellow could have appeared amber on the HUD.",
                "The HUD should have turned yellow after the update.",
                "The HUD would have become amber without the fix.",
                "The HUD may have looked yellow before.",
                "Yellow may not have been removed.",
                "Yellow might not have been removed.",
                "Yellow could not have been removed.",
                "Yellow should not have been removed.",
                "Yellow must not have been removed.",
                "Yellow didn't need to be removed.",
                "Die Markierung ist rot-gelb—grünlich.",
                "Die Palette enthält Gelb—Gold—Amber.",
                "Die Palette nutzt Gelb—Amber.",
                "Die Palette ist Gelb—Gold—Amber.",
                "Die Palette enthält Gelb und/oder Gold—Amber.",
                "Die Palette enthält Gelb+Gold—Amber.",
                "Die Palette enthält Gelb&Gold—Amber.",
                "Der Rahmen ist gelb-grünlich.",
                "Die Markierung ist rot-grünlich-amber.",
                "Die Palette nutzt gelb-orange.",
                "Die Palette nutzt orange-gelb.",
                "Der Rahmen ist gold-gelb.",
                "Der Rahmen ist in hellem Gelb getaucht, aber der Ring ist lavendel.",
                "Der Rahmen ist nicht gelb, Amber ist sichtbar.",
                "Der Rahmen ist nicht gelb, und Amber ist sichtbar.",
                "Der Rahmen ist nicht gelb und Amber ist sichtbar.",
                "Die Markierung ist nicht gelb, Gold leuchtet.",
                "Der Rahmen ist durch helles Gelb sichtbar.",
                "Der Rahmen ist seit hellem Gelb sichtbar.",
                "Ohne Gelb ist der Rahmen Amber.",
            ),
            allowed=(
                "Der Rahmen ist nicht in einem hellen Gelb.",
                "Der Rahmen ist nicht in einem leuchtenden Gelb.",
                "Der Rahmen ist nicht in einem leuchtenden Amber.",
                "Die Markierung ist nicht in hellem Gelbe getaucht.",
                "Der Rahmen ist nicht in leuchtendem Gelbton.",
                "Kein Rahmen ist in einem hellen Gelb.",
                "Kein Rahmen ist in einem leuchtenden Amber.",
                "Kein Rahmen erstrahlt in leuchtendem Amber.",
                "Kein Rahmen leuchtet in einem hellen Gelb.",
                "Kein Rahmen glänzt in einem leuchtenden Amber.",
                "Der Rahmen ist nicht auf hellem Gelb sichtbar.",
                "Der Rahmen ist nicht auf einem hellen Amber.",
                "Der Rahmen ist nicht bei hellem Gelb sichtbar.",
                "Der Rahmen ist nicht nach hellem Gelb benannt.",
                "Der Rahmen ist nicht von hellem Gelb umgeben.",
                "Der Rahmen ist nicht aus hellem Gelb.",
                "Der Rahmen ist nicht mit hellem Gelb getönt.",
                "Kein Rahmen ist auf hellem Gelb sichtbar.",
                "Kein Rahmen ist auf einem hellen Amber sichtbar.",
                "Kein Rahmen ist bei hellem Gelb sichtbar.",
                "Kein Rahmen ist nach hellem Gelb benannt.",
                "Kein Rahmen ist von hellem Gelb umgeben.",
                "Kein Rahmen ist aus hellem Gelb.",
                "Kein Rahmen ist mit hellem Gelb getönt.",
                "The HUD is not in a bright yellow.",
                "Der Rahmen ist nicht durch helles Gelb sichtbar.",
                "Der Rahmen ist nicht seit hellem Gelb sichtbar.",
                "Die Markierung ist gelb und wurde entfernt (danach wird sie nicht mehr angezeigt).",
                "Die Markierung ist gelb und wurde entfernt (danach ist sie nicht sichtbar).",
                "The HUD is not on a bright yellow background.",
                "The HUD is not shown on bright yellow.",
                "The HUD is not shown against bright yellow.",
                "The HUD is not displayed against pale amber.",
                "No HUD row is shown on bright yellow.",
                "No HUD row is displayed against pale amber.",
                "In keinem der Menüs ist der Rahmen gelb.",
                "Auf keinem der Bildschirme ist der Rahmen amber.",
                "Bei keinem der Rahmen ist Gelb zu sehen.",
                "Nach keinem der Updates ist der Rahmen gelb.",
                "Von keinem der Rahmen geht Gelb aus.",
                "In keinem Menü ist der Rahmen in hellem Gelb.",
                "Auf keinem Bildschirm ist der Rahmen in leuchtendem Gelb.",
                "Bei keinem Rahmen ist in leuchtendem Gelb etwas sichtbar.",
                "Nach keinem Update ist der Rahmen in hellem Gelb.",
                "Von keinem Rahmen ist in hellem Gelb etwas zu sehen.",
                "Keines der alten Menüs ist gelb.",
                "Keines der sichtbaren Elemente leuchtet amber.",
                "Keines dieser Felder erscheint gelb.",
                "Keines der Felder wird in Gelb getaucht.",
                "Keines der Felder ist in hellem Gelb.",
                "Keines der Felder ist in leuchtendem Amber.",
                "Keines der Felder ist in einem hellen Gelb.",
                "Keines der Felder ist auf hellem Gelb sichtbar.",
                "Keines der Felder ist von hellem Gelb umgeben.",
                "Keines der Felder leuchtet in hellem Gelb.",
                "Keines der Felder glänzt in leuchtendem Amber.",
                "Keines der Menüs ist in Gelb getaucht.",
                "Weder Rahmen noch Ring sind in hellem Gelb.",
                "Weder Rahmen noch Ring werden in leuchtendem Amber getaucht.",
                "Weder Rahmen noch Ring sind auf hellem Gelb sichtbar.",
                "Weder Rahmen noch Ring sind von hellem Gelb umgeben.",
                "Neither frame nor ring is shown on bright yellow.",
                "Neither frame nor ring is visible against pale amber.",
                "Neither frame nor ring is in a bright yellow.",
                "Nowhere in the HUD is the marker yellow.",
                "Nowhere on the screen is the frame yellow.",
                "Nowhere in the menu is the marker amber.",
                "Nowhere in the new HUD is the marker yellow.",
                "Nowhere on the large screen is the marker amber.",
                "Nowhere is the marker yellow.",
                "Nowhere is yellow shown on the HUD.",
                "Nowhere does the new HUD show amber.",
                "Never again will the HUD be amber.",
                "Never before has the HUD been yellow.",
                "Nowhere else is the HUD yellow.",
                "Nowhere at all is amber shown on the HUD.",
                "Never in the new HUD is yellow shown.",
                "Nirgendwo auf dem neuen Bildschirm ist der Rahmen gelb.",
                "Nirgendwo im neuen Menü ist der Rahmen amber.",
                "Nirgends auf dem neuen Bildschirm leuchtet der Rahmen gelb.",
                "Keinesfalls ist der Rahmen in hellem Gelb.",
                "Keineswegs ist der Rahmen in leuchtendem Amber.",
                "Der Rahmen ist nicht in hellem Gelb, sondern lavendel.",
                "Kein Rahmen ist in hellem Gelb, sondern lavendel.",
                "Ohne Gelb—Gold—Amber bleibt die Palette.",
                "Ohne Gelb, Gold und Amber bleibt die Palette.",
                "Ohne Gelb, Gold und/oder Amber bleibt die Palette.",
                "Ohne Gelb/Gold/Amber bleibt die Palette.",
                "Ohne Gelb & Gold & Amber bleibt die Palette.",
                "Ohne Gelb und Gold und Amber bleibt die Palette.",
                "Ohne Gelb, Gold—Amber bleibt die Palette.",
                "Die Palette ist ohne Gelb—Gold und ohne Amber.",
                "Die Palette enthält kein Gelb—Gold—Amber.",
                "Die Palette verwendet weder Gelb—Gold—Amber noch Orange.",
                "Die Palette ist ohne Gelb–Gold–Amber.",
                "Die Palette ist ohne Gelb/Gold—Amber.",
                "Die Palette ist ohne Gelb+Gold—Amber.",
                "Die Palette ist ohne Gelb&Gold—Amber.",
                "Die Palette ist ohne Gelb—Gold/Amber.",
                "Die Palette ist ohne Gelb—Gold+Amber.",
                "Die Palette ist ohne Gelb und Gold—Amber.",
                "Die Palette ist ohne Gelb—Gold und/oder Amber.",
                "Die Markierung ist nicht rötlich-gelb—grünlich-amber.",
                "Die Markierung ist nicht gelb-grünlich.",
                "Die Palette nutzt kein gelb-orange.",
                "Die Palette nutzt kein orange-gelb.",
                "Der Rahmen ist nicht gold-gelb.",
                "Der Rahmen ist lavendel, nicht gelb-orange.",
                "Die Markierung ist nicht rot-grün-orange-gelb—bläulich-amber.",
                "Die Palette ist ohne Gelb—Gold—Amber und ohne Orange.",
                "Die Palette verwendet kein Gelb—Gold—Amber.",
                "Die Palette enthält weder Gelb—Gold—Amber noch Orange.",
                "Der Rahmen war vor Zeiten gelb; der Ring ist jetzt lavendel.",
                "Der Rahmen war in früheren Zeiten gelb, aber der Ring ist heute lavendel.",
                "In alten Zeiten war der Rahmen gelb; der Ring ist lavendel.",
                "Vor Jahren war der Rahmen gelb, und der Ring ist lavendel.",
                "Der Rahmen war vor langer Zeit gelb; der Ring ist lavendel.",
                "Der Rahmen war gelb vor Jahren.",
                "Gelb war der Rahmen vor Jahren.",
                "Der Rahmen war gelb, anno dazumal, und der Ring ist lavendel.",
                "Anno dazumal leuchtete der Rahmen gelb.",
                "In früheren Zeiten leuchtete der Rahmen gelb.",
                "The HUD was yellow ages ago, but the marker is lavender.",
                "Ages ago the HUD was yellow.",
                "Years ago, the HUD was yellow, and the marker is lavender.",
                "The HUD was yellow long ago, but the marker is lavender.",
                "In bygone days the HUD was yellow.",
                "The HUD was yellow in bygone days.",
                "Der Rahmen war gelb auf dem sehr großen neuen Bildschirmbereich früher.",
                "Gelb war der Rahmen auf dem sehr großen neuen Bildschirmbereich früher.",
                "Yellow was visible on the very large new HUD screen formerly.",
                "Yellow was visible on the very large new HUD screen area formerly.",
                "Der Rahmen war vor Jahren gelb, sowie der Ring lavendel ist.",
                "Vor Jahren war der Rahmen gelb, aber der Ring ist lavendel.",
                "In bygone days, the HUD was yellow, and the marker is lavender.",
                "The HUD was yellow long ago, and the frame is lavender.",
                "Gelb war der Rahmen in alten Zeiten.",
                "Der Rahmen war in alten Zeiten eindeutig gelb.",
                "Anno dazumal war der Rahmen eindeutig gelb.",
                "Yellow may be removed from the HUD after the update.",
                "Yellow might be removed from the HUD after the update.",
                "Yellow could be removed from the HUD after the update.",
                "Yellow should be removed from the HUD after the update.",
                "Yellow can be removed from the HUD after the update.",
                "Yellow must be removed from the HUD after the update.",
                "Yellow may get removed from the HUD after the update.",
                "Yellow should get removed from the HUD after the update.",
                "Yellow could get removed from the HUD after the update.",
                "Yellow might get removed from the HUD after the update.",
                "Yellow can get removed from the HUD after the update.",
                "Yellow must get removed from the HUD after the update.",
                "Yellow may already be removed from the HUD.",
                "Yellow may have been removed from the HUD.",
                "Yellow could have been removed from the HUD.",
                "Yellow might have been removed from the HUD.",
                "Yellow should have been removed from the HUD.",
                "Yellow must have been removed from the HUD.",
                "Die Spezifikation erwartet 15 Waffen-Texturen.",
                "Im Bericht stehen 15 Waffen-Texturen und 12 Waffen-Skins.",
                "Das Handbuch listet 15 Waffen-Texturen.",
                "Auf der Folie stehen 15 Waffen-Texturen.",
            ),
        )

    def test_round8_boundaries_parentheticals_absence_and_fillers(self):
        self.assert_colour_batch(
            flagged=(
                "Die Leiste ist nicht gelb, Orange ist sichtbar.",
                "Der Rahmen ist nicht gelb – Orange ist sichtbar.",
                "Der Rahmen ist nicht gelb—Gold leuchtet.",
                "Der Rahmen ist nicht gelb – Gold leuchtet.",
                "Der Rahmen ist nicht gelb/Gold leuchtet.",
                "Die Markierung ist nicht gelb und Amber ist sichtbar.",
                "Die Leiste ist nicht gelb und der Balken ist orange.",
                "Der Rahmen ist nicht gelb, die Palette zeigt Amber.",
                "Die Leiste ist nicht gelb, Amber und Orange leuchten.",
                "Die Leiste ist nicht gelb, aber das Feld ist orange.",
                "Der Rahmen ist nicht in hellem Gelb, sondern orange.",
                "Der Rahmen ist nicht ohne Gelb sichtbar.",
                "Die Markierung ist nicht ohne Amber.",
                "Die Palette ist nicht ohne Gelb.",
                "Das HUD ist nicht ohne Amber.",
                "Der Rahmen ist nicht ohne helles Gelb sichtbar.",
                "The HUD is not without bright yellow.",
                "Der Rahmen ist nie ohne helles Gelb sichtbar.",
                "Der Rahmen ist nicht ganz ohne Gelb sichtbar.",
                "Die Markierung ist durch helles Gelb sichtbar.",
                "Die Markierung ist seit hellem Gelb sichtbar.",
                "Bei einem der Rahmen kommt Amber vor.",
                "In einem der Menüs liegt Gelb vor.",
                "Auf einem Rahmen liegt Amber.",
                "Hinter einem Rahmen liegt Gelb.",
                "Yellow wasn't ever removed from the HUD.",
                "Yellow hasn't ever been removed from the HUD.",
                "Yellow wouldn't be removed from the HUD.",
                "Yellow couldn't be removed from the HUD.",
                "Yellow mightn't be removed from the HUD.",
                "Yellow mustn't be removed from the HUD.",
                "Yellow oughtn't to be removed from the HUD.",
                "Die Palette enthält Gelb, Gold und Amber.",
                "Die Palette verwendet Gelb und Amber.",
                "Die Palette nutzt Gelb-Gold—Amber.",
                "Die Palette enthält Orange—Gelb—Amber.",
                "Die Leiste ist bläulich-amber—grünlich.",
                "Der Rahmen war in früheren Zeiten gelb, aber die Leiste ist orange.",
                "Anno dazumal war der Rahmen orange, und heute ist die Leiste amber.",
                "Die Markierung ist gelb, wurde am frühen Morgen nach dem Update nicht entfernt.",
                "Die Markierung ist gelb, wurde im Laufe des gestrigen Tages vollständig entfernt werden.",
                "Kein Gelb – Orange leuchtet.",
                "Ohne Gelb – Orange leuchtet.",
                "Kein Gelb, Orange leuchtet.",
                "Ohne Gelb, Orange leuchtet.",
            ),
            allowed=(
                "Die Leiste ist nicht gelb und Amber ist nicht sichtbar.",
                "Die Leiste ist nicht gelb, Orange ist nicht sichtbar.",
                "Der Rahmen ist nicht gelb – der Ring ist lavendel.",
                "Der Rahmen ist nicht gelb und der Ring ist lavendel.",
                "Die Markierung ist nicht grünlich-gelb, und Gold ist nicht sichtbar.",
                "Der Rahmen ist nicht in hellem Gelb, der Ring ist lavendel.",
                "Die Leiste ist nicht gelb; das Feld ist lavendel.",
                "Die Markierung ist gelb, wurde entfernt (danach wird sie nicht angezeigt).",
                "Die Markierung ist gelb, wurde später entfernt (danach ist sie nicht mehr sichtbar).",
                "Der Rahmen ist gelb und wurde entfernt (danach ist er nicht mehr sichtbar).",
                "Die Leiste ist gelb und wurde umgestellt (danach wird sie nicht mehr gezeigt).",
                "The marker is yellow and was removed (afterwards it is not visible).",
                "Ohne Gelb, Gold und Amber ist die Palette ruhig.",
                "Ohne Gelb—Gold—Amber bleibt der Rahmen ruhig.",
                "Ohne Gelb – Gold – Amber wirkt die Leiste ruhig.",
                "Ohne Gelb/Gold/Amber wirkt die Palette ruhig.",
                "Ohne Gelb und ohne Gold—Amber bleibt die Palette ruhig.",
                "Ohne Gelb+Gold+Amber wirkt die Palette ruhig.",
                "Der Rahmen ist ohne Gelb sichtbar.",
                "Der Rahmen ist nicht durch helles Gelb sichtbar.",
                "Der Rahmen ist nicht durch ein helles Gelb sichtbar.",
                "Die Markierung ist nicht durch helles Gelb sichtbar.",
                "Die Markierung ist nicht seit hellem Gelb sichtbar.",
                "Die Leiste ist nicht seit dem gelben Update sichtbar.",
                "Der Rahmen ist nicht in einem dunklen Gelb.",
                "Der Rahmen ist nicht bei dunklem Orange sichtbar.",
                "Kein Rahmen ist auf einem dunklen Amber sichtbar.",
                "Der Rahmen ist nicht hinter einem dunklen Gelb versteckt.",
                "The HUD is not within bright yellow.",
                "The HUD is not shown behind pale amber.",
                "No HUD row is shown within bright amber.",
                "The HUD is not likely to have been yellow.",
                "The HUD is not supposed to have been amber.",
                "The HUD was not shown having been yellow.",
                "The HUD is not shown having been in bright yellow.",
                "The HUD is not to have been amber.",
                "Von keinem der Rahmen geht Amber aus.",
                "Bei keinem der Rahmen kommt Gelb vor.",
                "In keinem der Menüs liegt Amber vor.",
                "Auf keinem Rahmen liegt Gelb.",
                "Hinter keinem Rahmen liegt Amber.",
                "Auf keinem Boden kommt Gelb vor.",
                "Unter keinem Balken liegt Orange.",
                "Über keinem Rahmen liegt Gelb.",
                "The marker cannot be amber in this menu.",
                "The HUD isn't in a bright yellow.",
                "Die Markierung ist gelb, wurde am frühen Morgen nach dem Update entfernt.",
                "Die Markierung ist gelb, wurde im Laufe des gestrigen Tages vollständig entfernt.",
                "Ohne Gelb—Gold—Amber leuchtet die Palette ruhig.",
                "Ohne Gelb, Gold—Amber leuchtet die Palette ruhig.",
                "Ohne Gelb und Orange leuchtet die Palette ruhig.",
                "Der Rahmen ist nicht ohne Grund nicht gelb.",
                "Der Rahmen ist nicht ohne Grund nicht mehr gelb.",
                "The HUD is not without reason not yellow.",
            ),
        )

    def test_round9_repeated_absence_lists_and_direct_double_absence(self):
        self.assert_colour_batch(
            flagged=(
                "Das Menü ist nicht ohne helles Orange sichtbar.",
                "The marker is not without pale amber.",
                "Die Leiste ist nicht ganz ohne Amber.",
                "Der Rahmen ist nicht gelb. Kein Amber, Orange leuchtet.",
                "Der Rahmen ist nicht gelb. Kein Amber – Orange leuchtet.",
                "Der Rahmen ist nicht gelb. Kein Amber, Gold leuchtet.",
                "Ohne Gelb bleibt der Rahmen ruhig. Kein Amber, Orange leuchtet.",
                "Die Leiste ist nicht etwa ohne Gelb.",
                "Die Leiste ist nicht ganz und gar ohne Gelb.",
            ),
            allowed=(
                "Ohne Gelb / ohne Orange wirkt die Palette klarer.",
                "Ohne Gelb & ohne Orange wirkt die Palette klarer.",
                "Ohne Gelb + ohne Orange wirkt die Palette klarer.",
                "Ohne Gelb – ohne Orange wirkt die Palette klarer.",
                "Ohne Amber / ohne Gold bleibt die Leiste ruhig.",
                "Kein Gelb / kein Orange ist sichtbar.",
                "Kein Gelb & kein Orange ist sichtbar.",
                "Kein Gelb + kein Orange ist sichtbar.",
                "Der Rahmen ist nicht ohne Grund nicht orange.",
                "The marker is not without good reason not amber.",
                "Der Rahmen ist nicht gelb. Kein Amber leuchtet.",
                "Kein Gelb, kein Amber, Orange leuchtet.",
                "Die Leiste ist nicht etwa Orange.",
                "Die Leiste ist nicht unbedingt ohne Gelb.",
                "The HUD is not necessarily without amber.",
                "Die Leiste ist nicht ohne Weiteres Gelb.",
                "Der Rahmen ist nicht sichtbar und ohne Amber.",
            ),
        )

    def test_round10_red_double_absence_scope(self):
        self.assert_colour_batch(
            flagged=(
                "Der Rahmen ist nicht ohne Rot.",
                "Die Leiste ist nicht ohne rotes Licht.",
                "Die Markierung ist nicht ohne rote Linie.",
                "Der Balken ist nicht ohne roten Rahmen.",
                "Der Rahmen ist nicht ohne helles Rot.",
                "Das Menü ist nicht ohne ein kräftiges Rot.",
                "Die Leiste ist nicht ohne sehr dunkles Rot sichtbar.",
                "Der Rahmen ist nicht ohne viel Rot.",
                "Das Menü ist nicht ohne ein bisschen Rot.",
                "Die Leiste ist nicht ohne etwas Rot.",
                "Der Rahmen ist nicht ohne genug Rot.",
                "Die Markierung ist nicht ohne ein paar rote Linien.",
                "Der Rahmen ist nicht etwa ohne Rot.",
                "Die Leiste ist nicht ganz und gar ohne Rot.",
                "Die Leiste ist nicht ganz ohne Rot.",
                "Die Palette ist nie ohne Rot.",
                "Das Menü ist keineswegs ohne Rot.",
                "Die Leiste ist nicht ohne roten Down-Ring.",
                "Das Menü ist nicht ohne rote Markierung sichtbar.",
                "Die Leiste ist nicht ohne rotes Signal sichtbar.",
                "The HUD is not without red.",
                "The marker is not without a red frame.",
                "The menu is not without any red.",
                "The HUD is not without some red.",
                "The frame is not without dark red.",
                "The HUD isn't without red.",
                "The HUD wasn't without red.",
                "The marker can't be without a red ring.",
                "Der Rahmen ist nicht ohne rötlichen Rand.",
                "Die Leiste ist nicht ohne rotfarbenes Licht.",
                "Das Menü ist nicht ohne rotfarbigen Streifen.",
                "Der Balken ist nicht ohne dunkelrotes Licht.",
                "Die Markierung ist nicht ohne hellroten Rahmen.",
                "Die Palette ist nicht ohne tiefrote Linie.",
                "Der Rahmen ist nicht ohne weinroten Rand.",
                "Die Leiste ist nicht ohne blutrotes Signal.",
                "The HUD is not without reddish light.",
                "The marker is not without reds.",
            ),
            allowed=(
                "Der Rahmen ist rot.",
                "Die Leiste zeigt einen roten Down-Ring.",
                "Der Gegner nutzt einen roten Down-Ring.",
                "Rot ist eine erlaubte Akzentfarbe.",
                "Die Palette enthält Rot für Gefahrenringe.",
                "Die Markierung ist rot und bleibt sichtbar.",
                "Die Leiste ist nicht Rot.",
                "Die Leiste ist ohne Rot.",
                "Die Palette ist ohne Rot.",
                "Die Leiste ist nicht etwa Rot.",
                "Der Rahmen ist nicht ohne Weiteres Rot.",
                "Das Menü ist nicht ohne weiteres rotes Licht sichtbar.",
                "Der Rahmen ist nicht unbedingt ohne Rot.",
                "Das Menü ist nicht zwingend ohne Rot.",
                "Die Leiste ist nicht notwendigerweise ohne Rot.",
                "Die Palette ist nicht automatisch ohne Rot.",
                "Der Rahmen ist nicht selbstverständlich ohne Rot.",
                "Die Leiste ist nicht sichtbar und ohne Rot.",
                "Der Rahmen ist nicht ohne Grund nicht Rot.",
                "Der Rahmen ist rot, aber nicht ohne Grund.",
                "Die rote Linie ist nicht ohne Grund sichtbar.",
                "Rot ist nicht ohne Grund sichtbar.",
                "The HUD is red.",
                "The marker has a red ring.",
                "The HUD is not red.",
                "The HUD is without red.",
                "The HUD is not necessarily without red.",
                "The frame is not automatically without red.",
                "The HUD is not visible and without red.",
                "The red marker stays visible.",
                "Red is allowed for danger rings.",
                "Der Rahmen zeigt einen dunkelroten Rand.",
                "Die Leiste hat ein rotfarbenes Licht.",
                "Der Gegner trägt einen rötlichen Ring.",
                "Die Leiste ist nicht ohne Brot.",
                "Das Menü ist nicht ohne Rotwein.",
                "Der Rahmen ist nicht ohne Rotation.",
                "Die Markierung ist nicht ohne Rotor.",
                "The HUD is not without redwood.",
                "The marker is not without credited work.",
            ),
        )
        violations = self.scan_with(
            "Docs/SecondaryWeapons-20261218.md",
            "# HUD\n\nDer Rahmen ist nicht ohne Rot.\n",
        )
        self.assertTrue(any("colour claim 'nicht ohne Rot'" in item for item in violations),
                        violations)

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
