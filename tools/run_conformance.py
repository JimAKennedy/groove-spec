# SPDX-License-Identifier: Apache-2.0
"""Run every conformance case against the Python evaluator in python/groovespec.

The format of a case, and what a runner checks, is defined in
conformance/README.md. This script uses the standard library only. It reads the
case files with the json module, which is the harness reading its own input; the
evaluator it tests has its own reader and never uses json.

Exit status: 0 when every case passes and coverage is complete, 1 when anything
fails, 2 when Python is too old to run the evaluator.
"""

import sys

if sys.version_info < (3, 10):
    sys.stderr.write(
        "run_conformance: Python 3.10 or later is needed, found %d.%d\n"
        % (sys.version_info[0], sys.version_info[1])
    )
    sys.exit(2)

import json  # noqa: E402
import re  # noqa: E402
from pathlib import Path  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
CASES = ROOT / "conformance"
README = CASES / "README.md"

sys.path.insert(0, str(ROOT / "python"))
# No bytecode beside the evaluator: a stale .pyc with the same size and second
# as an edited source would run the old code.
sys.dont_write_bytecode = True

from groovespec import perform  # noqa: E402

INT64_MIN = -(2**63)
INT64_MAX = 2**63 - 1

# The kinds of the case format's table; period-too-long is an evaluator's own.
KINDS = (
    "malformed",
    "unsupported",
    "invalid-argument",
    "unknown-name",
    "circular-name",
    "missing-capability",
)
OPERATORS = (
    "euclid",
    "residue",
    "cells",
    "fixed",
    "union",
    "intersect",
    "complement",
    "rotate",
    "ref",
)
RESERVED = (
    "role",
    "relation",
    "process",
    "section",
    "require",
    "prefer",
    "lock",
    "law",
    "transition",
    "ensemble.template",
    "lanes.*.articulation",
    "style",
    "hints",
    "archetype",
)

# Each kind's fields in the order of the case format's table.
FIELDS = {
    "malformed": ("pointer", "line", "column"),
    "unsupported": ("pointer", "construct"),
    "invalid-argument": ("pointer",),
    "unknown-name": ("pointer", "name"),
    "circular-name": ("pointer", "name"),
    "missing-capability": (
        "statement",
        "lane",
        "unsupported",
        "name",
        "needs",
        "limit",
    ),
}
# A field the case leaves out that the result must not carry either.
MUST_BE_ABSENT = ("pointer", "construct", "name", "statement", "lane")

ABSENT = object()


class BadCase(Exception):
    """A case file the runner refuses to run."""


# --- Reading a case file -------------------------------------------------


def _refuse_repeated_keys(pairs):
    seen = set()
    for key, _ in pairs:
        if key in seen:
            raise BadCase("key %s appears twice in one object" % json.dumps(key))
        seen.add(key)
    return dict(pairs)


def _refuse_constant(name):
    raise BadCase("%s is not JSON" % name)


def _walk(value, visit, path=""):
    visit(value, path)
    if isinstance(value, dict):
        for key, item in value.items():
            visit(key, path)
            _walk(item, visit, path + "/" + key)
    elif isinstance(value, list):
        for index, item in enumerate(value):
            _walk(item, visit, "%s/%d" % (path, index))


def _check_strict(value, path):
    if isinstance(value, bool):
        return
    if isinstance(value, int) and not INT64_MIN <= value <= INT64_MAX:
        raise BadCase("integer at %s does not fit in 64 bits" % (path or "/"))
    if isinstance(value, str):
        try:
            value.encode("utf-8")
        except UnicodeEncodeError:
            raise BadCase("string at %s holds a lone surrogate" % (path or "/"))


def _check_no_float(value, path):
    if isinstance(value, float):
        raise BadCase("document holds a number with a fraction or exponent at %s" % path)


