# SPDX-License-Identifier: Apache-2.0
"""Compare the library in JavaScript with the Python evaluator, over every conformance case
and every spec in examples/: the result, and the hits of blocks of uneven length around the
places where one could go wrong.

    python3 tools/compare_web.py node <node> <groovespec.mjs>

The two share no code. The wasm token runs it, through ctest.

Exit status: 0 when every case agrees, 1 when one does not, 2 for wrong use.
"""

import sys

from compare_command import compare, every_case
from run_conformance import capabilities_bytes, document_bytes

import base64  # noqa: E402
import json  # noqa: E402
import math  # noqa: E402
import subprocess  # noqa: E402
from fractions import Fraction  # noqa: E402
from pathlib import Path  # noqa: E402

from groovespec import heard, perform  # noqa: E402  (run_conformance puts it on the path)

TESTS = Path(__file__).resolve().parent.parent / "web" / "test"


def _base64(data):
    return None if data is None else base64.b64encode(data).decode("ascii")


class Song:
    """What a result plays, and when, worked out from design §4.3 alone."""

    def __init__(self, result):
        self.loops = "lanes" in result
        if self.loops:
            self.entries = [(Fraction(0), None, result["lanes"])]
        else:
            self.entries = [(Fraction(e["start"]), Fraction(e["length"]),
                             result["passages"][e["passage"]]["lanes"])
                            for e in result["arrangement"]]
        self.parts = [(start, length, name, lane, Fraction(lane["pulse"]))
                      for start, length, lanes in self.entries for name, lane in lanes.items()]

    def groups(self):
        """Lists of times, around the start, each change of entry and the end; and how many
        were left out because they reach a pulse that JavaScript cannot count."""
        if self.loops:
            anchors = [Fraction(0), Fraction(1000)]
        else:
            last = self.entries[-1]
            anchors = [start for start, _, _ in self.entries[:20]] + [last[0] + last[1]]
        shortest = min((part[4] for part in self.parts), default=Fraction(1))
        width = min(Fraction(2), 500 * shortest)
        groups, left_out = [], 0
        for anchor in anchors:
            edges = [anchor - width, anchor - width / 7, anchor, anchor + width / 3, anchor + width]
            if any((edges[-1] - start) / pulse > 2**52 for start, _, _, _, pulse in self.parts):
                left_out += 1
            else:
                groups.append(sorted({float(edge) for edge in edges if edge >= 0}))
        return groups, left_out

    def hits(self, order, since, until):
        """[[lane, at, level, pulse]] by time, and then by the lanes' order in the spec."""
        found = []
        for start, length, name, lane, pulse in self.parts:
            # A pulse more on either side, since the time compared is the rounded one.
            first = max(0, math.floor((Fraction(since) - start) / pulse) - 1)
            end = math.ceil((Fraction(until) - start) / pulse) + 1
            if length is not None:
                end = min(end, math.ceil(length / pulse))
            for p in range(first, end):
                at = float(start + p * pulse)
                level = heard(lane, p) if since <= at < until else None
                if level is not None:
                    found.append([name, at, level, p])
        return sorted(found, key=lambda hit: (hit[1], order[hit[0]]))


def question(case):
    """(what JavaScript is asked, what Python says of the spec, and of each block)"""
    text, declaration = document_bytes(case), capabilities_bytes(case)
    asked = {"text": _base64(text), "declaration": _base64(declaration), "blocks": []}
    want = perform(text, declaration)
    if "refused" in want:
        return asked, want, [], 0
    song = Song(want)
    asked["blocks"], left_out = song.groups()
    order = {name: i for i, name in enumerate(json.loads(text)["ensemble"]["lanes"])}
    hits = [[song.hits(order, since, until) for since, until in zip(edges, edges[1:])]
            for edges in asked["blocks"]]
    return asked, want, hits, left_out


def difference(want, hits, answer):
    if "thrown" in answer:
        return "threw %s" % answer["thrown"]
    if not answer["parsed"]:
        return "the object is not what its text says"
    if answer["hits"] != hits:
        return "hits %s, expected %s" % (answer["hits"], hits)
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
    asked, wanted, sounding, left_out = zip(*map(question, cases))
    answers = answers_to(asked)
    if len(answers) != len(cases):
        print("compare_web: %d answers to %d questions" % (len(answers), len(cases)))
        return 1
    wrong = 0
    for case, want, hits, answer in zip(cases, wanted, sounding, answers):
        found = difference(want, hits, answer)
        if found:
            wrong += 1
            print("FAIL %s: %s" % (case["case"], found[:400]))
    heard_in = {kind: sum(len(block) for want, groups in zip(wanted, sounding) if kind in want
                          for group in groups for block in group)
                for kind in ("lanes", "passages")}
    print("compare_web: %d cases, %d differ; %d hits compared in loops and %d in arrangements; "
          "%d places too far on to ask about"
          % (len(cases), wrong, heard_in["lanes"], heard_in["passages"], sum(left_out)))
    if 0 in heard_in.values():
        print("FAIL: there was nothing to compare")
        return 1
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main())
