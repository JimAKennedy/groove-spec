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
import subprocess  # noqa: E402
from pathlib import Path  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
CASES = ROOT / "conformance"
README = ROOT / "README.md"

sys.path.insert(0, str(ROOT / "python"))
# No bytecode beside the evaluator: a stale .pyc with the same size and second
# as an edited source would run the old code.
sys.dont_write_bytecode = True

from groovespec import heard, hit_at, perform, sounds  # noqa: E402
import guide_specs  # noqa: E402
from readme_cases import extract_readme_cases  # noqa: E402

INT64_MIN = -(2**63)
LANE_FIELDS = ["accented", "onsets", "period", "pulse"]  # required
OPTIONAL_LANE_FIELDS = {"levels", "voice", "pitchUnit", "origin", "pitch", "length", "dynamic", "laws", "changes", "shifts", "breaks", "then", "sounds"}  # may stand beside them
INT64_MAX = 2**63 - 1
ENTRY_FIELDS = ("passage", "start", "length")

# The kinds of the case format's table; period-too-long and too-much-work are an
# evaluator's own.
KINDS = (
    "malformed",
    "unsupported",
    "invalid-argument",
    "unknown-name",
    "circular-name",
    "passage-length",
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
    "moduli",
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
    "konnakol-transform",
    "korvai-cadence",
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
    "passage-length": ("pointer", "name", "lane"),
    "missing-capability": (
        "passage",
        "statement",
        "lane",
        "unsupported",
        "name",
        "needs",
        "limit",
    ),
}
# A field the case leaves out that the result must not carry either.
MUST_BE_ABSENT = ("pointer", "construct", "name", "passage", "statement", "lane")

# §4.2: arrays and objects nest at most 64 deep, counting the root.
MAX_NESTING = 64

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


def _check_nesting(value):
    """Refuse arrays and objects nested deeper than 64 levels, the root counting."""
    pending = [(value, 1)]
    while pending:
        item, depth = pending.pop()
        if isinstance(item, dict):
            children = list(item.values())
        elif isinstance(item, list):
            children = item
        else:
            continue
        if depth > MAX_NESTING:
            raise BadCase("nests deeper than %d levels" % MAX_NESTING)
        pending += [(child, depth + 1) for child in children]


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
    _check_nesting(case)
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
    if not isinstance(expect, dict) or len(set(expect) - {"meter", "arrangement"}) != 1:
        raise BadCase("expect is not an object with exactly one of lanes, passages and refused")
    if "lanes" in expect:
        _check_lanes(expect["lanes"], "expect/lanes")
    elif "passages" in expect:
        passages, entries = expect["passages"], expect.get("arrangement")
        if not isinstance(passages, dict):
            raise BadCase("expect/passages is not an object")
        for name, passage in passages.items():
            if not isinstance(passage, dict):
                raise BadCase("expect/passages/%s is not an object" % name)
            _check_lanes(passage.get("lanes"), "expect/passages/%s/lanes" % name)
        if not isinstance(entries, list):
            raise BadCase("expect/arrangement is not an array")
        for index, entry in enumerate(entries):
            if not isinstance(entry, dict) or set(entry) - {"playing", "laws", "sounds"} != set(ENTRY_FIELDS):
                raise BadCase("expect/arrangement/%d is not an entry" % index)
    elif "refused" in expect:
        refused = expect["refused"]
        if not isinstance(refused, list):
            raise BadCase("expect/refused is not an array")
        for index, refusal in enumerate(refused):
            if not isinstance(refusal, dict) or refusal.get("kind") not in FIELDS:
                raise BadCase("expect/refused/%d is not a refusal" % index)
    else:
        raise BadCase("expect has none of lanes, passages and refused")


