#!/usr/bin/env python3
"""Check current design documents for wrong colour claims and wrong totals.

The rules live in ``Config/WS2DocFactsPolicy.json``.  Shared verb, filler and
history token lists plus colour-word, colour-noun, red double-absence and hedge
regex fragments live once under ``colour.grammar``; placeholders in patterns
and negation_words are expanded from that single source.

* Historical release notes (``Docs/Release-*.md``, ``Docs/Release/**``),
  evidence folders and ``HANDOFF.md`` are excluded.
* Colour rules flag positive "gold/yellow/amber/orange" claims for markers,
  rings, bars, focus, HUD rows and similar elements; red/red is outside that
  palette and is flagged only in a double absence.  Sentences that clearly
  negate, remove or historicise the colour are allowed ("Gelb und Amber kommen
  nicht vor", "Die Markierung ist nicht gelb.", "Historisch war die Markierung
  gelb.", "goldene Bodenkreise ... entfernt").  An exemption must govern the
  colour claim: it counts before or inside the match, or directly after it as
  an affirmative removal verb (policy key ``postfix_exemptions``, including
  verschwunden/gelöscht/beseitigt/gone/deleted/fehlt) or a direct
  copula negation with a predicate nominal ("Gelb ist nicht die
  Markierungsfarbe.", "Gelb ist der Rahmen nicht.", "Yellow isn't the marker
  colour."), a late clause negation ("Gelb ist auf dem HUD nicht zu sehen.") or
  an affirmative removal in the clause after a comma ("Die Markierung ist
  gelb, wurde später entfernt."); a negated removal state ("Gelb ist nicht
  entfernt.", "Yellow isn't removed.", "Yellow won't be removed.", "Yellow
  cannot be removed.", "Yellow does not have to be removed.", "Yellow did not
  get removed.", "Yellow doesn't get removed.") is flagged; active verbs flag
  positive claims ("Gelb markiert den Rahmen.", "Yellow marks the frame.").
  Negations count before the colour word, including auxiliaries,
  contractions, fillers and qualifiers ("The HUD won't be yellow.", "The HUD
  won't ever be yellow.", "The HUD cannot be yellow.", "The HUD is no longer
  yellow.", "The HUD is no more yellow.", "The HUD has not been yellow.", "The
  HUD is by no means yellow.", "The HUD never shows yellow.", "No HUD element
  shows yellow.", "Formerly, the HUD was yellow.", "The HUD used to be
  yellow.", "Der Rahmen ist nicht ganz gelb.", "Der Rahmen ist keinesfalls
  gelb.", "Der Rahmen ist auf keinen Fall gelb.", "Der Rahmen ist in keinster
  Weise gelb.", "Der Rahmen ist nicht im Geringsten gelb.", "Der Rahmen ist
  nie und nimmer gelb.", "Der Rahmen war nicht früher gelb."), and in German
  clause-final position ("Gelb ist der Rahmen nicht ganz.", "Gelb ist der
  Rahmen nicht im Geringsten.", "Gelb ist der Rahmen, keinesfalls.").
  Subject negation and verb-first negation ("No HUD element is yellow.", "No
  HUD element can be yellow.", "No HUD element is visibly yellow.", "Kein
  Rahmen ist gelb.", "Kein Rahmen kann gelb sein.", "Kein Rahmen zeigt Gelb.",
  "Nirgends zeigt der Rahmen Gelb.", "Nirgends auf dem Boden ist der Kreis
  gelb.", "Neither HUD element is yellow.", "Neither frame nor ring can be
  yellow.", "Neither frame nor ring is visibly yellow.", "Weder Rahmen noch
  Ring sind gelb.", "Weder Rahmen noch Ring sind jemals gelb.", "Weder Rahmen
  noch Ring sind sichtbar gelb.", "Weder ist der Rahmen gelb noch der Ring
  amber.", "Never has the HUD been yellow.", "Never on the HUD is the marker
  yellow.", "Niemals ist der Rahmen gelb.", "Nirgends im HUD ist gelb zu
  sehen.", "Der Rahmen ist nirgends gelb.", "The HUD is nowhere yellow.",
  "Keineswegs ist der Rahmen gelb.") and "weder/neither ... noch/nor" also
  count.  Verb forms and fillers cover turns/gets/grows/stays/remains/shines/
  gleams and wurde/blieb/erstrahlt/glänzt/schimmert/sollte/musste/müsste/
  konnte/könnte/dürfte, German modals in colour-first claims, participial
  colour claims, German subjunctive wäre/hätte, prepositional no/kein subject
  negation with intervening words ("In no HUD row is yellow shown.", "In der
  Liste ist keine Zeile gelb.", "In keinem Menü ist der Rahmen gelb."),
  multi-part hyphenated mixed colours such as "grünlich-gelb" and
  "rot-grün-gelb", em-dash lists, "mitnichten" and "unter keinen Umständen" in
  verb-first order, adverbial and degree/time fillers plus "in" before the
  colour ("nicht einmal", "kein bisschen", "nicht unbedingt", "nicht
  dauerhaft", "nicht grundsätzlich", "nicht zwingend", "nicht immer", "nicht
  wieder", "nicht im Entferntesten", "nicht sehr", "nicht leuchtend", "nicht
  derzeit", "nicht in Gelb"), history words such as "seinerzeit", "zu jener
  Zeit", "zu dieser Zeit", "anno dazumal", "vor Zeiten", "vor Jahren",
  "back then", "at that time", "long ago", "years ago" and "in earlier
  times" (also with long post-clause modifiers), and pending removal (yet/
  still/likely/unlikely/going/about/due/bound to be/get/become removed, to
  be/get/become removed, German zu entfernen/entfernt werden is flagged;
  affirmative modal forms such as "Yellow may be removed." remain allowed, as
  do English double contractions in negated forms; inflected articles and
  colour adjectives after "in" count as fillers, and comma removal clauses
  accept arbitrary modifiers before the removal verb, while negation before
  or after that verb ("Die gelbe Markierung fehlt nicht.") is flagged).
  Negation after aber/but or a dash still governs the removal verb, while
  ohne/without modifiers keep it affirmative; listed German/English
    prepositions (including German durch and seit), articles, inflected
  adjectives (including dunklen/dunklem) and perfect auxiliaries
  (have/has/had) count as fillers, with up to six fillers recognised; list
  governance propagates through em dash, comma and repeated conjunction gaps
  but stops at independent clauses (after a finite preceding clause across
  dash, slash, ampersand or plus, and across comma or dash when the next
  colour starts its own predicate without a longer list or conjunction);
  parenthetical follow-ups after removal do not negate it, double absence
  (nicht ohne/not without) counts as a positive claim only when a negation
  directly precedes the absence (fillers allowed between, while hedges such
  as unbedingt/necessarily/zwingend do not assert the colour), while a repeated
  absence in a list across slash, ampersand or plus ("Ohne Gelb / ohne
  Orange") stays negating, and post-clause history modifiers have no fixed
  word limit. Red/red is outside the tracked palette; only a double absence
  that directly asserts it is flagged ("nicht ohne Rot", "nicht etwa ohne
  Rot", "nicht ganz und gar ohne Rot", inflected rotes/rote/roten/roter/rotem,
  "not without red", "not without a red ...", derived or compound red
  adjectives such as rötlich..., rotfarben/rotfarbig, dunkelrot/hellrot/tiefrot
  and reds/reddish, with fillers allowed and hedges such as nicht
  unbedingt/not necessarily excluded), while plain red descriptions such as
  "roter Down-Ring" stay clean.
  A later
  "und nicht ...", "und nicht entfernt", "und war früher
  rot", "sowie kein ...", a negation followed by nur/lediglich/bloß/only/just
  ("Yellow is not only bright.") or a negated removal with adverbs ("Gelb ist
  nicht ganz entfernt.") does not exempt a positive claim.  Historic words
  count before the colour in the same coordinating segment (also with a
  following comma or colon: "Formerly, the HUD was yellow.", "Historisch
  gesehen: Der Rahmen war gelb.", "Der Rahmen war ursprünglich gelb.", "Der
  Rahmen war vormals gelb.", "Der Rahmen war einst gelb.", "The HUD was
  yellow in the past.") or directly after it at clause end ("Der Rahmen war
  gelb früher.", "Der Rahmen war gelb früher einmal.", "Der Rahmen war gelb
  wie früher.", "Der Rahmen war gelb, laut Doku früher.", "Der Rahmen war
  gelb, wie schon früher.", "Gelb war der Rahmen früher.", "The HUD was
  yellow formerly.", "Der Rahmen war gelb, historisch betrachtet.", "The HUD
  was yellow (formerly)."); a history word in another clause does not
  ("Historisch war der Rahmen gelb und heute ist er amber." is flagged).
  Colour compounds such as goldgelb, gelblich, Goldton and hyphenated or
  punctuation lists (Gelb-Gold, Gelb & Amber, Gelb und/oder Amber) count as
  colour claims.
* Number rules compare totals in the current documents with the real data
  files (weapons, tiers, heroes, items, bosses, arenas, enemies).

Usage:
    python Tools/check_doc_facts.py
    python Tools/check_doc_facts.py --root <repository root>
"""
from __future__ import annotations

