# SPDX-License-Identifier: Apache-2.0
"""Check the JSON schemas against every labelled example in the language design
and every document under tests/documents/.

Run with the project's .venv active (jsonschema is pinned in requirements.txt).
"""

import json
import re
import sys
from pathlib import Path

from jsonschema import Draft202012Validator, validators
from jsonschema.exceptions import ValidationError

sys.path.insert(0, str(Path(__file__).resolve().parent))
from readme_cases import extract_readme_cases  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
SCHEMA_DIR = ROOT / "schema"
DESIGN = ROOT / "docs" / "language-design.md"
DOCUMENTS = ROOT / "tests" / "documents"
CASES = ROOT / "conformance"

KINDS = ("document", "statement", "meter", "pattern", "capabilities", "refusal", "later")
LABEL = re.compile(r"^<!-- example: (\S+) -->$")



def _pattern(validator, pattern, instance, schema):
    """`pattern` as ECMA-262 reads it: `$` ends the text. Python's `$` also matches
    before a final newline, so match the whole string instead."""
    if validator.is_type(instance, "string") and not re.fullmatch(pattern, instance):
        yield ValidationError(f"{instance!r} does not match {pattern!r}")


Validator = validators.extend(Draft202012Validator, {"pattern": _pattern})

# Which definition each kind of example is validated against.
TARGETS = {
    "document": ("groove-spec", None),
    "statement": ("groove-spec", "statement4"),
    "meter": ("groove-spec", "meter"),
    "pattern": ("groove-spec", "pattern7Level4"),
    "capabilities": ("capabilities", None),
    "refusal": ("capabilities", "refusal"),
}

# Malformed documents the schema cannot see. Each must pass the schema, so this
# list cannot go stale.
BEYOND_SCHEMA = {
    "duplicate-key.json": "Python keeps the last of two equal keys",
    "integer-as-float.json": "JSON Schema counts 4.0 as an integer",
    "undeclared-lane.json": "a reference between parts of the document",
    "two-plays.json": "a rule across statements",
}

