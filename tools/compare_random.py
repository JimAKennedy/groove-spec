# SPDX-License-Identifier: Apache-2.0
"""Compare `groovespec json` with the Python evaluator over random specs, most of them good
and the rest broken by a change or a few.

    python3 tools/compare_random.py <path to groovespec> [--seed N] [--count N] [--only I]

The two share no code. The seed is printed first and comes from the clock unless given, so each
run looks at new specs, and a difference is printed with what makes its spec again. A period or an
amount of work that is beyond the library's own limit is not a difference (section 4.3 of the
language design), and such specs are counted and passed over. A spec whose entries have `times`, or
whose laws give their weights by pattern, or whose sieves count from a note, is also played written out,
with each section an entry, each step with its weight and each sieve turned, which must give the same. What a pattern contains is worked out here for that, by
neither evaluator.

Exit status: 0 when every spec agrees, 1 when one does not or the specs were not varied enough
to mean anything, 2 for wrong use.
"""

import argparse
import collections
import fractions
import json
import multiprocessing
import os
import random
import signal
import subprocess
import sys
import tempfile
import time
from pathlib import Path

from compare_command import compare  # which puts the evaluator on the path
from groovespec import perform

COUNT = 12000
SECONDS = 20  # for one spec, which takes a few hundredths of one
OWN_LIMITS = ("period-too-long", "too-much-work")  # an evaluator's, and not the language's
KINDS = ("malformed", "unsupported", "invalid-argument", "unknown-name", "circular-name",
         "passage-length", "missing-capability")
PULSES = ("1/16", "1/16", "1/8", "1/12", "2/32", "3/16", "1/4")
OPERATORS = ("euclid", "residue", "cells", "fixed", "union", "intersect", "complement", "rotate", "ref", "moduli")
PROCESSES = ("break", "construction", "reduction", "phase-shift-lock")
LENGTHS = ("1/16", "1/8", "3/16", "1/4", "1/2", "1/1", "2/1")  # reduced, as a law's keys are
MARKS = ("ppp", "pp", "p", "mp", "mf", "f", "ff", "fff")
RESERVED = ("role", "relation", "section", "require", "prefer", "lock")
# What a value is changed to when a spec is broken. None is large: Python has no limits of its own.
ODD = (None, True, -1, 0, 1, 2, 3, 1.5, "", "x", "1/16", "4/4", "1/0", [], [0], [1, 1], {}, {"bars": 1},
       {"ref": "p0"}, {"euclid": [3, 8]}, {"meter": "bar"})
KEYS = ("colour", "lane", "lanes", "pattern", "accent", "meter", "bars", "pulses", "of", "span", "type",
        "statements", "passages", "arrangement", "patterns", "comment", "title", "style", "law",
        "voices", "voice", "cycle", "where", "use", "in", "else", "seed", "keep", "loop", "again", "laws", "maxVoices", "pitch", "unit", "range", "units", "articulation", "template", "archetype", "steps", "euclid",
        "origin", "from", "like", "notes", "lengths", "dynamics", "length", "dynamic", "moduli", "then", "at", "maxChanges", "to", "grid", "movingKeep", "times", "weight")


def moduli_of(pattern, patterns, depth=0):
    """The moduli of the formula `pattern` gives, or fewer where names go round."""
    found = set()
    if not isinstance(pattern, dict) or depth > 20:
        return found
    for op, given in pattern.items():
        if op == "residue":
            found.add(given[0])
        elif op == "ref":
            found |= moduli_of(patterns.get(given), patterns, depth + 1)
        elif op == "moduli":
            changes = {int(key): value for key, value in given[1].items()}
            found |= {changes.get(n, n) for n in moduli_of(given[0], patterns, depth + 1)}
        elif op in ("union", "intersect", "complement", "rotate"):
            for part in given if isinstance(given, list) else [given]:
                found |= moduli_of(part, patterns, depth + 1)
    return found


def semitones(note):
    """How far `note` is above C0."""
    return {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}[note[0]] + {"#": 1, "b": -1}.get(note[1], 0) + 12 * int(note[-1])


def units_above(lane, note):
    """How many of its units the lane's origin is above `note`, which may be no whole number. `lane` is its `pitch`."""
    return fractions.Fraction(semitones(lane["origin"]) - semitones(note), 12) / fractions.Fraction(lane["unit"].split()[0])