import argparse
import fnmatch
import json
import re
import sys
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
POLICY_PATH = "Config/WS2DocFactsPolicy.json"


class DocFactsError(RuntimeError):
    pass


def _read_policy(root: Path = ROOT) -> dict:
    path = root / POLICY_PATH
    try:
        policy = json.loads(path.read_text(encoding="utf-8-sig"))
    except (OSError, json.JSONDecodeError) as error:
        raise DocFactsError(f"cannot read doc facts policy {path}: {error}") from error
    if not isinstance(policy, dict) or policy.get("schema") != 3:
        raise DocFactsError(f"unsupported doc facts policy schema in {path}")
    for section in ("documents", "numbers"):
        if not isinstance(policy.get(section), dict):
            raise DocFactsError(f"doc facts policy section {section} is missing in {path}")
    documents = policy["documents"]
    if (not isinstance(documents.get("colour_extensions"), list)
            or not documents["colour_extensions"]):
        raise DocFactsError(f"doc facts policy documents.colour_extensions is missing in {path}")
    if not isinstance(policy["numbers"].get("rules"), list):
        raise DocFactsError(f"doc facts policy numbers.rules is missing in {path}")
    return policy


def _string_list(value, label: str, allow_empty: bool = False) -> list[str]:
    if not isinstance(value, list) or any(not isinstance(item, str) or not item for item in value):
        raise DocFactsError(f"doc facts policy grammar {label} must be a list of non-empty strings")
    if not value and not allow_empty:
        raise DocFactsError(f"doc facts policy grammar {label} must not be empty")
    return value


