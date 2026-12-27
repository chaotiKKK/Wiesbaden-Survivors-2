#!/usr/bin/env python3
"""Check current design documents for wrong colour claims and wrong totals.

The rules live in ``Config/WS2DocFactsPolicy.json``:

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
    r"früher|ehemals|zuvor|vorher|bisher|damals|anfangs|ursprünglich|historisch|veraltet|vormals|einst|seinerzeit"
    r"|zu\s+(?:jener|dieser)\s+Zeit|in\s+earlier\s+times|in\s+former\s+times"
    r"|back\s+then|at\s+that\s+time|at\s+the\s+time|in\s+those\s+days"
    r"|anno\s+dazumal|vor\s+Zeiten|in\s+früheren\s+Zeiten|zu\s+früheren\s+Zeiten|in\s+alten\s+Zeiten"
    r"|vor\s+Jahren|vor\s+langer\s+Zeit|in\s+jener\s+Zeit|long\s+ago|years\s+ago|ages\s+ago"
    r"|in\s+olden\s+times|in\s+bygone\s+days"
    r"|formerly|previously|originally|in\s+the\s+past|in\s+der\s+Vergangenheit"
)
HISTORY_MODIFIER = r"(?:wie\s+(?:schon\s+)?|schon\s+|laut\s+doku\s+)?"
FINITE_VERBS = (
    r"is|are|was|were|has|have|had|will|can|could|should|would|must|may|might"
    r"|shall|ought|do|does|did|need|needs|needed|remains|remain|remained|remaining"
    r"|stays|stay|stayed|staying|becomes|become|became|becoming|looks|look|looked|looking"
    r"|appears|appear|appeared|appearing|seems|seem|seemed|shows|show|showed|shown"
    r"|displays|display|displayed|displaying|uses|use|used|using|contains|contain|contained|containing"
    r"|marks|mark|marked|marking|indicates|indicate|indicated|indicating|glows|glow|glowed|glowing"
    r"|turns|turn|turned|turning|gets|get|got|getting|grows|grow|grew|grown|growing"
    r"|shines|shine|shone|shining|gleams|gleam|gleamed|gleaming|glitters|glitter|glittered"
    r"|ist|sind|war|waren|wird|werden|wurde|wurden|bleibt|bleiben|blieb|blieben"
    r"|kann|können|konnte|konnten|muss|müssen|musste|mussten|soll|sollen|sollte|sollten"
    r"|darf|dürfen|durfte|durften|müsste|müssten|könnte|könnten|dürfte|dürften|wollte|wollten|mochte|mochten"
    r"|wäre|wären|hätte|hätten"
    r"|hat|haben|hatte|hatten|wirkt|wirken|wirkte|wirkten|scheint|scheinen|schien|schienen"
    r"|zeigt|zeigen|zeigte|zeigten|verwendet|verwenden|verwendete|verwendeten"
    r"|nutzt|nutzen|nutzte|nutzten|enthält|enthalten|enthielt|enthielten"
    r"|markiert|markieren|kennzeichnet|kennzeichnen|erscheint|erscheinen|erschien|erschienen"
    r"|leuchtet|leuchten|leuchtete|leuchteten|trägt|tragen|trug|trugen|bietet|bieten|bot|boten"
    r"|erstrahlt|erstrahlen|erstrahlte|erstrahlten|glänzt|glänzen|glänzte|glänzten"
    r"|schimmert|schimmern|schimmerte|schimmerten|besitzt|besitzen|besaß|besaßen|steht|stehen|stand|standen"
    r"|geht|gehen|ging|gingen|kommt|kommen|kam|kamen|liegt|liegen|lag|lagen"
)
NEGATION_FILLER_PREPOSITIONS = (
    r"have|has|had|having|auf|bei|nach|von|vom|aus|zu|zum|zur|mit|über|unter|vor|hinter|neben|zwischen|für|gegen"
    r"|durch|seit|trotz|während|innerhalb|außerhalb|jenseits|diesseits|gegenüber|entlang|um|bis"
    r"|an|am|im|dem|den|des|der|die|das|eines|on|at|from|by|with|under|over|above|against|into|onto|of|off|for"
    r"|inside|within|behind|beside|between|through|during|the|a|an"
)
SUBJECT_FILLERS = (
    r"be|been|not|never|ever|always|usually|longer|more|yet|fully|completely"
    r"|entirely|really|actually|still|look|appear|become|stay|remain|seem"
    r"|visibly|clearly|shown|show|shows|display|displays|use|uses|contain|contains"
    r"|to|supposed|going|able|likely|unlikely|turns|turn|turned|turning"
    r"|gets|get|got|getting|grows|grow|grew|grown|growing|stays|stayed|staying"
    r"|remains|remained|remaining|appears|appeared|appearing|seems|seemed|looking|looked"
    r"|shining|shines|shine|shone|gleams|gleam|glitter|glitters|glows|glow|glowing"
    r"|displaying|displayed|using|used|containing|contained|showing|showed|marking|marked"
    r"|indicating|indicated|becoming|became"
    r"|necessarily|permanently|normally|typically|generally|temporarily|dauernd|konstant"
    r"|generell|prinzipiell|ausnahmslos|vorübergehend|unbedingt|dauerhaft|grundsätzlich|zwingend|wieder|immer"
    r"|very|particularly|especially|overly|too|quite|totally|currently|consistently|continuously"
    r"|anywhere|near|nearly|as|that|so|noticeably|just|recently|already"
    r"|sehr|besonders|sonderlich|allzu|derzeit|momentan|aktuell|zurzeit|ständig|durchgehend|ununterbrochen"
    r"|gelegentlich|manchmal|selten|häufig|meistens|meist|normalerweise|üblicherweise|gewöhnlich"
    r"|annähernd|leuchtend\w*|strahlend\w*|glänzend\w*|schimmernd\w*|grell\w*|hell\w*|dunk\w*|blass\w*|kräftig\w*|intensiv\w*"
    r"|bright|dark|pale|vivid|vibrant|bold|light|deep"
    rf"|{NEGATION_FILLER_PREPOSITIONS}"
    r"|total|völlig|komplett|absolut|recht|ziemlich|relativ|übermäßig|extrem|in|einem|einen|einer|ein|eine|der|die|das|dem|den"
    r"|mehr|länger|ganz|vollständig|teilweise|noch|jemals|überhaupt|einmal|mal|bisschen"
    r"|sichtbar|deutlich|wirklich|tatsächlich|auffällig|erkennbar|angezeigt|gezeigt"
)
NEGATION_FILLERS = (
    r"be|been|not|never|ever|always|usually|longer|more|yet|fully|completely"
    r"|entirely|visibly|clearly|shown|show|shows|display|displays"
    r"|still|to|supposed|going|able|likely|unlikely|turns|turn|turned|turning"
    r"|gets|get|got|getting|grows|grow|grew|grown|growing|stays|stay|stayed|staying"
    r"|remains|remain|remained|remaining|appears|appear|appeared|seems|seem|seemed|looking|looked|look"
    r"|shining|shines|shine|shone|gleams|gleam|glow|glows|glowing|displaying|displayed"
    r"|using|used|containing|contained|showing|showed|marking|marked|indicating|indicated|mark|indicate"
    r"|become|becoming|became|glitter|glitters|contain"
    r"|jemals|einmal|mal|bisschen|mehr|länger|ganz|vollständig|teilweise|noch|überhaupt"
    r"|necessarily|permanently|normally|typically|generally|temporarily|dauernd|konstant"
    r"|generell|prinzipiell|ausnahmslos|vorübergehend|unbedingt|dauerhaft|grundsätzlich|zwingend|wieder|immer"
    r"|very|particularly|especially|overly|too|quite|totally|currently|consistently|continuously"
    r"|anywhere|near|nearly|as|that|so|noticeably|just|recently|already"
    r"|sehr|besonders|sonderlich|allzu|derzeit|momentan|aktuell|zurzeit|ständig|durchgehend|ununterbrochen"
    r"|gelegentlich|manchmal|selten|häufig|meistens|meist|normalerweise|üblicherweise|gewöhnlich"
    r"|annähernd|leuchtend\w*|strahlend\w*|glänzend\w*|schimmernd\w*|grell\w*|hell\w*|dunk\w*|blass\w*|kräftig\w*|intensiv\w*"
    r"|bright|dark|pale|vivid|vibrant|bold|light|deep"
    rf"|{NEGATION_FILLER_PREPOSITIONS}"
    r"|total|völlig|komplett|absolut|recht|ziemlich|relativ|übermäßig|extrem|in|einem|einen|einer|ein|eine|der|die|das|dem|den"
    r"|sichtbar|deutlich|angezeigt|gezeigt"
)
TRAILING_NEGATION_QUALIFIERS = r"mehr|more|länger|ganz|vollständig|teilweise|einmal|mal|bisschen"
COLOUR_WORD = re.compile(
    r"(?i)\b(?:[a-zäöüß]+-)*(?:goldgelb\w*|gelblich\w*|goldig\w*|gold(?:en)?|gelb|yellow|amber|orange)"
    r"(?:e|en|er|es|em|ne|nen|ner|nes|nem|farben\w*|ton|töne|tön\w*|stich\w*|schimmer\w*|misch\w*)?\b"
)
COPULA_VERBS = ("ist", "sind", "bleibt", "bleiben", "war", "waren", "wird", "werden", "wurde", "wurden",
                "kann", "können", "konnte", "konnten", "muss", "müssen", "musste", "mussten",
                "soll", "sollen", "sollte", "sollten", "darf", "dürfen", "durfte", "durften",
                "müsste", "müssten", "könnte", "könnten", "dürfte", "dürften", "wollte", "wollten",
                "wäre", "wären", "hätte", "hätten",
                "blieb", "blieben", "schien", "schienen", "wirkte", "wirkten", "erschien", "erschienen",
                "erstrahlt", "erstrahlen", "erstrahlte", "erstrahlten", "glänzt", "glänzen", "glänzte", "glänzten",
                "schimmert", "schimmern", "schimmerte", "schimmerten", "leuchtete", "leuchteten",
                "zeigte", "zeigten", "verwendete", "verwendeten", "nutzte", "nutzten", "enthielt", "enthielten",
                "trug", "trugen", "bot", "boten", "besitzt", "besitzen", "besaß", "besaßen",
                "steht", "stehen", "stand", "standen",
                "is", "are", "was", "were", "will", "can", "should", "would",
                "could", "must", "may", "might", "shall", "ought", "do", "does",
                "did", "need", "needs", "has", "have", "had", "shows", "show", "showed", "shown",
                "displays", "display", "displayed", "uses", "use", "used", "contains", "contain", "contained",
                "marks", "mark", "marked", "indicates", "indicate", "indicated",
                "glows", "glow", "glowed", "appears", "appear", "appeared", "remains", "remain", "remained",
                "stays", "stay", "stayed", "becomes", "become", "became", "looks", "look", "looked",
                "seems", "seem", "seemed", "turns", "turn", "turned", "gets", "get", "got",
                "grows", "grow", "grew", "grown", "shines", "shine", "shone", "gleams", "gleam",
                "glitter", "glitters",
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
    "hadn’t", "don't", "don’t", "doesn't", "doesn’t", "didn't", "didn’t",
    "daren't", "daren’t")
PENDING_REMOVAL = re.compile(
    r"(?:\b(?:yet|still|unlikely|likely|going|about|due|bound)\s+to\s+(?:be|get|become)\s+"
    r"|\bto\s+(?:be|get|become)\s+|\bzu\s+)$",
    re.IGNORECASE)
DIRECT_FILLERS = (
    r"(?:(?:mehr|more|länger|ganz|vollständig|teilweise|die|der|das|ein|eine|einen|einem|einer"
    r"|einmal|mal|bisschen|wenig|viele|vieles|viel|etwas|genug|einige|mehrere|paar|some|several"
    r"|the|a|an|any|be|been|being|look|looks|looked|looking"
    r"|appear|appears|appeared|appearing|become|becomes|became|becoming|stay|stays|stayed|staying"
    r"|remain|remains|remained|remaining|seem|seems|seemed|always|usually|fully"
    r"|completely|entirely|yet|to|longer|use|uses|used|using|show|shows|showed|shown|showing"
    r"|display|displays|displayed|displaying|contain|contains|contained|containing"
    r"|im|geringsten|mindesten|entferntesten|sichtbar|deutlich|wirklich|tatsächlich"
    r"|erkennbar|clearly|visibly|really|actually|still|definitely|ever|immer|früher|ursprünglich"
    r"|anfangs|vormals|einst|seinerzeit|formerly|previously|originally|supposed|going|able|likely|unlikely"
    r"|marks|mark|marked|marking|indicates|indicate|indicated|indicating|glow|glows|glowed|glowing"
    r"|turns|turn|turned|turning|gets|get|got|getting|grows|grow|grew|grown|growing"
    r"|shines|shine|shone|gleams|gleam|glitters|glitter"
    r"|zeigt|zeigen|zeigte|verwendet|verwenden|verwendete|nutzt|nutzen|nutzte"
    r"|enthält|enthalten|enthielt|markiert|markieren|kennzeichnet|erscheint|erscheinen|erschien"
    r"|leuchtet|leuchten|leuchtete|erstrahlt|erstrahlen|glänzt|glänzen|schimmert|schimmern"
    r"|besitzt|besitzen|steht|stehen|trägt|tragen|bietet|bieten|wirkt|wirken|scheint|scheinen"
    r"|necessarily|permanently|normally|typically|generally|temporarily|dauernd|konstant"
    r"|generell|prinzipiell|ausnahmslos|vorübergehend|unbedingt|dauerhaft|grundsätzlich|zwingend|wieder|immer"
    r"|very|particularly|especially|overly|too|quite|totally|currently|consistently|continuously"
    r"|anywhere|near|nearly|as|that|so|noticeably|just|recently|already"
    r"|sehr|besonders|sonderlich|allzu|derzeit|momentan|aktuell|zurzeit|ständig|durchgehend|ununterbrochen"
    r"|gelegentlich|manchmal|selten|häufig|meistens|meist|normalerweise|üblicherweise|gewöhnlich"
    r"|annähernd|leuchtend\w*|strahlend\w*|glänzend\w*|schimmernd\w*|grell\w*|hell\w*|dunk\w*|blass\w*|kräftig\w*|intensiv\w*"
    r"|bright|dark|pale|vivid|vibrant|bold|light|deep"
    rf"|{NEGATION_FILLER_PREPOSITIONS}"
    r"|total|völlig|komplett|absolut|recht|ziemlich|relativ|übermäßig|extrem|in|einem|einen|einer|ein|eine|der|die|das|dem|den|etwa"
    r"|weiteres|weiteren|weiterem|weiterer)\s+){0,6}"
)
RED_COLOUR_WORD = (
    r"(?:(?:(?:dunkel|hell|tief|wein|blut|feuer|kirsch|blass|purpur|karmin"
    r"|zinnober|bräunlich|orange|rosa|gelb|grau|schwarz|braun)?rot(?:e|en|er|es|em)?"
    r"|rötlich(?:e|en|er|es|em)?|rotfarb(?:en|ig)(?:e|en|er|es|em)?|red(?:s|dish)?))"
)
RED_DOUBLE_ABSENCE = re.compile(
    rf"\b(?:ohne|without)\s+{DIRECT_FILLERS}{RED_COLOUR_WORD}\b", re.IGNORECASE)
DOUBLE_ABSENCE_HEDGES = re.compile(
    r"\b(?:unbedingt|notwendigerweise|zwingend|zwangsläufig|automatisch"
    r"|selbstverständlich|necessarily|automatically)\b", re.IGNORECASE)


def double_absence_bridge(between: str) -> bool:
    """Return True when only fillers (and the idiom und gar) bridge negation and absence."""
    bridge = re.sub(r"\b(?:und|and)\s+gar\b", " ", between.strip(), flags=re.IGNORECASE)
    return (not DOUBLE_ABSENCE_HEDGES.search(between)
            and (not between.strip() or bool(re.fullmatch(
                rf"(?:{DIRECT_FILLERS})", bridge + " ", re.IGNORECASE))))


def red_double_absence_claim(line: str, negation: re.Pattern) -> str | None:
    """Return a red/red double-absence colour claim; plain red mentions stay clean."""
    for match in RED_DOUBLE_ABSENCE.finditer(line):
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
        if not double_absence_bridge(between):
            continue
        return line[sentence_start + previous[-1].start():match.end()]
    return None


COLOUR_LIST_GAP = re.compile(
    r"[\s,/&+–—-]*(?:(?:und/oder|and/or|und|oder|noch|sowie|and|or|nor)\b[\s,/&+–—-]*)?",
    re.IGNORECASE)
NEGATIVE_CONTINUATION = re.compile(
    r"^\s*,\s*(?:nor|noch)\s+(?:is|are|was|were|ist|sind|war|waren)\s+\w+(?:\s+\w+)?\s*$",
    re.IGNORECASE)
SUBJECT_NEGATION = re.compile(
    rf"^[^\w]*(?:(?:in|im|auf|am|an|bei|beim|für|von|vom|zu|zum|zur|aus|über|unter|vor|nach|seit|gegen|trotz|hinter|neben|zwischen|durch|um|bis|on|at|for|from|with|without|under|over|inside|within|behind|beside|between|above|below|across|along|around|near|through|against|despite|during|beyond)\s+)?"
    rf"(?:(?:no|none|neither|never|nowhere|nirgends|nirgendwo|niemals|nie)\b.*"
    rf"\b(?:{FINITE_VERBS})(?:\s+(?:{SUBJECT_FILLERS})){{0,6}}"
    rf"|kein\w*\b.*\b(?:{FINITE_VERBS})(?:\s+(?:{SUBJECT_FILLERS})){{0,6}})\s+$",
    re.IGNORECASE)
PREPOSITIONAL_NEGATION = re.compile(
    rf"^[^\w]*(?:in|im|auf|am|an|bei|beim|für|von|vom|zu|zum|zur|aus|über|unter|vor|nach|seit|gegen|trotz|hinter|neben|zwischen|durch|um|bis|on|at|for|from|with|without|under|over|inside|within|behind|beside|between|above|below|across|along|around|near|through|against|despite|during|beyond)\b[^,;.!?]*?"
    rf"(?:(?:\b(?:no|none|neither|never|nowhere|nirgends|nirgendwo|niemals|nie|kein\w*)\b[^,;.!?]*?\b(?:{FINITE_VERBS})\b"
    rf"|\b(?:{FINITE_VERBS})\s+(?:no|none|neither|never|nowhere|nirgends|nirgendwo|niemals|nie|kein\w*)\b))[^,;.!?]*\s$", re.IGNORECASE)
INVERSION_NEGATION = re.compile(
    rf"^[^\w]*(?:never|nowhere|niemals|nie|nirgends|nirgendwo|neither|weder|keinesfalls|keineswegs|mitnichten"
    rf"|unter\s+(?:gar\s+)?keinen\s+Umständen"
    rf"|auf\s+(?:gar\s+)?keinen\s+Fall|in\s+keinster\s+Weise|in\s+keiner\s+Weise"
    rf"|in\s+keinerlei\s+Weise|durchaus\s+nicht)\b"
    rf"(?:\s+[a-zäöüß']+){{0,8}}\s+(?:{FINITE_VERBS})\b.*\s$", re.IGNORECASE)
BLOCKED_AFTER_NEGATION = r"(?:nur|lediglich|bloß|only|just|merely|solely|erst)\b"
NEGATION_PAIR = re.compile(
    rf"\b(?:weder|neither)\b[^,;.!?]*\b(?:noch|nor)\b"
    rf"(?:\s*$|[^,;.!?]*\b(?:{FINITE_VERBS})(?:\s+(?:{NEGATION_FILLERS})){{0,6}}\s+$)",
    re.IGNORECASE)
POSTFIX_HISTORY = re.compile(
    rf"\s*{HISTORY_MODIFIER}(?:{HISTORY_WORDS})(?:\s+(?:betrachtet|gesehen|einmal))?\s*[“”\"'»«]?\s*",
    re.IGNORECASE)
POSTFIX_CLAUSE_HISTORY = re.compile(
    rf"\s+(?:[a-zäöüß]+\s+)+{HISTORY_MODIFIER}(?:{HISTORY_WORDS})"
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
                         sentence_tail: str | None = None) -> bool:
    """Return True when a negation after the removal verb negates it."""
    if has_removal_negation(postfix_tail_segment(tail), negation):
        return True
    extended = tail if sentence_tail is None else sentence_tail
    rest = re.sub(r"^\s*(?:[,;–—-]\s*)?(?:aber|but)\b", "", extended, count=1,
                  flags=re.IGNORECASE)
    if rest != extended:
        for match in negation.finditer(rest):
            if match.group(0).strip().lower() in REMOVAL_BENIGN_NEGATIONS:
                continue
            if not re.search(rf"\b(?:{FINITE_VERBS})\b", rest[:match.start()],
                             re.IGNORECASE):
                return True
    return False


def affirmative_postfix(after: str, postfix_patterns: list[re.Pattern],
                        negation: re.Pattern, sentence_after: str | None = None) -> bool:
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
            if tail_negates_removal(tail, negation, full_tail):
                continue
            if re.search(r"\b(?:werden|wird)\b", segment):
                continue
            return True
    return False


def comma_postfix_removal(rest: str, postfix_patterns: list[re.Pattern],
                          negation: re.Pattern) -> bool:
    """Return True for an affirmative removal in the clause after a comma."""
    match = re.match(
        r"^\s*(?:war|waren|ist|sind|wurde|wurden|wird|werden)?\s*,\s*",
        rest, re.IGNORECASE)
    if not match:
        return False
    tail = rest[match.end():]
    end = re.search(r"[.!?;]", tail)
    clause = tail[:end.start()] if end else tail
    for pattern in postfix_patterns:
        for found in pattern.finditer(clause):
            before = clause[:found.start()]
            after = clause[found.end():]
            paren = after.find("(")
            if paren >= 0:
                after = after[:paren]
            if COLOUR_WORD.search(before):
                continue
            if has_removal_negation(before, negation) or PENDING_REMOVAL.search(before):
                continue
            segment = postfix_tail_segment(after)
            if tail_negates_removal(after, negation) or re.search(r"\b(?:werden|wird)\b", segment):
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
    segment as the colour.  Red/red is outside the tracked palette, but a
    double absence that directly asserts it is flagged as the same kind of
    colour claim.
    """
    red_claim = red_double_absence_claim(line, negation)
    if red_claim is not None:
        return red_claim

    def context_governed(context: str, intro_history: bool = False,
                          raw_before: str | None = None) -> bool:
        direct = direct_before.search(context)
        if direct:
            base = raw_before if raw_before is not None and len(raw_before) >= len(context) else context
            offset = len(base) - len(context)
            for absence in re.finditer(r"\b(?:ohne|without)\b", context, re.IGNORECASE):
                if absence.start() == direct.start():
                    if re.match(r"\s+(?:weiteres|weiteren|weiterem|weiterer)\b",
                                context[absence.end():], re.IGNORECASE):
                        break
                    prefix = base[:offset + absence.start()]
                    previous = list(negation.finditer(prefix))
                    if previous:
                        between = prefix[previous[-1].end():].strip()
                        if double_absence_bridge(between):
                            direct = None
                    break
        return (bool(direct)
                or bool(SUBJECT_NEGATION.search(context))
                or bool(PREPOSITIONAL_NEGATION.search(context))
                or bool(INVERSION_NEGATION.search(context))
                or bool(NEGATION_PAIR.search(context))
                or intro_history
                or any(unnegated_hit(context, word, negation)
                       for word in exemptions))

    def list_predecessor_governed(colour_start: int, colour_end: int,
                                  depth: int = 0) -> bool:
        """Return True when the previous list colour in this clause is governed."""
        if depth > 8:
            return False
        sentence_start = max(line.rfind(mark, 0, colour_start) for mark in ".!?;") + 1
        window_start = max(sentence_start, colour_start - 240)
        before = line[window_start:colour_start].lower()
        previous = list(COLOUR_WORD.finditer(before))
        if not previous:
            return False
        token = previous[-1]
        gap = before[token.end():]
        if not (COLOUR_LIST_GAP.fullmatch(gap)
                or NEGATIVE_CONTINUATION.fullmatch(gap)):
            return False
        prev_start = window_start + token.start()
        prev_end = window_start + token.end()
        prev_left, _ = clause_bounds(line, prev_start, prev_end, splitters)
        prev_context = line[prev_left:prev_start].lower()
        if (re.search(r"[,;/&+–—-]|\b(?:und|oder|and|or|sowie|noch)\b", gap, re.IGNORECASE)
                and re.search(rf"\b(?:{FINITE_VERBS})\b", prev_context,
                              re.IGNORECASE)):
            return False
        if (re.search(r"[,;–—-]", gap)
                and not re.search(r"\b(?:und|oder|noch|sowie|and|or|nor)\b", gap,
                                  re.IGNORECASE)
                and re.match(rf"\s+(?:{FINITE_VERBS})\b", line[colour_end:],
                             re.IGNORECASE)
                and len(previous) < 2):
            return False
        prev_intro = bool(INTRO_HISTORY.search(
            line[max(0, prev_left - 50):prev_left]))
        if context_governed(prev_context, prev_intro):
            return True
        return list_predecessor_governed(prev_start, prev_end, depth + 1)

    for pattern in colour_patterns:
        for match in pattern.finditer(line):
            phrase = match.group(0)
            _, right = clause_bounds(line, match.start(), match.end(), postfix_splitters)
            after = line[match.end():right].lower()
            sentence_end = re.search(r"[.!?;]", line[match.end():])
            sentence_right = (match.end() + sentence_end.start()
                             if sentence_end else len(line))
            sentence_after = line[match.end():sentence_right].lower()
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
                sentence_start = max(line.rfind(mark, 0, colour_start)
                                     for mark in ".!?;") + 1
                sentence_before = line[sentence_start:colour_start].lower()
                intro_history = bool(INTRO_HISTORY.search(
                    line[max(0, segment_left - 50):segment_left]))
                _, token_right = clause_bounds(line, colour_start, colour_end, splitters)
                token_after = line[colour_end:token_right].lower()
                token_tail = line[colour_end:].lower()
                token_postfix_history = (
                    bool(POSTFIX_HISTORY.fullmatch(token_after))
                    or bool(POSTFIX_CLAUSE_HISTORY.fullmatch(token_after))
                    or bool(TRAILING_HISTORY_TAG.match(token_tail)))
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
            negated_copula = last in NEGATED_COPULAS
            if trailing_negation.match(line[match.end():].lower()):
                continue
            if not negated_copula and (
                    affirmative_postfix(after, postfix_patterns, negation, sentence_after)
                    or comma_postfix_removal(line[match.end():], postfix_patterns,
                                             negation)):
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
        rf"(?:\s+im\s+(?:geringsten|mindesten|entferntesten))?"
        rf"(?:\s+und\s+(?:{negation_source})\s+[a-zäöüß]+)*\s*$",
        re.IGNORECASE)
    trailing_negation = re.compile(
        rf"^(?:\s*(?:[a-zäöüß]+(?:\s+[a-zäöüß]+){{0,4}})?\s*,\s*|\s*)"
        rf"(?:{negation_source})"
        rf"(?:\s+(?:{TRAILING_NEGATION_QUALIFIERS})){{0,2}}"
        rf"(?:\s+im\s+(?:geringsten|mindesten|entferntesten))?[“”\"'»«]?\s*"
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