def _check_lanes(lanes, where):
    if not isinstance(lanes, dict):
        raise BadCase("%s is not an object" % where)
    for name, lane in lanes.items():
        if not isinstance(lane, dict) or sorted(set(lane) - OPTIONAL_LANE_FIELDS) != LANE_FIELDS:
            raise BadCase("%s/%s is not a lane" % (where, name))
        for index, item in enumerate(lane.get("then", [])):
            if not isinstance(item, dict) or sorted(item) != ["at", "lane"]:
                raise BadCase("%s/%s/then/%d is not a change" % (where, name, index))
            _check_lanes({"lane": item["lane"]}, "%s/%s/then/%d" % (where, name, index))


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
    for performed in ("lanes", "passages"):
        if performed in result:
            return performed
    refused = result["refused"]
    return refused[0] if refused else "refused"


def _same(a, b):
    # bool is an int in Python; a case's 0 must not equal a result's False.
    return type(a) is type(b) and a == b


def compare(expect, result):
    """Return (path, expected, got) for the first difference, or None."""
    for field in sorted(set(result) - {"lanes", "meter", "passages", "arrangement", "refused"}):
        return "/expect/" + field, ABSENT, result[field]  # a title, say, is no part of a result
    for performed in ("lanes", "passages"):
        if (performed in expect) != (performed in result):
            return "/expect", _outcome(expect), _outcome(result)
    if "lanes" in expect:
        return _compare_part("/expect/", expect, result)
    if "passages" in expect:
        return _compare_passages(expect, result)
    want, got = expect["refused"], result["refused"]
    for index in range(min(len(want), len(got))):
        difference = _compare_refusal(index, want[index], got[index])
        if difference:
            return difference
    if len(want) != len(got):
        return "/expect/refused", len(want), len(got)
    return None


def _compare_part(base, expect, result):
    """The lanes and the meter of a document with statements, or of a passage."""
    want, got = expect["lanes"], result["lanes"]
    if sorted(want) != sorted(got):
        return base + "lanes", sorted(want), sorted(got)
    for lane in sorted(want):
        difference = _compare_lane("%slanes/%s/" % (base, lane), want[lane], got[lane])
        if difference:
            return difference
    want, got = expect.get("meter", ABSENT), result.get("meter", ABSENT)
    if want is ABSENT or got is ABSENT:
        return None if want is got else (base + "meter", want, got)
    for field in ("pulse", "bar", "weights"):
        if want[field] != got.get(field, ABSENT):
            return base + "meter/" + field, want[field], got.get(field, ABSENT)
    return None


def _compare_lane(base, want, got):
    """One lane, or a lane as it is from one of its changes on."""
    for field in ("pulse", "period", "onsets", "accented"):
        a, b = want[field], got.get(field, ABSENT)
        if b is ABSENT or a != b:
            return base + field, a, b
    # Left out by a case, `levels` is 1 for every accented hit. A result has it.
    a = want.get("levels", [1] * len(want["accented"]))
    b = got.get("levels", ABSENT)
    if a != b:
        return base + "levels", a, b
    for field in ("voice", "pitchUnit", "origin", "pitch", "length", "dynamic", "laws", "changes", "shifts", "breaks"):  # left out where there are none
        # A lane with no hits may have a voice or a pitch, which is then empty and not absent.
        none = [] if field in ("laws", "changes", "shifts", "breaks") else ABSENT
        a, b = want.get(field, none), got.get(field, none)
        if a != b:
            return base + field, a, b
    stretches, given = want.get("then", []), got.get("then", [])  # left out where the lane does not change
    for index, (a, b) in enumerate(zip(stretches, given)):
        if a["at"] != b.get("at", ABSENT):
            return "%sthen/%d/at" % (base, index), a["at"], b.get("at", ABSENT)
        difference = _compare_lane("%sthen/%d/lane/" % (base, index), a["lane"], b["lane"])
        if difference:
            return difference
    if len(stretches) != len(given):
        return base + "then", len(stretches), len(given)
    return _compare_sounds(base + "sounds", want.get("sounds", []), got)