def colour_grammar(policy: dict) -> dict:
    """Return the validated shared verb, filler, history and colour regex tables."""
    colour = policy.get("colour")
    grammar = colour.get("grammar") if isinstance(colour, dict) else None
    if not isinstance(grammar, dict):
        raise DocFactsError("doc facts policy colour grammar is missing")
    verbs = grammar.get("verbs")
    fillers = grammar.get("fillers")
    history = grammar.get("history")
    if not isinstance(verbs, dict) or not isinstance(fillers, dict) or not isinstance(history, list):
        raise DocFactsError("doc facts policy colour grammar is incomplete")
    _string_list(verbs.get("copula_claim"), "verbs.copula_claim")
    _string_list(verbs.get("copula_only"), "verbs.copula_only", allow_empty=True)
    _string_list(verbs.get("finite_only"), "verbs.finite_only", allow_empty=True)
    _string_list(verbs.get("negated_copula_patterns"), "verbs.negated_copula_patterns")
    for group in ("prepositions", "qualifiers", "common", "subject_negation",
                  "subject_direct", "negation_direct", "subject_only",
                  "negation_only", "direct_only"):
        _string_list(fillers.get(group), f"fillers.{group}", allow_empty=True)
    if not history:
        raise DocFactsError("doc facts policy grammar history must not be empty")
    for index, entry in enumerate(history):
        if not isinstance(entry, dict) or not isinstance(entry.get("text"), str) or not entry["text"].strip():
            raise DocFactsError(f"doc facts policy grammar history[{index}] needs non-empty text")
        if not set(entry) <= {"text", "filler"} or ("filler" in entry and not isinstance(entry["filler"], bool)):
            raise DocFactsError(f"doc facts policy grammar history[{index}] has unsupported fields")
    colour_words = grammar.get("colour_words")
    if not isinstance(colour_words, dict):
        raise DocFactsError("doc facts policy colour grammar colour_words is missing")
    if not isinstance(colour_words.get("compound_prefix"), str) or not colour_words["compound_prefix"]:
        raise DocFactsError("doc facts policy grammar colour_words.compound_prefix must be a non-empty string")
    _string_list(colour_words.get("suffixes"), "colour_words.suffixes")
    forms = colour_words.get("forms")
    if not isinstance(forms, list) or not forms:
        raise DocFactsError("doc facts policy grammar colour_words.forms must be a non-empty list")
    keys: list[str] = []
    for index, form in enumerate(forms):
        if not isinstance(form, dict) or not isinstance(form.get("key"), str) or not form["key"]:
            raise DocFactsError(f"doc facts policy grammar colour_words.forms[{index}] needs a non-empty key")
        if not set(form) <= {"key", "pattern"}:
            raise DocFactsError(f"doc facts policy grammar colour_words.forms[{index}] has unsupported fields")
        if "pattern" in form and (not isinstance(form["pattern"], str) or not form["pattern"]):
            raise DocFactsError(f"doc facts policy grammar colour_words.forms[{index}] pattern must be a non-empty string")
        keys.append(form["key"])
    if len(keys) != len(set(keys)):
        raise DocFactsError("doc facts policy grammar colour_words.forms keys must be unique")
    order = _string_list(colour_words.get("capitalised_order"), "colour_words.capitalised_order")
    if len(order) != len(set(order)) or any(key not in keys for key in order):
        raise DocFactsError("doc facts policy grammar colour_words.capitalised_order must reference unique form keys")
    nouns = _string_list(grammar.get("colour_nouns"), "colour_nouns")
    if len(nouns) != len(set(nouns)):
        raise DocFactsError("doc facts policy grammar colour_nouns must be unique")
    red_word = grammar.get("red_colour_word")
    if not isinstance(red_word, dict):
        raise DocFactsError("doc facts policy grammar red_colour_word is missing")
    if not set(red_word) <= {"prefixes", "suffixes", "inflected_forms", "fixed_forms"}:
        raise DocFactsError("doc facts policy grammar red_colour_word has unsupported fields")
    for group in ("prefixes", "suffixes", "inflected_forms"):
        tokens = _string_list(red_word.get(group), f"red_colour_word.{group}")
        if len(tokens) != len(set(tokens)):
            raise DocFactsError(f"doc facts policy grammar red_colour_word.{group} must be unique")
    fixed_forms = _string_list(red_word.get("fixed_forms"),
                               "red_colour_word.fixed_forms", allow_empty=True)
    if len(fixed_forms) != len(set(fixed_forms)):
        raise DocFactsError("doc facts policy grammar red_colour_word.fixed_forms must be unique")
    hedges = _string_list(grammar.get("double_absence_hedges"), "double_absence_hedges")
    if len(hedges) != len(set(hedges)):
        raise DocFactsError("doc facts policy grammar double_absence_hedges must be unique")
    return grammar


PLACEHOLDER = re.compile(r"\{([A-Z][A-Z_]*)\}")


def _colour_fragments(grammar: dict) -> dict[str, str]:
    """Derive every shared colour-word and colour-noun regex from grammar."""
    words = grammar["colour_words"]
    prefix = words["compound_prefix"]
    suffixes = "|".join(words["suffixes"])
    forms = words["forms"]
    lower = "|".join(form.get("pattern", form["key"]) for form in forms)
    by_key = {form["key"]: form for form in forms}
    capitalised = "|".join(
        by_key[key]["key"][:1].upper() + by_key[key]["key"][1:]
        for key in words["capitalised_order"]
    )
    red = grammar["red_colour_word"]
    red_prefixes = "|".join(red["prefixes"])
    red_suffixes = "|".join(red["suffixes"])
    red_inflected = red["inflected_forms"]
    red_alternatives = [
        rf"(?:{red_prefixes})?{red_inflected[0]}(?:{red_suffixes})?"
    ]
    red_alternatives.extend(
        rf"{form}(?:{red_suffixes})?" for form in red_inflected[1:]
    )
    red_alternatives.extend(red["fixed_forms"])
    return {
        "COLOUR_WORD": rf"(?:{prefix})*(?:{lower})(?:{suffixes})?",
        "CAPITALISED_COLOUR_WORD": rf"(?:{prefix})*(?:{capitalised})",
        "COLOUR_NOUNS": "|".join(grammar["colour_nouns"]),
        "RED_COLOUR_WORD": "(?:(?:" + "|".join(red_alternatives) + "))",
        "DOUBLE_ABSENCE_HEDGES": "|".join(grammar["double_absence_hedges"]),
    }


def colour_fragments(policy: dict) -> dict[str, str]:
    """Return the shared colour-word, colour-noun and absence regex fragments."""
    return _colour_fragments(colour_grammar(policy))


def _expand_negated_copulas(patterns: list[str]) -> tuple[str, ...]:
    expanded: list[str] = []
    for pattern in patterns:
        if "['’]" in pattern:
            expanded.extend((pattern.replace("['’]", "'"), pattern.replace("['’]", "’")))
        else:
            expanded.append(pattern)
    return tuple(expanded)


def _resolve_colour_policy(policy: dict) -> None:
    """Expand grammar placeholders so callers see the complete rules as before."""
    colour = policy.get("colour")
    if not isinstance(colour, dict):
        raise DocFactsError("doc facts policy colour rules are missing")
    grammar = colour_grammar(policy)
    patterns = colour.get("patterns")
    negation_words = colour.get("negation_words")
    exemptions = colour.get("exemptions")
    are_strings = (lambda value: isinstance(value, list)
                   and all(isinstance(item, str) and item for item in value))
    if not are_strings(patterns):
        raise DocFactsError("doc facts policy colour patterns must be a list of non-empty strings")
    if not are_strings(negation_words):
        raise DocFactsError("doc facts policy colour negation_words must be a list of non-empty strings")
    if not are_strings(exemptions):
        raise DocFactsError("doc facts policy colour exemptions must be a list of non-empty strings")
    fragments = _colour_fragments(grammar)
    fragments["NEGATED_COPULAS"] = "|".join(grammar["verbs"]["negated_copula_patterns"])
    fragments["COLOUR_VERBS"] = "|".join(grammar["verbs"]["copula_claim"])

    def expand(value: str, label: str) -> str:
        def replace(match: re.Match[str]) -> str:
            name = match.group(1)
            if name not in fragments:
                raise DocFactsError(
                    f"doc facts policy {label} has unknown placeholder {match.group(0)}")
            return fragments[name]

        resolved = PLACEHOLDER.sub(replace, value)
        leftover = PLACEHOLDER.search(resolved)
        if leftover:
            raise DocFactsError(
                f"doc facts policy {label} has unknown placeholder {leftover.group(0)}")
        return resolved

    colour["patterns"] = [expand(pattern, "colour pattern") for pattern in patterns]
    words: list[str] = []
    for word in negation_words:
        if word == "{NEGATED_COPULAS}":
            words.extend(grammar["verbs"]["negated_copula_patterns"])
        else:
            words.append(expand(word, "colour negation word"))
    colour["negation_words"] = words
    colour["exemptions"] = list(exemptions) + [entry["text"].lower() for entry in grammar["history"]]


