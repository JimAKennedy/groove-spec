# SPDX-License-Identifier: Apache-2.0
"""Check the example engine against the Python evaluator, which shares no code with it.

    python3 check_midi.py <midi-engine> <ahead_and_live>

For every conformance case, and every spec in examples/, the MIDI file is read back, and each note compared with what
the case's document means. Exit status: 0 when all is right, 1 when it is not.
"""

import json
import math
import os
import subprocess
import sys
import tempfile
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "tools"))

from run_conformance import CASES, README, document_bytes, example_cases  # noqa: E402
from run_conformance import load_case, readme_cases  # noqa: E402

from groovespec import heard, perform  # noqa: E402  (run_conformance puts it on the path)

TICKS = 3840  # to a whole note
LONGEST = 65536  # whole notes the engine plays
FINEST = 2**31  # and the parts of one it can count
MOST = 2**20  # pulses of a lane in one entry
VELOCITY = {0: 72, 1: 120, 2: 104, 3: 88}
LOOPED = 4  # bars, or whole notes, to write of a piece that loops


class Wrong(Exception):
    pass


def require(right, message):
    if not right:
        raise Wrong(message)


# --- Reading a MIDI file --------------------------------------------------


def _length(data, at):
    value = 0
    while True:
        byte = data[at]
        at += 1
        value = value << 7 | byte & 127
        if byte < 128:
            return value, at