def _compare_sounds(path, windows, lane, own=0, law=None):
    """What a case asks of a lane, in playing `own` where it does not say, and under the law an entry gives it."""
    for window in windows if isinstance(windows, list) else [windows]:
        playing = window.get("playing", own)
        asked = [(p, hit_at(lane, p, playing, law)) for p in range(window["from"], window["to"])]
        for p, hit in asked:  # the two shorter questions have the same answer
            told = heard(lane, p, playing, law), sounds(lane, p, playing, law)
            if told != ((None, False) if hit is None else (hit["level"], True)):
                return path, "heard and sounds as hit_at", "pulse %d: %s" % (p, told)
        pulses = [p for p, hit in asked if hit is not None]
        if window["pulses"] != pulses:
            return path, window["pulses"], pulses
        levels = [hit["level"] for _, hit in asked if hit is not None]
        if window.get("levels", levels) != levels:
            return path, window["levels"], levels
        for field in ("voice", "pitch", "length", "dynamic"):
            taken = [hit.get(field, ABSENT) for _, hit in asked if hit is not None]
            if window.get(field, taken) != taken:
                return path, window[field], [str(v) for v in taken]
    return None


def _compare_passages(expect, result):
    if "meter" in result:  # each passage gives its own, and the document gives none
        return "/expect/meter", ABSENT, result["meter"]
    want, got = expect["passages"], result["passages"]
    if sorted(want) != sorted(got):
        return "/expect/passages", sorted(want), sorted(got)
    for name in sorted(want):
        difference = _compare_part("/expect/passages/%s/" % name, want[name], got[name])
        if difference:
            return difference
    want, got = expect["arrangement"], result.get("arrangement", [])
    for index in range(min(len(want), len(got))):
        for field in (*ENTRY_FIELDS, "playing", "laws"):
            expected, value = want[index].get(field, ABSENT), got[index].get(field, ABSENT)
            if expected != value:
                return "/expect/arrangement/%d/%s" % (index, field), expected, value
        asked, entry = want[index].get("sounds", {}), got[index]
        for name in sorted(asked):
            path = "/expect/arrangement/%d/sounds/%s" % (index, name)
            lane = result["passages"][entry["passage"]]["lanes"][name]
            law = entry.get("laws", {}).get(name)
            difference = _compare_sounds(path, asked[name], lane, entry.get("playing", 0), law)
            if difference:
                return difference
    if len(want) != len(got):
        return "/expect/arrangement", len(want), len(got)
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


def readme_cases(text):
    """Return (cases, problems) built from the README's markers, or None if none."""
    built, problems = extract_readme_cases(text)
    if built is None:
        return None, []
    cases = []
    for case in built:
        try:
            check_case(case, case["case"])
        except BadCase as error:
            problems.append("README.md#%s: %s" % (case["case"], error))
            continue
        cases.append(case)
    return cases, problems


def example_cases():
    """The specs in examples/ and in the guide, as cases that say nothing of the result. For the scripts that
    compare one program with another; there is nothing here to run them against."""
    return [
        {"case": "%s-%s" % (path.parent.name, path.stem), "documentText": path.read_text(encoding="utf-8")}
        for path in sorted(ROOT.glob("examples/*/*.json"))
        if '"schemaVersion"' in path.read_text(encoding="utf-8")
    ] + [
        {"case": "guide-%s-%s-%s" % (spec["chapter"], spec["kind"], spec["name"]), "documentText": spec["text"]}
        for spec in guide_specs.specs()[0]
        if (spec["chapter"], spec["name"]) not in guide_specs.LIMITED
    ]


# --- Running -------------------------------------------------------------


def raised(text, oldest=1):
    """The bytes of a document of version `oldest` to 8 with its version raised to 9, which must
    change nothing that it plays (section 4); None for one of any other version."""
    changed, count = re.subn(rb'("schemaVersion"\s*:\s*)[%d-8](?![0-9])' % oldest, rb"\g<1>9", text, count=1)
    return changed if count else None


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
    # What is refused at version 3 to 7 is refused at 8, but for the cases named as what 8 allows.
    again = raised(text, 3 if "refused" in case["expect"] else 1)
    if again is None or case["case"].endswith(("-in-version-3", "-in-version-4", "-in-version-5", "-in-version-6", "-in-version-7", "-in-version-8")):
        return True
    raised_case = dict(case, documentHex=again.hex())
    raised_case.pop("document", None)
    raised_case.pop("documentText", None)
    return run_case(label + ", raised to version 9", raised_case, failures)