def load_case(raw, name):
    """Parse one case file's bytes and refuse what the case format refuses."""
    try:
        text = raw.decode("utf-8")
    except UnicodeDecodeError as error:
        raise BadCase("not UTF-8: %s" % error)
    try:
        case = json.loads(
            text,
            object_pairs_hook=_refuse_repeated_keys,
            parse_constant=_refuse_constant,
        )
    except (ValueError, RecursionError) as error:
        # JSONDecodeError is a ValueError, and so is Python's refusal to convert an
        # integer of more than 4,300 digits.
        raise BadCase("not JSON: %s" % error)
    if not isinstance(case, dict):
        raise BadCase("a case is a JSON object")
    check_case(case, name)
    return case


def check_case(case, name):
    """Refuse what the schema cannot see: strict JSON, the name, a document's
    numbers, and a pointerless malformed refusal expected of a document."""
    _check_shape(case)
    _walk(case, _check_strict)
    if case.get("case") != name:
        raise BadCase(
            "case is %s but the file is named %s"
            % (json.dumps(case.get("case"), ensure_ascii=False), name)
        )
    if "document" in case:
        _walk(case["document"], _check_no_float)
        refused = case.get("expect", {}).get("refused", [])
        for refusal in refused:
            if refusal.get("kind") == "malformed" and "pointer" not in refusal:
                raise BadCase(
                    "a document case expects a malformed refusal with no pointer;"
                    " write it as documentText or documentHex"
                )


def _check_shape(case):
    """The little of a case's shape this runner relies on. The schema token checks
    the rest; this only keeps a malformed case file from crashing the run."""
    sources = [key for key in ("document", "documentText", "documentHex") if key in case]
    if len(sources) != 1:
        raise BadCase("a case has exactly one of document, documentText and documentHex")
    kinds = {"document": dict, "documentText": str, "documentHex": str}
    if not isinstance(case[sources[0]], kinds[sources[0]]):
        raise BadCase("%s has the wrong type" % sources[0])
    if "capabilities" in case and not isinstance(case["capabilities"], dict):
        raise BadCase("capabilities is not an object")
    expect = case.get("expect")
    if not isinstance(expect, dict) or len(expect) != 1:
        raise BadCase("expect is not an object with exactly one of lanes and refused")
    if "lanes" in expect:
        lanes = expect["lanes"]
        if not isinstance(lanes, dict):
            raise BadCase("expect/lanes is not an object")
        for name, lane in lanes.items():
            if not isinstance(lane, dict) or sorted(lane) != ["accented", "onsets", "period"]:
                raise BadCase("expect/lanes/%s is not a lane" % name)
    elif "refused" in expect:
        refused = expect["refused"]
        if not isinstance(refused, list):
            raise BadCase("expect/refused is not an array")
        for index, refusal in enumerate(refused):
            if not isinstance(refusal, dict) or refusal.get("kind") not in FIELDS:
                raise BadCase("expect/refused/%d is not a refusal" % index)
    else:
        raise BadCase("expect has neither lanes nor refused")


def _as_text(value):
    return json.dumps(value, ensure_ascii=False, separators=(", ", ": ")).encode("utf-8")


def document_bytes(case):
    if "document" in case:
        return _as_text(case["document"])
    if "documentText" in case:
        return case["documentText"].encode("utf-8")
    hex_text = case["documentHex"]
    if not re.fullmatch(r"(?:[0-9a-f]{2})+", hex_text):
        raise BadCase("documentHex is not lowercase hexadecimal byte pairs")
    return bytes.fromhex(hex_text)


def capabilities_bytes(case):
    if "capabilities" not in case:
        return None
    return _as_text(case["capabilities"])


# --- Comparing -----------------------------------------------------------


def _show(value):
    if value is ABSENT:
        return "absent"
    return json.dumps(value, ensure_ascii=False, separators=(",", ":"))


def _outcome(result):
    if "lanes" in result:
        return "lanes"
    refused = result["refused"]
    return refused[0] if refused else "refused"


def _same(a, b):
    # bool is an int in Python; a case's 0 must not equal a result's False.
    return type(a) is type(b) and a == b


