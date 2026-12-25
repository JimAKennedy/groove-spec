# SPDX-License-Identifier: Apache-2.0
"""Compare the library in JavaScript with the Python evaluator, over every conformance case
and every spec in examples/.

    python3 tools/compare_web.py node <node> <groovespec.mjs>

The two share no code. The wasm token runs it, through ctest.

Exit status: 0 when every case agrees, 1 when one does not, 2 for wrong use.
"""

import sys

from compare_command import compare, every_case
from run_conformance import capabilities_bytes, document_bytes

import base64  # noqa: E402
import json  # noqa: E402
import subprocess  # noqa: E402
from pathlib import Path  # noqa: E402

from groovespec import perform  # noqa: E402  (run_conformance puts it on the path)

TESTS = Path(__file__).resolve().parent.parent / "web" / "test"


def _base64(data):
    return None if data is None else base64.b64encode(data).decode("ascii")


def question(case):
    """(what JavaScript is asked, what Python says)"""
    text, declaration = document_bytes(case), capabilities_bytes(case)
    asked = {"text": _base64(text), "declaration": _base64(declaration)}
    return asked, perform(text, declaration)


def difference(want, answer):
    if "thrown" in answer:
        return "threw %s" % answer["thrown"]
    if not answer["parsed"]:
        return "the object is not what its text says"
    return compare(want, answer["json"].encode("utf-8"))


def in_node(node, module, asked):
    lines = "".join(json.dumps(each) + "\n" for each in asked)
    ran = subprocess.run([node, str(TESTS / "run_node.mjs"), module], input=lines, timeout=100,
                         capture_output=True, text=True, encoding="utf-8")
    if ran.returncode != 0 or ran.stderr:
        sys.stderr.write(ran.stderr)
        return []
    return [json.loads(line) for line in ran.stdout.splitlines()]


def main():
    if len(sys.argv) == 4 and sys.argv[1] == "node":
        answers_to = lambda asked: in_node(sys.argv[2], sys.argv[3], asked)  # noqa: E731
    else:
        sys.stderr.write(__doc__)
        return 2
    cases = every_case()
    if cases is None:
        print("compare_web: the cases cannot be read; run tools/run_conformance.py")
        return 1
    asked, wanted = zip(*map(question, cases))
    answers = answers_to(asked)
    if len(answers) != len(cases):
        print("compare_web: %d answers to %d questions" % (len(answers), len(cases)))
        return 1
    wrong = 0
    for case, want, answer in zip(cases, wanted, answers):
        found = difference(want, answer)
        if found:
            wrong += 1
            print("FAIL %s: %s" % (case["case"], found[:400]))
    print("compare_web: %d cases, %d differ" % (len(cases), wrong))
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main())
