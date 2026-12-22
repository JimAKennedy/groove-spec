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

ROOT = Path(__file__).resolve().parent.parent
SCHEMA_DIR = ROOT / "schema"
DESIGN = ROOT / "docs" / "language-design.md"
DOCUMENTS = ROOT / "tests" / "documents"
CASES = ROOT / "conformance"

KINDS = ("document", "statement", "pattern", "capabilities", "refusal", "later")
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
    "statement": ("groove-spec", "statement"),
    "pattern": ("groove-spec", "pattern4"),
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
    "malformed-undeclared-lane.json": "a reference between parts of the document",
    "malformed-two-plays.json": "a rule across statements",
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


README_MARKER = re.compile(r"<!-- case: (readme(?:-[0-9]+)?) (document|expect) -->")


def readme_cases(failures):
    """(name, case) for each case in README.md, extracted as conformance/README.md
    defines: a marker line, blank lines, a ```json line, then the block."""
    lines = [l[:-1] if l.endswith("\r") else l for l in (ROOT / "README.md").read_text(encoding="utf-8").split("\n")]
    blocks = {}
    for i, line in enumerate(lines):
        m = README_MARKER.fullmatch(line)
        if not m:
            continue
        key = (m.group(1), m.group(2))
        j = i + 1
        while j < len(lines) and not lines[j].strip():
            j += 1
        if j >= len(lines) or lines[j] != "```json":
            failures.append(f"README.md: the {key[0]} {key[1]} marker is not followed by a json block")
            continue
        end = j + 1
        while end < len(lines) and lines[end] != "```":
            end += 1
        try:
            blocks[key] = json.loads("\n".join(lines[j + 1 : end]))
        except ValueError as e:
            failures.append(f"README.md#{key[0]}: the {key[1]} block is not JSON: {e}")
    found = []
    for name in sorted({n for n, _ in blocks}):
        if (name, "document") not in blocks or (name, "expect") not in blocks:
            failures.append(f"README.md: {name} lacks a document or an expect block")
            continue
        found.append((name, {
            "case": name,
            "description": f"The README's document {name}",
            "document": blocks[(name, "document")],
            "expect": blocks[(name, "expect")],
        }))
    if not any(n == "readme" for n, _ in found):
        failures.append("README.md: there is no case named readme")
    return found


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
