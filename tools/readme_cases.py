# SPDX-License-Identifier: Apache-2.0
"""Extract the cases in README.md, as conformance/README.md defines them.

Harness code shared by tools/run_conformance.py and tools/check_schema.py. It uses
the standard library only and never imports the evaluator.
"""

import json
import re

MARKER = re.compile(r"<!-- case: (readme(?:-[0-9]+)?) (document|expect) -->")


class StrictJsonError(Exception):
    pass


def _refuse_repeated_keys(pairs):
    seen = set()
    for key, _ in pairs:
        if key in seen:
            raise StrictJsonError("key %s appears twice in one object" % json.dumps(key))
        seen.add(key)
    return dict(pairs)


def _refuse_constant(name):
    raise StrictJsonError("%s is not JSON" % name)


def strict_loads(text):
    return json.loads(
        text, object_pairs_hook=_refuse_repeated_keys, parse_constant=_refuse_constant
    )


def extract_readme_cases(text):
    """Return (cases, problems), or (None, []) when the README has no marker. Each
    case is {"case", "description", "document", "expect"}. A fault is a problem
    string that starts "README.md"."""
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
            document = strict_loads(blocks[(name, "document")])
            expect = strict_loads(blocks[(name, "expect")])
        except (json.JSONDecodeError, StrictJsonError) as error:
            problems.append("README.md#%s: %s" % (name, error))
            continue
        cases.append(
            {
                "case": name,
                "description": "The README's document %s" % name,
                "document": document,
                "expect": expect,
            }
        )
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