def load_policy(root: Path = ROOT) -> dict:
    policy = _read_policy(root)
    _resolve_colour_policy(policy)
    return policy


def read_document(root: Path, relative: str, overrides: dict[str, str] | None = None) -> str:
    if overrides and relative in overrides:
        return overrides[relative]
    return (root / relative).read_text(encoding="utf-8-sig", errors="replace")


def colour_documents(root: Path, policy: dict) -> list[str]:
    documents = policy["documents"]
    extensions = tuple(extensions.lower() for extensions in documents["colour_extensions"])
    excluded = list(documents.get("colour_exclude", []))
    names: set[str] = set()
    for relative in documents.get("colour_files", []):
        if (root / relative).is_file():
            names.add(relative)
    for folder in documents.get("colour_roots", []):
        base = root / folder
        if not base.is_dir():
            continue
        for path in base.rglob("*"):
            if path.is_file() and path.suffix.lower() in extensions:
                names.add(path.relative_to(root).as_posix())
    result = []
    for relative in sorted(names):
        if any(fnmatch.fnmatch(relative, pattern) for pattern in excluded):
            continue
        result.append(relative)
    return result


def number_documents(root: Path, policy: dict) -> list[str]:
    """Current documents for the number rules: all colour docs minus historic snapshots."""
    excluded = list(policy["documents"].get("number_exclude", []))
    return [relative for relative in colour_documents(root, policy)
            if not any(fnmatch.fnmatch(relative, pattern) for pattern in excluded)]


def expected_counts(root: Path, policy: dict) -> dict[str, int]:
    counts: dict[str, int] = {}
    for rule in policy["numbers"]["rules"]:
        source = rule["source"]
        if "constant" in source:
            counts[rule["key"]] = int(source["constant"])
            continue
        path = root / source["file"]
        try:
            data = json.loads(path.read_text(encoding="utf-8-sig"))
        except (OSError, json.JSONDecodeError) as error:
            raise DocFactsError(f"cannot read data file {path}: {error}") from error
        kind = source.get("count")
        if kind == "list_length":
            counts[rule["key"]] = len(data) if isinstance(data, list) else len(data.get("items", []))
        elif kind == "weapon_tiers":
            counts[rule["key"]] = sum(len(weapon.get("tiers", [])) for weapon in data)
        else:
            raise DocFactsError(f"unsupported count kind {kind!r} for rule {rule['key']}")
    return counts


HISTORY_MODIFIER = r"(?:wie\s+(?:schon\s+)?|schon\s+|laut\s+doku\s+)?"
PENDING_REMOVAL = re.compile(
    r"(?:\b(?:yet|still|unlikely|likely|going|about|due|bound)\s+to\s+(?:be|get|become)\s+"
    r"|\bto\s+(?:be|get|become)\s+|\bzu\s+)$",
    re.IGNORECASE)
COLOUR_LIST_GAP = re.compile(
    r"[\s,/&+–—-]*(?:(?:und/oder|and/or|und|oder|noch|sowie|and|or|nor)\b[\s,/&+–—-]*)?",
    re.IGNORECASE)
NEGATIVE_CONTINUATION = re.compile(
    r"^\s*,\s*(?:nor|noch)\s+(?:is|are|was|were|ist|sind|war|waren)\s+\w+(?:\s+\w+)?\s*$",
    re.IGNORECASE)
BLOCKED_AFTER_NEGATION = r"(?:nur|lediglich|bloß|only|just|merely|solely|erst)\b"
LOOKBACK = 24


@dataclass(frozen=True)
class ColourRules:
    history_words: str
    history_filler_words: tuple[str, ...]
    finite_verbs: str
    copula_verbs: tuple[str, ...]
    negated_copulas: tuple[str, ...]
    negation_filler_prepositions: str
    subject_fillers: str
    negation_fillers: str
    trailing_negation_qualifiers: str
    direct_fillers: str
    colour_word: re.Pattern
    double_absence_hedges: re.Pattern
    red_double_absence: re.Pattern
    subject_negation: re.Pattern
    prepositional_negation: re.Pattern
    inversion_negation: re.Pattern
    negation_pair: re.Pattern
    postfix_history: re.Pattern
    postfix_clause_history: re.Pattern
    trailing_history_tag: re.Pattern
    intro_history: re.Pattern
    colour_patterns: tuple[re.Pattern, ...]
    exemptions: tuple[str, ...]
    postfix_patterns: tuple[re.Pattern, ...]
    negation: re.Pattern
    direct_before: re.Pattern
    direct_after: re.Pattern
    subject_final_negation: re.Pattern
    trailing_negation: re.Pattern
    splitters: re.Pattern
    postfix_splitters: re.Pattern