# Conformance cases whose `malformed` document the groove-spec schema accepts, because
# the rule is one the schema cannot see. Each must pass the schema, so this list cannot
# go stale.
CASES_BEYOND_SCHEMA = {
    "malformed-sieve-origin-between-two-steps.json": "how far one note is from another",
    "malformed-sieve-origin-between-two-steps-in-thirds.json": "how far one note is from another",
    "malformed-sieve-origin-between-two-steps-in-a-where.json": "how far one note is from another",
    "malformed-sieve-origin-between-two-steps-in-a-then.json": "how far one note is from another",
    "malformed-sieve-origin-beyond-64-bits.json": "how far one note is from another",
    "malformed-sieve-origin-of-a-tuned-drum.json": "a reference between parts of the document",
    "malformed-sieve-origin-of-a-tuned-drum-in-a-law.json": "a reference between parts of the document",
    "malformed-sieve-origin-of-a-tuned-drum-in-a-where.json": "a reference between parts of the document",
    "malformed-sieve-origin-of-a-tuned-drum-in-a-then.json": "a reference between parts of the document",
    "malformed-grid-row-beside-a-great-times.json": "a reference between parts of the document",
    "malformed-grid-row-beside-times-beyond-64-bits.json": "a reference between parts of the document",
    "malformed-entry-length-beyond-64-bits.json": "an integer beyond 64 bits",
    "malformed-entry-bars-without-a-meter-with-times.json": "whether a meter is in force",
    "malformed-entry-after-one-with-times.json": "a reference between parts of the document",
    "malformed-grid-row-of-entries.json": "a reference between parts of the document",
    "malformed-grid-row-one-short-of-the-sections.json": "a reference between parts of the document",
    "malformed-grid-row-one-past-the-sections.json": "a reference between parts of the document",
    "malformed-grid-cell-beside-a-law-in-a-later-section.json": "a reference between parts of the document",
    "malformed-grid-cell-in-a-later-section.json": "a comparison of two values",
    "malformed-grid-cell-beside-a-law-of-some-hits.json": "a reference between parts of the document",
    "malformed-grid-moving-cell-beside-a-moving-law.json": "a reference between parts of the document",
    "malformed-grid-bad-cell-before-an-undeclared-lane.json": "a comparison of two values",
    "malformed-moving-keep-to-above-one.json": "a comparison of two values",
    "malformed-moving-keep-to-too-many-parts.json": "a comparison of two values",
    "malformed-moving-keep-span-empty.json": "a comparison of two values",
    "malformed-moving-keep-without-a-meter.json": "whether a meter is in force",
    "malformed-moving-keep-span-before-to.json": "a comparison of two values",
    "malformed-moving-keep-without-a-seed.json": "whether the document has a seed",
    "malformed-grid-undeclared-lane.json": "a reference between parts of the document",
    "malformed-grid-row-too-short.json": "a reference between parts of the document",
    "malformed-grid-row-too-long.json": "a reference between parts of the document",
    "malformed-grid-row-too-long-before-a-bad-cell.json": "a reference between parts of the document",
    "malformed-grid-cell-above-one.json": "a comparison of two values",
    "malformed-grid-cell-of-two-above-one.json": "a comparison of two values",
    "malformed-grid-cell-beside-a-law.json": "a reference between parts of the document",
    "malformed-grid-cell-beside-a-law-in-one-passage.json": "a reference between parts of the document",
    "malformed-grid-cell-beside-a-law-of-a-lane-not-played.json": "a reference between parts of the document",
    "malformed-then-of-a-law-is-no-from.json": "a reference between parts of the document",
    "malformed-then-of-a-law-without-a-meter.json": "whether a meter is in force",
    "malformed-then-at-between-earlier-ones.json": "a comparison of two values",
    "malformed-moduli-key-beyond-64-bits.json": "an integer beyond 64 bits in a key",
    "malformed-then-at-the-same.json": "a comparison of two values",
    "malformed-then-at-earlier.json": "a comparison of two values",
    "malformed-then-without-a-meter.json": "whether a meter is in force",
    "malformed-then-meter-of-another-passage.json": "whether a meter is in force",
    "malformed-then-of-a-law-out-of-order.json": "a comparison of two values",
    "malformed-then-of-a-pitch-without-a-meter.json": "whether a meter is in force",
    "malformed-then-of-a-pitch-is-no-from.json": "a reference between parts of the document",
    "malformed-then-of-a-law-before-its-seed.json": "whether the document has a seed",
    "malformed-lengths-twice-when-reduced.json": "two values the same when reduced",
    "malformed-lengths-beyond-64-bits.json": "a number beyond 64 bits in a string",
    "malformed-length-not-listed.json": "a reference between parts of the document",
    "malformed-dynamic-not-listed.json": "a reference between parts of the document",
    "malformed-length-use-not-listed.json": "a reference between parts of the document",
    "malformed-dynamic-else-not-listed.json": "a reference between parts of the document",
    "malformed-length-lane-without-lengths.json": "a reference between parts of the document",
    "malformed-dynamic-lane-without-dynamics.json": "a reference between parts of the document",
    "malformed-dynamic-lane-with-lengths-alone.json": "a reference between parts of the document",
    "malformed-law-dynamic-lane-with-lengths-alone.json": "a reference between parts of the document",
    "malformed-law-length-lane-with-dynamics-alone.json": "a reference between parts of the document",
    "malformed-length-twice.json": "a rule across statements",
    "malformed-length-after-a-law.json": "a rule across statements",
    "malformed-law-length-after-a-statement.json": "a rule across statements",
    "malformed-law-length-twice.json": "a rule across statements",
    "malformed-law-length-all-zero.json": "a sum of values",
    "malformed-dynamic-twice.json": "a rule across statements",
    "malformed-dynamic-after-a-law.json": "a rule across statements",
    "malformed-law-dynamic-after-a-statement.json": "a rule across statements",
    "malformed-law-dynamic-twice.json": "a rule across statements",
    "malformed-law-dynamic-all-zero.json": "a sum of values",
    "malformed-law-length-unreduced.json": "a reference between parts of the document",
    "malformed-law-length-not-listed.json": "a reference between parts of the document",
    "malformed-law-dynamic-not-listed.json": "a reference between parts of the document",
    "malformed-law-length-without-seed.json": "whether the document has a seed",
    "malformed-from-lane-without-pitch.json": "a reference between parts of the document",
    "malformed-pitch-step-out-of-range-without-from.json": "a reference between parts of the document",
    "malformed-law-from-key-beyond-64-bits.json": "an integer beyond 64 bits in a key",
    "malformed-law-from-weights-all-zero.json": "a sum of values",
    "malformed-law-pitch-step-out-of-range-without-from.json": "a reference between parts of the document",
    "malformed-law-any-for-a-lane-without-pitch.json": "a reference between parts of the document",
    "malformed-law-any-without-seed.json": "whether the document has a seed",
    "malformed-law-any-beside-a-pitch-statement.json": "a rule across statements",
    "malformed-law-like-unknown.json": "a reference between parts of the document",
    "malformed-law-like-in-another-case.json": "a reference between parts of the document",
    "malformed-law-like-a-lane.json": "a reference between parts of the document",
    "malformed-law-loop-without-a-meter.json": "a rule across the document",
    "malformed-law-loop-meter-of-another-passage.json": "a rule across the document",
    "malformed-law-in-a-passage-without-seed.json": "whether the document has a seed",
    "malformed-law-in-a-passage-of-an-unknown-lane.json": "a reference between parts of the document",
    "malformed-law-twice-in-a-passage.json": "a rule across statements",
    "malformed-law-beside-a-voice-in-a-passage.json": "a rule across statements",
    "malformed-law-before-a-pitch-in-a-passage.json": "a rule across statements",
    "malformed-law-pitch-without-seed.json": "whether the document has a seed",
    "malformed-law-voice-sum-after-every-weight.json": "a reference between parts of the document",
    "malformed-law-voice-sum-beyond-32-bits.json": "a sum of values",
    "malformed-law-voice-before-a-voice-statement-after-its-values.json": "a reference between parts of the document",
    "malformed-law-pitch-before-a-pitch-statement-after-its-values.json": "a reference between parts of the document",
    "malformed-law-pitch-step-beyond-64-bits-by-a-turn.json": "a reference between parts of the document",
    "malformed-law-pitch-step-of-many-digits.json": "a reference between parts of the document",
    "malformed-law-pitch-step-below-an-uneven-range.json": "a reference between parts of the document",
    "malformed-law-voice-without-seed.json": "whether the document has a seed",
    "malformed-law-voice-without-voices.json": "a reference between parts of the document",
    "malformed-law-pitch-without-pitch.json": "a reference between parts of the document",
    "malformed-law-voice-all-zero.json": "a sum of values",
    "malformed-law-pitch-all-zero.json": "a sum of values",
    "malformed-law-voice-sum-too-great.json": "a sum of values",
    "malformed-law-pitch-sum-too-great.json": "a sum of values",
    "malformed-law-voice-unknown.json": "a reference between parts of the document",
    "malformed-law-voice-unknown-of-weight-zero.json": "a reference between parts of the document",
    "malformed-law-pitch-step-too-high.json": "a reference between parts of the document",
    "malformed-law-pitch-step-too-low.json": "a reference between parts of the document",
    "malformed-law-pitch-step-beyond-64-bits.json": "a reference between parts of the document",
    "malformed-law-voice-twice.json": "a rule across statements",
    "malformed-law-pitch-twice.json": "a rule across statements",
    "malformed-law-voice-after-a-voice-statement.json": "a rule across statements",
    "malformed-law-voice-before-a-voice-statement.json": "a rule across statements",
    "malformed-law-pitch-after-a-pitch-statement.json": "a rule across statements",
    "malformed-law-pitch-before-a-pitch-statement.json": "a rule across statements",
    "malformed-law-keep-zero-over-too-great.json": "a denominator that is too great",
    "malformed-law-without-seed.json": "whether the document has a seed",
    "malformed-law-without-seed-before-its-values.json": "a reference between parts of the document",
    "malformed-law-lane-undeclared.json": "a reference between parts of the document",
    "malformed-law-keep-above-one.json": "a comparison of two values",
    "malformed-law-keep-above-one-by-little.json": "a comparison of two values",
    "malformed-law-keep-denominator-too-great.json": "a denominator that is too great",
    "malformed-law-keep-denominator-too-great-before-reducing.json": "a denominator that is too great",
    "malformed-law-keep-beyond-64-bits.json": "a denominator that is too great",
    "malformed-law-twice.json": "a rule across statements",
    "malformed-law-twice-with-another-between.json": "a rule across statements",
    "malformed-law-twice-after-its-values.json": "a reference between parts of the document",
    "malformed-undeclared-lane.json": "a reference between parts of the document",
    "malformed-two-plays.json": "a rule across statements",
    "malformed-pitch-cycle-above-range.json": "a reference between parts of the document",
    "malformed-pitch-cycle-below-range.json": "a reference between parts of the document",
    "malformed-pitch-else-out-of-range.json": "a reference between parts of the document",
    "malformed-pitch-lane-undeclared.json": "a reference between parts of the document",
    "malformed-pitch-lane-without-pitch.json": "a reference between parts of the document",
    "malformed-pitch-where-use-out-of-range.json": "a reference between parts of the document",
    "malformed-pitch-where-for-a-lane-with-voices.json": "a reference between parts of the document",
    "malformed-pitch-twice.json": "a rule across statements",
    "malformed-pitch-twice-in-a-passage.json": "a rule across statements",
    "malformed-tuning-unit-beyond-64-bits.json": "a pulse whose parts exceed 64 bits",
    "malformed-voice-lane-with-only-pitch.json": "a reference between parts of the document",
    "malformed-pitch-cycle-beyond-the-nearer-end.json": "a reference between parts of the document",
    "malformed-pitch-cycle-in-another-lanes-range.json": "a reference between parts of the document",
    "malformed-pitch-twice-after-its-values.json": "a reference between parts of the document",
    "malformed-pitch-twice-with-another-between.json": "a rule across statements",
    "malformed-tuning-unit-numerator-beyond-64-bits.json": "a pulse whose parts exceed 64 bits",
    "malformed-voice-cycle-in-another-case.json": "a reference between parts of the document",
    "malformed-voice-cycle-of-another-lane.json": "a reference between parts of the document",
    "malformed-voice-cycle-unknown.json": "a reference between parts of the document",
    "malformed-voice-else-unknown.json": "a reference between parts of the document",
    "malformed-voice-lane-undeclared.json": "a reference between parts of the document",
    "malformed-voice-lane-without-voices.json": "a reference between parts of the document",
    "malformed-voice-where-for-a-lane-without-voices.json": "a reference between parts of the document",
    "malformed-voice-where-use-unknown.json": "a reference between parts of the document",
    "malformed-voice-twice.json": "a rule across statements",
    "malformed-voice-twice-after-its-values.json": "a reference between parts of the document",
    "malformed-voice-twice-in-a-passage.json": "a rule across statements",
    "malformed-meter-level-twice.json": "a rule across the levels of a meter",
    "malformed-entry-passage-undeclared.json": "a reference between parts of the document",
    "malformed-entry-of-undeclared.json": "a reference between parts of the document",
    "malformed-passages-empty.json": "a reference between parts of the document",
    "malformed-passage-statement.json": "a reference between parts of the document",
    "malformed-passage-two-plays.json": "a rule across statements",
    "malformed-entry-bars-without-meter.json": "whether a meter is in force",
    "malformed-entry-bars-without-meter-in-its-passage.json": "whether a meter is in force",
    "malformed-entry-bars-without-meter-after-values.json": "a reference between parts of the document",
    "malformed-entry-passage-names-a-lane.json": "a reference between parts of the document",
    "malformed-entry-of-names-a-passage.json": "a reference between parts of the document",
    "malformed-entry-after-unsupported.json": "a reference between parts of the document",
    "malformed-construction-lane-before-meter.json": "a reference between parts of the document",
    "malformed-construction-lane-undeclared.json": "a reference between parts of the document",
    "malformed-construction-span-empty.json": "a comparison of two values",
    "malformed-construction-without-meter.json": "whether a meter is in force",
    "malformed-overlap-after-meter.json": "whether a meter is in force",
    "malformed-overlap-around-an-earlier-one.json": "a rule across statements",
    "malformed-overlap-before-a-later-fault.json": "a rule across statements",
    "malformed-overlap-by-one-bar.json": "a rule across statements",
    "malformed-overlap-in-a-passage.json": "a rule across statements",
    "malformed-overlap-inside.json": "a rule across statements",
    "malformed-overlap-same-span.json": "a rule across statements",
    "malformed-overlap-with-the-first-of-three.json": "a rule across statements",
    "malformed-overlap-after-reserved.json": "a rule across statements",
    "malformed-overlap-containing-an-earlier-one.json": "a rule across statements",
    "malformed-overlap-of-a-lane-not-played.json": "a rule across statements",
    "malformed-overlap-with-the-second-of-three.json": "a rule across statements",
    "malformed-shift-lane-undeclared.json": "a reference between parts of the document",
    "malformed-shift-overlap.json": "a rule across statements",
    "malformed-shift-overlap-around-an-earlier-one.json": "a rule across statements",
    "malformed-shift-overlap-by-a-shift-to-zero.json": "a rule across statements",
    "malformed-shift-overlap-same-offset.json": "a rule across statements",
    "malformed-shift-overlap-with-the-first-of-three.json": "a rule across statements",
    "malformed-shift-without-meter.json": "whether a meter is in force",
    "malformed-process-after-reserved.json": "a reference between parts of the document",
    "malformed-process-before-play.json": "a reference between parts of the document",
    "malformed-process-without-meter-length-first.json": "whether a meter is in force",
    "malformed-process-in-a-passage.json": "a reference between parts of the document",
    "malformed-process-lane-undeclared.json": "a reference between parts of the document",
    "malformed-process-length-equal-to-every.json": "a comparison of two values",
    "malformed-process-length-longer-than-every.json": "a comparison of two values",
    "malformed-process-meter-only-in-another-passage.json": "whether a meter is in force",
    "malformed-process-without-meter.json": "whether a meter is in force",
    "malformed-process-without-meter-before-length.json": "whether a meter is in force",
    "malformed-pulse-beyond-64-bits.json": "a pulse whose parts exceed 64 bits",
    "malformed-pulse-5000-digit-denominator.json": "a pulse whose parts exceed 64 bits",
}


