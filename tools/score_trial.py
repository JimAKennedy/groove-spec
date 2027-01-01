#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Scores what models wrote in the trial of docs/plans/weights-by-sieve: score_trial.py KEY FOLDER

KEY says what a right answer plays: {"lanes": {name: {"origin": note, "range": [low, high]}},
"passages": {name: {note of the octave: weight, ...}}}. Lanes are in semitones, and a note
that is not listed is not to sound. FOLDER has the answers, as FORM/MODEL/RUN.txt, where FORM is
"long" for the rules of version 8 and "short" for those with the proposed forms.

An answer is {"patterns": {...}, "passages": {passage: {lane: {"from": ..., "pitch": ...}}}}. Each law
in it gets one verdict:

  right       every step has the weight of the key, or all of them in the same proportion
  turned      it would be right if all its notes were moved by the same interval
  notes       it plays a note the key does not have, or leaves one out
  weights     it plays the right notes with other weights
  refused     the rules the model was given do not allow it
  missing     the answer has no such law
  unreadable  the answer is not JSON of that shape, which is counted for each of its laws

The evaluator of this repository reads the version 8 forms. The proposed forms are turned into
those here, and nothing else knows them yet."""

import json
import math
import re
import sys
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "python"))

from groovespec import perform  # noqa: E402

VERDICTS = ("right", "weights", "notes", "turned", "refused", "missing", "unreadable")
LETTERS = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}


class Refused(Exception):
    """What the rules do not allow."""


def note(name):
    """Semitones above C0 of a note such as "F#3"."""
    match = re.fullmatch(r"([A-G])([#b]?)([0-9])", name) if isinstance(name, str) else None
    if not match:
        raise Refused("not a note: %r" % (name,))
    return LETTERS[match[1]] + {"": 0, "#": 1, "b": -1}[match[2]] + 12 * int(match[3])


def weights_of(lane, patterns, law):
    """{step: weight above 0} of a law of version 8, as the evaluator performs it."""
    document = {"schemaVersion": 8, "seed": 0, "patterns": patterns,
                "ensemble": {"lanes": {"x": {"pulse": "1/4", "pitch": {"unit": "1/12 octave", **lane}}}},
                "statements": [{"play": {"lane": "x", "pattern": {"residue": [1, [0]]}}}, {"law": {**law, "lane": "x"}}]}
    result = perform(json.dumps(document).encode())
    if "refused" in result:
        raise Refused(result["refused"][0])
    return {int(step): weight for step, weight in result["lanes"]["x"]["laws"][0]["pitch"].items()}


def steps_of(lane, patterns, source, origin):
    """The steps of the lane that a sieve has when it is counted from the note `origin`."""
    turned = {"rotate": [source, note(origin) - note(lane["origin"])]}
    return set(weights_of(lane, patterns, {"from": turned, "pitch": "any"}))


def favoured(lane, patterns, source, origin):
    """The same for an `in`, which may have none of the lane's steps."""
    turned = {"rotate": [source, note(origin) - note(lane["origin"])]}
    low, high = lane["range"]
    # Every step is a member of this, so a refusal is one of the sieve itself. Steps of the sieve are
    # then found as those that its complement does not have.
    weights_of(lane, patterns, {"from": {"union": [turned, {"residue": [1, [0]]}]}, "pitch": "any"})
    try:
        return set(range(low, high + 1)) - set(weights_of(lane, patterns, {"from": {"complement": turned}, "pitch": "any"}))
    except Refused:  # the complement has no step: the sieve has them all
        return set(range(low, high + 1))


def whole(value):
    return isinstance(value, int) and not isinstance(value, bool) and value >= 0


