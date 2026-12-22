# SPDX-License-Identifier: Apache-2.0
"""Writes the reference tables the tests read, and checks that they have not drifted.

    python3 tools/make_fixtures.py           write tests/fixtures/euclid.json
    python3 tools/make_fixtures.py --check   exit 1 if the committed copy differs

euclid(k, n) follows the sequence-pairing procedure Toussaint (2005) describes
for Bjorklund's algorithm, as recorded in docs/plans/language-v1/M001-decisions.md.
It is written from that description only.
"""
import argparse
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EUCLID_PATH = ROOT / "tests" / "fixtures" / "euclid.json"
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
    text = render_euclid(patterns)
    json.loads(text)  # must be valid JSON
    if args.check:
        current = EUCLID_PATH.read_text() if EUCLID_PATH.exists() else None
        if current != text:
            print(f"error: {EUCLID_PATH.relative_to(ROOT)} differs from the generated copy; "
                  f"run python3 tools/make_fixtures.py", file=sys.stderr)
            return 1
        print(f"{EUCLID_PATH.relative_to(ROOT)} is up to date")
        return 0
    EUCLID_PATH.parent.mkdir(parents=True, exist_ok=True)
    EUCLID_PATH.write_text(text)
    print(f"wrote {EUCLID_PATH.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