def bjorklund(k, n):
    """`euclid [k, n]`, a list of n numbers, 1 where it has an onset."""
    leading, rest = [[1] for _ in range(k)], [[0] for _ in range(n - k)]
    while k and len(rest) > 1:
        pairs = min(len(leading), len(rest))
        leading, rest = [a + b for a, b in zip(leading, rest)], leading[pairs:] or rest[pairs:]
    return sum(leading + rest, [])


def changed_moduli(pattern, changes, drops, patterns):
    """`pattern` without names, each modulus of it that `changes` has made the one it gives."""
    (op, given), = [(key, value) for key, value in pattern.items() if key != "steps"]
    if op == "ref":
        return changed_moduli(patterns[given], changes, drops, patterns)
    if op == "moduli":
        own = {int(key): value for key, value in given[1].items()}
        return changed_moduli(changed_moduli(given[0], own, given[2:] == ["drop"], patterns), changes, drops, patterns)
    if op == "residue":
        n = changes.get(given[0], given[0])
        return {op: [n, sorted({each % n for each in given[1] if each < n or not drops})]}
    if op in ("union", "intersect"):
        return {op: [changed_moduli(part, changes, drops, patterns) for part in given]}
    if op == "complement":
        return {op: changed_moduli(given, changes, drops, patterns)}
    if op == "rotate":
        return {op: [changed_moduli(given[0], changes, drops, patterns), given[1]]}
    return pattern


def contains(pattern, number):
    """Whether `pattern`, which has neither names nor changes of moduli, has `number` in it."""
    (op, given), = [(key, value) for key, value in pattern.items() if key != "steps"]
    if op == "euclid":
        return bjorklund(*given)[number % given[1]] == 1
    if op == "residue":
        return number % given[0] in given[1]
    if op == "cells":
        return number % sum(given) in [sum(given[:i]) for i in range(len(given))]
    if op == "fixed":
        return number % pattern["steps"] in given
    if op == "complement":
        return not contains(given, number)
    if op == "rotate":
        return contains(given[0], number - given[1])
    return (any if op == "union" else all)(contains(part, number) for part in given)


