# SPDX-License-Identifier: Apache-2.0
"""The examples and the words of docs/reference/refusals.md and docs/reference/declaration.md.

make_reference.py runs each of them, and refuses one that does not do what is said of it here.
"""

from dataclasses import dataclass, field


@dataclass
class Refused:
    kind: str
    name: str  # of its box
    says: str
    spec: str
    engine: dict | None = None


@dataclass
class Member:
    name: str
    since: int
    what: str
    without: str  # what leaving it out means
    has: dict  # it, as an engine has it that plays the spec
    spec: str | None = None  # one that needs it; none for what every declaration has
    lacks: dict = field(default_factory=dict)  # what an engine has instead that does not play it
    beside: dict = field(default_factory=dict)  # what else both have


def lanes(statements, more="", version=1, lane="", names=("kick",)):
    """A small spec."""
    each = ",\n".join('   "%s": {"pulse": "1/16"%s}' % (name, lane) for name in names)
    return '{"schemaVersion": %d,%s\n "ensemble": {"lanes": {\n%s}},\n "statements": [\n   %s]}\n' % (
        version, more, each, ",\n   ".join(statements))


def play(pattern, more="", lane="kick"):
    return '{"play": {"lane": "%s", "pattern": %s%s}}' % (lane, pattern, more)


FOUR = '{"euclid": [4, 16]}'



def drawn(pitch, more="", unit="1/12", origin=', "origin": "C3"'):
    """A bass that draws its steps, for what version 9 refuses."""
    return ('{"schemaVersion": 9,\n "seed": 3,\n "ensemble": {"lanes": {\n   "bass": {"pulse": "1/8",\n            "pitch": {"unit": "%s octave"%s, "range": [-12, 12]}}}},\n'
            ' "patterns": {\n   "white": {"residue": [12, [0, 2, 4, 5, 7, 9, 11]]},\n   "chord": {"residue": [12, [0, 4, 7]]}},\n "statements": [\n   %s,\n'
            '   {"law": {"lane": "bass"%s,\n            "pitch": %s}}]}\n' % (unit, origin, play('{"euclid": [5, 8]}', lane="bass"), more, pitch))


REFUSED = [
    Refused("malformed", "not-json",
            "The text is not JSON, or it is and has not the shape of a spec. Reading stops at the first such fault. If the text is not JSON, look just before the "
            "place that is named: often a comma or a bracket is missing there.",
            lanes([play(FOUR)]).replace('"1/16"}}},', '"1/16"}}}')),
    Refused("malformed", "wrong-shape",
            "A misspelt name is of the same kind. A spec with one is never played without the part that you meant.",
            lanes([play(FOUR)]).replace('"pattern"', '"patern"')),
    Refused("malformed", "a-where-without-else",
            "Where a law gives its weights by pattern, `else` says what the other steps have. It is never guessed: write `\"else\": 0` if they are not to be drawn.",
            drawn('{"where": [{"weight": 6, "in": {"ref": "chord"}}]}', ', "from": {"ref": "white"}')),
    Refused("malformed", "less-than-never",
            "A `weight` is a whole number of 0 or more, and 0 is for what is never drawn.",
            drawn('{"where": [{"weight": -1, "in": {"ref": "chord"}}], "else": 1}', ', "from": {"ref": "white"}')),
    Refused("malformed", "no-note-to-count-from",
            "An `origin` beside a sieve is measured from the lane's own, and this lane has none. Give its `pitch` an `origin`.",
            drawn('"any"', ', "from": {"ref": "white"}, "origin": "D3"', origin="")),
    Refused("malformed", "between-two-steps",
            "This lane goes in whole tones from C, so none of its steps is a D flat. Nothing is rounded. Count from a note that the lane has, or give it a smaller unit.",
            drawn('"any"', ', "from": {"ref": "white"}, "origin": "Db3"', unit="1/6")),
    Refused("malformed", "nothing-to-count",
            "An `origin` says from which note a sieve is counted, and this law has no sieve. Leave it out, or write the `from` that it is for.",
            drawn('"any"', ', "origin": "D3"')),
    Refused("unsupported", "a-reserved-word",
            "The language has kept a word for later, or the spec is of a newer version than the library knows. It is no mistake, and it is not played as if the word were "
            "not there. Every such word in the spec is listed.",
            lanes([play(FOUR), '{"process": {"type": "transition"}}'], version=3)),
    Refused("unknown-name", "no-such-pattern",
            "A `ref` names a pattern that is not under `patterns`. Look at how both are spelt.",
            lanes([play('{"ref": "fuor"}')], '\n "patterns": {"four": %s},' % FOUR)),
    Refused("circular-name", "round-and-round",
            "A name leads back to itself, by however many others, so there is no rhythm at the end of it. Write one of them out.",
            lanes([play('{"ref": "a"}')], '\n "patterns": {\n   "a": {"complement": {"ref": "b"}},\n   "b": {"rotate": [{"ref": "a"}, 1]}},')),
    Refused("invalid-argument", "too-many-hits",
            "A pattern has numbers that it cannot have. The sentence says which rule they break.",
            lanes([play('{"euclid": [5, 4]}')])),
    Refused("passage-length", "half-a-pulse",
            "An entry of the arrangement ends in the middle of a pulse of some lane. Make the entry longer, or give the lane a pulse that fits.",
            '{"schemaVersion": 2,\n "meter": "3/4",\n "ensemble": {"lanes": {\n   "kick": {"pulse": "1/2"}}},\n "passages": {\n   "A": {"statements": [\n'
            '     {"play": {"lane": "kick", "pattern": {"cells": [1]}}}]}},\n "arrangement": [{"passage": "A", "bars": 1}]}\n'),
    Refused("period-too-long", "never-comes-round",
            "This is a limit of the library and no rule of the language. Patterns of several lengths are put together, and it takes too long until all of them start at once again. Use lengths that have a factor in common, or put each "
            "pattern in a lane of its own: lanes may differ as they like.",
            lanes([play('{"union": [\n     {"residue": [251, [0]]},\n     {"residue": [256, [0]]},\n     {"residue": [255, [0]]}]}')])),
    Refused("too-much-work", "too-much-to-work-out",
            "This is another limit of the library. The spec is short, and what it asks for is not. The limit is there so that a spec from a stranger cannot hold a program for long. An engine sets its own, in `Limits`.",
            lanes([play(FOUR), '{"process": {"type": "phase-shift-lock", "lane": "kick",\n                "span": [0, 20000000], "offset": 20000000}}'], '\n "meter": "4/4",', 3)),
    Refused("missing-capability", "more-than-the-engine-has",
            "The spec is right, and the engine that it was checked against cannot play it. Every such thing is listed at once. [What a declaration can say](declaration.md) has "
            "an example of each.",
            lanes([play('{"cells": [3, 2]}')]), {"capabilitiesVersion": 1, "operators": ["euclid"]}),
]