def _build_colour_rules(policy: dict) -> ColourRules:
    """Build every derived colour regex from one resolved policy."""
    grammar = colour_grammar(policy)
    fragments = _colour_fragments(grammar)
    verbs = grammar["verbs"]
    fillers = grammar["fillers"]
    history = grammar["history"]
    history_words = "|".join(
        entry["text"].replace(" ", r"\s+") for entry in history
    )
    history_filler_words = tuple(
        entry["text"] for entry in history if entry.get("filler")
    )
    finite_verbs = "|".join(
        verbs["copula_claim"] + verbs["copula_only"] + verbs["finite_only"]
    )
    copula_verbs = tuple(verbs["copula_claim"] + verbs["copula_only"])
    negated_copulas = _expand_negated_copulas(verbs["negated_copula_patterns"])

    def filler_tokens(*groups: str) -> str:
        return "|".join(token for group in groups for token in fillers[group])

    negation_filler_prepositions = "|".join(fillers["prepositions"])
    trailing_negation_qualifiers = "|".join(fillers["qualifiers"])
    subject_fillers = filler_tokens(
        "prepositions", "qualifiers", "common", "subject_negation",
        "subject_direct", "subject_only",
    )
    negation_fillers = filler_tokens(
        "prepositions", "qualifiers", "common", "subject_negation",
        "negation_direct", "negation_only",
    )
    direct_base = filler_tokens(
        "prepositions", "qualifiers", "common", "subject_direct",
        "negation_direct", "direct_only",
    )
    direct_fillers = (
        r"(?:(?:" + direct_base
        + ("|" if history_filler_words else "")
        + "|".join(history_filler_words)
        + r")\s+){0,6}"
    )
    colour_word = re.compile(rf"(?i)\b{fragments['COLOUR_WORD']}\b")
    double_absence_hedges = re.compile(
        rf"\b(?:{fragments['DOUBLE_ABSENCE_HEDGES']})\b", re.IGNORECASE)
    red_double_absence = re.compile(
        rf"\b(?:ohne|without)\s+{direct_fillers}{fragments['RED_COLOUR_WORD']}\b", re.IGNORECASE)
    subject_negation = re.compile(
        rf"^[^\w]*(?:(?:in|im|auf|am|an|bei|beim|für|von|vom|zu|zum|zur|aus|über|unter|vor|nach|seit|gegen|trotz|hinter|neben|zwischen|durch|um|bis|on|at|for|from|with|without|under|over|inside|within|behind|beside|between|above|below|across|along|around|near|through|against|despite|during|beyond)\s+)?"
        rf"(?:(?:no|none|neither|never|nowhere|nirgends|nirgendwo|niemals|nie)\b.*"
        rf"\b(?:{finite_verbs})(?:\s+(?:{subject_fillers})){{0,6}}"
        rf"|kein\w*\b.*\b(?:{finite_verbs})(?:\s+(?:{subject_fillers})){{0,6}})\s+$",
        re.IGNORECASE,
    )
    prepositional_negation = re.compile(
        rf"^[^\w]*(?:in|im|auf|am|an|bei|beim|für|von|vom|zu|zum|zur|aus|über|unter|vor|nach|seit|gegen|trotz|hinter|neben|zwischen|durch|um|bis|on|at|for|from|with|without|under|over|inside|within|behind|beside|between|above|below|across|along|around|near|through|against|despite|during|beyond)\b[^,;.!?]*?"
        rf"(?:(?:\b(?:no|none|neither|never|nowhere|nirgends|nirgendwo|niemals|nie|kein\w*)\b[^,;.!?]*?\b(?:{finite_verbs})\b"
        rf"|\b(?:{finite_verbs})\s+(?:no|none|neither|never|nowhere|nirgends|nirgendwo|niemals|nie|kein\w*)\b))[^,;.!?]*\s$",
        re.IGNORECASE,
    )
    inversion_negation = re.compile(
        rf"^[^\w]*(?:never|nowhere|niemals|nie|nirgends|nirgendwo|neither|weder|keinesfalls|keineswegs|mitnichten"
        rf"|unter\s+(?:gar\s+)?keinen\s+Umständen"
        rf"|auf\s+(?:gar\s+)?keinen\s+Fall|in\s+keinster\s+Weise|in\s+keiner\s+Weise"
        rf"|in\s+keinerlei\s+Weise|durchaus\s+nicht)\b"
        rf"(?:\s+[a-zäöüß']+){{0,8}}\s+(?:{finite_verbs})\b.*\s$",
        re.IGNORECASE,
    )
    negation_pair = re.compile(
        rf"\b(?:weder|neither)\b[^,;.!?]*\b(?:noch|nor)\b"
        rf"(?:\s*$|[^,;.!?]*\b(?:{finite_verbs})(?:\s+(?:{negation_fillers})){{0,6}}\s+$)",
        re.IGNORECASE,
    )
    postfix_history = re.compile(
        rf"\s*{HISTORY_MODIFIER}(?:{history_words})(?:\s+(?:betrachtet|gesehen|einmal))?\s*[“”\"'»«]?\s*",
        re.IGNORECASE,
    )
    postfix_clause_history = re.compile(
        rf"\s+(?:[a-zäöüß]+\s+)+{HISTORY_MODIFIER}(?:{history_words})"
        rf"(?:\s+(?:betrachtet|gesehen|einmal))?\s*[“”\"'»«]?\s*",
        re.IGNORECASE,
    )
    trailing_history_tag = re.compile(
        rf"^\s*(?:,\s*|\(\s*)?{HISTORY_MODIFIER}(?:{history_words})(?:\s+(?:betrachtet|gesehen|einmal))?"
        rf"\s*\)?\s*[“”\"'»«]?\s*(?=[.,;:!?)]|$)",
        re.IGNORECASE,
    )
    intro_history = re.compile(
        rf"\b(?:{history_words})(?:\s+(?:betrachtet|gesehen))?\s*[,:]\s*$",
        re.IGNORECASE,
    )
    colour = policy["colour"]
    colour_patterns = tuple(re.compile(pattern) for pattern in colour["patterns"])
    exemptions = tuple(item.lower() for item in colour["exemptions"])
    postfix_patterns = tuple(
        re.compile(pattern, re.IGNORECASE)
        for pattern in colour.get("postfix_exemptions", [])
    )
    negation_source = r"\b(?:" + "|".join(colour["negation_words"]) + r")\b"
    negation = re.compile(negation_source, re.IGNORECASE)
    direct_before = re.compile(
        rf"(?:{negation_source})\s+{direct_fillers}$", re.IGNORECASE)
    removal_source = "|".join(colour.get("postfix_exemptions", [])) or r"(?!x)x"
    direct_after = re.compile(
        rf"\s*(?:{negation_source})(?!\s+(?:(?:{BLOCKED_AFTER_NEGATION})"
        rf"|(?:[a-zäöüß]+\s+){{0,3}}(?:{removal_source})))",
        re.IGNORECASE,
    )
    subject_final_negation = re.compile(
        rf"^\s+(?:[a-zäöüß]+\s+){{1,5}}(?:{negation_source})"
        rf"(?:\s+(?:{trailing_negation_qualifiers})){{0,2}}"
        rf"(?:\s+im\s+(?:geringsten|mindesten|entferntesten))?"
        rf"(?:\s+und\s+(?:{negation_source})\s+[a-zäöüß]+)*\s*$",
        re.IGNORECASE,
    )
    trailing_negation = re.compile(
        rf"^(?:\s*(?:[a-zäöüß]+(?:\s+[a-zäöüß]+){{0,4}})?\s*,\s*|\s*)"
        rf"(?:{negation_source})"
        rf"(?:\s+(?:{trailing_negation_qualifiers})){{0,2}}"
        rf"(?:\s+im\s+(?:geringsten|mindesten|entferntesten))?[“”\"'»«]?\s*"
        rf"(?=[.,;:!?)]|$)",
        re.IGNORECASE,
    )
    splitters = re.compile(
        colour.get("clause_splitters", "[.,;:!?()]|\\b(?:aber|jedoch|sondern|allerdings)\\b"),
        re.IGNORECASE,
    )
    postfix_splitters = re.compile(
        colour.get("postfix_splitters", "[.,;:!?()]|\\b(?:aber|jedoch|sondern|allerdings)\\b"),
        re.IGNORECASE,
    )
    return ColourRules(
        history_words=history_words,
        history_filler_words=history_filler_words,
        finite_verbs=finite_verbs,
        copula_verbs=copula_verbs,
        negated_copulas=negated_copulas,
        negation_filler_prepositions=negation_filler_prepositions,
        subject_fillers=subject_fillers,
        negation_fillers=negation_fillers,
        trailing_negation_qualifiers=trailing_negation_qualifiers,
        direct_fillers=direct_fillers,
        colour_word=colour_word,
        double_absence_hedges=double_absence_hedges,
        red_double_absence=red_double_absence,
        subject_negation=subject_negation,
        prepositional_negation=prepositional_negation,
        inversion_negation=inversion_negation,
        negation_pair=negation_pair,
        postfix_history=postfix_history,
        postfix_clause_history=postfix_clause_history,
        trailing_history_tag=trailing_history_tag,
        intro_history=intro_history,
        colour_patterns=colour_patterns,
        exemptions=exemptions,
        postfix_patterns=postfix_patterns,
        negation=negation,
        direct_before=direct_before,
        direct_after=direct_after,
        subject_final_negation=subject_final_negation,
        trailing_negation=trailing_negation,
        splitters=splitters,
        postfix_splitters=postfix_splitters,
    )