def read_midi(data):
    """[(name, [(tick, number, velocity)], {meta type: [(tick, bytes)]}, end)], a track each."""
    require(data[:8] == b"MThd\0\0\0\6", "no header")
    form, count, division = (int.from_bytes(data[i : i + 2], "big") for i in (8, 10, 12))
    require((form, division) == (1, TICKS // 4), "format %d, division %d" % (form, division))
    tracks, at = [], 14
    for _ in range(count):
        require(data[at : at + 4] == b"MTrk", "no track")
        end = at + 8 + int.from_bytes(data[at + 4 : at + 8], "big")
        at += 8
        tick, notes, meta, sounding = 0, [], {}, Counter()
        while at < end:
            wait, at = _length(data, at)
            tick += wait
            status = data[at]
            if status == 0xFF:
                kind = data[at + 1]
                size, at = _length(data, at + 2)
                meta.setdefault(kind, []).append((tick, data[at : at + size]))
                at += size
            else:
                require(status in (0x99, 0x89), "status %x" % status)
                number, velocity = data[at + 1], data[at + 2]
                at += 3
                if status == 0x99:
                    notes.append((tick, number, velocity))
                    sounding[number] += 1
                else:
                    require(sounding[number] > 0, "a note ends that did not start")
                    sounding[number] -= 1
        require(at == end and list(meta[0x2F]) == [(tick, b"")], "a track does not end")
        require(not +sounding, "a note never ends")
        tracks.append((meta[3][0][1].decode(), notes, meta, tick))
    require(at == len(data), "there is more after the last track")
    return tracks


# --- What a document means -------------------------------------------------


def tick_of(time):
    return math.floor(time * TICKS + Fraction(1, 2))


def sections_of(result):
    """[(lanes, start, length, meter)] in whole notes."""
    if "passages" in result:
        return [
            (result["passages"][e["passage"]]["lanes"], Fraction(e["start"]), Fraction(e["length"]),
             result["passages"][e["passage"]].get("meter"))
            for e in result["arrangement"]
        ]
    meter = result.get("meter")
    unit = meter["bar"] * Fraction(meter["pulse"]) if meter else Fraction(1)
    return [(result["lanes"], Fraction(0), LOOPED * unit, meter)]


def beyond(sections):
    """Whether the engine says that it cannot play this, though its declaration does not."""
    for lanes, start, length, _ in sections:
        if start + length > LONGEST:
            return True
        parts = math.lcm(start.denominator, length.denominator)
        for lane in lanes.values():
            pulse = Fraction(lane["pulse"])
            if math.lcm(parts, pulse.denominator) > FINEST or math.ceil(length / pulse) > MOST:
                return True
    return False


def notes_of(sections):
    """{lane: sorted [(tick, velocity)]}"""
    notes = {}
    for lanes, start, length, _ in sections:
        for name, lane in lanes.items():
            pulse = Fraction(lane["pulse"])
            found = notes.setdefault(name, [])
            for p in range(math.ceil(length / pulse)):
                level = heard(lane, p)
                if level is not None:
                    found.append((tick_of(start + p * pulse), VELOCITY[level]))
    return {name: sorted(found) for name, found in notes.items()}


def signatures_of(sections):
    """[(tick, beats, unit)] of the meters MIDI can write, where they change."""
    told, last = [], None
    for _, start, _, meter in sections:
        if meter is None:
            continue
        pulse = Fraction(meter["pulse"])
        unit = pulse.denominator
        if pulse.numerator != 1 or unit & unit - 1 or unit > 128 or meter["bar"] > 255:
            continue
        if last != (meter["bar"], unit):
            last = (meter["bar"], unit)
            told.append((tick_of(start),) + last)
    return told


# --- The checks ------------------------------------------------------------


def run(command, *arguments):
    return subprocess.run([command, *map(str, arguments)], capture_output=True, timeout=120)


def check_case(engine, declaration, case, scratch):
    """What became of the case: "played", "refused" or "beyond"."""
    spec, out, live = (scratch / (case["case"] + end) for end in (".json", ".mid", ".live.mid"))
    text = document_bytes(case)
    spec.write_bytes(text)
    result = perform(text, declaration)
    sections = None if "refused" in result else sections_of(result)
    options = [] if "refused" in result or "passages" in result else (
        ["--bars" if "meter" in result else "--whole-notes", LOOPED])
    ran = run(engine, spec, out, *options)
    if sections is None or beyond(sections):
        require(ran.returncode == 1 and ran.stderr and not out.exists(), "not refused: %s" % ran)
        return "refused" if sections is None else "beyond"
    require(ran.returncode == 0 and not ran.stderr, "refused: %s" % ran)
    ran = run(engine, spec, live, *options, "--live")
    require(ran.returncode == 0, "refused live: %s" % ran)
    require(out.read_bytes() == live.read_bytes(), "ahead and live differ")

    (_, none, meta, end), *tracks = read_midi(out.read_bytes())
    want = notes_of(sections)
    require(not none, "notes on the first track")
    require([t[0] for t in tracks] == list(want), "tracks %s" % [t[0] for t in tracks[1:]])
    for name, notes, _, _ in tracks:
        got = sorted((tick, velocity) for tick, _, velocity in notes)
        require(got == want[name], "%s: %s, expected %s" % (name, got[:20], want[name][:20]))
        require(len({number for _, number, _ in notes}) <= 1, "%s has several notes" % name)
    require(meta[0x51] == [(0, (500000).to_bytes(3, "big"))], "tempo %s" % meta[0x51])
    signatures = [(tick, data[0], 2 ** data[1]) for tick, data in meta.get(0x58, [])]
    require(signatures == signatures_of(sections), "signatures %s" % signatures)
    require(end == tick_of(sections[-1][1] + sections[-1][2]), "ends at %d" % end)
    return "played"


KIT = {
    "schemaVersion": 1,
    "ensemble": {"lanes": {name: dict({"pulse": "1/4"}, **more) for name, more in {
        "kick": {}, "SnareTop": {}, "hat_closed": {}, "open-hat": {}, "ride": {}, "crash": {},
        "toms": {}, "clap": {}, "bell": {}, "a": {"stratum": "low"}, "b": {"stratum": "mid"},
        "c": {"stratum": "high"}, "d": {}}.items()}},
}
KIT["statements"] = [{"play": {"lane": lane, "pattern": {"euclid": [1, 1]}}}
                     for lane in KIT["ensemble"]["lanes"]]
NUMBERS = [36, 38, 42, 46, 51, 49, 45, 39, 56, 36, 38, 42, 76]


def check_options(engine, scratch):
    spec, out = scratch / "kit.json", scratch / "kit.mid"
    spec.write_text(json.dumps(KIT))

    def written(*options):
        ran = run(engine, spec, out, *options)
        require(ran.returncode == 0, "%s: %s" % (options, ran))
        return ran.stdout.decode(), read_midi(out.read_bytes())

    said, tracks = written()
    require([t[1][0][1] for t in tracks[1:]] == NUMBERS, "notes %s" % [t[1][0][1] for t in tracks[1:]])
    require(tracks[0][3] == 16 * TICKS, "16 whole notes by default")
    for name, number in zip(KIT["ensemble"]["lanes"], NUMBERS):
        require("%s = %d" % (name, number) in said, "%s is not told: %s" % (name, said))
    _, tracks = written("--bpm", "90", "--whole-notes", "2", "--note", "d=60", "--note", "kick=35")
    require(tracks[0][2][0x51][0][1] == round(60e6 / 90).to_bytes(3, "big"), "tempo")
    require(tracks[0][3] == 2 * TICKS, "two whole notes")
    require((tracks[1][1][0][1], tracks[-1][1][0][1]) == (35, 60), "the notes asked for")

    piece = scratch / "piece.json"
    piece.write_text(json.dumps({
        "schemaVersion": 2, "meter": "4/4", "ensemble": {"lanes": {"kick": {"pulse": "1/4"}}},
        "passages": {"A": {"statements": [{"play": {"lane": "kick", "pattern": {"euclid": [1, 4]}}}]}},
        "arrangement": [{"passage": "A", "bars": 2}]}))
    for arguments, says in (
        ([], "usage"),
        ([spec], "needs"),
        ([spec, out, out], "too many"),
        ([scratch / "absent.json", out], "cannot read"),
        ([spec, scratch / "absent" / "out.mid"], "cannot write"),
        ([spec, out, "--loud"], "--loud"),
        ([spec, out, "--bpm"], "--bpm"),
        ([spec, out, "--bpm", "3"], "--bpm"),
        ([spec, out, "--bpm", "fast"], "--bpm"),
        ([spec, out, "--whole-notes", "0"], "--whole-notes"),
        ([spec, out, "--bars", "4"], "no meter"),
        ([piece, out, "--bars", "4"], "its own length"),
        ([spec, out, "--note", "kick"], "--note"),
        ([spec, out, "--note", "kick=128"], "--note"),
        ([spec, out, "--note", "cowbell=56"], "cowbell"),
    ):
        ran = run(engine, *arguments)
        require(ran.returncode == 2 and says in ran.stderr.decode(), "%s: %s" % (arguments, ran))


def main():
    engine, ahead_and_live = (str(Path(p).resolve()) for p in sys.argv[1:3])
    declaration = run(engine, "--capabilities").stdout
    cases = [load_case(path.read_bytes(), path.stem) for path in sorted(CASES.glob("*.json"))]
    cases += readme_cases(README.read_text(encoding="utf-8"))[0] + example_cases()
    wrong, became = [], {}
    with tempfile.TemporaryDirectory() as name:
        scratch = Path(name)

        def one(case):
            try:
                return check_case(engine, declaration, case, scratch)
            except Wrong as error:
                return error

        with ThreadPoolExecutor(max_workers=os.cpu_count()) as pool:
            for case, outcome in zip(cases, pool.map(one, cases)):
                if isinstance(outcome, Wrong):
                    wrong.append("FAIL %s: %s" % (case["case"], outcome))
                else:
                    became.setdefault(outcome, []).append(str(scratch / (case["case"] + ".json")))
        try:
            check_options(engine, scratch)
        except Wrong as error:
            wrong.append("FAIL options: %s" % error)
        played = became.get("played", [])
        for i in range(0, len(played), 50):  # a command line has a greatest length on Windows
            ran = run(ahead_and_live, *played[i : i + 50])
            if ran.returncode != 0:
                wrong.append("FAIL ahead_and_live: %s" % ran.stdout.decode())
    counts = {outcome: len(names) for outcome, names in sorted(became.items())}
    if min(counts.get(outcome, 0) for outcome in ("played", "refused", "beyond")) == 0:
        wrong.append("FAIL: a check that nothing reached: %s" % counts)
    print("\n".join(wrong[:20]))
    print("check_midi: %s, %d wrong" % (counts, len(wrong)))
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main())
