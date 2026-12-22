# SPDX-License-Identifier: Apache-2.0
"""Writes the reference tables the tests read, and checks that they have not drifted.

    python3 tools/make_fixtures.py           write tests/fixtures/euclid.json and sieves.json
    python3 tools/make_fixtures.py --check   exit 1 if a committed copy differs

euclid(k, n) follows the sequence-pairing procedure Toussaint (2005) describes
for Bjorklund's algorithm, as recorded in docs/plans/language-v1/M001-decisions.md.
It is written from that description only.
"""
import argparse
import json
import math
import multiprocessing
import random
import sys
from pathlib import Path

from music21 import sieve

ROOT = Path(__file__).resolve().parent.parent
EUCLID_PATH = ROOT / "tests" / "fixtures" / "euclid.json"
SIEVES_PATH = ROOT / "tests" / "fixtures" / "sieves.json"
SIEVE_SEED = 20261221
SIEVE_COUNT = 500
MAX_SIEVE_PERIOD = 1200
SIEVE_MIN_COMPLEMENTS = 150
GENERATOR = "tools/make_fixtures.py"
MAX_N = 64
# The counts docs/language-design.md section 3.1 states.
EXPECT_ROUNDING_DOWN = 490
EXPECT_ROUNDING_UP = 869


def euclid(k, n):
    """Onsets of euclid(k, n), sorted. k == 0 is silent and never runs the loop."""
    if k == 0:
        return []
    a = [[1] for _ in range(k)]
    b = [[0] for _ in range(n - k)]
    while len(b) > 1:
        m = min(len(a), len(b))
        paired = [a[i] + b[i] for i in range(m)]
        remainder = a[m:] if len(a) > m else b[m:]
        a, b = paired, remainder
    steps = [s for seq in a + b for s in seq]
    return [i for i, s in enumerate(steps) if s]


def rounding_down(k, n):
    return sorted({(i * n) // k for i in range(k)})


def rounding_up(k, n):
    return sorted({-((-i * n) // k) for i in range(k)})


def euclid_patterns():
    return [(k, n, euclid(k, n)) for n in range(1, MAX_N + 1) for k in range(1, n + 1)]


def self_check(patterns):
    down = sum(1 for k, n, o in patterns if o == rounding_down(k, n))
    up = sum(1 for k, n, o in patterns if o == rounding_up(k, n))
    print(f"{len(patterns)} pairs; equal to rounding down: {down}; equal to rounding up: {up}")
    problems = []
    if len(patterns) != 2080:
        problems.append(f"expected 2080 pairs, got {len(patterns)}")
    if down != EXPECT_ROUNDING_DOWN:
        problems.append(f"expected {EXPECT_ROUNDING_DOWN} equal to rounding down, got {down}")
    if up != EXPECT_ROUNDING_UP:
        problems.append(f"expected {EXPECT_ROUNDING_UP} equal to rounding up, got {up}")
    return problems


def render_euclid(patterns):
    lines = ["{", f'"generator": "{GENERATOR}",', '"patterns": [']
    rows = [
        '{"k": %d, "n": %d, "onsets": %s}' % (k, n, json.dumps(o)) for k, n, o in patterns
    ]
    lines.append(",\n".join(rows))
    lines += ["]", "}"]
    return "\n".join(lines) + "\n"


def lcm(values):
    out = 1
    for v in values:
        out = out * v // math.gcd(out, v)
    return out


def random_sieve(rng):
    """One expression: a union of one to four terms, each an intersection of one
    to three residue classes, the whole complemented with probability one half.
    Returns (rpn, music21 expression, period, complemented)."""
    rpn = []
    terms = []
    moduli = []
    for _ in range(rng.randint(1, 4)):
        classes = []
        count = rng.randint(1, 3)
        for _ in range(count):
            m = rng.randint(2, 12)
            moduli.append(m)
            rs = sorted(rng.sample(range(m), rng.randint(1, min(3, m))))
            rpn.append("R %d %d %s" % (m, len(rs), " ".join(map(str, rs))))
            classes.append("(" + "|".join("%d@%d" % (m, r) for r in rs) + ")")
        rpn.append("I %d" % count)
        terms.append("(" + "&".join(classes) + ")")
    rpn.append("U %d" % len(terms))
    expr = "(" + "|".join(terms) + ")"
    complemented = rng.random() < 0.5
    if complemented:
        rpn.append("C")
        expr = "-" + expr
    return " ".join(rpn), expr, lcm(moduli), complemented


def music21_onsets(job):
    expr, period = job
    pulses = sieve.Sieve(expr, list(range(max(100, 3 * period)))).segment()
    return sorted(int(v) for v in pulses if 0 <= v < period)


def sieve_records():
    """500 sieves. An expression whose period exceeds MAX_SIEVE_PERIOD is drawn
    again, because music21 takes minutes over the longest periods."""
    rng = random.Random(SIEVE_SEED)
    drawn = []
    while len(drawn) < SIEVE_COUNT:
        sv = random_sieve(rng)
        if sv[2] <= MAX_SIEVE_PERIOD:
            drawn.append(sv)
    # Single-process generation takes about 80 seconds, so the expressions run in
    # parallel. Each is independent and the order is kept, so the output is the same.
    with multiprocessing.Pool() as pool:
        onsets = pool.map(music21_onsets, [(expr, period) for _, expr, period, _ in drawn],
                          chunksize=1)
    records = [(rpn, period, o) for (rpn, _, period, _), o in zip(drawn, onsets)]
    return records, sum(1 for d in drawn if d[3])


def render_sieves(records):
    lines = ["{", f'"generator": "{GENERATOR}",', f'"seed": {SIEVE_SEED},', '"sieves": [']
    rows = [
        '{"rpn": "%s", "period": %d, "onsets": %s}' % (rpn, period, json.dumps(o))
        for rpn, period, o in records
    ]
    lines.append(",\n".join(rows))
    lines += ["]", "}"]
    return "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--check", action="store_true", help="fail if the committed fixtures differ")
    args = parser.parse_args()

    patterns = euclid_patterns()
    problems = self_check(patterns)
    if problems:
        for p in problems:
            print("error:", p, file=sys.stderr)
        return 1
    records, complements = sieve_records()
    print(f"{len(records)} sieves; {complements} contain a complement")
    if len(records) != SIEVE_COUNT or complements < SIEVE_MIN_COMPLEMENTS:
        print("error: too few sieves or complements", file=sys.stderr)
        return 1
    outputs = [(EUCLID_PATH, render_euclid(patterns)), (SIEVES_PATH, render_sieves(records))]
    for _, text in outputs:
        json.loads(text)  # must be valid JSON
    if args.check:
        status = 0
        for path, text in outputs:
            current = path.read_text() if path.exists() else None
            if current != text:
                print(f"error: {path.relative_to(ROOT)} differs from the generated copy; "
                      f"run python3 tools/make_fixtures.py", file=sys.stderr)
                status = 1
            else:
                print(f"{path.relative_to(ROOT)} is up to date")
        return status
    for path, text in outputs:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)
        print(f"wrote {path.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