def compile_colour_rules(policy: dict) -> ColourRules:
    """Compile policy regexes and turn malformed patterns into DocFactsError."""
    try:
        return _build_colour_rules(policy)
    except re.error as error:
        raise DocFactsError(f"invalid doc facts policy regex: {error}") from error


DEFAULT_RULES = compile_colour_rules(load_policy(ROOT))
HISTORY_WORDS = DEFAULT_RULES.history_words
FINITE_VERBS = DEFAULT_RULES.finite_verbs
NEGATION_FILLER_PREPOSITIONS = DEFAULT_RULES.negation_filler_prepositions
TRAILING_NEGATION_QUALIFIERS = DEFAULT_RULES.trailing_negation_qualifiers
SUBJECT_FILLERS = DEFAULT_RULES.subject_fillers
NEGATION_FILLERS = DEFAULT_RULES.negation_fillers
COPULA_VERBS = DEFAULT_RULES.copula_verbs
NEGATED_COPULAS = DEFAULT_RULES.negated_copulas
DIRECT_FILLERS = DEFAULT_RULES.direct_fillers


def double_absence_bridge(between: str, rules: ColourRules | None = None) -> bool:
    """Return True when only fillers (and the idiom und gar) bridge negation and absence."""
    active = rules or DEFAULT_RULES
    bridge = re.sub(r"\b(?:und|and)\s+gar\b", " ", between.strip(), flags=re.IGNORECASE)
    return (not active.double_absence_hedges.search(between)
            and (not between.strip() or bool(re.fullmatch(
                rf"(?:{active.direct_fillers})", bridge + " ", re.IGNORECASE))))


def red_double_absence_claim(line: str, negation: re.Pattern,
                            rules: ColourRules | None = None) -> str | None:
    """Return a red/red double-absence colour claim; plain red mentions stay clean."""
    active = rules or DEFAULT_RULES
    for match in active.red_double_absence.finditer(line):
        absence = re.match(r"(?:ohne|without)\b", line[match.start():], re.IGNORECASE)
        if absence and re.match(r"\s+(?:weiteres|weiteren|weiterem|weiterer)\b",
                                line[match.start() + absence.end():], re.IGNORECASE):
            continue
        sentence_start = max(line.rfind(mark, 0, match.start()) for mark in ".!?;") + 1
        prefix = line[sentence_start:match.start()].lower()
        previous = list(negation.finditer(prefix))
        if not previous:
            continue
        between = prefix[previous[-1].end():].strip()
        if not double_absence_bridge(between, active):
            continue
        return line[sentence_start + previous[-1].start():match.end()]
    return None


def clause_bounds(line: str, start: int, end: int, splitters: re.Pattern) -> tuple[int, int]:
    """Return the clause bounds around the match, so a negation elsewhere does not count."""
    left = 0
    right = len(line)
    for splitter in splitters.finditer(line):
        if splitter.end() <= start:
            left = splitter.end()
        elif splitter.start() >= end:
            right = splitter.start()
            break
    return left, right


def unnegated_hit(text: str, word: str, negation: re.Pattern) -> bool:
    """Return True when ``word`` occurs in ``text`` without a negation right before it."""
    start = 0
    while True:
        index = text.find(word, start)
        if index < 0:
            return False
        if not negation.search(text[max(0, index - LOOKBACK):index]):
            return True
        start = index + len(word)


def postfix_tail_segment(tail: str) -> str:
    """Return the part of a post-removal tail in the same predicate segment."""
    return re.split(r"\b(?:und|oder|aber|and|or|but)\b|[,;]", tail, maxsplit=1,
                    flags=re.IGNORECASE)[0]


REMOVAL_BENIGN_NEGATIONS = {"ohne", "without"}


def has_removal_negation(text: str, negation: re.Pattern) -> bool:
    """Return True for a negation that is not a benign ohne/without modifier."""
    for match in negation.finditer(text):
        if match.group(0).strip().lower() not in REMOVAL_BENIGN_NEGATIONS:
            return True
    return False


