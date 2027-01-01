# SPDX-License-Identifier: Apache-2.0
"""Check that every MIDI file in examples/ is what the example engine makes of the spec beside it.

    python3 check_files.py <midi-engine> [--write]

With --write the files are made where they are. Exit status: 0 when all is right, 1 when it is not.
"""

import json
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

EXAMPLES = Path(__file__).resolve().parents[2]
# Quarter notes a minute, by folder and then by what a file's name starts with, most often a number. A spec holds no tempo.
TEMPOS = {
    "pieces": {84: "two-chords"},
    "ancient-greek-and-byzantine": {80: "01 02 03 04 05 06", 120: "07 08 09 10"},
    "ancient-greek-and-byzantine-as-modes": {80: "01 02 03 04 05 06", 120: "07 08 09 10"},
    "xenakis-studies": {60: "10 11 12", 80: "05 18", 84: "06 17", 90: "03 16 19 26", 96: "07", 104: "02", 110: "27 29", 152: "13"},
}


def notes_for(name, lanes):
    """The notes of the drums that no name tells, as the folder's README gives them."""
    if name.startswith("02-achorripsis"):
        return {"percussion": 76}
    if name.startswith("10-persephassa"):
        return {lane: dict(zip("ABCDEF", (36, 41, 45, 48, 61, 76)))[lane[0]] for lane in lanes}
    if name.startswith("11-linaia"):
        return {"%s.%s" % (lane, voice): 36 + 4 * i + j for i, lane in enumerate(lanes)
                for j, voice in enumerate(lanes[lane]["voices"])}
    if name.startswith("12-horos"):
        return {"%s.%s" % (lane, voice): 39 + i for i, lane in enumerate(lanes) for voice in lanes[lane]["voices"]}
    if name.startswith("13-psappha"):
        return {"b1": 60, "b2": 63, "b3": 64}
    return {}


LENGTHS = {"05-ata-from-its-classes": 3, "11-linaia-agon-odds": 32, "12-horos-automaton": 2}  # whole notes, of those that loop


def options_of(spec):
    options = ["--bpm", next(bpm for bpm, files in TEMPOS[spec.parent.name].items() if spec.name.startswith(tuple(files.split())))]
    for lane, note in notes_for(spec.stem, json.loads(spec.read_text(encoding="utf-8"))["ensemble"]["lanes"]).items():
        options += ["--note", "%s=%d" % (lane, note)]
    if spec.stem in LENGTHS:
        options += ["--whole-notes", LENGTHS[spec.stem]]
    return list(map(str, options))


def main():
    engine, write = str(Path(sys.argv[1]).resolve()), sys.argv[2:] == ["--write"]
    files = sorted(EXAMPLES.glob("*/*.mid"))

    def one(made):
        spec = made.with_suffix(".json")
        with tempfile.TemporaryDirectory() as scratch:
            out = made if write else Path(scratch) / "out.mid"
            ran = subprocess.run([engine, str(spec), str(out), *options_of(spec)], capture_output=True, timeout=120)
            if ran.returncode != 0:
                return "FAIL %s: %s" % (made.relative_to(EXAMPLES), ran.stderr.decode())
            if out.read_bytes() != made.read_bytes():
                return "FAIL %s is not what the engine makes now: use --write" % made.relative_to(EXAMPLES)
        return None

    with ThreadPoolExecutor() as pool:
        wrong = [fault for fault in pool.map(one, files) if fault]
    if not files:
        wrong.append("FAIL: there are no files")
    print("\n".join(wrong + ["check_files: %d files, %d wrong" % (len(files), len(wrong))]))
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main())