def load_schema(name):
    return json.loads((SCHEMA_DIR / f"{name}.schema.json").read_text(encoding="utf-8"))


def validator_for(schemas, name, definition):
    schema = schemas[name]
    if definition is None:
        return Validator(schema)
    return Validator(
        {
            "$schema": schema["$schema"],
            "$defs": schema["$defs"],
            "$ref": f"#/$defs/{definition}",
        }
    )


def json_values(text):
    """Every JSON value in text, in turn. raw_decode does not skip whitespace."""
    decoder = json.JSONDecoder()
    values, pos, ws = [], 0, re.compile(r"\s*")
    while True:
        pos = ws.match(text, pos).end()
        if pos >= len(text):
            return values
        value, pos = decoder.raw_decode(text, pos)
        values.append(value)


def design_blocks():
    """(line of the opening fence, label or None, text) of each json block."""
    lines = DESIGN.read_text(encoding="utf-8").split("\n")
    blocks, i = [], 0
    while i < len(lines):
        if lines[i].startswith("```json"):
            opening = i
            j = opening - 1
            while j >= 0 and not lines[j].strip():
                j -= 1
            m = LABEL.match(lines[j].strip()) if j >= 0 else None
            end = opening + 1
            while end < len(lines) and not lines[end].startswith("```"):
                end += 1
            blocks.append((opening + 1, m.group(1) if m else None, "\n".join(lines[opening + 1 : end])))
            i = end
        i += 1
    return blocks