def compare(expect, result):
    """Return (path, expected, got) for the first difference, or None."""
    if ("lanes" in expect) != ("lanes" in result):
        return "/expect", _outcome(expect), _outcome(result)
    if "lanes" in expect:
        want, got = expect["lanes"], result["lanes"]
        if sorted(want) != sorted(got):
            return "/expect/lanes", sorted(want), sorted(got)
        for lane in sorted(want):
            for field in ("period", "onsets", "accented"):
                a, b = want[lane][field], got[lane].get(field, ABSENT)
                if b is ABSENT or a != b:
                    return "/expect/lanes/%s/%s" % (lane, field), a, b
        return None
    want, got = expect["refused"], result["refused"]
    for index in range(min(len(want), len(got))):
        difference = _compare_refusal(index, want[index], got[index])
        if difference:
            return difference
    if len(want) != len(got):
        return "/expect/refused", len(want), len(got)
    return None


def _compare_refusal(index, want, got):
    base = "/expect/refused/%d/" % index
    if want["kind"] != got.get("kind"):
        return base + "kind", want["kind"], got.get("kind", ABSENT)
    given = FIELDS[want["kind"]]
    for field in given:
        if field in want:
            value = got.get(field, ABSENT)
            if value is ABSENT or not _same(want[field], value):
                return base + field, want[field], value
        elif field in MUST_BE_ABSENT:
            difference = _absent(base, field, got)
            if difference:
                return difference
    for field in MUST_BE_ABSENT:
        if field not in given and field not in want:
            difference = _absent(base, field, got)
            if difference:
                return difference
    return None


def _absent(base, field, got):
    """A field the case leaves out. pointer must be absent outright, since a
    refusal at the root has the pointer ""; the others may also be empty."""
    value = got.get(field, ABSENT)
    if value is ABSENT or (field != "pointer" and value == ""):
        return None
    return base + field, ABSENT, value


# --- The README's cases --------------------------------------------------

MARKER = re.compile(r"<!-- case: (readme(?:-[0-9]+)?) (document|expect) -->")


def readme_cases(text):
    """Return (cases, problems) built from the README's markers, or None if none."""
    lines = [line[:-1] if line.endswith("\r") else line for line in text.split("\n")]
    blocks = {}
    problems = []
    found = False
    for number, line in enumerate(lines):
        match = MARKER.fullmatch(line)
        if not match:
            continue
        found = True
        name, part = match.group(1), match.group(2)
        if (name, part) in blocks:
            problems.append("README.md: %s has two %s markers" % (name, part))
            continue
        block = _block_after(lines, number + 1)
        if block is None:
            problems.append(
                "README.md: the %s %s marker is not followed by a json block" % (name, part)
            )
            continue
        blocks[(name, part)] = block
    if not found:
        return None, []
    names = sorted({name for name, _ in blocks})
    cases = []
    for name in names:
        missing = [part for part in ("document", "expect") if (name, part) not in blocks]
        if missing:
            problems.append("README.md: %s has no %s marker" % (name, missing[0]))
            continue
        try:
            document = json.loads(
                blocks[(name, "document")],
                object_pairs_hook=_refuse_repeated_keys,
                parse_constant=_refuse_constant,
            )
            expect = json.loads(
                blocks[(name, "expect")],
                object_pairs_hook=_refuse_repeated_keys,
                parse_constant=_refuse_constant,
            )
        except (json.JSONDecodeError, BadCase) as error:
            problems.append("README.md#%s: %s" % (name, error))
            continue
        case = {
            "case": name,
            "description": "The README's document %s" % name,
            "document": document,
            "expect": expect,
        }
        try:
            check_case(case, name)
        except BadCase as error:
            problems.append("README.md#%s: %s" % (name, error))
            continue
        cases.append(case)
    if "readme" not in names:
        problems.append("README.md: there is no case named readme")
    return cases, problems


def _block_after(lines, start):
    index = start
    while index < len(lines) and lines[index].strip() == "":
        index += 1
    if index >= len(lines) or lines[index] != "```json":
        return None
    body = []
    index += 1
    while index < len(lines) and lines[index] != "```":
        body.append(lines[index])
        index += 1
    if index >= len(lines):
        return None
    return "\n".join(body)


# --- Running -------------------------------------------------------------


