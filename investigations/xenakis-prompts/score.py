# SPDX-License-Identifier: Apache-2.0
"""Compare the specs that the models wrote with the studies that the briefs describe.

    python3 investigations/xenakis-prompts/score.py

It asks the Python evaluator for every hit: when it is, and its voice, pitch, length, level and dynamic. What a lane is called
does not count, but in a study with chance the draws depend on it. A spec that loops is heard for 32 whole notes.
"""

import json
import re
import sys
from collections import Counter
from fractions import Fraction
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "python"))
from groovespec import hit_at, perform  # noqa: E402

LOOPED = "32/1"
NOTES = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}


def octaves(pitch, step):
    """How far a step is above C0."""
    letter, sign, octave = re.fullmatch(r"([A-G])([#b]?)(-?\d+)", pitch["origin"]).groups()
    semitones = 12 * int(octave) + NOTES[letter] + {"#": 1, "b": -1, "": 0}[sign]
    return Fraction(semitones, 12) + step * Fraction(pitch["unit"].split()[0])


def played(path):
    """(the hits, counted; where each section starts; how long it lasts; the meters), or None when the spec is refused."""
    text = path.read_bytes()
    result = perform(text)
    if "refused" in result:
        return None
    lanes_written = json.loads(text)["ensemble"]["lanes"]
    entries = result.get("arrangement")
    hits, starts, at, meters = Counter(), [], Fraction(0), []
    for entry in entries or [{"length": LOOPED}]:
        placed = result["passages"][entry["passage"]] if entries else result
        starts.append(at)
        meters.append(placed.get("meter"))
        for name, lane in placed["lanes"].items():
            pulse, step = 0, Fraction(lane["pulse"])
            while pulse * step < Fraction(entry["length"]):
                hit = hit_at(lane, pulse, entry.get("playing", 0), entry.get("laws", {}).get(name))
                if hit is not None:
                    pitch = octaves(lanes_written[name]["pitch"], hit["pitch"]) if "pitch" in hit else None
                    hits[at + pulse * step, pitch, *(hit.get(key) for key in ("voice", "length", "level", "dynamic"))] += 1
                pulse += 1
        at += Fraction(entry["length"])
    return hits, starts, at if entries else None, meters


def compared(study, spec):
    if spec is None:
        return "refused"
    (hits, starts, end, meters), (its, its_starts, its_end, its_meters) = study, spec
    until = min(each for each in (end, its_end, Fraction(LOOPED)) if each is not None)
    hits, its = ({hit: n for hit, n in each.items() if hit[0] < until} for each in (hits, its))
    said = ["the same notes" if hits == its else "%d of %d notes" % (sum((Counter(hits) & Counter(its)).values()), sum(hits.values()))]
    if end != its_end:
        said.append("ends where the study does not" if its_end else "never ends")
    if starts != its_starts:
        said.append("%d sections for %d" % (len(its_starts), len(starts)))
    if meters[0] != its_meters[0]:
        said.append("another meter")
    return ", ".join(said)


def main():
    print("| Study | Large | Small | Bytes: study, large, small |\n|---|---|---|---|")
    for brief in sorted((HERE / "briefs").glob("*.md")):
        (path,) = (ROOT / "examples" / "xenakis-studies").glob(brief.stem + "-*.json")
        specs = [HERE / size / (brief.stem + ".json") for size in ("large", "small")]
        study = played(path)
        print("| %s | %s | %s | %s |" % (path.stem, *(compared(study, played(spec)) for spec in specs),
                                        ", ".join("{:,}".format(each.stat().st_size) for each in [path, *specs])))


if __name__ == "__main__":
    main()
