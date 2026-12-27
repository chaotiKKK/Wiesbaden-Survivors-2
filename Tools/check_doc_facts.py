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
  a removal/history verb (policy key ``postfix_exemptions``) or a direct copula
  negation ("Gelb ist nicht die Markierungsfarbe.").  A later "und nicht ..."
  or "sowie kein ..." in the same clause does not exempt a positive claim.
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


COPULA_VERBS = ("ist", "sind", "bleibt", "bleiben", "war", "waren", "wird", "werden")
DIRECT_NEGATION = re.compile(r"\s*(?:nicht|kein\w*|ohne)\b")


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


def colour_violation(line: str, colour_patterns: list[re.Pattern], exemptions: list[str],
                     postfix_exemptions: list[str], splitters: re.Pattern) -> str | None:
    """Return a colour match unless its clause negates, removes or historicises it.

    Exemptions before or inside the match always count ("nicht gelb", "früher
    goldene ...").  After the match only removal/history verbs count ("wurden
    entfernt") and a direct "Gelb ist nicht ..." negation; a later "und nicht
    gut sichtbar" does not hide a positive colour claim.
    """
    for pattern in colour_patterns:
        for match in pattern.finditer(line):
            left, right = clause_bounds(line, match.start(), match.end(), splitters)
            before = line[left:match.start()].lower()
            within = match.group(0).lower()
            after = line[match.end():right].lower()
            if any(word in before or word in within for word in exemptions):
                continue
            if any(word in after for word in postfix_exemptions):
                continue
            words = within.split()
            if words and words[-1] in COPULA_VERBS and DIRECT_NEGATION.match(after):
                continue
            return match.group(0)
    return None


def scan(root: Path = ROOT, overrides: dict[str, str] | None = None) -> list[str]:
    policy = load_policy(root)
    violations: list[str] = []
    colour_patterns = [re.compile(pattern) for pattern in policy["colour"]["patterns"]]
    exemptions = [item.lower() for item in policy["colour"]["exemptions"]]
    postfix_exemptions = [item.lower()
                          for item in policy["colour"].get("postfix_exemptions", [])]
    splitters = re.compile(policy["colour"].get(
        "clause_splitters", "[.,;:!?()]|\\b(?:aber|jedoch|sondern|allerdings)\\b"), re.IGNORECASE)
    for relative in colour_documents(root, policy):
        text = read_document(root, relative, overrides)
        for number, line in enumerate(text.splitlines(), 1):
            claim = colour_violation(line, colour_patterns, exemptions, postfix_exemptions,
                                     splitters)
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