def performed(lane, patterns, law, form):
    """{step: weight above 0} of a law in the rules of `form`."""
    if not isinstance(law, dict):
        raise Refused("a law is an object")
    if set(law) - {"from", "pitch"} - ({"origin"} if form == "short" else set()) or "pitch" not in law:
        raise Refused("keys: %s" % sorted(law))
    pitch = law["pitch"]
    where = form == "short" and isinstance(pitch, dict) and "where" in pitch
    if "origin" in law:
        note(law["origin"])
        if "from" not in law and not where:
            raise Refused("an origin with nothing to count")
    origin = law.get("origin", lane["origin"])
    if not where:
        if "origin" in law:
            law = {"from": {"rotate": [law["from"], note(origin) - note(lane["origin"])]}, "pitch": pitch}
        return weights_of(lane, patterns, law)
    items = pitch["where"]
    if set(pitch) != {"where", "else"} or not whole(pitch["else"]) or not isinstance(items, list) or not items:
        raise Refused("where and else")
    low, high = lane["range"]
    steps = steps_of(lane, patterns, law["from"], origin) if "from" in law else set(range(low, high + 1))
    weights = dict.fromkeys(steps, pitch["else"])
    for item in reversed(items):  # the first that matches holds, so it is written last
        if not isinstance(item, dict) or not {"weight", "in"} <= set(item) <= {"weight", "in", "origin"} or not whole(item["weight"]):
            raise Refused("an item of where")
        for step in steps & favoured(lane, patterns, item["in"], item.get("origin", origin)):
            weights[step] = item["weight"]
    if not 0 < sum(weights.values()) < 2 ** 31:
        raise Refused("the sum of the weights")
    return {step: weight for step, weight in weights.items() if weight}


def reduced(weights):
    by = math.gcd(*weights.values()) or 1
    return {step: weight // by for step, weight in weights.items()}


def wanted(lane, notes, moved=0):
    """What the key asks of a lane, or the same with every note moved."""
    octave = {(note(name + "4") + moved) % 12: weight for name, weight in notes.items()}
    low, high = lane["range"]
    first = note(lane["origin"])
    return reduced({k: octave[(first + k) % 12] for k in range(low, high + 1) if (first + k) % 12 in octave})


def verdict(lane, notes, patterns, law, form):
    try:
        got = reduced(performed(lane, patterns, law, form))
    except Refused:
        return "refused"
    if got == wanted(lane, notes):
        return "right"
    if any(got == wanted(lane, notes, moved) for moved in range(1, 12)):
        return "turned"
    return "weights" if set(got) == set(wanted(lane, notes)) else "notes"


def read(text):
    """The object in an answer: the last block of code if there is one, else from the first brace to the last."""
    blocks = re.findall(r"```[a-zA-Z]*\n(.*?)```", text, re.S)
    written = blocks[-1] if blocks else text[text.find("{"):text.rfind("}") + 1]
    answer = json.loads(written)
    if not isinstance(answer, dict) or not isinstance(answer.get("patterns", {}), dict) or not isinstance(answer.get("passages"), dict):
        raise ValueError("not an answer")
    return answer


def score(key, text, form):
    """{(passage, lane): verdict} for one answer."""
    laws = [(passage, lane) for passage in key["passages"] for lane in key["lanes"]]
    try:
        answer = read(text)
    except ValueError:
        return dict.fromkeys(laws, "unreadable")
    out = {}
    for passage, lane in laws:
        given = answer["passages"].get(passage)
        if not isinstance(given, dict) or lane not in given:
            out[passage, lane] = "missing"
        else:
            out[passage, lane] = verdict(key["lanes"][lane], key["passages"][passage], answer.get("patterns", {}), given[lane], form)
    return out


def main(key_file, folder):
    key = json.loads(Path(key_file).read_text(encoding="utf-8"))
    print("| Form | Model | Runs | Laws | Right | Runs all right | Weights | Notes | Turned | Refused | Missing | Unreadable | Right in each run |")
    print("|" + "---|" * 13)
    lanes = {}
    for form in ("long", "short"):
        for model in sorted(p for p in (Path(folder) / form).glob("*") if p.is_dir()):
            runs = [score(key, run.read_text(encoding="utf-8"), form) for run in sorted(model.glob("*.txt"))]
            count = Counter(v for run in runs for v in run.values())
            right = [sum(v == "right" for v in run.values()) for run in runs]
            perfect = sum(set(run.values()) == {"right"} for run in runs)
            cells = [form, model.name, len(runs), sum(map(len, runs)), count["right"], perfect, *(count[v] for v in VERDICTS[1:]), ", ".join(map(str, right))]
            print("| " + " | ".join(map(str, cells)) + " |")
            for lane in key["lanes"]:
                lanes[form, model.name, lane] = (sum(run[p, lane] == "right" for run in runs for p in key["passages"]), len(runs) * len(key["passages"]))
    print("\nRight by lane:")
    for (form, model, lane), (right, of) in lanes.items():
        print("  %s, %s, %s: %d of %d" % (form, model, lane, right, of))


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(*sys.argv[1:])
