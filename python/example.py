# SPDX-License-Identifier: Apache-2.0
"""The code that chapter 13 of the guide shows. tools/run_conformance.py runs it, so what the chapter says works.

    python3 python/example.py
"""

# region:perform
from fractions import Fraction
from pathlib import Path

from groovespec import heard, perform


def read(path, declaration=None):
    """What the spec in a file plays. A wrong one raises a ValueError."""
    result = perform(Path(path).read_bytes(), declaration)
    if "refused" in result:
        raise ValueError("\n".join(map(str, result["refused"])))
    return result
# endregion:perform

SPECS = Path(__file__).resolve().parent.parent / "examples" / "specs"


# region:hits
def hits(piece):
    """The hits of an arrangement in order: (when, lane, level)."""
    found = []
    for entry in piece["arrangement"]:
        start, length = Fraction(entry["start"]), Fraction(entry["length"])
        for name, lane in piece["passages"][entry["passage"]]["lanes"].items():
            pulse = Fraction(lane["pulse"])
            for p in range(int(length / pulse)):  # from 0 in each entry
                level = heard(lane, p)
                if level is not None:
                    found.append((start + p * pulse, name, level))
    return sorted(found)
# endregion:hits


def refusal(path, declaration=None):
    try:
        read(path, declaration)
    except ValueError as error:
        return str(error)
    raise AssertionError("not refused")


def main():
    piece = read(SPECS / "toms-build.json")
    played = hits(piece)
    # Counted off the grid that `groovespec show` prints: 96 of the ride, 48 of the kick and 9 of the toms.
    assert [sum(name == lane for _, name, _ in played) for lane in ("ride", "kick", "toms")] == [96, 48, 9]
    assert played[:3] == [(0, "kick", 0), (0, "ride", 1), (Fraction(1, 8), "ride", 0)]
    assert min(when for when, name, _ in played if name == "toms") == 9  # a bar into the second passage
    wrong = {"kind": "invalid-argument", "pointer": "/passages/B/statements/2/play/pattern"}
    assert refusal(SPECS / "toms-wrong.json") == str(wrong)
    # A refusal has other members for text that is not JSON, and for what an engine lacks.
    assert refusal(Path(__file__)) == str({"kind": "malformed", "line": 1, "column": 1})
    only_euclid = b'{"capabilitiesVersion": 2, "operators": ["euclid", "ref"], "arrangement": true}'
    assert "'name': 'construction'" in refusal(SPECS / "toms-build.json", only_euclid)


if __name__ == "__main__":
    main()
