# SPDX-License-Identifier: Apache-2.0
"""Check the example engine against the Python evaluator, which shares no code with it.

    python3 check_midi.py <midi-engine> <ahead_and_live> <drums>

For every conformance case, and every spec in examples/, the MIDI file is read back, and each note compared with what
the case's document means. Exit status: 0 when all is right, 1 when it is not.
"""

import json
import math
import os
import re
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

from groovespec import hit_at, perform  # noqa: E402  (run_conformance puts it on the path)

TICKS = 3840  # to a whole note
LONGEST = 65536  # whole notes the engine plays
FINEST = 2**31  # and the parts of one it can count
MOST = 2**20  # pulses of a lane in one entry
VELOCITY = {0: 72, 1: 120, 2: 104, 3: 88}
MARKS = ("ppp", "pp", "p", "mp", "mf", "f", "ff", "fff")
DRUM = TICKS // 32  # how long a drum is held
WHEEL = Fraction(2, 8192)  # semitones to each step of the pitch wheel
SETUP = [(101, 0), (100, 0), (6, 2), (38, 0), (101, 127), (100, 127)]  # that it bends by 2 semitones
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
    """[(name, [(tick, (channel, number), velocity)], {meta type: [(tick, bytes)]}, end)], a track each. Under
    "sounds" the metas have [(tick, end, channel, pitch in semitones, velocity)], and under "programs" {channel: number}."""
    require(data[:8] == b"MThd\0\0\0\6", "no header")
    form, count, division = (int.from_bytes(data[i : i + 2], "big") for i in (8, 10, 12))
    require((form, division) == (1, TICKS // 4), "format %d, division %d" % (form, division))
    tracks, at = [], 14
    for _ in range(count):
        require(data[at : at + 4] == b"MTrk", "no track")
        end = at + 8 + int.from_bytes(data[at + 4 : at + 8], "big")
        at += 8
        tick, notes, meta, sounding = 0, [], {"sounds": [], "programs": {}}, Counter()
        wheel, controls, open_ = {}, {}, {}
        while at < end:
            wait, at = _length(data, at)
            tick += wait
            status = data[at]
            if status == 0xFF:
                kind = data[at + 1]
                size, at = _length(data, at + 2)
                meta.setdefault(kind, []).append((tick, data[at : at + size]))
                at += size
            elif status >> 4 == 0xC:
                require(tick == 0 and not notes and status != 0xC9, "a program at %d" % tick)
                meta["programs"][status % 16 + 1] = data[at + 1]
                at += 2
            elif status >> 4 == 0xB:
                require(tick == 0 and not notes and status != 0xB9, "a control at %d" % tick)
                controls.setdefault(status % 16 + 1, []).append((data[at + 1], data[at + 2]))
                at += 3
            elif status >> 4 == 0xE:
                channel = status % 16 + 1
                require(channel != 10 and not any(sounding[each] for each in sounding if each[0] == channel),
                        "a wheel turned while a note sounds, at %d" % tick)
                wheel[channel] = (data[at + 1] + 128 * data[at + 2] - 8192) * WHEEL
                at += 3
            else:
                require(status >> 4 in (8, 9), "status %x" % status)
                number, velocity = (status % 16 + 1, data[at + 1]), data[at + 2]
                at += 3
                if status >> 4 == 9:
                    notes.append((tick, number, velocity))
                    sounding[number] += 1
                    open_[number] = len(meta["sounds"])
                    meta["sounds"].append((tick, None, number[0], number[1] + wheel.get(number[0], 0), velocity))
                else:
                    require(sounding[number] > 0, "a note ends that did not start")
                    sounding[number] -= 1
                    began = meta["sounds"][open_[number]]
                    meta["sounds"][open_[number]] = (began[0], tick) + began[2:]
        require(set(controls) == set(meta["programs"]) and all(each == SETUP for each in controls.values()),
                "how far the wheel bends: %s" % controls)
        require(at == end and list(meta[0x2F]) == [(tick, b"")], "a track does not end")
        require(not +sounding, "a note never ends")
        tracks.append((meta[3][0][1].decode(), notes, meta, tick))
    require(at == len(data), "there is more after the last track")
    return tracks


# --- What a document means -------------------------------------------------


def tick_of(time):
    return math.floor(time * TICKS + Fraction(1, 2))


def sections_of(result):
    """[(lanes, start, length, meter, playing, laws)], where a grid gives the lanes `laws`; the times in whole notes."""
    if "passages" in result:
        return [
            (result["passages"][e["passage"]]["lanes"], Fraction(e["start"]), Fraction(e["length"]),
             result["passages"][e["passage"]].get("meter"), e.get("playing", 0), e.get("laws", {}))
            for e in result["arrangement"]
        ]
    meter = result.get("meter")
    unit = meter["bar"] * Fraction(meter["pulse"]) if meter else Fraction(1)
    return [(result["lanes"], Fraction(0), LOOPED * unit, meter, 0, {})]


def beyond(sections):
    """Whether the engine says that it cannot play this, though its declaration does not."""
    for lanes, start, length, *_ in sections:
        if start + length > LONGEST:
            return True
        parts = math.lcm(start.denominator, length.denominator)
        for lane in lanes.values():
            pulse = Fraction(lane["pulse"])
            if math.lcm(parts, pulse.denominator) > FINEST or math.ceil(length / pulse) > MOST:
                return True
    return False


def chooses(lane, kind):
    """Whether something gives the lane's hits a `voice` or a `pitch`: a statement, or a law that draws it."""
    return kind in lane or any(kind in law for law in lane.get("laws", []))


def note_number(name):
    return "C D EF G A B".index(name[0]) + ("#" in name) + 12 * (int(name[-1]) + 1)


def velocity_of(hit):
    if "dynamic" not in hit:
        return VELOCITY[hit["level"]]
    return (16, 30, 44, 58, 72, 86, 99, 112)[MARKS.index(hit["dynamic"])] + (0, 15, 10, 5)[hit["level"]]


def options_for(document, sections):
    """The options that give every voice and every tuned drum a note, and what they give:
    {(lane, voice, or None where it has none): (note, or None where it is guessed, whether tuned)}"""
    options, given = [], {}
    for name, declared in document["ensemble"]["lanes"].items():
        played = [lanes[name] for lanes, *_ in sections if name in lanes]
        tuned = any(chooses(lane, "pitch") for lane in played)
        if "origin" in declared.get("pitch", {}):  # the spec says which notes it plays
            voices = declared["voices"][:16] if any(chooses(lane, "voice") for lane in played) else []
            for voice in [None] + voices:
                given[name, voice] = (note_number(next((lane["origin"] for lane in played), "C4")), True)
            continue
        option = "--tuned" if tuned else "--note"
        if any(chooses(lane, "voice") for lane in played):
            for i, voice in enumerate(declared["voices"][:16]):
                given[name, voice] = (50 + i, tuned)
                options += [option, "%s.%s=%d" % (name, voice, 50 + i)]
            # Where a passage does not choose, the lane has its first.
            given[name, None] = given[name, declared["voices"][0]]
        else:
            given[name, None] = (50 if tuned else None, tuned)
            options += [option, name + "=50"] if tuned else []
    return options, given


def notes_of(sections, given):
    """{lane: [(tick, velocity, pitch in semitones, whether tuned, ticks to hold it if no other comes)]} in order"""
    notes = {}
    for lanes, start, length, _, playing, laws in sections:
        for name, lane in lanes.items():
            pulse = Fraction(lane["pulse"])
            found = notes.setdefault(name, [])
            for p in range(math.ceil(length / pulse)):
                hit = hit_at(lane, p, playing, laws.get(name))
                if hit is not None:
                    number, tuned = given[name, hit.get("voice")]
                    pitch = number and number + 12 * hit.get("pitch", 0) * Fraction(lane.get("pitchUnit", 1))
                    lasts = DRUM
                    if "length" in hit or "origin" in lane:
                        lasts = max(1, tick_of(min(Fraction(hit.get("length", lane["pulse"])), LONGEST)))
                    found.append((tick_of(start + p * pulse), velocity_of(hit), pitch, tuned, lasts, "length" in hit or "origin" in lane))
    return notes


def last_bar(left, unit):
    """(beats, unit) of the shortest bar MIDI can write that holds `left`, in the first unit that has it, from `unit` on."""
    units = [unit * 2**k for k in range(8) if k == 0 or unit * 2**k <= 64]
    bars = [(math.ceil(left * each), each) for each in units]
    return min((bar for bar in bars if bar[0] <= 255), key=lambda bar: Fraction(*bar))


def laid_out(sections):
    """What the engine makes of the sections: (the same, each from where the last bar of the one before ends;
    [(tick, beats, unit)] of the time signatures; [(section from 1, beats, unit, rest in whole notes)] where MIDI cannot
    write the last bar; the whole notes of rest after the last one)."""
    moved, told, rests, at, rest = [], [], [], Fraction(0), Fraction(0)

    def tell(time, *signature):
        if not told or told[-1][1:] != signature:
            told.append((tick_of(time), *signature))

    for number, (lanes, _, length, meter, *more) in enumerate(sections, 1):
        moved.append((lanes, at, length, meter, *more))
        rest = Fraction(0)
        pulse = Fraction(meter["pulse"]) if meter else None
        unit = pulse.denominator if meter else 0
        if meter and pulse.numerator == 1 and not unit & unit - 1 and unit <= 128 and meter["bar"] <= 255:
            bar = Fraction(meter["bar"], unit)
            left = length % bar
            if length >= bar:
                tell(at, meter["bar"], unit)
            if left:
                last = last_bar(left, unit)
                tell(at + length - left, *last)
                rest = Fraction(*last) - left
                if rest:
                    rests.append((number, *last, rest))
        at += length + rest
    return moved, told, rests, rest


# --- The checks ------------------------------------------------------------


def run(command, *arguments):
    return subprocess.run([command, *map(str, arguments)], capture_output=True, timeout=120)


def check_bars(meta, end, sections, signed, silence):
    """That the file has the bars it should and lasts as long. The tick at which the music ends."""
    signatures = [(tick, data[0], 2 ** data[1]) for tick, data in meta.get(0x58, [])]
    require(signatures == signed, "signatures %s, expected %s" % (signatures, signed))
    over = sections[-1][1] + sections[-1][2]
    require(end == tick_of(over + silence), "ends at %d" % end)
    return tick_of(over)


RESTS = re.compile(r"entry (\d+), '[^']+', ends with a bar of (\d+)/(\d+) and a rest of (\d+/\d+) of a whole note")


def told_of(said):
    """What the engine says of rests, as `laid_out` gives them."""
    return [(int(n), int(beats), int(unit), Fraction(rest)) for n, beats, unit, rest in RESTS.findall(said)]


def check_last_bars(engine, scratch):
    """Entries that end within a bar, by hand: what the engine writes, and that it moves nothing but what follows a rest."""
    spec, out = scratch / "bars.json", scratch / "bars.mid"

    def written(meter, *lengths):
        """Each length as (pulses, pulse). The signatures, what is said of rests, the ticks of the hits, and the end."""
        lanes = {"p%d" % i: {"pulse": pulse} for i, (_, pulse) in enumerate(lengths)}
        spec.write_text(json.dumps({
            "schemaVersion": 2, "meter": meter, "ensemble": {"lanes": lanes},
            "passages": {"on_" + name: {"statements": [{"play": {"lane": name, "pattern": {"residue": [1, [0]]}}}]}
                         for name in lanes},
            "arrangement": [{"passage": "on_" + name, "pulses": pulses, "of": name}
                            for name, (pulses, _) in zip(lanes, lengths)]}))
        ran = run(engine, spec, out)
        require(ran.returncode == 0, "%s: %s" % (lengths, ran))
        (_, _, meta, end), *tracks = read_midi(out.read_bytes())
        return ([(tick, data[0], 2 ** data[1]) for tick, data in meta[0x58]], told_of(ran.stdout.decode()),
                [[tick for tick, *_ in notes] for _, notes, *_ in tracks], end)

    whole = TICKS
    signed, rests, _, end = written("4/4", (3, "1/2"), (15, "1/8"), (1, "1/2"), (1, "1/1"))
    require(signed == [(0, 4, 4), (whole, 2, 4), (3 * whole // 2, 4, 4), (5 * whole // 2, 7, 8),
                       (27 * whole // 8, 2, 4), (31 * whole // 8, 4, 4)], "bars that MIDI can write: %s" % signed)
    require(rests == [] and end == 39 * whole // 8, "rests that nothing needs: %s, %d" % (rests, end))
    # 2/3 is no bar of MIDI's: 43/64 is, with a rest of 1/192, which is 20 ticks. The first has a whole bar before it.
    signed, rests, hits, end = written("4/4", (5, "1/3"), (1, "1/1"), (2, "1/3"))
    require(signed == [(0, 4, 4), (whole, 43, 64), (whole + 2580, 4, 4), (2 * whole + 2580, 43, 64)], "a rest: %s" % signed)
    require(rests == [(1, 43, 64, Fraction(1, 192)), (3, 43, 64, Fraction(1, 192))], "rests told: %s" % rests)
    require(hits == [[0, 1280, 2560, 3840, 5120], [whole + 2580], [2 * whole + 2580, 2 * whole + 3860]], "hits: %s" % hits)
    require(end == 2 * whole + 2 * 2580, "a rest at the end: %d" % end)
    # A bar has at most 255 beats, so what is left may have a unit that says it, and still not be written.
    signed, rests, _, _ = written({"pulse": "1/1", "groups": [6]}, (321, "1/64"), (1, "6/1"))
    require(signed == [(0, 161, 32), (whole * 161 // 32, 6, 1)], "too many beats: %s" % signed)
    require(rests == [(1, 161, 32, Fraction(1, 64))], "too many beats: %s" % rests)
    # What fills a whole bar is one.
    signed, rests, _, _ = written("4/4", (2, "1/1"), (127, "3/381"))
    require((signed, rests) == ([(0, 4, 4)], []), "whole bars: %s, %s" % (signed, rests))
    signed, rests, _, _ = written("4/4", (199, "1/200"), (1, "1/1"))
    require((signed, rests) == ([(0, 4, 4)], [(1, 4, 4, Fraction(1, 200))]), "a rest up to the bar: %s, %s" % (signed, rests))


# What is left of a bar after so many of Akea's triplet eighths, and what the engine makes of it: a bar, and a rest.
AKEA_LEFT = {37: (3, 32, "1/96"), 38: (11, 64, "1/192"), 39: (1, 4, 0), 40: (11, 32, "1/96"), 41: (27, 64, "1/192"), 42: (2, 4, 0),
             43: (19, 32, "1/96"), 44: (43, 64, "1/192"), 45: (3, 4, 0), 46: (27, 32, "1/96"), 47: (59, 64, "1/192"), 48: None}


def check_akea(engine, scratch):
    """The study of Akea without the rest that its spec has. Its strings then walk 44 notes of 1/12, which leave 2/3 of a
    whole note, and here they walk every number that fills the fourth bar. What follows must start on a bar, and be what it is."""
    study = ROOT / "examples/xenakis-studies/17-akea-scale-and-rest.json"
    _, *asked = read_midi(study.with_suffix(".mid").read_bytes())
    second, whole = 37 * TICKS // 16, TICKS
    third = second + 15 * whole // 4  # where the file beside the spec has it

    def one(count):
        document = json.loads(study.read_bytes())
        entry, (play, _) = document["arrangement"][1], document["passages"]["rest"]["statements"]
        require((entry["length"], play["play"]["lane"]) == ("15/4", "strings"), "the study is not as this test knows it")
        entry["length"], play["play"]["pattern"] = "%d/12" % count, {"residue": [1, [0]]}
        spec, out = scratch / ("akea-%d.json" % count), scratch / ("akea-%d.mid" % count)
        spec.write_text(json.dumps(document))
        ran = run(engine, spec, out)
        require(ran.returncode == 0, "akea, %d: %s" % (count, ran))
        (_, _, meta, _), *tracks = read_midi(out.read_bytes())
        *bar, rest = AKEA_LEFT[count] or (4, 4, 0)
        start = second + tick_of(3 + Fraction(*bar))
        signed = [(0, 4, 4), (2 * whole, 5, 16), (second, 4, 4)]
        signed += [(second + 3 * whole, *bar), (start, 4, 4)] if AKEA_LEFT[count] else []
        signed += [(start + 6 * whole, 15, 16), (start + 111 * whole // 16, 4, 4)]
        signatures = [(tick, data[0], 2 ** data[1]) for tick, data in meta[0x58]]
        require(signatures == signed, "akea, %d: signatures %s, expected %s" % (count, signatures, signed))
        require(told_of(ran.stdout.decode()) == ([(2, *bar, Fraction(rest))] if rest else []), "akea, %d: %s" % (count, ran))
        markers = [tick for tick, _ in meta[6]]
        require(markers == [0, second, start, start + 6 * whole, start + 111 * whole // 16], "akea, %d: %s" % (count, markers))
        for (name, notes, *_), (_, before, *_) in zip(tracks, asked, strict=True):
            walked = [note for note in notes if second <= note[0] < start]
            require([note[0] for note in walked] == [second + whole * i // 12 for i in range(count if name == "strings" else 0)],
                    "akea, %d: the walk of %s" % (count, name))
            require(walked[:44] == [note for note in before if second <= note[0] < third][:count], "akea, %d: notes of the walk" % count)
            require([note for note in notes if note[0] < second] == [note for note in before if note[0] < second],
                    "akea, %d: before the walk" % count)
            require([(tick - start, *more) for tick, *more in notes if tick >= start]
                    == [(tick - third, *more) for tick, *more in before if tick >= third], "akea, %d: after the walk" % count)

    with ThreadPoolExecutor(max_workers=os.cpu_count()) as pool:
        list(pool.map(one, AKEA_LEFT))


def check_case(engine, declaration, case, scratch):
    """What became of the case: "played", "changed" where a lane changed as it played, "thinned" where a grid gave an entry
    a law, "refused" or "beyond"."""
    spec, out, live = (scratch / (case["case"] + end) for end in (".json", ".mid", ".live.mid"))
    text = document_bytes(case)
    spec.write_bytes(text)
    result = perform(text, declaration)
    sections = None if "refused" in result else sections_of(result)
    options = [] if "refused" in result or "passages" in result else (
        ["--bars" if "meter" in result else "--whole-notes", LOOPED])
    chosen, given = options_for(json.loads(text), sections) if sections and not beyond(sections) else ([], {})
    options += chosen
    ran = run(engine, spec, out, *options)
    if sections is None or beyond(sections):
        require(ran.returncode == 1 and ran.stderr and not out.exists(), "not refused: %s" % ran)
        return "refused" if sections is None else "beyond"
    require(ran.returncode == 0 and not ran.stderr, "refused: %s" % ran)
    said = ran.stdout.decode()
    ran = run(engine, spec, live, *options, "--live")
    require(ran.returncode == 0, "refused live: %s" % ran)
    require(out.read_bytes() == live.read_bytes(), "ahead and live differ")

    (_, none, meta, end), *tracks = read_midi(out.read_bytes())
    sections, signed, rests, silence = laid_out(sections)
    end = check_bars(meta, end, sections, signed, silence)
    require(told_of(said) == rests, "rests %s, expected %s" % (told_of(said), rests))
    markers = [(tick, data.decode()) for tick, data in meta.get(6, [])]
    names = [entry["passage"] for entry in result.get("arrangement", [])]
    marked = [(tick_of(at), "%s %d of %d" % (name, names[: i + 1].count(name), names.count(name)))
              for i, (name, (_, at, *_)) in enumerate(zip(names, sections))]
    require(markers == marked, "markers %s, expected %s" % (markers, marked))
    want = notes_of(sections, given)
    require(not none, "notes on the first track")
    require([t[0] for t in tracks] == list(want), "tracks %s" % [t[0] for t in tracks[1:]])
    for name, notes, _, _ in tracks:
        guessed = given[name, None][0] is None
        sounds = [t for t in tracks if t[0] == name][0][2]["sounds"]
        require(len(sounds) == len(want[name]), "%s: %d notes, expected %d" % (name, len(sounds), len(want[name])))
        for i, (sound, meant) in enumerate(zip(sounds, want[name])):
            tick, stops, channel, pitch, velocity = sound
            require((tick, velocity, channel != 10) == (meant[0], meant[1], meant[3]), "%s: %s, expected %s" % (name, sound, meant))
            # The nearest place of the wheel, which halves can round to either side of.
            require(guessed or abs(pitch - meant[2]) <= WHEEL * Fraction(5001, 10000), "%s: %s, expected %s" % (name, sound, meant))
            until = tick + meant[4]
            if meant[5]:  # the piece's end ends a note, though not a drum
                until = max(tick, min(until, end))
            if i + 1 < len(sounds):
                until = min(until, sounds[i + 1][0])
            require(stops == until, "%s: %s ends at %s, expected %d" % (name, sound, stops, until))
        require(not guessed or len({number for _, number, _ in notes}) <= 1, "%s has several notes" % name)
    require(meta[0x51] == [(0, (500000).to_bytes(3, "big"))], "tempo %s" % meta[0x51])
    changes = any(Fraction(change["at"]) < length for lanes, _, length, *_ in sections
                  for lane in lanes.values() for change in lane.get("then", []))
    return "thinned" if any(laws for *_, laws in sections) else "changed" if changes else "played"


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


DEMO = json.loads((ROOT / "examples/pieces/two-sounds.json").read_text(encoding="utf-8"))
SOUNDS = {"schemaVersion": 4,
          "ensemble": {"lanes": {
              "hat": {"pulse": "1/4", "voices": ["shut", "open", "half"]},
              "drum": {"pulse": "1/4", "voices": ["soft", "hard"], "pitch": {"unit": "1/12 octave", "range": [-9, 9]}}}},
          "statements": [{"play": {"lane": "hat", "pattern": {"residue": [1, [0]]}}},
                         {"play": {"lane": "drum", "pattern": {"residue": [1, [0]]}}}]}


def check_voices(engine, scratch):
    """The demo and what may be said of voices and tuned lanes."""
    spec, out = scratch / "voices.json", scratch / "voices.mid"

    def written(document, *options):
        spec.write_text(json.dumps(document))
        ran = run(engine, spec, out, *options)
        require(ran.returncode == 0, "%s: %s" % (options, ran))
        return ran.stdout.decode(), {t[0]: t[1] for t in read_midi(out.read_bytes())[1:]}

    said, tracks = written(DEMO, "--tuned", "bass=36")
    numbers = {name: {number for _, number, _ in notes} for name, notes in tracks.items()}
    require(numbers == {
        "kick": {(10, 36)}, "snare": {(10, 38)}, "hat": {(10, 42), (10, 44), (10, 46)},
        "toms": {(10, 45), (10, 47), (10, 50)}, "bass": {(1, 31), (1, 34), (1, 36), (1, 39), (1, 43)}},
        "the demo's notes: %s" % numbers)
    for line in ("kick = 36", "hat.closed = 42", "hat.open = 46", "toms.high = 50", "bass = 36 at step 0, on channel 1"):
        require(line in said.splitlines(), "%s is not told: %s" % (line, said))

    # Drums alone: the same hits.
    plain = json.loads(json.dumps(DEMO))
    for passage in plain["passages"].values():
        passage["statements"] = [s for s in passage["statements"] if "voice" not in s and "pitch" not in s]
    _, alone = written(plain)
    hits = [{name: [(tick, velocity) for tick, _, velocity in notes] for name, notes in each.items()}
            for each in (tracks, alone)]
    require(hits[0] == hits[1], "the demo without its choosing statements has other hits")
    require(all(len({number for _, number, _ in notes}) == 1 for notes in alone.values()), "one note a lane")

    def with_(*statements):
        return {**SOUNDS, "statements": SOUNDS["statements"] + list(statements)}

    hat = {"voice": {"lane": "hat", "cycle": ["shut", "open"]}}
    half = {"voice": {"lane": "hat", "cycle": ["shut", "half"]}}
    tuned = {"pitch": {"lane": "drum", "cycle": [0, 9, -9]}}
    hard = {"voice": {"lane": "drum", "cycle": ["soft", "hard"]}}
    _, tracks = written(with_(hat), "--note", "hat=60")
    require([n for _, n, _ in tracks["hat"][:2]] == [(10, 60), (10, 46)], "a lane's note is its first voice's")
    _, tracks = written(with_(half), "--note", "hat.half=61")
    require([n for _, n, _ in tracks["hat"][:2]] == [(10, 42), (10, 61)], "a note for one voice")
    _, tracks = written(with_(tuned, hard), "--tuned", "drum=40", "--tuned", "drum.hard=60")
    require([n for _, n, _ in tracks["drum"][:4]] == [(1, 40), (2, 69), (1, 31), (2, 60)],
            "a channel for each voice that is tuned")

    def turns(lane, *voices):
        return {"schemaVersion": 4,
                "ensemble": {"lanes": {lane: {"pulse": "1/4", "voices": list(voices)}}},
                "statements": [{"play": {"lane": lane, "pattern": {"residue": [1, [0]]}}},
                               {"voice": {"lane": lane, "cycle": list(voices)}}]}

    # A voice has the drum of its own name, wherever it is in the list.
    for lane, notes in (("toms", {"high": 50, "mid": 47, "low": 45}), ("hat", {"open": 46, "closed": 42, "pedal": 44}),
                        ("conga", {"low": 64, "mute": 62, "open": 63}), ("bongo", {"low": 61, "high": 60})):
        for names in (list(notes), list(notes)[::-1]):
            _, tracks = written(turns(lane, *names))
            require([n for _, (_, n), _ in tracks[lane][:len(names)]] == [notes[v] for v in names],
                    "the notes of %s %s" % (lane, names))
    # The first has the lane's note where its name is no drum, and a note that is given comes before a guess.
    _, tracks = written(turns("toms", "floor", "high"))
    require([n for _, (_, n), _ in tracks["toms"][:2]] == [45, 50], "a first voice whose name is no drum")
    _, tracks = written(turns("toms", "high", "low"), "--note", "toms=60")
    require([n for _, (_, n), _ in tracks["toms"][:2]] == [60, 45], "a lane's note comes before the voice's name")
    clash = turns("toms", "floor", "low")
    for document, options, says in (
        (with_(half), [], "--note hat.half=N"),
        # Everything that is missing is told at once.
        (with_(half, tuned), [], "--note hat.half=N"),
        (with_(half, tuned), [], "--tuned drum=N"),
        (with_(half), ["--note", "hat.hafl=61"], "--note hat.half=N"),
        (with_(half), ["--note", "hat.hafl=61"], "hat.hafl"),
        (with_(half), ["--note", "hat.half=61", "--note", "hat.none=40"], "hat.none"),
        (clash, [], "'low' of lane 'toms' would have note 45, which 'floor' has"),
        (with_(hat), ["--note", "hat.none=40"], "hat.none"),
        (with_(tuned), [], "--tuned drum=N"),
        (with_(tuned, hard), ["--tuned", "drum=40"], "--tuned drum.hard=N"),
        (with_(tuned), ["--note", "drum=40"], "--tuned drum=N"),
        (with_(hat), ["--tuned", "hat=40"], "--note hat.shut=N"),
        (with_(tuned), ["--tuned", "drum=128"], "0 to 127"),
        (with_(tuned), ["--tuned", "drum=8"], "beyond"),
        (with_(tuned), ["--tuned", "drum=119"], "beyond"),
        (with_(tuned), ["--tuned", "drum=40", "--tuned", "bass=36"], "bass"),
    ):
        spec.write_text(json.dumps(document))
        out.unlink(missing_ok=True)
        ran = run(engine, spec, out, *options)
        require(ran.returncode == 2 and says in ran.stderr.decode() and not out.exists(), "%s: %s" % (options, ran))


def check_notes(engine, scratch):
    """Lanes that play notes: quarter tones, dynamics and accents, channels, and what may not be said of them."""
    spec, out = scratch / "notes.json", scratch / "notes.mid"

    def ran_with(document, *options):
        spec.write_text(json.dumps(document))
        out.unlink(missing_ok=True)
        return run(engine, spec, out, *options)

    def lane_of(**more):
        return {"pulse": "1/4", "pitch": {"unit": "1/24 octave", "origin": "C3", "range": [-24, 24]}, **more}

    def piece(lanes, *statements):
        plays = [{"play": {"lane": lane, "pattern": {"residue": [1, [0]]}, "accent": {"residue": [2, [1]]}}} for lane in lanes]
        return {"schemaVersion": 6, "ensemble": {"lanes": lanes}, "statements": plays + list(statements)}

    cello = piece({"cello": lane_of(dynamics=list(MARKS), lengths=["1/8", "1/1"])},
                  {"pitch": {"lane": "cello", "cycle": [0, 0, 1, 1, -1, -1]}},
                  {"length": {"lane": "cello", "cycle": ["1/8", "1/8", "1/1"]}},
                  {"dynamic": {"lane": "cello", "cycle": [mark for mark in MARKS for _ in range(2)]}})
    ran = ran_with(cello, "--whole-notes", "4")
    require(ran.returncode == 0 and "cello = C3 at step 0, on channel 1" in ran.stdout.decode().splitlines(), "%s" % ran)
    meta = read_midi(out.read_bytes())[1][2]
    require(meta["programs"] == {1: 42}, "a cello sounds as %s" % meta["programs"])
    sounds = meta["sounds"]
    require([s[3] for s in sounds[:6]] == [48, 48, 48.5, 48.5, 47.5, 47.5], "quarter tones: %s" % sounds[:6])
    require([s[1] - s[0] for s in sounds[:3]] == [480, 480, 960], "an eighth, and a whole note cut by the next: %s" % sounds[:3])
    loud = [s[4] for s in sounds[:16]]
    require(all(a < b for a, b in zip(loud[::2], loud[1::2])), "an accent is louder than none on one mark, fff too: %s" % loud)
    require(loud[::2] == sorted(set(loud[::2])) and loud[1::2] == sorted(set(loud[1::2])) and loud[-1] <= 127, "a louder mark is louder: %s" % loud)
    for option in ("--tuned", "--note"):
        ran = ran_with(cello, option, "cello=48")
        require(ran.returncode == 2 and b"plays notes" in ran.stderr and not out.exists(), "%s" % ran)
    # MIDI has fifteen channels beside the drums'.
    many = {"n%d" % i: lane_of() for i in range(15)}
    ran = ran_with(piece(many))
    require(ran.returncode == 0, "fifteen lanes of notes: %s" % ran)
    channels = [set(s[2] for s in t[2]["sounds"]) for t in read_midi(out.read_bytes())[1:]]
    require(sorted(c for each in channels for c in each) == [c for c in range(1, 17) if c != 10], "their channels: %s" % channels)
    ran = ran_with(piece({**many, "n15": lane_of()}))
    require(ran.returncode == 2 and b"15" in ran.stderr and not out.exists(), "sixteen lanes of notes: %s" % ran)
    # What the engine cannot write is refused: a note above MIDI's.
    high = piece({"flute": lane_of(pitch={"unit": "1/12 octave", "origin": "G9", "range": [0, 1]})})
    ran = ran_with(high)
    require(ran.returncode == 1 and b"flute" in ran.stderr and not out.exists(), "a note beyond MIDI's: %s" % ran)
    # A tuned drum bends too.
    drum = piece({"tom": {"pulse": "1/4", "pitch": {"unit": "1/24 octave", "range": [-9, 9]}}}, {"pitch": {"lane": "tom", "cycle": [0, 3, -3]}})
    ran = ran_with(drum, "--tuned", "tom=40")
    require(ran.returncode == 0, "%s" % ran)
    require([s[3] for s in read_midi(out.read_bytes())[1][2]["sounds"][:3]] == [40, 41.5, 38.5], "a drum tuned by quarter tones")


def check_seed(engine, scratch):
    """`--seed` plays the spec as it would be with that seed, ahead and live, and does not stand in for one."""
    path = ROOT / "examples/specs/chance.json"
    document = json.loads(path.read_text(encoding="utf-8"))
    spec, out = scratch / "seed.json", scratch / "seed.mid"

    def written(*options, **changed):
        spec.write_text(json.dumps({**document, **changed}))
        ran = run(engine, spec, out, *options)
        require(ran.returncode == 0, "%s: %s" % (options, ran))
        return out.read_bytes()

    require(written("--seed", 8) == written(seed=8) == written("--seed", 8, "--live"), "--seed 8 is not seed 8")
    require(written("--seed", 8) != written(), "--seed changes nothing")
    drawn = ROOT / "examples/specs/drawn.json"
    ran = run(engine, drawn, out, "--tuned", "bass=36", "--bars", 8)
    require(ran.returncode == 0, "voices and steps that are drawn: %s" % ran)
    tracks = {t[0]: t[1] for t in read_midi(out.read_bytes())[1:]}
    lanes = perform(drawn.read_bytes())["lanes"]
    for name, kind, notes in (("hat", "voice", {"closed": (10, 42), "pedal": (10, 44), "open": (10, 46)}),
                              ("bass", "pitch", {-2: (1, 34), 0: (1, 36), 3: (1, 39)})):
        hits = [hit for hit in (hit_at(lanes[name], p) for p in range(8 * 16)) if hit]
        require([n for _, n, _ in tracks[name]] == [notes[hit[kind]] for hit in hits], "the notes of %s" % name)
        require({hit[kind] for hit in hits} == set(notes), "%s does not vary" % name)

    del document["seed"]
    spec.write_text(json.dumps(document))
    ran = run(engine, spec, out, "--seed", 8)
    require(ran.returncode == 1 and b"seed" in ran.stderr, "a law without a seed: %s" % ran)


def check_again(engine, scratch):
    """The piece by chance: its groove is drawn anew each time it plays, and with `repeat` it is not, ahead and live alike."""
    text = (ROOT / "examples/pieces/by-chance.json").read_text(encoding="utf-8")
    spec, out, live = (scratch / ("again" + end) for end in (".json", ".mid", ".live.mid"))
    bar = tick_of(Fraction(1))
    first = {}
    for word in ("redraw", "repeat"):
        spec.write_text(text.replace('"redraw"', '"%s"' % word), encoding="utf-8")
        for path, options in ((out, []), (live, ["--live"])):
            ran = run(engine, spec, path, "--tuned", "bass=36", *options)
            require(ran.returncode == 0, "the piece by chance: %s" % ran)
        require(out.read_bytes() == live.read_bytes(), "ahead and live differ with %s" % word)
        tracks = read_midi(out.read_bytes())[1:]
        for name, notes in ((t[0], t[1]) for t in tracks):
            # The groove is the first seven bars of every eight.
            times = [[(tick - 8 * n * bar, *rest) for tick, *rest in notes if 8 * n * bar <= tick < (8 * n + 7) * bar] for n in range(4)]
            require(all(times), "%s is silent" % name)
            require(all(each == times[0] for each in times) == (word == "repeat"), "%s with %s" % (name, word))
            require(first.setdefault(name, times[0]) == times[0], "%s: the first time is the same with both words" % name)


def check_two_chords(engine, scratch):
    """The piece with its weights given by sieve, and its sieves counted from notes, is the piece of version 8 that has
    each step's weight counted out by hand, lane by lane."""
    document = json.loads((ROOT / "examples/pieces/two-chords.json").read_text(encoding="utf-8"))
    white, chords = {0, 2, 4, 5, 7, 9, 11}, {"on_c": {0, 4, 7}, "on_d": {2, 5, 9}}  # above any C
    lanes = {"flute": (2, range(-5, 13), 6), "cello": (4, range(-4, 16), 12)}  # step 0 above a C, the steps, a chord's weight
    for name, passage in document["passages"].items():
        for law in (statement["law"] for statement in passage["statements"] if "law" in statement):
            above, steps, weight = lanes[law["lane"]]
            del law["from"], law["origin"]
            law["pitch"] = {str(step): weight if (step + above) % 12 in chords[name] else 1 for step in steps if (step + above) % 12 in white}
    document["schemaVersion"] = 8
    spec, out = scratch / "two-chords.json", scratch / "two-chords.mid"
    spec.write_text(json.dumps(document))
    ran = run(engine, spec, out, "--bpm", "84")
    require(ran.returncode == 0, "two chords written out: %s" % ran)
    require(out.read_bytes() == (ROOT / "examples/pieces/two-chords.mid").read_bytes(), "two chords written out is another piece")


def check_drums(drums, scratch):
    """The engine for drums alone: it plays the pieces that have one sound to a lane, and refuses the demo."""
    for name in ("club", "phasing", "polymetric"):
        path = ROOT / "examples/pieces" / (name + ".json")
        result = perform(path.read_bytes())
        hits = 0
        for lanes, _, length, *_ in sections_of(result):
            for lane in lanes.values():
                pulses = length / Fraction(lane["pulse"]) if "passages" in result else 64
                hits += sum(hit_at(lane, p) is not None for p in range(math.ceil(pulses)))
        ran = run(drums, path)
        require(ran.returncode == 0 and ran.stdout.decode().rstrip().endswith(": %d hits" % hits), "%s: %s" % (name, ran))
    # Entries that start between two samples: 1/7 of a whole note is 13714 and a bit.
    sevenths = scratch / "sevenths.json"
    sevenths.write_text(json.dumps({
        "schemaVersion": 2, "ensemble": {"lanes": {"a": {"pulse": "1/7"}}},
        "passages": {"A": {"statements": [{"play": {"lane": "a", "pattern": {"residue": [1, [0]]}}}]}},
        "arrangement": [{"passage": "A", "pulses": n, "of": "a"} for n in (1, 2, 5, 11)]}))
    ran = run(drums, sevenths)
    require(ran.returncode == 0 and ran.stdout.decode().rstrip().endswith(": 19 hits"), "sevenths: %s" % ran)
    ran = run(drums, ROOT / "examples/pieces/two-sounds.json")
    require(ran.returncode == 1 and "voices" in ran.stdout.decode() and "tuned" in ran.stdout.decode(), "%s" % ran)


def check_separate(engine, scratch):
    """Drums taken off the drums' channel, to be instruments of their own."""
    spec, out = scratch / "separate.json", scratch / "separate.mid"
    hits = {"residue": [1, [0]]}
    lanes = {"kick": {"pulse": "1/4"}, "woodblock": {"pulse": "1/4"}, "flute": {"pulse": "1/4", "pitch": {"unit": "1/12 octave", "origin": "C4", "range": [0, 1]}},
             "congas": {"pulse": "1/4", "voices": ["open", "low", "mute"]}, "gong": {"pulse": "1/4"}}
    document = {"schemaVersion": 6, "ensemble": {"lanes": lanes},
                "statements": [{"play": {"lane": lane, "pattern": hits}} for lane in lanes] + [{"voice": {"lane": "congas", "cycle": ["open", "low"]}}]}

    def ran_with(document, *options):
        spec.write_text(json.dumps(document))
        out.unlink(missing_ok=True)
        return run(engine, spec, out, *options)

    def written(*options):
        ran = ran_with(document, "--whole-notes", "1", *options)
        require(ran.returncode == 0, "%s: %s" % (options, ran))
        tracks = {name: ([n[:2] for n in notes], meta["programs"]) for name, notes, meta, _ in read_midi(out.read_bytes())[1:]}
        return tracks, ran.stdout.decode().splitlines()

    def beats(channel, *numbers):
        return [(i * TICKS // 4, (channel, numbers[i % len(numbers)])) for i in range(4)]

    before, _ = written()
    require([track for track, (_, programs) in before.items() if programs] == ["flute"], "drums share a channel unless told: %s" % before)
    # The lanes of notes keep the channels they have without it, and the others are not touched.
    tracks, said = written("--separate", "woodblock", "--separate", "congas=12", "--separate", "gong")
    require(list(tracks) == list(before) and all(tracks[each] == before[each] for each in ("kick", "flute")), "the others: %s" % tracks)
    require(tracks["woodblock"] == (beats(2, 76), {2: 115}), "a wood block: %s" % (tracks["woodblock"],))
    require(tracks["congas"] == (beats(3, 63, 64), {3: 11}), "one channel for a lane's voices, and sound 12 is written as 11: %s" % (tracks["congas"],))
    require(tracks["gong"] == (beats(4, 76), {4: 118}), "a drum with no sound of its own: %s" % (tracks["gong"],))
    for line in ("woodblock = 76, on channel 2 with sound 116", "congas.low = 64, on channel 3 with sound 12", "kick = 36"):
        require(line in said, "%s is not told: %s" % (line, said))
    require(not any("tell them apart" in line for line in said), "note 76 on two channels is no clash: %s" % said)
    # A voice has a track too, and the lane keeps the rest of its notes, if any are left.
    tracks, said = written("--separate", "congas.low")
    require(list(tracks) == ["kick", "woodblock", "flute", "congas", "congas.low", "gong"], "%s" % list(tracks))
    require((tracks["congas"], tracks["congas.low"]) == ((beats(10, 63)[::2], {}), ([(960, (2, 64)), (2880, (2, 64))], {2: 117})), "%s" % tracks)
    tracks, _ = written("--separate", "congas.low", "--separate", "congas")
    require((tracks["congas"][1], tracks["congas.low"][1]) == ({2: 117}, {3: 117}), "a lane and one of its voices: %s" % tracks)
    tracks, _ = written("--separate", "congas.low", "--separate", "congas.open=1", "--separate", "congas.mute")
    require([each for each in tracks if each[:6] == "congas"] == ["congas.open", "congas.low"], "no empty track is left: %s" % list(tracks))
    require(tracks["congas.open"][1] == {2: 0}, "the first sound there is: %s" % tracks)
    live = ran_with(document, "--whole-notes", "1", "--separate", "congas.low"), out.read_bytes()
    ran_with(document, "--whole-notes", "1", "--separate", "congas.low", "--live")
    require(live[1] == out.read_bytes(), "it is the same when played live")
    for options, says in ((["cowbell"], "cowbell"), (["congas.slap"], "congas.slap"), (["flute"], "a channel of its own"), (["kick=0"], "1 to 128"),
                          (["kick=129"], "1 to 128"), (["kick="], "1 to 128"), (["=5"], "--separate"), ([], "--separate")):
        ran = ran_with(document, "--separate", *options)
        require(ran.returncode == 2 and says in ran.stderr.decode() and not out.exists(), "%s: %s" % (options, ran))
    many = {"d%d" % i: {"pulse": "1/4"} for i in range(16)}
    piece = {"schemaVersion": 6, "ensemble": {"lanes": many}, "statements": [{"play": {"lane": lane, "pattern": hits}} for lane in many]}
    each = [option for lane in many for option in ("--separate", lane)]
    require(ran_with(piece, *each[:-2]).returncode == 0, "fifteen drums on channels of their own")
    ran = ran_with(piece, *each)
    require(ran.returncode == 2 and b"15" in ran.stderr and not out.exists(), "sixteen: %s" % ran)


def check_options(engine, scratch):
    spec, out = scratch / "kit.json", scratch / "kit.mid"
    spec.write_text(json.dumps(KIT))

    def written(*options):
        ran = run(engine, spec, out, *options)
        require(ran.returncode == 0, "%s: %s" % (options, ran))
        return ran.stdout.decode(), read_midi(out.read_bytes())

    said, tracks = written()
    require([t[1][0][1] for t in tracks[1:]] == [(10, n) for n in NUMBERS], "notes %s" % [t[1][0][1] for t in tracks[1:]])
    require(tracks[0][3] == 16 * TICKS, "16 whole notes by default")
    for name, number in zip(KIT["ensemble"]["lanes"], NUMBERS):
        require("%s = %d" % (name, number) in said, "%s is not told: %s" % (name, said))
    lines = said.splitlines()
    require("d = 76 (neither its name nor a stratum says which drum it is)" in lines, said)
    require("note 36 plays kick and a: use --note to tell them apart" in lines, said)
    require("note 42 plays hat_closed and c: use --note to tell them apart" in lines, said)
    said, _ = written("--note", "d=36", "--note", "a=36", "--note", "kick=36", "--note", "b=40", "--note", "c=41")
    require("tell them apart" not in said and "d = 36" in said.splitlines(), "notes that were asked for: %s" % said)
    _, tracks = written("--bpm", "90", "--whole-notes", "2", "--note", "d=60", "--note", "kick=35")
    require(tracks[0][2][0x51][0][1] == round(60e6 / 90).to_bytes(3, "big"), "tempo")
    require(tracks[0][3] == 2 * TICKS, "two whole notes")
    require((tracks[1][1][0][1], tracks[-1][1][0][1]) == ((10, 35), (10, 60)), "the notes asked for")

    check_voices(engine, scratch)
    check_notes(engine, scratch)
    check_separate(engine, scratch)
    check_seed(engine, scratch)

    # The place of what is wrong comes straight after the file's name, so that an editor can go to it.
    bad = scratch / "bad.json"
    bad.write_bytes(b'{"schemaVersion": 1, "ensemble": {"lanes": {}},\n "statements": [], "x": 1}')
    ran = run(engine, bad, out)
    require(ran.returncode == 1 and ran.stderr.decode().splitlines() == ["%s:2:25: key not allowed: x" % bad], "%s" % ran)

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
        ([spec, out, "--seed", "-1"], "--seed"),
        ([spec, out, "--seed", "9007199254740992"], "--seed"),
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
    engine, ahead_and_live, drums = (str(Path(p).resolve()) for p in sys.argv[1:4])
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
            check_again(engine, scratch)
            check_two_chords(engine, scratch)
            check_last_bars(engine, scratch)
            check_akea(engine, scratch)
            check_drums(drums, scratch)
        except Wrong as error:
            wrong.append("FAIL options: %s" % error)
        played = became.get("played", []) + became.get("changed", []) + became.get("thinned", [])
        for i in range(0, len(played), 50):  # a command line has a greatest length on Windows
            ran = run(ahead_and_live, *played[i : i + 50])
            if ran.returncode != 0:
                wrong.append("FAIL ahead_and_live: %s" % ran.stdout.decode())
    counts = {outcome: len(names) for outcome, names in sorted(became.items())}
    if min(counts.get(outcome, 0) for outcome in ("played", "changed", "thinned", "refused", "beyond")) == 0:
        wrong.append("FAIL: a check that nothing reached: %s" % counts)
    print("\n".join(wrong[:20]))
    print("check_midi: %s, %d wrong" % (counts, len(wrong)))
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main())