def run_case(label, case, failures):
    try:
        text = document_bytes(case)
        capabilities = capabilities_bytes(case)
    except BadCase as error:
        failures.append("FAIL %s: %s" % (label, error))
        return False
    try:
        result = perform(text, capabilities)
    except Exception as error:  # an evaluator crash fails the case, not the run
        failures.append("FAIL %s: perform raised %s: %s" % (label, type(error).__name__, error))
        return False
    try:
        difference = compare(case["expect"], result)
    except Exception as error:  # a result of the wrong shape fails the case
        failures.append("FAIL %s: comparing raised %s: %s" % (label, type(error).__name__, error))
        return False
    if difference:
        path, want, got = difference
        failures.append(
            "FAIL %s: %s: expected %s, got %s" % (label, path, _show(want), _show(got))
        )
        return False
    return True


def coverage(cases):
    """Return the names the cases leave uncovered."""
    kinds, constructs, used_keys = set(), set(), set()
    for case in cases:
        expect = case.get("expect", {})
        for refusal in expect.get("refused", []):
            kinds.add(refusal.get("kind"))
            if "construct" in refusal:
                constructs.add(refusal["construct"])
        if "lanes" in expect and "document" in case:
            _collect_operators(case["document"], used_keys)
    missing = []
    missing += ["refusal kind %s" % kind for kind in KINDS if kind not in kinds]
    missing += ["operator %s" % op for op in OPERATORS if op not in used_keys]
    for construct in RESERVED + ("unconstrained lane",):
        if construct not in constructs:
            missing.append("construct %s" % construct)
    if not any(re.fullmatch(r"schemaVersion [0-9]+", c) for c in constructs):
        missing.append("construct schemaVersion N")
    return missing


def _collect_operators(document, keys):
    """The keys of every expression in a document: its named patterns, and each
    play's pattern and accent, read down through the operators that hold
    expressions. A lane or pattern that happens to be named like an operator is
    not counted."""
    pending = []
    if isinstance(document.get("patterns"), dict):
        pending += list(document["patterns"].values())
    statements = document.get("statements")
    for statement in statements if isinstance(statements, list) else []:
        play = statement.get("play") if isinstance(statement, dict) else None
        if isinstance(play, dict):
            pending += [play[key] for key in ("pattern", "accent") if key in play]
    while pending:
        expr = pending.pop()
        if not isinstance(expr, dict):
            continue
        keys.update(expr)
        for op in ("union", "intersect"):
            if isinstance(expr.get(op), list):
                pending += expr[op]
        if "complement" in expr:
            pending.append(expr["complement"])
        if isinstance(expr.get("rotate"), list) and expr["rotate"]:
            pending.append(expr["rotate"][0])


def main():
    failures = []
    passed = 0
    total = 0
    cases = []
    names = set()
    for entry in sorted(CASES.iterdir()):
        if entry.name == "README.md" and entry.is_file() and not entry.is_symlink():
            continue
        if entry.suffix != ".json" or not entry.is_file() or entry.is_symlink():
            failures.append("FAIL %s: not a case file" % entry.name)
            continue
        total += 1
        try:
            case = load_case(entry.read_bytes(), entry.stem)
        except BadCase as error:
            failures.append("FAIL %s: %s" % (entry.name, error))
            continue
        if case["case"] in names:
            failures.append("FAIL %s: case name %s used twice" % (entry.name, case["case"]))
            continue
        names.add(case["case"])
        cases.append(case)
        if run_case(entry.name, case, failures):
            passed += 1

    built, problems = readme_cases(README.read_text(encoding="utf-8"))
    if built is None:
        print("SKIP README.md: no case markers")
    else:
        failures += ["FAIL " + problem for problem in problems]
        for case in built:
            total += 1
            cases.append(case)
            if run_case("README.md#" + case["case"], case, failures):
                passed += 1

    failures += ["FAIL coverage: no case covers %s" % name for name in coverage(cases)]

    for line in failures:
        print(line)
    if failures:
        print("run_conformance: %d failures, %d of %d cases passed" % (len(failures), passed, total))
        return 1
    print("run_conformance: %d cases passed" % passed)
    return 0


if __name__ == "__main__":
    sys.exit(main())