def main():
    failures = []
    schemas = {}
    for name in ("groove-spec", "capabilities", "case"):
        try:
            schemas[name] = load_schema(name)
            Draft202012Validator.check_schema(schemas[name])
        except Exception as e:  # missing file, bad JSON or bad schema
            failures.append(f"schema/{name}.schema.json: {e}")
    if failures:
        return report(failures)

    examples = 0
    for line, kind, text in design_blocks():
        where = f"docs/language-design.md:{line}"
        if kind is None:
            failures.append(f"{where}: json block has no <!-- example: K --> label")
            continue
        if kind not in KINDS:
            failures.append(f"{where}: unknown example kind {kind!r}")
            continue
        try:
            values = json_values(text)
        except ValueError as e:
            failures.append(f"{where}: not JSON: {e}")
            continue
        for value in values:
            examples += 1
            if kind == "later":
                continue
            name, definition = TARGETS[kind]
            errors = list(validator_for(schemas, name, definition).iter_errors(value))
            for err in errors[:3]:
                failures.append(f"{where}: {kind} example: {err.message} at /{'/'.join(map(str, err.path))}")

    documents = 0
    doc_validator = validator_for(schemas, "groove-spec", None)
    cap_validator = validator_for(schemas, "capabilities", None)
    for sub in ("valid", "unsupported"):
        for path in sorted((DOCUMENTS / sub).glob("*.json")):
            documents += 1
            rel = path.relative_to(ROOT)
            try:
                value = json.loads(path.read_text(encoding="utf-8"))
            except ValueError as e:
                failures.append(f"{rel}: not JSON: {e}")
                continue
            for err in list(doc_validator.iter_errors(value))[:3]:
                failures.append(f"{rel}: {err.message} at /{'/'.join(map(str, err.path))}")
    for path in sorted((DOCUMENTS / "capabilities").glob("*.json")):
        documents += 1
        rel = path.relative_to(ROOT)
        value = json.loads(path.read_text(encoding="utf-8"))
        for err in list(cap_validator.iter_errors(value))[:3]:
            failures.append(f"{rel}: {err.message} at /{'/'.join(map(str, err.path))}")

    seen = set()
    for path in sorted((DOCUMENTS / "malformed").glob("*.json")):
        documents += 1
        rel = path.relative_to(ROOT)
        seen.add(path.name)
        try:
            value = json.loads(path.read_text(encoding="utf-8"))
        except ValueError:
            refused = True
        else:
            refused = not doc_validator.is_valid(value)
        if path.name in BEYOND_SCHEMA:
            if refused:
                failures.append(f"{rel}: listed in BEYOND_SCHEMA but the schema refuses it")
        elif not refused:
            failures.append(f"{rel}: malformed, but neither json.loads nor the schema refuses it")
    for name in BEYOND_SCHEMA:
        if name not in seen:
            failures.append(f"BEYOND_SCHEMA names {name}, which is not in tests/documents/malformed")

    cases = check_cases(schemas, doc_validator, cap_validator, failures)

    if failures:
        return report(failures)
    print(f"check_schema: {examples} examples, {documents} documents and {cases} cases checked")
    return 0