def passages(count, entries):
    named = "ABCDEFGH"[:count]
    each = ",\n".join('   "%s": {"statements": [%s]}' % (name, play(FOUR)) for name in named)
    return ('{"schemaVersion": 2,\n "meter": "4/4",\n "ensemble": {"lanes": {\n   "kick": {"pulse": "1/16"}}},\n "passages": {\n%s},\n "arrangement": [%s]}\n'
            % (each, ",\n                 ".join('{"passage": "%s", "bars": 1}' % named[i % count] for i in range(entries))))


BARS = '\n "meter": "4/4",'
TUNED = ', "pitch": {"unit": "1/12 octave", "range": [-5, 5]}'
NOTES = ', "pitch": {"unit": "1/12 octave", "origin": "C3", "range": [0, 12]}'
STEPS = '{"pitch": {"lane": "bass", "cycle": [0, 0, 3]}}'
EUCLID = ', "pattern": %s' % FOUR
LAW = '{"law": {"lane": "kick", "keep": "1/2"}}'

MEMBERS = [
    Member("capabilitiesVersion", 1,
           "Which version of a declaration this is, a whole number from 1 to 7. Each version adds members, and an engine of any version can be asked about a spec of any.",
           "The declaration is refused.", {}),
    Member("operators", 1,
           "The patterns that you play, by their names in a spec, `ref` among them. `moduli` needs version 7. What counts is what a pattern is made of, also under a name.",
           "The declaration is refused. An empty list is allowed.",
           {"operators": ["euclid", "cells"]}, lanes([play('{"cells": [3, 2]}')]), {"operators": ["euclid"]}),
    Member("accent", 1, "Whether you play accented hits differently.", "You do play accents.",
           {"accent": True}, lanes([play(FOUR, ', "accent": {"fixed": [0], "steps": 16}')]), {"accent": False}),
    Member("accentLevels", 2, "How many levels of accent you tell apart, not counting a hit with none.", "You tell one level.",
           {"accentLevels": 2}, lanes([play(FOUR, ',\n             "accent": [{"meter": "bar"}, {"meter": "beat"}]')], BARS, 2)),
    Member("arrangement", 2, "Whether you play a spec that has an `arrangement`, from its first entry to its last.", "You play no arrangement, and only what loops.",
           {"arrangement": True}, passages(1, 1)),
    Member("processes", 3, "The processes that you play: `break`, `construction`, `reduction` and `phase-shift-lock`.", "You play no process.",
           {"processes": ["break"]}, lanes([play(FOUR), '{"process": {"type": "break", "lanes": ["kick"],\n                "every": {"bars": 4}, "length": {"bars": 1}}}'], BARS, 3)),
    Member("maxLanes", 1, "The most lanes that a spec may have, whether or not each plays in every passage.", "There is no limit.",
           {"maxLanes": 2}, lanes([play(FOUR), play('{"euclid": [8, 16]}', lane="hat")], names=("kick", "hat")), {"maxLanes": 1}),
    Member("maxPeriod", 1, "The most pulses after which a lane must come round, hits and accents together. It is the shortest such period that counts, and not the one written.",
           "There is no limit.",
           {"maxPeriod": 77}, lanes([play('{"euclid": [2, 7]}', ', "accent": {"euclid": [3, 11]}')]), {"maxPeriod": 64}),
    Member("pulses", 1, "The pulses that a lane may have.", "A lane may have any.",
           {"pulses": ["1/16", "1/12"]}, lanes([play('{"euclid": [4, 12]}')]).replace("1/16", "1/12"), {"pulses": ["1/16"]}),
    Member("maxPassages", 3, "The most passages that a spec may have, those that no entry names included.", "There is no limit.",
           {"maxPassages": 2}, passages(2, 2), {"maxPassages": 1}, {"arrangement": True}),
    Member("maxEntries", 3, "The most entries that an arrangement may have.", "There is no limit.",
           {"maxEntries": 3}, passages(2, 3), {"maxEntries": 2}, {"arrangement": True}),
    Member("maxVoices", 4, "The most voices of one lane that you play.", "You play one voice, the ordinary one.",
           {"maxVoices": 2}, lanes([play(FOUR, lane="hat"), '{"voice": {"lane": "hat", "cycle": ["closed", "open"]}}'], "", 4,
                                   ', "voices": ["closed", "open"]', ("hat",))),
    Member("pitch", 4, "That you can tune a lane, with the three members below. In versions 4 and 5 it must have `units` and `range`, and no `notes`.", "You tune nothing.",
           {"pitch": {"units": ["1/12 octave"], "range": [-12, 12]}}, lanes([play(FOUR, lane="bass"), STEPS], "", 4, TUNED, ("bass",))),
    Member("pitch.units", 4, "The steps that you can tune by, each a part of an octave.", "In versions 4 and 5 `pitch` is refused. From version 6, you can tune by any.",
           {"pitch": {"units": ["1/12 octave"], "range": [-12, 12]}}, lanes([play(FOUR, lane="bass"), STEPS], "", 4, TUNED, ("bass",)),
           {"pitch": {"units": ["1/24 octave"], "range": [-12, 12]}}),
    Member("pitch.range", 4, "The lowest and the highest step that you can tune a drum to, counted from its own sound.", "In versions 4 and 5 `pitch` is refused. From version 6, there is no limit.",
           {"pitch": {"units": ["1/12 octave"], "range": [-12, 12]}}, lanes([play(FOUR, lane="bass"), STEPS], "", 4, TUNED, ("bass",)),
           {"pitch": {"units": ["1/12 octave"], "range": [-3, 12]}}),
    Member("pitch.notes", 6, "The lowest and the highest note that you can play, for a lane that has an `origin`.", "You play no lane that has an `origin`.",
           {"pitch": {"notes": ["C1", "C6"]}}, lanes([play(FOUR, lane="bass"), STEPS], "", 6, NOTES, ("bass",)), {"pitch": {}}),
    Member("laws", 5, "The kinds of chance that you play: `keep`, `voice` and `pitch`, and from version 6 `length` and `dynamic`.", "You play nothing by chance.",
           {"laws": ["keep"]}, lanes([play(FOUR), LAW], '\n "seed": 7,', 5)),
    Member("lengths", 6, "Whether you play a note for as long as it says.", "You play no lane that lists `lengths`.",
           {"lengths": True}, lanes([play(FOUR, lane="bass")], "", 6, ', "lengths": ["1/8", "1/4"]', ("bass",))),
    Member("dynamics", 6, "Whether you play a note as loud as it says.", "You play no lane that lists `dynamics`.",
           {"dynamics": True}, lanes([play(FOUR, lane="bass")], "", 6, ', "dynamics": ["mf", "ff"]', ("bass",))),
    Member("maxChanges", 7, "How many times one lane may change its pattern or its scale within a passage.", "You play no lane that changes.",
           {"maxChanges": 1}, lanes([play(FOUR, ',\n             "then": [{"at": 5, "pattern": {"euclid": [5, 16]}}]')], BARS, 7)),
    Member("movingKeep", 7, "Whether you play a `keep` that moves from one chance to another.", "You play only a chance that stays.",
           {"movingKeep": True}, lanes([play(FOUR), LAW.replace('"1/2"', '"1/4", "to": "1/1", "span": [0, 8]')], '\n "seed": 7,' + BARS, 7), {}, {"laws": ["keep"]}),
    Member("grid", 7, "Whether you play a `grid`, which gives lanes a chance in each entry of an arrangement.", "You play no grid.",
           {"grid": True}, passages(1, 2).replace('"schemaVersion": 2,', '"schemaVersion": 7,\n "seed": 7,').replace("}]}\n", '}],\n "grid": {"again": "redraw", "keep": {"kick": ["1/2", "1/4"]}}}\n'),
           {}, {"arrangement": True, "laws": ["keep"]}),
]