class Writer:
    """Writes one spec, and perhaps an engine's declaration, from a random.Random."""

    def __init__(self, r):
        self.r = r
        self.version = r.choice((1, 2, 3, 4, 4, 5, 5, 6, 6, 6, 7, 7, 7, 8, 8, 9, 9, 9, 9, 9))
        self.passages = []
        self.patterns = {}  # those written so far
        self.known = None  # the names written so far, while they are being written
        self.names = ["p%d" % i for i in range(r.randrange(4))]
        self.lanes = r.sample(["kick", "snare", "hat", "toms"], r.randint(1, 4))
        self.voices = {lane: r.sample(("low", "mid", "high", "open", "p0"), r.randint(1, 4))
                       for lane in self.lanes if self.version >= 4 and self.chance(50)}
        self.tunings = {lane: (r.choice(("1/12", "2/24", "1/24", "3/2")), -r.randint(0, 4), r.randint(0, 4))
                        for lane in self.lanes if self.version >= 4 and self.chance(50)}
        if self.version >= 6:  # wider, so that a scale has members
            self.tunings = {lane: (r.choice(("1/12", "1/24", "1/31", "3/2")), -r.randint(0, 24), r.randint(0, 24))
                            for lane in self.tunings}
        self.lists = {key: {lane: r.sample(some, r.randint(1, 4)) for lane in self.lanes if self.version >= 6 and self.chance(40)}
                      for key, some in (("length", LENGTHS), ("dynamic", MARKS))}
        self.origins = {lane: r.choice("ABCDEFG") + r.choice(("", "", "#", "b")) + str(r.randint(0, 9) if self.chance(30) else 3)
                        for lane in self.tunings if self.version >= 6 and self.chance(60)}

    def chance(self, percent):
        return self.r.random() * 100 < percent

    def odd(self):
        """A value of its own, since a later change may alter it."""
        return json.loads(json.dumps(self.r.choice(ODD)))

    def leaf(self):
        r = self.r
        kind = r.choice(("euclid", "euclid", "residue", "residue", "cells", "fixed", "ref"))
        n = r.choice((1, 2, 3, 4, 5, 6, 7, 8, 8, 12, 16, 16, 16, 24))
        if kind == "ref" and self.names:
            known = self.names if self.known is None or self.chance(15) else self.known  # so that few go round
            if known:
                return {"ref": r.choice(known) if self.chance(99) else "nowhere"}
            kind = "euclid"
        if kind == "residue":
            return {"residue": [n, r.sample(range(n + self.chance(1)), r.randint(1, min(n, 4)))]}
        if kind == "cells":
            return {"cells": [r.randint(1, 5) for _ in range(r.randint(1, 5))]}
        if kind == "fixed":
            return {"fixed": r.sample(range(n), r.randint(0, min(n, 6))), "steps": n}
        return {"euclid": [r.randint(0, n + self.chance(1)), n]}

    def pattern(self, level=1):
        """An expression; one in a hundred of the deepest is a level too deep."""
        r = self.r
        if level > 4 or (level == 4 and not self.chance(1)) or self.chance(35 + 15 * level):
            return self.leaf()
        if self.version >= 7 and self.chance(30) or self.chance(0.2):
            return self.changed(self.pattern(level + 1))
        op = r.choice(("union", "intersect", "complement", "rotate"))
        if op == "complement":
            return {op: self.pattern(level + 1)}
        if op == "rotate":
            return {op: [self.pattern(level + 1), r.randint(-20, 20)]}
        return {op: [self.pattern(level + 1) for _ in range(r.randint(1, 3))]}

    def changed(self, pattern):
        """`pattern` with some of its moduli made others."""
        r = self.r
        there = sorted(moduli_of(pattern, self.patterns))
        if not there and self.chance(98):
            return pattern
        some = r.sample(there, r.randint(1, len(there))) if there else [8]
        changes = {str(n if self.chance(99.5) else n + 1): r.choice((1, 2, 3, 4, 5, 6, 7, 9, 11, 13)) if self.chance(99.5) else 0
                   for n in some}
        return {"moduli": [pattern, changes] + r.choice(([], [], ["wrap"], ["drop"], ["drop"]))}

    def counted_from(self, lane, sieve=True):
        """An `origin` for a sieve of the lane, or nothing."""
        r = self.r
        if not self.chance((45 if lane in self.origins else 0.5) if self.version >= 9 and sieve else 0.2):
            return {}
        notes = ["ABCDEFG"[i] + sign + str(octave) for i in range(7) for sign in ("", "#", "b") for octave in range(1, 9)]
        if lane in self.origins and self.chance(98):
            pitch = {"unit": self.tunings[lane][0], "origin": self.origins[lane]}
            notes = [note for note in notes if units_above(pitch, note).denominator == 1] or notes
        return {"origin": r.choice(notes)}

    def then(self, key, one, metered, more=dict):
        """What a statement changes to: a `key` from each of a few bars on, and `more` beside it."""
        r = self.r
        if not self.chance(35 if self.version >= 7 and metered else 0.2):
            return {}
        bars = sorted(r.sample(range(1, 13), r.randint(1, 3)))
        if self.chance(1):
            r.shuffle(bars)
        return {"then": [self.shuffled({"at": bar, key: one(), **more()}) for bar in bars]}

    def meter(self):
        r = self.r
        form = r.randrange(3)
        if form == 0:
            return r.choice(("4/4", "3/4", "6/8"))
        if form == 1:
            return {"groups": [r.randint(1, 4) for _ in range(r.randint(1, 4))], "pulse": r.choice(PULSES)}
        levels = [{"name": "bar", "pattern": {"residue": [r.choice((2, 3, 4, 8, 16)), [0]]}}]
        for name in r.sample(("half", "beat", "phrase"), r.randint(0, 2)):
            levels.insert(r.randint(0, len(levels)), {"name": name, "pattern": self.leaf()})
        return {"pulse": r.choice(PULSES), "levels": levels}

    def accent_item(self, metered):
        if self.version >= 2 and self.chance(30 if metered else 1):
            return {"meter": self.r.choice(("bar", "bar", "bar", "beat", "beat", "half"))}
        return self.pattern(2)

    def play(self, lane, metered):
        play = {"lane": lane, "pattern": self.pattern()}
        if self.chance(40):
            play["accent"] = self.accent_item(metered)
            if self.version >= 2 and self.chance(50):
                play["accent"] = [self.accent_item(metered) for _ in range(self.r.randint(1, 3))]
        again = play["pattern"]  # which it may turn, as a piece would
        play.update(self.then("pattern", lambda: self.changed(again) if self.chance(50) else self.pattern(), metered))
        return {"play": self.shuffled(play)}

    def voice(self, lane, metered):
        names = self.voices[lane]
        return self.choice("voice", lane, metered, lambda: self.r.choice(names) if self.chance(99.7) else "nobody")

    def pitch(self, lane, metered):
        _, low, high = self.tunings[lane]
        if self.scaled():
            made = self.choice("pitch", lane, metered, lambda: self.member(lane))
            made["pitch"]["from"] = self.scale()
            made["pitch"].update(self.then("from", self.scale, metered, lambda: self.counted_from(lane)))
            made["pitch"].update(self.counted_from(lane))
            made["pitch"] = self.shuffled(made["pitch"])
            return made
        return self.choice("pitch", lane, metered, lambda: self.r.randint(low, high) if self.chance(99.7) else high + 1)

    def listed(self, kind, lane, metered):
        names = self.lists[kind][lane]
        return self.choice(kind, lane, metered, lambda: self.r.choice(names) if self.chance(99.7) else "1/3")

    def scaled(self):
        return self.chance(50 if self.version >= 6 else 0.2)

    def scale(self):
        """A pattern, most often a sieve with a member in most ranges."""
        r = self.r
        if self.chance(30):
            return self.pattern()
        if self.version >= 7 and self.chance(25):
            return self.changed(self.scale())
        moduli = [r.choice((2, 3, 5, 7, 8, 11, 13)) for _ in range(r.randint(1, 3))]
        parts = [{"residue": [n, r.sample(range(n), r.randint(1, max(1, n // 3)))]} for n in moduli]
        return parts[0] if len(parts) == 1 else {r.choice(("union", "union", "union", "intersect")): parts}

    def member(self, lane):
        """The number of a member that most scales have in the lane's range."""
        _, low, high = self.tunings[lane]
        return self.r.randint(-(-low // 10), high // 10) if self.chance(98) else self.r.randint(low, high)

    def choice(self, key, lane, metered, one):
        r = self.r
        if self.chance(50):
            return {key: self.shuffled({"lane": lane, "cycle": [one() for _ in range(r.randint(1, 7))]})}
        places = [self.shuffled({"use": one(), "in": self.accent_item(metered)}) for _ in range(r.randint(1, 3))]
        return {key: self.shuffled({"lane": lane, "where": places, "else": one()})}

    def law(self, lane, metered, in_passage):
        r = self.r
        q = r.choice((1, 2, 3, 4, 8, 100, 2147483647))
        law = {"lane": lane, "keep": "%d/%d" % (r.randint(0, q), q)}
        if self.chance(50):
            law["in"] = self.accent_item(metered)
        if self.chance(35 if self.version >= 7 and metered else 0.2):
            start = r.choice((0, 0, 1, 2, 5, 2**40 if self.chance(5) else 3))
            law.update(to=self.a_chance(), span=[start, start + r.choice((1, 2, 3, 8, 100)) - self.chance(0.5)])
        return self.rest_of_law(law, metered, in_passage)

    def a_chance(self):
        q = self.r.choice((1, 2, 3, 4, 7, 8, 100, 2147483647))
        return "%d/%d" % (self.r.randint(0, q), q)

    def grid(self, spec):
        """A row for some of the lanes, most of which lose the laws of their passages that would stand beside a cell."""
        r = self.r

        def keeps(statement):
            law = statement.get("law")
            return isinstance(law, dict) and "keep" in law

        kept = set()
        for name, passage in spec["passages"].items():
            passage["statements"] = [s for s in passage["statements"] if not keeps(s) or self.chance(20)]
            kept |= {(name, s["law"].get("lane")) for s in passage["statements"] if keeps(s)}

        def cell(name, lane):
            if self.chance(25) or ((name, lane) in kept and self.chance(99)):
                return None
            return self.a_chance() if self.chance(50) else [self.a_chance(), self.a_chance()]

        rows = {lane: [cell(entry["passage"], lane) for entry in spec["arrangement"] for _ in range(entry.get("times", 1))]
                for lane in r.sample(self.lanes, r.randint(self.chance(95), len(self.lanes)))}
        return self.shuffled({"again": r.choice(("repeat", "redraw")), "keep": rows})

    def rest_of_law(self, law, metered, in_passage):
        r = self.r
        if self.chance(12 if metered else 0.2):
            law["loop"] = {"bars": r.choice((2, 4, 6, 8, 12, 48) if self.chance(90) else (1, 3, 7, 2**40, 2**59, 2**62))}
        if self.chance(99.7 if in_passage else 0.2):
            law["again"] = r.choice(("repeat", "redraw"))
        if self.version >= 6 and self.chance(30 if in_passage else 0.2):
            law["like"] = r.choice("ABC") if self.chance(20) else r.choice(self.passages or "A")
        if self.chance(0.5):
            law[r.choice(("keep", "voice", "pitch", "loop", "again"))] = self.odd()
        return {"law": self.shuffled(law)}

    def weights(self, kind, lane, metered, in_passage):
        """A law for the voices or the steps of a lane that has them."""
        r = self.r
        if kind == "voice":
            known = self.voices[lane]
        elif kind != "pitch":
            known = self.lists[kind][lane]
        else:
            known = [str(step) for step in range(self.tunings[lane][1], self.tunings[lane][2] + 1)]
        rest = {}
        if kind == "pitch" and self.scaled():
            rest["from"] = self.scale()
            rest.update(self.then("from", self.scale, metered, lambda: self.counted_from(lane)))
            known = sorted({str(self.member(lane)) for _ in range(6)})
        if kind == "pitch":
            rest.update(self.counted_from(lane, "from" in rest))
        if kind == "pitch" and self.chance(0.2 if self.version < 6 else 30 if self.version < 9 else 15):
            return self.rest_of_law({"lane": lane, "pitch": "any", **rest}, metered, in_passage)
        most = r.choice((1, 3, 8, 100, 2**29))
        if kind == "pitch" and self.chance(75 if self.version >= 9 else 0.2):
            if most == 2**29 and self.chance(80):  # which a few steps are enough to make too much
                most = 2**24
            if "from" not in rest and self.chance(30):
                rest.update(self.then("from", self.scale, metered, lambda: self.counted_from(lane)))
            rest.update(self.counted_from(lane))
            items = [self.shuffled({"weight": r.randint(0, most), "in": self.scale(), **self.counted_from(lane)}) for _ in range(r.randint(1, 3))]
            law = self.shuffled({"where": items, "else": r.randint(self.chance(70), most)})
            return self.rest_of_law({"lane": lane, kind: law, **rest}, metered, in_passage)
        law = {each: r.randint(0, most) for each in r.sample(known, r.randint(1, len(known)))}
        if not any(law.values()) and self.chance(95):
            law[r.choice(list(law))] = 1
        return self.rest_of_law({"lane": lane, kind: law, **rest}, metered, in_passage)

    def shuffled(self, members):
        """The same object with its keys in another order, now and then."""
        if self.chance(80):
            return members
        return dict(self.r.sample(list(members.items()), len(members)))

    def processes(self):
        r = self.r
        found, free = [], collections.defaultdict(int)  # where each lane's next span may start
        for _ in range(r.randint(0, 4)):
            kind = r.choice(PROCESSES)
            if kind == "break":
                every = r.randint(2, 8)
                found.append({"type": kind, "lanes": r.sample(self.lanes, r.randint(1, len(self.lanes))),
                              "every": {"bars": every}, "length": {"bars": r.randint(1, every - 1)}})
                continue
            lane = r.choice(self.lanes)
            key = lane, kind == "phase-shift-lock"
            start = free[key] + r.randint(0, 4) - self.chance(2)
            end = start + r.randint(1, 12)
            free[key] = end
            process = {"type": kind, "lane": lane, "span": [max(start, 0), end]}
            if kind == "phase-shift-lock":
                process["offset"] = r.randint(-20, 20)
            found.append(process)
        return [{"process": self.shuffled(process)} for process in found]

    def statements(self, metered, every_lane):
        r = self.r
        lanes = self.lanes if every_lane and self.chance(98) else r.sample(self.lanes, r.randint(0, len(self.lanes)))
        statements = [self.play(lane, metered) for lane in lanes]
        if self.version >= 3 and metered:
            statements += self.processes()
        if self.version < 5 and self.chance(1):
            statements.append({"law": self.odd()})
        if self.version >= 5:
            statements += [self.law(lane, metered, not every_lane) for lane in self.lanes if self.chance(60)]
        # Whether or not the lane is played.
        choices = []
        for kind, one, chosen in (("voice", self.voice, self.voices), ("pitch", self.pitch, self.tunings)):
            for lane in chosen:
                if self.version >= 5 and self.chance(40):
                    choices.append(self.weights(kind, lane, metered, not every_lane))
                elif self.chance(60):
                    choices.append(one(lane, metered))
        for kind, lists in self.lists.items():
            for lane in lists:
                if self.chance(40):
                    choices.append(self.weights(kind, lane, metered, not every_lane))
                elif self.chance(50):
                    choices.append(self.listed(kind, lane, metered))
        r.shuffle(choices)
        statements += choices
        if self.chance(2):
            statements.append({r.choice(RESERVED): self.odd()})
        return r.sample(statements, len(statements))

    def comment(self, to):
        if self.chance(10 if self.version >= 4 else 0.3):
            to["comment"] = self.r.choice(("", "a comment", "caf\u00e9 \"quoted\"\n"))
        return to

    def spec(self):
        r = self.r
        metered = self.version >= 2 and self.chance(75)
        spec = {"schemaVersion": self.version}
        if self.version >= 4 and self.chance(20):
            spec["title"] = "a title"
        if self.version >= 5 and self.chance(99):
            spec["seed"] = r.choice((0, 7, r.randrange(2**53), 2**53 - 1))
        self.comment(spec)
        lanes = {}
        for lane in self.lanes:
            lanes[lane] = self.comment({"pulse": r.choice(PULSES)})
            if self.chance(20):
                lanes[lane]["stratum"] = r.choice(("low", "mid", "high"))
            if lane in self.voices:
                lanes[lane]["voices"] = self.voices[lane]
            if lane in self.tunings:
                unit, low, high = self.tunings[lane]
                origin = {"origin": self.origins[lane]} if lane in self.origins else {}
                lanes[lane]["pitch"] = self.shuffled({"unit": unit + " octave", **origin, "range": [low, high]})
            for kind, lists in self.lists.items():
                if lane in lists:
                    lanes[lane][kind + "s"] = [
                        "%d/%d" % (2 * int(each.split("/")[0]), 2 * int(each.split("/")[1])) if "/" in each and self.chance(20) else each
                        for each in lists[lane]]
        spec["ensemble"] = {"lanes": lanes}
        if self.names:
            for name in self.names:
                self.known = list(self.patterns)
                self.patterns[name] = self.pattern()
            self.known = None
            spec["patterns"] = dict(self.patterns)
        if metered:
            spec["meter"] = self.meter()
        if self.version == 1 or self.chance(50):
            spec["statements"] = self.statements(metered, True)
            return self.shuffled(spec)
        passages, in_bars = {}, {}
        self.passages = r.sample("ABC", r.randint(1, 3))
        for name in self.passages:
            own = self.chance(25)
            passages[name] = self.comment({"meter": self.meter()} if own else {})
            passages[name]["statements"] = self.statements(metered or own, False)
            in_bars[name] = metered or own
        spec["passages"] = passages
        spec["arrangement"] = []
        for _ in range(r.randint(1, 5)):
            name = r.choice(list(passages))
            if in_bars[name] and self.chance(70):
                spec["arrangement"].append({"passage": name, "bars": r.randint(1, 16)})
            else:
                spec["arrangement"].append(
                    {"passage": name, "pulses": 48 * r.randint(1, 4) + self.chance(5), "of": r.choice(self.lanes)})
            entry = spec["arrangement"][-1]
            if self.chance(50 if self.version >= 8 else 0.1):
                for key in ("bars", "pulses", "of"):
                    entry.pop(key, None)
                entry["length"] = r.choice(("3/1", "6/2", "9/4", "3/2", "3/4", "15/4", "13/2" if self.chance(20) else "6/1"))
            if self.chance(50 if self.version >= 8 else 0.1):
                entry["times"] = r.choice((1, 2, 2, 3, 4, 7))
            spec["arrangement"][-1] = self.shuffled(entry)
        if self.chance(60 if self.version >= 7 else 0.2):
            spec["grid"] = self.grid(spec)
        return self.shuffled(spec)

    def declaration(self):
        r = self.r
        version = r.choice((1, 2, 3, 4, 5, 6, 6, 7, 7, 7))
        made = {"capabilitiesVersion": version,
                "operators": [op for op in OPERATORS if self.chance(90) and (op != "moduli" or version >= 7)]}
        optional = {"accent": self.chance(80), "maxLanes": r.randint(1, 4), "maxPeriod": r.choice((4, 16, 64, 256)),
                    "pulses": sorted(set(r.choices(PULSES, k=5)))}
        if version >= 2:
            optional.update(accentLevels=r.randint(1, 3), arrangement=self.chance(85))
        if version >= 3:
            optional.update(processes=[p for p in PROCESSES if self.chance(80)],
                            maxPassages=r.randint(1, 3), maxEntries=r.randint(1, 5))
        if version >= 4:
            optional.update(maxVoices=r.randint(1, 4),
                            pitch={"units": [unit + " octave" for unit in r.sample(("1/12", "1/24", "3/2"), r.randint(0, 3))],
                                   "range": [-r.randint(0, 4), r.randint(0, 4)]})
        if version >= 6:
            limits = {"units": optional["pitch"]["units"] + ["1/31 octave"], "range": [-r.randint(0, 24), r.randint(0, 24)],
                      "notes": r.choice((["C0", "G9"], ["C2", "Bb4"], ["F#2", "F#2"], ["B8", "B#8"]))}
            optional.update(pitch={key: limits[key] for key in limits if self.chance(70)})
            optional.update(lengths=self.chance(85), dynamics=self.chance(85))
        if version >= 7:
            optional.update(maxChanges=r.randint(0, 5), movingKeep=self.chance(85), grid=self.chance(85))
        if version >= 5:
            kinds = ("keep", "voice", "pitch") + (("length", "dynamic") if version >= 6 else ())
            optional.update(laws=[kind for kind in kinds if self.chance(85)])
        made.update({key: value for key, value in optional.items() if self.chance(50)})
        return made

    def broken(self, spec):
        """`spec` with one change somewhere in it."""
        r = self.r
        odd = self.odd()
        if self.version >= 4 and self.chance(10):  # both at once, to see which is judged first
            spec.update(r.sample([("title", odd), ("comment", 4)], 2))
            return spec
        places, pending = [], [spec]
        while pending:
            holder = pending.pop()
            keys = list(holder) if isinstance(holder, dict) else range(len(holder))
            places += [(holder, key) for key in keys]
            pending += [holder[key] for key in keys if isinstance(holder[key], (dict, list))]
        holder, key = r.choice(places)
        change = r.randrange(5)
        if change == 0:
            del holder[key]
        elif change == 1:
            holder[key] = odd
        elif change == 2 and type(holder[key]) is int:
            holder[key] += r.choice((-1, 1))
        elif change == 3:  # what stands somewhere else in the spec
            other, there = r.choice(places)
            holder[key] = json.loads(json.dumps(other[there]))
        elif isinstance(holder, dict):
            # A key renamed, or another added.
            holder[r.choice(KEYS)] = holder.pop(key) if self.chance(50) else odd
        else:
            holder.append(odd)
        return spec


def question(seed, index):
    """(the text of spec `index` from `seed`, and of a declaration or None), as bytes"""
    writer = Writer(random.Random("%d:%d" % (seed, index)))
    spec = writer.spec()
    if writer.chance(12):  # which leaves well over a third to perform
        for _ in range(writer.r.choice((1, 1, 1, 2, 3))):  # with two faults, the first is reported
            spec = writer.broken(spec)
    declaration = writer.declaration() if writer.chance(30) else None
    text = lambda value: json.dumps(value, ensure_ascii=False).encode("utf-8")  # noqa: E731
    return text(spec), None if declaration is None else text(declaration)


def turn_sieves(body, lane, patterns):
    """Turns each sieve of a `pitch` statement or a law by hand, so that it needs no `origin`. Whether it had any.
    Each is given a name, so that none is nested deeper than it may be."""
    own = body.pop("origin", None)
    found = own is not None

    def turned(holder, key):
        nonlocal found
        note = holder.pop("origin", None)
        found |= note is not None
        note = note or own
        if note is not None:
            patterns["sieve-%d" % len(patterns)] = holder[key]
            holder[key] = {"rotate": [{"ref": "sieve-%d" % (len(patterns) - 1)}, -int(units_above(lane, note))]}

    if "from" in body:
        turned(body, "from")
    for item in body.get("then", []):
        turned(item, "from")
    weights = body.get("pitch")
    for item in weights.get("where", []) if isinstance(weights, dict) else []:
        turned(item, "in")
    return found


def count_weights_out(law, lane, patterns):
    """Gives each step its own weight in a law that gives them by pattern, whose scale never changes. Whether it did."""
    weights = law.get("pitch")
    if not isinstance(weights, dict) or "where" not in weights or "then" in law:
        return False
    low, high = lane["range"]
    plain = lambda pattern: changed_moduli(pattern, {}, False, patterns)  # noqa: E731
    scale = plain(law.pop("from", {"residue": [1, [0]]}))
    items = [(plain(item["in"]), item["weight"]) for item in weights["where"]]
    law["pitch"] = {str(step): next((weight for pattern, weight in items if contains(pattern, step)), weights["else"])
                    for step in range(low, high + 1) if contains(scale, step)}
    return True


def written_out(spec):
    """`spec` as text, with each section an entry of its own, each sieve turned and each step with its own weight,
    and which of these it had written short: some of times, origins and weights."""
    document = json.loads(spec)
    entries = document.get("arrangement", [])
    short = {"times"} if any("times" in entry for entry in entries) else set()
    if entries:
        document["arrangement"] = [{key: value for key, value in entry.items() if key != "times"}
                                   for entry in entries for _ in range(entry.get("times", 1))]
    lanes = document["ensemble"]["lanes"]
    patterns = document.setdefault("patterns", {})
    for part in [document, *document.get("passages", {}).values()]:
        for statement in part.get("statements", []):
            for kind in ("pitch", "law"):
                body = statement.get(kind)
                if body is None or "pitch" not in lanes[body["lane"]]:
                    continue
                pitch = lanes[body["lane"]]["pitch"]
                if turn_sieves(body, pitch, patterns):
                    short.add("origins")
                if kind == "law" and count_weights_out(body, pitch, patterns):
                    short.add("weights")
    return json.dumps(document, ensure_ascii=False).encode("utf-8"), short


def too_long(signum, frame):
    raise TimeoutError


def answer(asked):
    """(what became of the spec, how the two differ or None, what it was also played written out for)"""
    signal.signal(signal.SIGALRM, too_long)
    signal.alarm(SECONDS)
    try:
        return compared(*asked)
    except TimeoutError:
        return "failed", "no answer in %d seconds" % SECONDS, ()
    finally:
        signal.alarm(0)


def compared(command, seed, index):
    spec, declaration = question(seed, index)
    arguments = [command, "json", "-"]
    with tempfile.TemporaryDirectory() if declaration else open(os.devnull) as scratch:
        if declaration:
            engine = Path(scratch) / "engine.json"
            engine.write_bytes(declaration)
            arguments += ["--engine", str(engine)]
        ran = subprocess.run(arguments, input=spec, capture_output=True)
        long, short = written_out(spec) if ran.returncode == 0 else (None, ())
        # With no engine, which may lack what the long way needs.
        same = not short or subprocess.run(arguments[:3], input=long, capture_output=True).stdout == ran.stdout
    if ran.returncode not in (0, 1) or ran.stderr:
        return "failed", "exit status %d: %s" % (ran.returncode, ran.stderr.decode("utf-8", "replace")), ()
    # The library is asked first, so what is beyond its limits is never given to Python.
    if ran.returncode == 1:
        kind = json.loads(ran.stdout)["refused"][0]["kind"]
        if kind in OWN_LIMITS:
            return kind, None, ()
    want = perform(spec, declaration)
    kind = want["refused"][0]["kind"] if "refused" in want else "performs"
    if ran.returncode != (0 if kind == "performs" else 1):
        return kind, "expected %s, got %s" % (json.dumps(want), ran.stdout.decode("utf-8")), ()
    if not same:
        return kind, "not the same with its sections, its sieves and its weights written out", short
    return kind, compare(want, ran.stdout), short


def main():
    parser = argparse.ArgumentParser(description="Compare the two evaluators over random specs.")
    parser.add_argument("command", help="the built groovespec")
    parser.add_argument("--seed", type=int, default=None)
    parser.add_argument("--count", type=int, default=COUNT)
    parser.add_argument("--only", type=int, help="the one spec of this number")
    options = parser.parse_args()
    if not os.path.isfile(options.command):
        parser.error("there is no %s" % options.command)
    command = os.path.abspath(options.command)
    seed = time.time_ns() // 10**6 % 10**9 if options.seed is None else options.seed
    print("compare_random: seed %d" % seed, flush=True)

    indices = range(options.count) if options.only is None else [options.only]
    with multiprocessing.Pool() as pool:
        answers = pool.map(answer, [(command, seed, i) for i in indices], chunksize=50)
    became = collections.Counter(kind for kind, _, _ in answers)
    wrong = [(i, difference) for i, (_, difference, _) in zip(indices, answers) if difference]
    for index, difference in wrong[:5]:
        spec, declaration = question(seed, index)
        print("FAIL spec %d: %s" % (index, difference[:1000]))
        print("  %s" % spec.decode("utf-8"))
        if declaration:
            print("  for the engine %s" % declaration.decode("utf-8"))
        print("  again: python3 tools/compare_random.py %s --seed %d --only %d" % (options.command, seed, index))
    long = collections.Counter(each for _, _, short in answers for each in short)
    print("compare_random: %d specs, %d differ; played written out too: %d with times, %d with origins, %d with weights by pattern; %s" % (
        len(answers), len(wrong), long["times"], long["origins"], long["weights"], ", ".join("%d %s" % (n, kind) for kind, n in became.most_common())))
    if wrong:
        return 1
    if options.only is None and options.count >= COUNT:
        few = [kind for kind in KINDS if became[kind] < options.count // 1000]
        if few or became["performs"] < options.count // 3:
            print("FAIL: too few of these to mean anything: %s" % ", ".join(few or ["performs"]))
            return 1
        if min(long["times"], long["origins"], long["weights"]) < options.count // 120:
            print("FAIL: too few were played written out")
            return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