def tail_negates_removal(tail: str, negation: re.Pattern,
                         sentence_tail: str | None = None,
                         rules: ColourRules | None = None) -> bool:
    """Return True when a negation after the removal verb negates it."""
    active = rules or DEFAULT_RULES
    if has_removal_negation(postfix_tail_segment(tail), negation):
        return True
    extended = tail if sentence_tail is None else sentence_tail
    rest = re.sub(r"^\s*(?:[,;–—-]\s*)?(?:aber|but)\b", "", extended, count=1,
                  flags=re.IGNORECASE)
    if rest != extended:
        for match in negation.finditer(rest):
            if match.group(0).strip().lower() in REMOVAL_BENIGN_NEGATIONS:
                continue
            if not re.search(rf"\b(?:{active.finite_verbs})\b", rest[:match.start()],
                             re.IGNORECASE):
                return True
    return False


def affirmative_postfix(after: str, postfix_patterns: tuple[re.Pattern, ...],
                        negation: re.Pattern, sentence_after: str | None = None,
                        rules: ColourRules | None = None) -> bool:
    """Return True when an affirmative removal verb follows the colour claim."""
    full_after = after if sentence_after is None else sentence_after
    for pattern in postfix_patterns:
        for match in pattern.finditer(after):
            before = after[:match.start()]
            if has_removal_negation(before, negation) or PENDING_REMOVAL.search(before):
                continue
            tail = after[match.end():]
            full_tail = full_after[match.end():] if match.end() <= len(full_after) else tail
            segment = postfix_tail_segment(tail)
            if tail_negates_removal(tail, negation, full_tail, rules):
                continue
            if re.search(r"\b(?:werden|wird)\b", segment):
                continue
            return True
    return False


def comma_postfix_removal(rest: str, postfix_patterns: tuple[re.Pattern, ...],
                          negation: re.Pattern,
                          rules: ColourRules | None = None) -> bool:
    """Return True for an affirmative removal in the clause after a comma."""
    match = re.match(
        r"^\s*(?:war|waren|ist|sind|wurde|wurden|wird|werden)?\s*,\s*",
        rest, re.IGNORECASE)
    if not match:
        return False
    tail = rest[match.end():]
    end = re.search(r"[.!?;]", tail)
    clause = tail[:end.start()] if end else tail
    active = rules or DEFAULT_RULES
    for pattern in postfix_patterns:
        for found in pattern.finditer(clause):
            before = clause[:found.start()]
            after = clause[found.end():]
            paren = after.find("(")
            if paren >= 0:
                after = after[:paren]
            if active.colour_word.search(before):
                continue
            if has_removal_negation(before, negation) or PENDING_REMOVAL.search(before):
                continue
            segment = postfix_tail_segment(after)
            if tail_negates_removal(after, negation, None, rules) or re.search(r"\b(?:werden|wird)\b", segment):
                continue
            if PENDING_REMOVAL.search(segment):
                continue
            return True
    return False


def late_negation_exempts(after: str, negation: re.Pattern,
                          postfix_patterns: list[re.Pattern]) -> bool:
    """Return True for a clause negation later in a colour-first claim."""
    excluded = {"ohne", "weder", "neither", "no", "kein", "keine", "keiner",
                "keines", "keinem", "keinen", "keinerlei"}
    for match in negation.finditer(after):
        word = match.group(0).strip().lower()
        if word in excluded:
            continue
        if re.search(r"\b(?:und|oder|sondern|aber|and|or|but)\b",
                     after[:match.start()], re.IGNORECASE):
            continue
        tail = after[match.end():]
        if re.match(r"\s*(?:nur|lediglich|bloß|only|just|merely|solely|erst|ohne)\b", tail):
            continue
        window = " ".join(tail.split()[:4])
        if any(pattern.search(window) for pattern in postfix_patterns):
            continue
        return True
    return False