def check_cases(schemas, doc_validator, cap_validator, failures):
    """Validate every conformance case's shape, document and declaration."""
    case_validator = validator_for(schemas, "case", None)
    cases, seen = 0, set()
    for path in sorted(CASES.glob("*.json")):
        cases += 1
        rel = path.relative_to(ROOT)
        seen.add(path.name)
        try:
            value = json.loads(path.read_text(encoding="utf-8"))
        except ValueError as e:
            failures.append(f"{rel}: not JSON: {e}")
            continue
        for err in list(case_validator.iter_errors(value))[:3]:
            failures.append(f"{rel}: {err.message} at /{'/'.join(map(str, err.path))}")
        if "capabilities" in value:
            for err in list(cap_validator.iter_errors(value["capabilities"]))[:3]:
                failures.append(f"{rel}: capabilities: {err.message} at /{'/'.join(map(str, err.path))}")
        if "document" not in value:
            continue
        expect = value.get("expect")
        refused = expect.get("refused") if isinstance(expect, dict) else None
        expects_malformed = bool(refused) and isinstance(refused[0], dict) and refused[0].get("kind") == "malformed"
        accepted = doc_validator.is_valid(value["document"])
        if expects_malformed and path.name in CASES_BEYOND_SCHEMA:
            if not accepted:
                failures.append(f"{rel}: listed in CASES_BEYOND_SCHEMA but the schema refuses its document")
        elif expects_malformed:
            if accepted:
                failures.append(f"{rel}: expects malformed, but the schema accepts its document")
        elif not accepted:
            failures.append(f"{rel}: the schema must accept its document: {first_error(doc_validator, value['document'])}")
    for name in CASES_BEYOND_SCHEMA:
        if name not in seen:
            failures.append(f"CASES_BEYOND_SCHEMA names {name}, which is not in conformance/")
    for name, value in readme_cases(failures):
        cases += 1
        where = f"README.md#{name}"
        for err in list(case_validator.iter_errors(value))[:3]:
            failures.append(f"{where}: {err.message} at /{'/'.join(map(str, err.path))}")
        if not doc_validator.is_valid(value["document"]):
            failures.append(f"{where}: the schema must accept its document: {first_error(doc_validator, value['document'])}")
    return cases


def readme_cases(failures):
    """(name, case) for each case in README.md, extracted by tools/readme_cases.py,
    the extraction tools/run_conformance.py uses. A fault fails this token by name."""
    built, problems = extract_readme_cases((ROOT / "README.md").read_text(encoding="utf-8"))
    if built is None:
        failures.append("README.md: no case markers")
        return []
    failures.extend(problems)
    return [(case["case"], case) for case in built]


def first_error(validator, value):
    err = next(iter(validator.iter_errors(value)), None)
    return "no error" if err is None else f"{err.message} at /{'/'.join(map(str, err.path))}"


def report(failures):
    for f in failures:
        print(f"FAIL {f}")
    print(f"check_schema: {len(failures)} failure(s)")
    return 1


if __name__ == "__main__":
    sys.exit(main())
