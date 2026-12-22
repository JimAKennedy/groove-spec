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
    for name in ("groove-spec", "capabilities"):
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

    if failures:
        return report(failures)
    print(f"check_schema: {examples} examples and {documents} documents checked")
    return 0


def report(failures):
    for f in failures:
        print(f"FAIL {f}")
    print(f"check_schema: {len(failures)} failure(s)")
    return 1


if __name__ == "__main__":
    sys.exit(main())