def colour_violation(line: str, rules: ColourRules | None = None) -> str | None:
    """Return a colour match unless an exemption governs its colour predicate.

    For each colour word in the match, a negation directly before that word
    ("Die Markierung ist nicht gelb.") or a governing/history word before it in
    the clause ("Historisch war die Markierung gelb.") exempts the claim.  After
    the match only an affirmative removal verb ("wurden entfernt") or a direct
    copula negation with a predicate nominal ("Gelb ist nicht die
    Markierungsfarbe.") exempts it; "Gelb ist nicht entfernt." stays flagged.
    A later "und nicht gut sichtbar", "und nicht entfernt", "und war früher
    rot" or "nicht nur gelb" does not.  Exemptions must sit in the same clause
    segment as the colour.  Red/red is outside the tracked palette, but a
    double absence that directly asserts it is flagged as the same kind of
    colour claim.
    """
    active = rules or DEFAULT_RULES
    red_claim = red_double_absence_claim(line, active.negation, active)
    if red_claim is not None:
        return red_claim

    def context_governed(context: str, intro_history: bool = False,
                          raw_before: str | None = None) -> bool:
        direct = active.direct_before.search(context)
        if direct:
            base = raw_before if raw_before is not None and len(raw_before) >= len(context) else context
            offset = len(base) - len(context)
            for absence in re.finditer(r"\b(?:ohne|without)\b", context, re.IGNORECASE):
                if absence.start() == direct.start():
                    if re.match(r"\s+(?:weiteres|weiteren|weiterem|weiterer)\b",
                                context[absence.end():], re.IGNORECASE):
                        break
                    prefix = base[:offset + absence.start()]
                    previous = list(active.negation.finditer(prefix))
                    if previous:
                        between = prefix[previous[-1].end():].strip()
                        if double_absence_bridge(between, active):
                            direct = None
                    break
        return (bool(direct)
                or bool(active.subject_negation.search(context))
                or bool(active.prepositional_negation.search(context))
                or bool(active.inversion_negation.search(context))
                or bool(active.negation_pair.search(context))
                or intro_history
                or any(unnegated_hit(context, word, active.negation)
                       for word in active.exemptions))

    def list_predecessor_governed(colour_start: int, colour_end: int,
                                  depth: int = 0) -> bool:
        """Return True when the previous list colour in this clause is governed."""
        if depth > 8:
            return False
        sentence_start = max(line.rfind(mark, 0, colour_start) for mark in ".!?;") + 1
        window_start = max(sentence_start, colour_start - 240)
        before = line[window_start:colour_start].lower()
        previous = list(active.colour_word.finditer(before))
        if not previous:
            return False
        token = previous[-1]
        gap = before[token.end():]
        if not (COLOUR_LIST_GAP.fullmatch(gap)
                or NEGATIVE_CONTINUATION.fullmatch(gap)):
            return False
        prev_start = window_start + token.start()
        prev_end = window_start + token.end()
        prev_left, _ = clause_bounds(line, prev_start, prev_end, active.splitters)
        prev_context = line[prev_left:prev_start].lower()
        if (re.search(r"[,;/&+–—-]|\b(?:und|oder|and|or|sowie|noch)\b", gap, re.IGNORECASE)
                and re.search(rf"\b(?:{active.finite_verbs})\b", prev_context,
                              re.IGNORECASE)):
            return False
        if (re.search(r"[,;–—-]", gap)
                and not re.search(r"\b(?:und|oder|noch|sowie|and|or|nor)\b", gap,
                                  re.IGNORECASE)
                and re.match(rf"\s+(?:{active.finite_verbs})\b", line[colour_end:],
                             re.IGNORECASE)
                and len(previous) < 2):
            return False
        prev_intro = bool(active.intro_history.search(
            line[max(0, prev_left - 50):prev_left]))
        if context_governed(prev_context, prev_intro):
            return True
        return list_predecessor_governed(prev_start, prev_end, depth + 1)

    for pattern in active.colour_patterns:
        for match in pattern.finditer(line):
            phrase = match.group(0)
            _, right = clause_bounds(line, match.start(), match.end(), active.postfix_splitters)
            after = line[match.end():right].lower()
            sentence_end = re.search(r"[.!?;]", line[match.end():])
            sentence_right = (match.end() + sentence_end.start()
                             if sentence_end else len(line))
            sentence_after = line[match.end():sentence_right].lower()
            tokens = list(active.colour_word.finditer(phrase))
            if not tokens:
                continue
            governed = True
            previous_governed = False
            previous_end = 0
            for token in tokens:
                colour_start = match.start() + token.start()
                colour_end = match.start() + token.end()
                segment_left, _ = clause_bounds(line, colour_start, colour_end, active.splitters)
                context = line[segment_left:colour_start].lower()
                sentence_start = max(line.rfind(mark, 0, colour_start)
                                     for mark in ".!?;") + 1
                sentence_before = line[sentence_start:colour_start].lower()
                intro_history = bool(active.intro_history.search(
                    line[max(0, segment_left - 50):segment_left]))
                _, token_right = clause_bounds(line, colour_start, colour_end, active.splitters)
                token_after = line[colour_end:token_right].lower()
                token_tail = line[colour_end:].lower()
                token_postfix_history = (
                    bool(active.postfix_history.fullmatch(token_after))
                    or bool(active.postfix_clause_history.fullmatch(token_after))
                    or bool(active.trailing_history_tag.match(token_tail)))
                token_governed = (context_governed(context, intro_history, sentence_before)
                                  or token_postfix_history)
                if not token_governed and previous_governed:
                    gap = phrase[previous_end:token.start()]
                    token_governed = bool(COLOUR_LIST_GAP.fullmatch(gap)
                                          or NEGATIVE_CONTINUATION.fullmatch(gap))
                if not token_governed:
                    token_governed = list_predecessor_governed(colour_start, colour_end)
                if not token_governed:
                    governed = False
                    break
                previous_governed = True
                previous_end = token.end()
            if governed:
                continue
            words = phrase.lower().split()
            last = words[-1] if words else ""
            negated_copula = last in active.negated_copulas
            if active.trailing_negation.match(line[match.end():].lower()):
                continue
            if not negated_copula and (
                    affirmative_postfix(after, active.postfix_patterns, active.negation,
                                       sentence_after, active)
                    or comma_postfix_removal(line[match.end():], active.postfix_patterns,
                                             active.negation, active)):
                continue
            if last in active.copula_verbs and (
                    active.direct_after.match(after)
                    or active.subject_final_negation.match(after)
                    or late_negation_exempts(after, active.negation,
                                             active.postfix_patterns)):
                continue
            if negated_copula and not any(pattern.search(after) for pattern in active.postfix_patterns):
                continue
            return phrase
    return None


def scan(root: Path = ROOT, overrides: dict[str, str] | None = None) -> list[str]:
    policy = load_policy(root)
    rules = compile_colour_rules(policy)
    violations: list[str] = []
    for relative in colour_documents(root, policy):
        text = read_document(root, relative, overrides)
        for number, line in enumerate(text.splitlines(), 1):
            claim = colour_violation(line, rules)
            if claim is not None:
                violations.append(
                    f"{relative}:{number}: colour claim {claim!r} :: {line.strip()[:160]}"
                )
    counts = expected_counts(root, policy)
    exempt_phrases = [item.lower() for item in policy["numbers"].get("exempt_line_contains", [])]
    for relative in number_documents(root, policy):
        if not (root / relative).is_file() and not (overrides and relative in overrides):
            violations.append(f"{relative}: current number document is missing")
            continue
        text = read_document(root, relative, overrides)
        for number, line in enumerate(text.splitlines(), 1):
            lowered = line.lower()
            if any(phrase in lowered for phrase in exempt_phrases):
                continue
            for rule in policy["numbers"]["rules"]:
                try:
                    pattern = re.compile(rule["pattern"])
                except (KeyError, TypeError, re.error) as error:
                    raise DocFactsError(
                        f"invalid doc facts number rule: {error}") from error
                for match in pattern.finditer(line):
                    value = int(match.group(1))
                    expected = counts[rule["key"]]
                    if value != expected:
                        violations.append(
                            f"{relative}:{number}: {rule['key']} says {value}, data has {expected} "
                            f":: {line.strip()[:160]}"
                        )
                        break
    return sorted(set(violations))


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--root", type=Path, default=ROOT, help="repository root (for tests)")
    args = parser.parse_args(argv)
    root = args.root.resolve()
    try:
        violations = scan(root)
        policy = load_policy(root)
    except DocFactsError as error:
        print(f"DOC_FACTS_FAILED: {error}", file=sys.stderr)
        return 1
    if violations:
        for violation in violations:
            print(f"DOC_FACTS_FAILED: {violation}", file=sys.stderr)
        return 1
    print(f"DOC_FACTS_OK documents={len(colour_documents(root, policy))} "
          f"number_documents={len(number_documents(root, policy))} "
          f"rules={len(policy['numbers']['rules'])}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