def coverage(cases):
    """Return the names the cases leave uncovered."""
    kinds, constructs, used_keys = set(), set(), set()
    for case in cases:
        expect = case.get("expect", {})
        for refusal in expect.get("refused", []):
            kinds.add(refusal.get("kind"))
            if "construct" in refusal:
                constructs.add(refusal["construct"])
        if ("lanes" in expect or "passages" in expect) and "document" in case:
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


def _expressions(part):
    """What stands where an expression may in the meter and the statements of a
    document or a passage."""
    found = []
    meter = part.get("meter")
    levels = meter.get("levels") if isinstance(meter, dict) else None
    for level in levels if isinstance(levels, list) else []:
        found += [level.get("pattern")] if isinstance(level, dict) else []
    statements = part.get("statements")
    for statement in statements if isinstance(statements, list) else []:
        play = statement.get("play") if isinstance(statement, dict) else None
        if isinstance(play, dict):
            accent = play.get("accent")
            found += [play.get("pattern")] + (accent if isinstance(accent, list) else [accent])
        for key in ("voice", "pitch", "length", "dynamic"):
            chosen = statement.get(key) if isinstance(statement, dict) else None
            where = chosen.get("where") if isinstance(chosen, dict) else None
            found += [chosen.get("from")] if isinstance(chosen, dict) else []
            for place in where if isinstance(where, list) else []:
                found += [place.get("in")] if isinstance(place, dict) else []
        law = statement.get("law") if isinstance(statement, dict) else None
        found += [law.get("in"), law.get("from")] if isinstance(law, dict) else []
        weights = law.get("pitch") if isinstance(law, dict) else None
        items = weights.get("where") if isinstance(weights, dict) else None
        for item in items if isinstance(items, list) else []:
            found += [item.get("in")] if isinstance(item, dict) else []
        for changing in (play, statement.get("pitch") if isinstance(statement, dict) else None, law):
            then = changing.get("then") if isinstance(changing, dict) else None
            for item in then if isinstance(then, list) else []:
                found += [item.get("pattern"), item.get("from")] if isinstance(item, dict) else []
    return found


def _collect_operators(document, keys):
    """The keys of every expression in a document: its named patterns, the levels
    of its meters, and each play's pattern and accents, read down through the operators that hold
    expressions. A lane or pattern that happens to be named like an operator is
    not counted."""
    pending = []
    if isinstance(document.get("patterns"), dict):
        pending += list(document["patterns"].values())
    passages = document.get("passages")
    parts = [document] + (list(passages.values()) if isinstance(passages, dict) else [])
    for part in parts:
        if isinstance(part, dict):
            pending += _expressions(part)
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
        for op in ("rotate", "moduli"):
            if isinstance(expr.get(op), list) and expr[op]:
                pending.append(expr[op][0])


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
        failures.append("FAIL README.md: no case markers")
        built = []
    failures += ["FAIL " + problem for problem in problems]
    for case in built:
        total += 1
        cases.append(case)
        if run_case("README.md#" + case["case"], case, failures):
            passed += 1

    of_guide, wrong = guide_specs.faults(perform, sounds)
    failures += ["FAIL a page of the guide: " + each for each in wrong]
    if not of_guide:
        failures.append("FAIL docs/guide: no specs")

    example = subprocess.run([sys.executable, "-B", str(ROOT / "python" / "example.py")], capture_output=True, text=True)
    if example.returncode != 0:
        failures.append("FAIL python/example.py\n" + example.stderr)

    failures += ["FAIL coverage: no case covers %s" % name for name in coverage(cases)]

    for line in failures:
        print(line)
    if failures:
        print("run_conformance: %d failures, %d of %d cases passed" % (len(failures), passed, total))
        return 1
    print("run_conformance: %d cases passed, and %d specs of the guide" % (passed, len(of_guide)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
