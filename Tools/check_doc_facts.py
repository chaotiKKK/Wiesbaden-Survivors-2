#!/usr/bin/env python3
"""Check current design documents for wrong colour claims and wrong totals.

The rules live in ``Config/WS2DocFactsPolicy.json``:

* Historical release notes (``Docs/Release-*.md``, ``Docs/Release/**``),
  evidence folders and ``HANDOFF.md`` are excluded.
* Colour rules flag positive "gold/yellow/amber/orange" claims for markers,
  rings, bars, focus, HUD rows and similar elements.  Sentences that clearly
  negate, remove or historicise the colour are allowed ("Gelb und Amber kommen
  nicht vor", "Die Markierung ist nicht gelb.", "Historisch war die Markierung
  gelb.", "goldene Bodenkreise ... entfernt").  An exemption must govern the
  colour claim: it counts before or inside the match, or directly after it as
  an affirmative removal verb (policy key ``postfix_exemptions``) or a direct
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
  count.  A later "und nicht ...", "und nicht entfernt", "und war früher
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
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
POLICY_PATH = "Config/WS2DocFactsPolicy.json"


class DocFactsError(RuntimeError):
    pass


def load_policy(root: Path = ROOT) -> dict:
    path = root / POLICY_PATH
    try:
        policy = json.loads(path.read_text(encoding="utf-8-sig"))
    except (OSError, json.JSONDecodeError) as error:
        raise DocFactsError(f"cannot read doc facts policy {path}: {error}") from error
    if not isinstance(policy, dict) or policy.get("schema") != 1:
        raise DocFactsError(f"unsupported doc facts policy schema in {path}")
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


HISTORY_WORDS = (
    r"früher|ehemals|zuvor|vorher|bisher|damals|anfangs|ursprünglich|historisch|veraltet|vormals|einst"
    r"|formerly|previously|originally|in\s+the\s+past|in\s+der\s+Vergangenheit"
)
HISTORY_MODIFIER = r"(?:wie\s+(?:schon\s+)?|schon\s+|laut\s+doku\s+)?"
FINITE_VERBS = (
    r"is|are|was|were|has|have|had|will|can|could|should|would|must|may|might"
    r"|shall|ought|do|does|did|remains|stays|becomes|looks|appears|seems"
    r"|shows|show|displays|display|uses|use|contains|contain|marks|mark"
    r"|indicates|indicate|glows|glow"
    r"|ist|sind|war|waren|wird|werden|bleibt|bleiben|kann|können|muss|müssen"
    r"|soll|sollen|darf|dürfen|hat|haben|hatte|hatten|wirkt|wirken|scheint|scheinen"
    r"|zeigt|zeigen|verwendet|verwenden|nutzt|nutzen|enthält|enthalten"
    r"|markiert|markieren|kennzeichnet|kennzeichnen|erscheint|erscheinen"
    r"|leuchtet|leuchten|trägt|tragen|bietet|bieten"
)
SUBJECT_FILLERS = (
    r"be|been|not|never|ever|always|usually|longer|more|yet|fully|completely"
    r"|entirely|really|actually|still|look|appear|become|stay|remain|seem"
    r"|visibly|clearly|shown|show|shows|display|displays|use|uses|contain|contains"
    r"|mehr|länger|ganz|vollständig|teilweise|noch|jemals|überhaupt"
    r"|sichtbar|deutlich|wirklich|tatsächlich|auffällig|erkennbar|angezeigt|gezeigt"
)
NEGATION_FILLERS = (
    r"be|been|not|never|ever|always|usually|longer|more|yet|fully|completely"
    r"|entirely|visibly|clearly|shown|show|shows|display|displays"
    r"|jemals|mehr|länger|ganz|vollständig|teilweise|noch|überhaupt"
    r"|sichtbar|deutlich|angezeigt|gezeigt"
)
TRAILING_NEGATION_QUALIFIERS = r"mehr|more|länger|ganz|vollständig|teilweise"
COLOUR_WORD = re.compile(
    r"(?i)\b(?:goldgelb\w*|gelblich\w*|goldig\w*|gold(?:en)?|gelb|yellow|amber|orange)"
    r"(?:e|en|er|es|em|ne|nen|ner|nes|nem|farben\w*|ton|töne|tön\w*|stich\w*|schimmer\w*|misch\w*)?\b"
)
COPULA_VERBS = ("ist", "sind", "bleibt", "bleiben", "war", "waren", "wird", "werden",
                "is", "are", "was", "were", "will", "can", "should", "would",
                "could", "must", "may", "might", "shall", "ought", "do", "does",
                "did", "need", "has", "have", "had", "shows", "show", "displays", "display",
                "uses", "use", "contains", "contain", "marks", "mark", "indicates",
                "indicate", "glows", "glow", "appears", "appear", "remains", "remain",
                "stays", "stay", "becomes", "become", "looks", "look", "seems", "seem",
                "markiert",
                "markieren", "kennzeichnet", "kennzeichnen", "erscheint", "erscheinen",
                "leuchtet", "leuchten", "zeigt", "zeigen", "verwendet", "verwenden",
                "nutzt", "nutzen", "enthält", "enthalten", "trägt", "tragen",
                "bietet", "bieten", "wirkt", "wirken", "scheint", "scheinen")
NEGATED_COPULAS = (
    "isn't", "isn’t", "aren't", "aren’t", "wasn't", "wasn’t", "weren't", "weren’t",
    "won't", "won’t", "can't", "can’t", "cannot", "shouldn't", "shouldn’t",
    "wouldn't", "wouldn’t", "couldn't", "couldn’t", "mustn't", "mustn’t",
    "mightn't", "mightn’t", "needn't", "needn’t", "oughtn't", "oughtn’t",
    "shan't", "shan’t", "hasn't", "hasn’t", "haven't", "haven’t", "hadn't",
    "hadn’t", "don't", "don’t", "doesn't", "doesn’t", "didn't", "didn’t")
DIRECT_FILLERS = (
    r"(?:(?:mehr|more|länger|ganz|vollständig|teilweise|die|der|das|ein|eine|einen|einem|einer"
    r"|the|a|an|any|be|been|look|appear|become|stay|remain|seem|always|usually|fully"
    r"|completely|entirely|yet|to|longer|use|im|geringsten|mindesten|entferntesten"
    r"|sichtbar|deutlich|wirklich|tatsächlich|erkennbar|clearly|visibly|really|actually"
    r"|still|definitely|ever|immer|früher|ursprünglich|anfangs|vormals|einst"
    r"|formerly|previously|originally|show|shows|display|displays|uses|use|contains|contain"
    r"|marks|mark|indicates|indicate|glow|glows|appear|appears|zeigt|zeigen|verwendet|verwenden"
    r"|nutzt|nutzen|enthält|enthalten|markiert|markieren|kennzeichnet|erscheint|leuchtet)\s+){0,3}"
)
COLOUR_LIST_GAP = re.compile(
    r"[\s,/&+–-]*(?:(?:und/oder|and/or|und|oder|noch|sowie|and|or|nor)\b[\s,/&+–-]*)?",
    re.IGNORECASE)
NEGATIVE_CONTINUATION = re.compile(
    r"^\s*,\s*(?:nor|noch)\s+(?:is|are|was|were|ist|sind|war|waren)\s+\w+(?:\s+\w+)?\s*$",
    re.IGNORECASE)
SUBJECT_NEGATION = re.compile(
    rf"^[^\w]*(?:(?:no|none|neither|never|nowhere|nirgends|nirgendwo|niemals|nie)\b.*"
    rf"\b(?:{FINITE_VERBS})(?:\s+(?:{SUBJECT_FILLERS})){{0,3}}"
    rf"|kein\w*\b.*\b(?:{FINITE_VERBS})(?:\s+(?:{SUBJECT_FILLERS})){{0,3}})\s+$",
    re.IGNORECASE)
INVERSION_NEGATION = re.compile(
    rf"^[^\w]*(?:never|nowhere|niemals|nie|nirgends|nirgendwo|neither|weder|keinesfalls|keineswegs"
    rf"|auf\s+(?:gar\s+)?keinen\s+Fall|in\s+keinster\s+Weise|in\s+keiner\s+Weise"
    rf"|in\s+keinerlei\s+Weise|durchaus\s+nicht)\b"
    rf"(?:\s+[a-zäöüß']+){{0,4}}\s+(?:{FINITE_VERBS})\b.*\s$", re.IGNORECASE)
BLOCKED_AFTER_NEGATION = r"(?:nur|lediglich|bloß|only|just|merely|solely|erst)\b"
NEGATION_PAIR = re.compile(
    rf"\b(?:weder|neither)\b[^,;.!?]*\b(?:noch|nor)\b"
    rf"(?:\s*$|[^,;.!?]*\b(?:{FINITE_VERBS})(?:\s+(?:{NEGATION_FILLERS})){{0,3}}\s+$)",
    re.IGNORECASE)
POSTFIX_HISTORY = re.compile(
    rf"\s*{HISTORY_MODIFIER}(?:{HISTORY_WORDS})(?:\s+(?:betrachtet|gesehen|einmal))?\s*[“”\"'»«]?\s*",
    re.IGNORECASE)
POSTFIX_CLAUSE_HISTORY = re.compile(
    rf"\s+(?:[a-zäöüß]+\s+){{1,4}}{HISTORY_MODIFIER}(?:{HISTORY_WORDS})"
    rf"(?:\s+(?:betrachtet|gesehen|einmal))?\s*[“”\"'»«]?\s*",
    re.IGNORECASE)
TRAILING_HISTORY_TAG = re.compile(
    rf"^\s*(?:,\s*|\(\s*)?{HISTORY_MODIFIER}(?:{HISTORY_WORDS})(?:\s+(?:betrachtet|gesehen|einmal))?"
    rf"\s*\)?\s*[“”\"'»«]?\s*(?=[.,;:!?)]|$)",
    re.IGNORECASE)
INTRO_HISTORY = re.compile(
    rf"\b(?:{HISTORY_WORDS})(?:\s+(?:betrachtet|gesehen))?\s*[,:]\s*$",
    re.IGNORECASE)
LOOKBACK = 24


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


def affirmative_postfix(after: str, postfix_patterns: list[re.Pattern],
                        negation: re.Pattern) -> bool:
    """Return True when an affirmative removal verb follows the colour claim."""
    for pattern in postfix_patterns:
        for match in pattern.finditer(after):
            if not negation.search(after[:match.start()]):
                return True
    return False


def comma_postfix_removal(rest: str, postfix_patterns: list[re.Pattern]) -> bool:
    """Return True for an affirmative removal in the clause after a comma."""
    match = re.match(
        r"^\s*(?:war|waren|ist|sind|wurde|wurden|wird|werden)?\s*,\s*"
        r"(?:(?:sie|er|es)\s+)?"
        r"(?:(?:wurde|wurden|war|waren|ist|sind|wird|werden)\b\s*)?"
        r"(?:(?:aber|jedoch|später|danach|dann|bereits|inzwischen|früher|gestern"
        r"|sofort|anschließend|vollständig|komplett|endgültig|damals|zuvor|vorher|einst)\s+){0,3}",
        rest, re.IGNORECASE)
    if not match:
        return False
    tail = rest[match.end():]
    return any(pattern.match(tail) for pattern in postfix_patterns)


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


def colour_violation(line: str, colour_patterns: list[re.Pattern], exemptions: list[str],
                     postfix_patterns: list[re.Pattern], negation: re.Pattern,
                     direct_before: re.Pattern, direct_after: re.Pattern,
                     subject_final_negation: re.Pattern, trailing_negation: re.Pattern,
                     splitters: re.Pattern, postfix_splitters: re.Pattern) -> str | None:
    """Return a colour match unless an exemption governs its colour predicate.

    For each colour word in the match, a negation directly before that word
    ("Die Markierung ist nicht gelb.") or a governing/history word before it in
    the clause ("Historisch war die Markierung gelb.") exempts the claim.  After
    the match only an affirmative removal verb ("wurden entfernt") or a direct
    copula negation with a predicate nominal ("Gelb ist nicht die
    Markierungsfarbe.") exempts it; "Gelb ist nicht entfernt." stays flagged.
    A later "und nicht gut sichtbar", "und nicht entfernt", "und war früher
    rot" or "nicht nur gelb" does not.  Exemptions must sit in the same clause
    segment as the colour.
    """
    for pattern in colour_patterns:
        for match in pattern.finditer(line):
            phrase = match.group(0)
            _, right = clause_bounds(line, match.start(), match.end(), postfix_splitters)
            after = line[match.end():right].lower()
            tokens = list(COLOUR_WORD.finditer(phrase))
            if not tokens:
                continue
            governed = True
            previous_governed = False
            previous_end = 0
            for token in tokens:
                colour_start = match.start() + token.start()
                colour_end = match.start() + token.end()
                segment_left, _ = clause_bounds(line, colour_start, colour_end, splitters)
                context = line[segment_left:colour_start].lower()
                intro_history = bool(INTRO_HISTORY.search(
                    line[max(0, segment_left - 50):segment_left]))
                _, token_right = clause_bounds(line, colour_start, colour_end, splitters)
                token_after = line[colour_end:token_right].lower()
                token_tail = line[colour_end:].lower()
                token_postfix_history = (
                    bool(POSTFIX_HISTORY.fullmatch(token_after))
                    or bool(POSTFIX_CLAUSE_HISTORY.fullmatch(token_after))
                    or bool(TRAILING_HISTORY_TAG.match(token_tail)))
                token_governed = (bool(direct_before.search(context))
                                  or bool(SUBJECT_NEGATION.search(context))
                                  or bool(INVERSION_NEGATION.search(context))
                                  or bool(NEGATION_PAIR.search(context))
                                  or intro_history or token_postfix_history
                                  or any(unnegated_hit(context, word, negation)
                                         for word in exemptions))
                if not token_governed and previous_governed:
                    gap = phrase[previous_end:token.start()]
                    token_governed = bool(COLOUR_LIST_GAP.fullmatch(gap)
                                          or NEGATIVE_CONTINUATION.fullmatch(gap))
                if not token_governed:
                    governed = False
                    break
                previous_governed = True
                previous_end = token.end()
            if governed:
                continue
            words = phrase.lower().split()
            last = words[-1] if words else ""
            negated_copula = last in NEGATED_COPULAS
            if trailing_negation.match(line[match.end():].lower()):
                continue
            if not negated_copula and (
                    affirmative_postfix(after, postfix_patterns, negation)
                    or comma_postfix_removal(line[match.end():], postfix_patterns)):
                continue
            if last in COPULA_VERBS and (
                    direct_after.match(after)
                    or subject_final_negation.match(after)
                    or late_negation_exempts(after, negation, postfix_patterns)):
                continue
            if negated_copula and not any(pattern.search(after) for pattern in postfix_patterns):
                continue
            return phrase
    return None


def scan(root: Path = ROOT, overrides: dict[str, str] | None = None) -> list[str]:
    policy = load_policy(root)
    violations: list[str] = []
    colour_patterns = [re.compile(pattern) for pattern in policy["colour"]["patterns"]]
    exemptions = [item.lower() for item in policy["colour"]["exemptions"]]
    postfix_patterns = [re.compile(pattern, re.IGNORECASE)
                        for pattern in policy["colour"].get("postfix_exemptions", [])]
    negation_source = r"\b(?:" + "|".join(policy["colour"]["negation_words"]) + r")\b"
    negation = re.compile(negation_source, re.IGNORECASE)
    direct_before = re.compile(rf"(?:{negation_source})\s+{DIRECT_FILLERS}$", re.IGNORECASE)
    removal_source = "|".join(policy["colour"].get("postfix_exemptions", [])) or r"(?!x)x"
    direct_after = re.compile(
        rf"\s*(?:{negation_source})(?!\s+(?:(?:{BLOCKED_AFTER_NEGATION})"
        rf"|(?:[a-zäöüß]+\s+){{0,3}}(?:{removal_source})))",
        re.IGNORECASE)
    subject_final_negation = re.compile(
        rf"^\s+(?:[a-zäöüß]+\s+){{1,5}}(?:{negation_source})"
        rf"(?:\s+(?:{TRAILING_NEGATION_QUALIFIERS})){{0,2}}"
        rf"(?:\s+im\s+(?:geringsten|mindesten))?"
        rf"(?:\s+und\s+(?:{negation_source})\s+[a-zäöüß]+)*\s*$",
        re.IGNORECASE)
    trailing_negation = re.compile(
        rf"^(?:\s*(?:[a-zäöüß]+(?:\s+[a-zäöüß]+){{0,4}})?\s*,\s*|\s*)"
        rf"(?:{negation_source})"
        rf"(?:\s+(?:{TRAILING_NEGATION_QUALIFIERS})){{0,2}}[“”\"'»«]?\s*"
        rf"(?=[.,;:!?)]|$)",
        re.IGNORECASE)
    splitters = re.compile(policy["colour"].get(
        "clause_splitters", "[.,;:!?()]|\\b(?:aber|jedoch|sondern|allerdings)\\b"), re.IGNORECASE)
    postfix_splitters = re.compile(policy["colour"].get(
        "postfix_splitters", "[.,;:!?()]|\\b(?:aber|jedoch|sondern|allerdings)\\b"),
        re.IGNORECASE)
    for relative in colour_documents(root, policy):
        text = read_document(root, relative, overrides)
        for number, line in enumerate(text.splitlines(), 1):
            claim = colour_violation(line, colour_patterns, exemptions, postfix_patterns,
                                     negation, direct_before, direct_after,
                                     subject_final_negation, trailing_negation,
                                     splitters, postfix_splitters)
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
                pattern = re.compile(rule["pattern"])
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
