# SPDX-License-Identifier: Apache-2.0
"""The code that chapter 13 of the guide shows. tools/run_conformance.py runs it, so what the chapter says works.

    python3 python/example.py
"""

from pathlib import Path

SPECS = Path(__file__).resolve().parent.parent / "examples" / "specs"

# region:perform
from fractions import Fraction

from groovespec import heard, perform


def read(path, declaration=None):
    """The performance of the spec in a file. What is wrong with it raises a ValueError."""
    result = perform(Path(path).read_bytes(), declaration)
    if "refused" in result:
        raise ValueError("; ".join("%(kind)s at %(pointer)s" % each for each in result["refused"]))
    return result
# endregion:perform


# region:hits
def hits(piece):
    """Every hit of a piece with an arrangement: (when, lane, accent level), in order."""
    found = []
    for entry in piece["arrangement"]:
        start, length = Fraction(entry["start"]), Fraction(entry["length"])
        for name, lane in piece["passages"][entry["passage"]]["lanes"].items():
            pulse = Fraction(lane["pulse"])
            for p in range(int(length / pulse)):  # each entry counts from 0 again
                level = heard(lane, p)
                if level is not None:
                    found.append((start + p * pulse, name, level))
    return sorted(found)
# endregion:hits


def main():
    piece = read(SPECS / "toms-build.json")
    played = hits(piece)
    # Counted off the grid that `groovespec show` prints: 96 of the ride, 48 of the kick and 9 of the toms.
    assert [sum(name == lane for _, name, _ in played) for lane in ("ride", "kick", "toms")] == [96, 48, 9]
    assert played[:3] == [(0, "kick", 0), (0, "ride", 1), (Fraction(1, 8), "ride", 0)]
    assert min(when for when, name, _ in played if name == "toms") == 9  # a bar into the second passage
    try:
        read(SPECS / "toms-wrong.json")
    except ValueError as error:
        assert str(error) == "invalid-argument at /passages/B/statements/2/play/pattern"
    else:
        raise AssertionError("a wrong spec is not refused")


if __name__ == "__main__":
    main()
