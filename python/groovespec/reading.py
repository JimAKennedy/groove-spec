# SPDX-License-Identifier: Apache-2.0
"""Reading a document, section 4.2 of the language design.

read_document(text) returns a Document, or a list of refusals: one malformed
refusal alone, or every unsupported construct in text order.
"""

from itertools import islice

from .jsontext import INT64_MAX, INT64_MIN, TextFault, fits_int64, parse

OPERATORS = (
    "euclid",
    "residue",
    "cells",
    "fixed",
    "union",
    "intersect",
    "complement",
    "rotate",
    "ref",
    "moduli",  # the last, from version 7
)
RESERVED_STATEMENTS = (
    "role",
    "relation",
    "section",
    "require",
    "prefer",
    "lock",
    "law",
)
# The types of a process (section 3.4): those the language gives, and those it reserves.
PROCESSES = ("break", "construction", "reduction", "phase-shift-lock")
RESERVED_PROCESSES = (
    "konnakol-transform",
    "korvai-cadence",
    "transition",
)
# What a statement or a law may choose for each hit, the last two from version 6 (sections 3.8, 3.9
# and 3.11), and the kinds of a law (section 3.10).
CHOICES = ("voice", "pitch", "length", "dynamic")
LAWS = ("keep",) + CHOICES
# The marks a lane's dynamics are among, from the softest to the loudest (section 3.11).
MARKS = ("ppp", "pp", "p", "mp", "mf", "f", "ff", "fff")
# What a law in a passage does when the passage plays again.
AGAIN = ("repeat", "redraw")
MAX_EXPRESSION_LEVEL = 4
NEWEST_VERSION = 9
GREATEST_SEED = 9007199254740991
GREATEST_CHANCE_DENOMINATOR = 2147483647
GREATEST_WEIGHT = 2147483647  # of one weight, and of a law's together
MAX_NAME_LENGTH = 128
_LETTERS = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
_DIGITS = "0123456789"
_NAME_REST = _LETTERS + _DIGITS + "_-"
_OCTAVE = " octave"
# The notes of an octave, in semitones from its C (section 3.9).
NOTES = ("C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B")
_SIGNS = {"": 0, "#": 1, "b": -1}


class Expr:
    """A pattern expression as written. args depend on op:

    euclid (k, n); residue (m, [r...]); cells [c...]; fixed ([o...], steps);
    union and intersect [Expr...]; complement Expr; rotate (Expr, r); ref name; moduli
    (Expr, {old modulus: new}, whether a remainder without room is dropped).
    """

    __slots__ = ("op", "args")

    def __init__(self, op, args):
        self.op = op
        self.args = args


class LevelName:
    """An accent written {"meter": name}, naming a level of the meter (section 3.6).
    It is not a pattern expression."""

    __slots__ = ("name",)

    def __init__(self, name):
        self.name = name


class Meter:
    """pulse is (p, q) reduced; levels is [(name, Expr)], strongest first. A short
    form is held as the levels it stands for (section 3.6)."""

    def __init__(self, pulse, levels):
        self.pulse = pulse
        self.levels = levels


class Play:
    """accents holds the accents, strongest first, each an Expr or a LevelName, and
    is empty when the play has none. One pattern written alone means the same as a list of it
    (section 3.5); accent_is_list says which was written, since a refusal is
    located differently in each (section 4.3). then is [(bar, Expr)], the patterns the lane
    changes to, in order, empty when it does not change."""

    __slots__ = ("index", "lane", "pattern", "accents", "accent_is_list", "then")

    def __init__(self, index, lane, pattern, accents, accent_is_list, then):
        self.index = index
        self.lane = lane
        self.pattern = pattern
        self.accents = accents
        self.accent_is_list = accent_is_list
        self.then = then


class Break:
    """A process of type break: the lanes it names, in the order written, are silent
    for the last length bars of every every (section 3.4)."""

    __slots__ = ("index", "lanes", "every", "length")
    type = "break"

    def __init__(self, index, lanes, every, length):
        self.index = index
        self.lanes = lanes
        self.every = every
        self.length = length


class Change:
    """A process of type construction or reduction: the lane gains its hits one after
    another, or loses them, from the bar begin to the bar end (section 3.4)."""

    __slots__ = ("index", "type", "lane", "begin", "end")

    def __init__(self, index, type, lane, begin, end):
        self.index = index
        self.type = type
        self.lane = lane
        self.begin = begin
        self.end = end


class Shift:
    """A process of type phase-shift-lock: the lane moves, from the bar begin to the bar
    end, to offset pulses after its pattern as written (section 3.4)."""

    __slots__ = ("index", "lane", "begin", "end", "offset")
    type = "phase-shift-lock"

    def __init__(self, index, lane, begin, end, offset):
        self.index = index
        self.lane = lane
        self.begin = begin
        self.end = end
        self.offset = offset


class Tuning:
    """What a lane gives as its pitch: unit is (p, q) reduced, a fraction of an octave, and
    low and high the ends of its range of steps, and origin the note that step 0 is, in
    semitones above C0, or None for a drum's own sound (section 3.9)."""

    __slots__ = ("unit", "low", "high", "origin")

    def __init__(self, unit, low, high, origin):
        self.unit = unit
        self.low = low
        self.high = high
        self.origin = origin


class Choice:
    """A statement of one of CHOICES, as kind says: which of its lane's voices each hit takes
    (section 3.8), which step (section 3.9), or which length or dynamic (section 3.11). An item is
    a voice's name, a step, a length as a reduced "p/q" or a mark. cycle
    is the items taken in turn, or None; otherwise where is [(item, Expr or LevelName)],
    tried in order, and otherwise the item of a hit in none of them. source is the Expr of a
    pitch's from, whose members its items then count and not steps, or None, and then is
    [(bar, Expr)], the scales a pitch changes to, in order, whose members they then count.

    distances says from where the sieves of a pitch are counted: {where a sieve stands in the
    statement, as "then/0/from": how many steps the lane's origin is above the note that is the
    origin beside it}, one for each that has an origin of its own, and under None that of the
    statement's origin, which holds for the rest (section 3.9)."""

    __slots__ = (
        "index",
        "kind",
        "lane",
        "cycle",
        "where",
        "otherwise",
        "source",
        "then",
        "distances",
    )

    def __init__(self, index, kind, lane, cycle, where, otherwise, source, then, distances):
        self.index = index
        self.kind = kind
        self.lane = lane
        self.cycle = cycle
        self.where = where
        self.otherwise = otherwise
        self.source = source
        self.then = then
        self.distances = distances


class Law:
    """A law, of the kind that is one of LAWS (section 3.10). One that keeps has keep, (p, q)
    reduced, and within, the Expr or LevelName of the hits it concerns, or None when it concerns
    every one; and where its chance moves to, (p, q) likewise, and span, (from, to) in bars. One
    that draws voices, lengths or dynamics has weights, {item: weight}, those above
    0 alone, in the order the lane lists them. One that draws steps has weights, {step: weight}
    as written, 0 among them, or None when it is any or by pattern, and may have source, the Expr of
    its from, whose members are then counted and not steps. One by pattern has where, [(weight,
    Expr)], tried in order, and otherwise, the weight of a step in none of them. Any may have
    loop, a number of bars, again, one of AGAIN, which every one in a passage has, and like, a
    passage's name. What a law does not have is None. then and distances are those of a Choice,
    empty for one that does not draw steps; an in of where stands at "pitch/where/0/in"."""

    __slots__ = (
        "index",
        "kind",
        "lane",
        "keep",
        "to",
        "span",
        "within",
        "weights",
        "where",
        "otherwise",
        "source",
        "loop",
        "again",
        "like",
        "then",
        "distances",
    )

    def __init__(
        self,
        index,
        kind,
        lane,
        keep,
        to,
        span,
        within,
        weights,
        where,
        otherwise,
        source,
        loop,
        again,
        like,
        then,
        distances,
    ):
        self.index = index
        self.kind = kind
        self.lane = lane
        self.keep = keep
        self.to = to
        self.span = span
        self.within = within
        self.weights = weights
        self.where = where
        self.otherwise = otherwise
        self.source = source
        self.loop = loop
        self.again = again
        self.like = like
        self.then = then
        self.distances = distances


class Passage:
    """name; meter, the passage's own Meter or None; plays: [Play], breaks: [Break],
    changes: [Change], shifts: [Shift], choices: [Choice], the voices and the pitches
    together, and laws: [Law], each in statement order.
    The statements at a document's root are held as a passage whose name is None."""

    __slots__ = ("name", "meter", "plays", "breaks", "changes", "shifts", "choices", "laws")

    def __init__(self, name, meter, plays, breaks, changes, shifts, choices, laws):
        self.name = name
        self.meter = meter
        self.plays = plays
        self.breaks = breaks
        self.changes = changes
        self.shifts = shifts
        self.choices = choices
        self.laws = laws

    @property
    def pointer(self):
        """Where its meter and statements stand in the document."""
        # A name holds only ASCII letters, digits, _ and -, so it needs no escaping.
        return "" if self.name is None else "/passages/" + self.name


class Entry:
    """An entry of the arrangement as it is written (section 3.7): passage is a passage's name;
    length is its length in whole notes, (p, q) reduced, or None, and then count is a number of
    pulses of the lane named by of, or of bars when of is None; and times is how many sections
    it is."""

    __slots__ = ("passage", "count", "of", "length", "times")

    def __init__(self, passage, count, of, length, times):
        self.passage = passage
        self.count = count
        self.of = of
        self.length = length
        self.times = times


class Lane:
    """pulse is (p, q) reduced; stratum a string or None; voices the names the lane gives
    its voices, a tuple in the order written, empty when it gives none; tuning its Tuning or
    None; and lengths, each a reduced "p/q", and dynamics, tuples as voices is (section 3.11)."""

    __slots__ = ("pulse", "stratum", "voices", "tuning", "lengths", "dynamics")

    def __init__(self, pulse, stratum, voices, tuning, lengths, dynamics):
        self.pulse = pulse
        self.stratum = stratum
        self.voices = voices
        self.tuning = tuning
        self.lengths = lengths
        self.dynamics = dynamics

    def among(self, kind):
        """What a statement or a law of one of CHOICES chooses among: the items the lane lists, or
        its Tuning; false when it has none."""
        return {
            "voice": self.voices,
            "pitch": self.tuning,
            "length": self.lengths,
            "dynamic": self.dynamics,
        }[kind]


class Grid:
    """The chances of lanes in the sections of the arrangement (section 3.10): again, one of AGAIN,
    and rows, {lane: [cell]}, a cell for each section: None, or (keep, to), each (p, q) reduced, to
    None where the chance does not move."""

    __slots__ = ("again", "rows")

    def __init__(self, again, rows):
        self.again = again
        self.rows = rows


class Document:
    """seed: an int, or None when none is written; lanes: {name: Lane} in the order written;
    patterns: {name: Expr} as written; meter: Meter or None; passages: [Passage] in
    the order written, and arrangement: [Entry]. A document with statements has the
    one Passage named None, and its arrangement is None. grid: Grid or None."""

    def __init__(self, seed, lanes, patterns, meter, passages, arrangement, grid):
        self.seed = seed
        self.lanes = lanes
        self.patterns = patterns
        self.meter = meter
        self.passages = passages
        self.arrangement = arrangement
        self.grid = grid


class _Malformed(Exception):
    def __init__(self, value):
        super().__init__(value.pointer)
        self.value = value


def operators_of(version):
    """The operators of a version of the language, or of a declaration."""
    return OPERATORS if version >= 7 else OPERATORS[:-1]


def is_name(text):
    """A letter, then letters, digits, _ and -, all ASCII, and nothing else, at most
    MAX_NAME_LENGTH characters in all."""
    if not text or len(text) > MAX_NAME_LENGTH or text[0] not in _LETTERS:
        return False
    return all(character in _NAME_REST for character in text[1:])


def _gcd(a, b):
    while b:
        a, b = b, a % b
    return a


def read_pulse(text):
    """Return (p, q) reduced for a pulse written p/q, or None if it is not one."""
    parts = text.split("/")
    if len(parts) != 2:
        return None
    numbers = []
    for part in parts:
        if not part or part[0] == "0" or any(c not in _DIGITS for c in part):
            return None
        if not fits_int64(part):
            return None
        numbers.append(int(part))
    p, q = numbers
    divisor = _gcd(p, q)
    return p // divisor, q // divisor


def read_unit(text):
    """Return (p, q) reduced for a unit of pitch written "p/q octave", or None if it is not
    one (section 3.9)."""
    size, octave = text[: -len(_OCTAVE)], text[-len(_OCTAVE) :]
    return read_pulse(size) if octave == _OCTAVE else None


def read_origin(text):
    """The note of that name, in semitones above C0, or None if it is not one from C0 to B9
    (section 3.9)."""
    letter, sign, octave = text[:1], text[1:-1], text[-1:]
    if letter not in NOTES or sign not in _SIGNS or not octave or octave not in _DIGITS:
        return None
    note = 12 * int(octave) + NOTES.index(letter) + _SIGNS[sign]
    return note if 0 <= note < 120 else None


def read_chance(text):
    """Return (p, q) reduced for a chance written p/q, from 0/1 to 1/1, or None if it is not
    one (section 3.10)."""
    top, _, bottom = text.partition("/")
    # It is formed as a pulse is, but that its first number may be 0.
    chance = read_pulse("1/" + bottom if top == "0" else text)
    if chance is None:
        return None
    if int(bottom) > GREATEST_CHANCE_DENOMINATOR or int(top) > int(bottom):
        return None
    return (0, 1) if top == "0" else chance


def read_step(text):
    """The step written as a decimal integer in the one shortest way, or None if it is not one
    (section 3.10)."""
    digits = text[1:] if text.startswith("-") else text
    if not digits or any(c not in _DIGITS for c in digits):
        return None
    if digits[0] == "0" and text != "0":
        return None
    return int(text) if fits_int64(text) else None


def _every(pulses):
    return Expr("residue", (pulses, [0]))


# The meters written as a string.
_METER_STRINGS = {
    "4/4": Meter((1, 4), [("bar", _every(4)), ("half", _every(2)), ("beat", _every(1))]),
    "3/4": Meter((1, 4), [("bar", _every(3)), ("beat", _every(1))]),
    "6/8": Meter((1, 8), [("bar", _every(6)), ("beat", _every(3))]),
}


def _is_integer(value):
    return value.kind == "integer"


def range_fault(value):
    """The value at fault in a range of steps, [low, high] with 0 between them or at an end,
    or None when it is one (sections 3.9 and 4.2)."""
    if value.kind != "array" or len(value.value) != 2:
        return value
    for end in value.value:
        if not _is_integer(end):
            return end
    low, high = value.value
    return None if low.value <= 0 <= high.value else value


class _DocumentReader:
    def __init__(self):
        self.unsupported = []  # (offset, refusal)
        self.version = None  # the document's schemaVersion, once read

    def _report(self, value, construct):
        self.unsupported.append(
            (
                value.offset,
                {
                    "kind": "unsupported",
                    "pointer": value.pointer,
                    "construct": construct,
                    "line": value.line,
                    "column": value.column,
                },
            )
        )

    # -- the root --

    def read(self, root):
        if root.kind != "object":
            raise _Malformed(root)
        version = root.member("schemaVersion")
        if version is None:
            raise _Malformed(root)
        if not _is_integer(version) or version.value < 1:
            raise _Malformed(version)
        if version.value > NEWEST_VERSION:
            self.unsupported = []
            self._report(version, "schemaVersion %d" % version.value)
            return None
        self.version = version.value
        for key, value in root.value:
            if key in ("style", "hints"):
                continue
            if key in ("meter", "passages", "arrangement") and self.version >= 2:
                continue
            if key in ("title", "comment") and self.version >= 4:
                continue
            if key == "seed" and self.version >= 5:
                continue
            if key == "grid" and self.version >= 7:
                continue
            if key not in ("schemaVersion", "ensemble", "patterns", "statements"):
                raise _Malformed(value)
        ensemble = root.member("ensemble")
        statements = root.member("statements")
        passages_value = root.member("passages")
        arrangement_value = root.member("arrangement")
        if ensemble is None:
            raise _Malformed(root)
        if statements is None:
            if passages_value is None or arrangement_value is None:
                raise _Malformed(root)
        elif passages_value is not None or arrangement_value is not None:
            raise _Malformed(root)
        for key in ("title", "comment"):
            if root.member(key) is not None:
                self._text(root.member(key))
        seed_value = root.member("seed")
        seed = None if seed_value is None else self._seed(seed_value)
        for key, value in root.value:
            if key in ("style", "hints"):
                self._report(value, key)
        lanes = self._ensemble(ensemble)
        patterns_value = root.member("patterns")
        patterns = self._patterns(patterns_value) if patterns_value is not None else {}
        meter_value = root.member("meter")
        meter = self._meter(meter_value) if meter_value is not None else None
        if statements is None:
            passages = self._passages(
                passages_value, lanes, meter_value is not None, seed is not None
            )
            arrangement = self._arrangement(arrangement_value, passages, lanes, meter)
        else:
            found = self._statements(
                statements, lanes, meter_value is not None, None, seed is not None
            )
            plays = found[0]
            passages = {None: Passage(None, None, *found)}
            arrangement = None
            played = {play.lane for play in plays}
            for name, value in ensemble.member("lanes").value:
                if name not in played:
                    self._report(value, "unconstrained lane")
        grid = None
        if root.member("grid") is not None:
            grid = self._grid(root.member("grid"), lanes, passages, arrangement, seed is not None)
        return Document(
            seed,
            lanes,
            patterns,
            meter,
            list(passages.values()),
            arrangement,
            grid,
        )

    @staticmethod
    def _text(value):
        """A title or a comment is any string. It is judged and not kept, since it has
        no part in a performance (section 4)."""
        if value.kind != "string":
            raise _Malformed(value)

    def _seed(self, value):
        if not 0 <= self._integer(value) <= GREATEST_SEED:
            raise _Malformed(value)
        return value.value

    # -- ensemble --

    def _ensemble(self, ensemble):
        if ensemble.kind != "object":
            raise _Malformed(ensemble)
        for key, value in ensemble.value:
            if key not in ("lanes", "template"):
                raise _Malformed(value)
        lanes_value = ensemble.member("lanes")
        if lanes_value is None:
            raise _Malformed(ensemble)
        lanes = {}
        for key, value in ensemble.value:
            if key == "template":
                self._report(value, "ensemble.template")
            else:
                lanes = self._lanes(value)
        return lanes

    def _lanes(self, lanes_value):
        if lanes_value.kind != "object":
            raise _Malformed(lanes_value)
        for name, value in lanes_value.value:
            if not is_name(name):
                raise _Malformed(value)
        return {name: self._lane(value) for name, value in lanes_value.value}

    def _lane(self, lane):
        if lane.kind != "object":
            raise _Malformed(lane)
        for key, value in lane.value:
            if key in ("comment", "voices", "pitch") and self.version >= 4:
                continue
            if key in ("lengths", "dynamics") and self.version >= 6:
                continue
            if key not in ("pulse", "stratum", "articulation"):
                raise _Malformed(value)
        if lane.member("pulse") is None:
            raise _Malformed(lane)
        pulse = stratum = tuning = None
        voices = lengths = dynamics = ()
        for key, value in lane.value:
            if key == "pulse":
                pulse = self._pulse(value)
            elif key == "stratum":
                if value.kind != "string" or value.value not in ("low", "mid", "high"):
                    raise _Malformed(value)
                stratum = value.value
            elif key == "comment":
                self._text(value)
            elif key == "voices":
                voices = self._different(value, self._name)
            elif key == "lengths":
                lengths = self._different(value, self._length)
            elif key == "dynamics":
                dynamics = self._different(value, lambda item: self._declared(item, MARKS))
            elif key == "pitch":
                tuning = self._tuning(value)
            else:
                self._report(value, "lanes.*.articulation")
        return Lane(pulse, stratum, voices, tuning, lengths, dynamics)

    def _different(self, value, read):
        """The items a lane lists, each as read gives it: at least one, each once."""
        items = {}
        for value_of_item in self._filled(value):
            item = read(value_of_item)
            if item in items:
                raise _Malformed(value_of_item)
            items[item] = True
        return tuple(items)

    def _length(self, value, among=None):
        """A length as a reduced "p/q", and one of among when that is given."""
        length = "%d/%d" % self._pulse(value)
        if among is not None and length not in among:
            raise _Malformed(value)
        return length

    def _tuning(self, value):
        """A lane's pitch: its unit and its range, both there, and its origin."""
        if value.kind != "object":
            raise _Malformed(value)
        for key, item in value.value:
            if key not in ("unit", "range") + (("origin",) if self.version >= 6 else ()):
                raise _Malformed(item)
        if value.member("unit") is None or value.member("range") is None:
            raise _Malformed(value)
        unit = low = high = origin = None
        for key, item in value.value:
            if key == "unit":
                unit = read_unit(item.value) if item.kind == "string" else None
                if unit is None:
                    raise _Malformed(item)
            elif key == "origin":
                origin = read_origin(item.value) if item.kind == "string" else None
                if origin is None:
                    raise _Malformed(item)
            else:
                fault = range_fault(item)
                if fault is not None:
                    raise _Malformed(fault)
                low, high = (end.value for end in item.value)
        return Tuning(unit, low, high, origin)

    @staticmethod
    def _pulse(value):
        pulse = read_pulse(value.value) if value.kind == "string" else None
        if pulse is None:
            raise _Malformed(value)
        return pulse

    # -- patterns --

    def _patterns(self, patterns_value):
        if patterns_value.kind != "object":
            raise _Malformed(patterns_value)
        for name, value in patterns_value.value:
            if not is_name(name):
                raise _Malformed(value)
        return {name: self._expression(value, 1) for name, value in patterns_value.value}

    # -- meter --

    def _meter(self, meter):
        if meter.kind == "string" and meter.value in _METER_STRINGS:
            return _METER_STRINGS[meter.value]
        if meter.kind != "object":
            raise _Malformed(meter)
        for key, value in meter.value:
            if key not in ("pulse", "levels", "groups"):
                raise _Malformed(value)
        keys = meter.keys()
        if "pulse" not in keys or ("levels" in keys) == ("groups" in keys):
            raise _Malformed(meter)
        pulse = levels = None
        for key, value in meter.value:
            if key == "pulse":
                pulse = self._pulse(value)
            elif key == "groups":
                levels = self._groups(value)
            else:
                levels = self._levels(value)
        return Meter(pulse, levels)

    def _groups(self, groups):
        """The levels that groups stand for."""
        if groups.kind != "array" or not groups.value:
            raise _Malformed(groups)
        sizes = []
        for item in groups.value:
            if not _is_integer(item) or item.value < 1:
                raise _Malformed(item)
            sizes.append(item.value)
        return [("bar", _every(sum(sizes))), ("beat", Expr("cells", sizes))]

    def _levels(self, levels_value):
        if levels_value.kind != "array":
            raise _Malformed(levels_value)
        levels = {}
        for level in levels_value.value:
            if level.kind != "object":
                raise _Malformed(level)
            for key, value in level.value:
                if key not in ("name", "pattern"):
                    raise _Malformed(value)
            if level.member("name") is None or level.member("pattern") is None:
                raise _Malformed(level)
            name = pattern = None
            for key, value in level.value:
                if key == "name":
                    name = self._name(value)
                    if name in levels:
                        raise _Malformed(level)
                else:
                    pattern = self._expression(value, 1)
            levels[name] = pattern
        if "bar" not in levels:
            raise _Malformed(levels_value)
        return list(levels.items())

    # -- statements --

    def _statements(self, statements, lanes, has_meter, passages, has_seed):
        """The plays, the breaks, the changes, the shifts, the choices and the laws. has_meter
        is whether a meter is in force, passages the names of the document's passages, or None
        when these are the document's own statements and not a passage's, and has_seed whether
        the document has a seed."""
        if statements.kind != "array":
            raise _Malformed(statements)
        plays, breaks, changes, shifts, choices, laws = [], [], [], [], [], []
        # chosen holds (kind, lane) of each choice and each law: what one of CHOICES names is given
        # to a lane by one of either.
        played, chosen = set(), set()
        choosing = CHOICES if self.version >= 6 else CHOICES[:2] if self.version >= 4 else ()
        allowed = ("play", "process") + choosing
        for index, statement in enumerate(statements.value):
            if statement.kind != "object":
                raise _Malformed(statement)
            for key, value in statement.value:
                if key not in allowed and key not in RESERVED_STATEMENTS:
                    raise _Malformed(value)
            if len(statement.value) != 1:
                raise _Malformed(statement)
            key, value = statement.value[0]
            if key == "play":
                plays.append(self._play(index, statement, value, lanes, played, has_meter))
            elif key in choosing:
                choice = self._choice(index, key, value, lanes, has_meter)
                if (key, choice.lane) in chosen:
                    raise _Malformed(statement)
                chosen.add((key, choice.lane))
                choices.append(choice)
            elif key == "law" and self.version >= 5:
                law = self._law(index, value, lanes, has_meter, passages, has_seed)
                if (law.kind, law.lane) in chosen:
                    raise _Malformed(statement)
                chosen.add((law.kind, law.lane))
                laws.append(law)
            elif key != "process":
                self._report(value, key)
            elif self.version < 3:
                kind = value.member("type") if value.kind == "object" else None
                transition = kind is not None and kind.kind == "string" and kind.value == "transition"
                self._report(value, "transition" if transition else "process")
            else:
                process = self._process(index, value, lanes, has_meter)
                if isinstance(process, Break):
                    breaks.append(process)
                elif process is not None:
                    alike = shifts if isinstance(process, Shift) else changes
                    if any(self._overlap(process, earlier) for earlier in alike):
                        raise _Malformed(statement)
                    alike.append(process)
        return plays, breaks, changes, shifts, choices, laws

    @staticmethod
    def _overlap(a, b):
        return a.lane == b.lane and a.begin < b.end and b.begin < a.end

    def _process(self, index, process, lanes, has_meter):
        """A Break, a Change or a Shift, or None for a type the language reserves, which is
        reported."""
        if process.kind != "object":
            raise _Malformed(process)
        kind = process.member("type")
        if kind is None:
            raise _Malformed(process)
        if kind.kind != "string" or kind.value not in PROCESSES + RESERVED_PROCESSES:
            raise _Malformed(kind)
        if kind.value in RESERVED_PROCESSES:
            self._report(process, kind.value)
            return None
        if kind.value == "break":
            return self._break(index, process, lanes, has_meter)
        return self._spanned(index, kind.value, process, lanes, has_meter)

    @staticmethod
    def _process_keys(process, keys):
        """A process has these keys, every one, and no other."""
        for key, value in process.value:
            if key not in keys:
                raise _Malformed(value)
        if len(process.value) != len(keys):
            raise _Malformed(process)

    def _break(self, index, process, lanes, has_meter):
        self._process_keys(process, ("type", "lanes", "every", "length"))
        named = every = length = None
        for key, value in process.value:
            if key == "lanes":
                named = self._process_lanes(value, lanes)
            elif key == "every":
                every = self._bars(value)
            elif key == "length":
                length = self._bars(value)
        if not has_meter:
            raise _Malformed(process.member("every").member("bars"))
        if length >= every:
            raise _Malformed(process.member("length"))
        return Break(index, named, every, length)

    def _spanned(self, index, kind, process, lanes, has_meter):
        """A process of one lane over a span: a Change or a Shift."""
        shift = kind == Shift.type
        self._process_keys(process, ("type", "lane", "span") + (("offset",) if shift else ()))
        lane = begin = end = offset = None
        for key, value in process.value:
            if key == "lane":
                lane = self._declared(value, lanes)
            elif key == "span":
                begin, end = self._span(value)
            elif key == "offset":
                offset = self._integer(value)
        if not has_meter:
            raise _Malformed(process.member("span"))
        if shift:
            return Shift(index, lane, begin, end, offset)
        return Change(index, kind, lane, begin, end)

    def _span(self, value):
        """The bars a span written [from, to] begins and ends at."""
        first, second = self._array(value, 2)
        begin = self._integer(first)
        if begin < 0:
            raise _Malformed(first)
        end = self._integer(second)
        if end <= begin:
            raise _Malformed(value)
        return begin, end

    def _process_lanes(self, value, lanes):
        """The lanes a process names: declared, each once, and at least one."""
        if value.kind != "array" or not value.value:
            raise _Malformed(value)
        named = []
        for item in value.value:
            lane = self._declared(item, lanes)
            if lane in named:
                raise _Malformed(item)
            named.append(lane)
        return named

    def _bars(self, value):
        """The number in a length of time written {"bars": n}."""
        if value.kind != "object":
            raise _Malformed(value)
        for key, item in value.value:
            if key != "bars":
                raise _Malformed(item)
        bars = value.member("bars")
        if bars is None:
            raise _Malformed(value)
        if self._integer(bars) < 1:
            raise _Malformed(bars)
        return bars.value

    def _then(self, value, changed, has_meter, tuning=None, distances=None):
        """[(bar, Expr)]: what a lane or its scale changes to, changed being the key of each Expr,
        in items of growing bars (section 3.5). A scale may have an origin beside it, for which
        tuning is its lane's, and distances that of a Choice, to which it is added."""
        origin = self._origin_key() if changed == "from" else ()
        then = []
        for item in self._filled(value):
            if item.kind != "object":
                raise _Malformed(item)
            for key, part in item.value:
                if key not in ("at", changed) + origin:
                    raise _Malformed(part)
            if item.member("at") is None or item.member(changed) is None:
                raise _Malformed(item)
            at = expr = None
            for key, part in item.value:
                if key == changed:
                    expr = self._expression(part, 1)
                    continue
                if key == "origin":
                    distances["then/%d/from" % len(then)] = self._distance(part, tuning)
                    continue
                at = self._integer(part)
                if at < 1 or (then and at <= then[-1][0]) or not has_meter:
                    raise _Malformed(part)
            then.append((at, expr))
        return then

    def _play(self, index, statement, play, lanes, played, has_meter):
        if play.kind != "object":
            raise _Malformed(play)
        for key, value in play.value:
            if key not in ("lane", "pattern", "accent") + self._then_key():
                raise _Malformed(value)
        if play.member("lane") is None or play.member("pattern") is None:
            raise _Malformed(play)
        lane = pattern = None
        accents, accent_is_list, then = [], False, []
        for key, value in play.value:
            if key == "lane":
                lane = self._declared(value, lanes)
                if lane in played:
                    raise _Malformed(statement)
                played.add(lane)
            elif key == "pattern":
                pattern = self._expression(value, 1)
            elif key == "then":
                then = self._then(value, "pattern", has_meter)
            elif self.version >= 2 and value.kind == "array":
                if not value.value:
                    raise _Malformed(value)
                accents = [self._accent(item) for item in value.value]
                accent_is_list = True
            else:
                accents = [self._accent(value)]
        return Play(index, lane, pattern, accents, accent_is_list, then)

    def _then_key(self):
        """The key of the changes of a statement that may have them, from version 7."""
        return ("then",) if self.version >= 7 else ()

    def _origin_key(self):
        """The key of the note a sieve is counted from, where one may stand, from version 9."""
        return ("origin",) if self.version >= 9 else ()

    @staticmethod
    def _distance(value, tuning):
        """How many units of a lane's tuning, or None, the lane's origin is above the note that an
        origin beside a sieve is, below 0 where it is below it. It is a whole number, and is found
        exactly (section 3.9)."""
        note = read_origin(value.value) if value.kind == "string" else None
        if note is None or tuning is None or tuning.origin is None:
            raise _Malformed(value)
        p, q = tuning.unit
        distance, rest = divmod((tuning.origin - note) * q, len(NOTES) * p)
        if rest or not INT64_MIN <= distance <= INT64_MAX:
            raise _Malformed(value)
        return distance

    def _choice(self, index, kind, choice, lanes, has_meter):
        """A statement of one of CHOICES: they differ in what the lane must have and in what an item
        is, and a pitch may have a from, a then and an origin."""
        if choice.kind != "object":
            raise _Malformed(choice)
        allowed = ("lane", "cycle", "where", "else")
        if kind == "pitch" and self.version >= 6:
            allowed += ("from",) + self._then_key() + self._origin_key()
        for key, value in choice.value:
            if key not in allowed:
                raise _Malformed(value)
        needed = set(choice.keys()) - {"from", "then", "origin"}
        if needed not in ({"lane", "cycle"}, {"lane", "where", "else"}):
            raise _Malformed(choice)
        # The lane is read first, wherever it is written: the rest depends on what it has.
        lane = self._declared(choice.member("lane"), lanes)
        read = {"pitch": self._step, "length": self._length}.get(kind, self._declared)
        among = lanes[lane].among(kind)
        if not among:
            raise _Malformed(choice.member("lane"))
        if choice.member("from") is not None:
            # A number counts members, and whether there is such a one is not a matter of reading.
            def read(value, _):
                return self._integer(value)

        cycle = where = otherwise = source = None
        then, distances = [], {}
        for key, value in choice.value:
            if key == "cycle":
                cycle = [read(item, among) for item in self._filled(value)]
            elif key == "where":
                where = [self._where(item, read, among) for item in self._filled(value)]
            elif key == "else":
                otherwise = read(value, among)
            elif key == "from":
                source = self._expression(value, 1)
            elif key == "then":
                then = self._then(value, "from", has_meter, among, distances)
            elif key == "origin":
                distances[None] = self._distance(value, among)
                if choice.member("from") is None and choice.member("then") is None:
                    raise _Malformed(value)
        return Choice(index, kind, lane, cycle, where, otherwise, source, then, distances)

    def _law(self, index, law, lanes, has_meter, passages, has_seed):
        """passages holds the names of the document's passages, or is None at its root."""
        if law.kind != "object":
            raise _Malformed(law)
        allowed = ("lane", "in", "loop") + (LAWS + ("from",) if self.version >= 6 else LAWS[:3])
        allowed += ("then", "to", "span") if self.version >= 7 else ()
        allowed += self._origin_key()
        if passages is not None:
            allowed += ("again", "like") if self.version >= 6 else ("again",)
        for key, value in law.value:
            if key not in allowed:
                raise _Malformed(value)
        kinds = [key for key in law.keys() if key in LAWS]
        if law.member("lane") is None or len(kinds) != 1:
            raise _Malformed(law)
        kind = kinds[0]
        if kind != "keep" and any(key in ("in", "to", "span") for key in law.keys()):
            raise _Malformed(law)
        if (law.member("to") is None) != (law.member("span") is None):
            raise _Malformed(law)
        if (law.member("from") or law.member("then")) is not None and kind != "pitch":
            raise _Malformed(law)
        if (passages is not None and law.member("again") is None) or not has_seed:
            raise _Malformed(law)
        # The lane is read first, wherever it is written: the weights depend on what it has.
        lane = self._declared(law.member("lane"), lanes)
        among = None if kind == "keep" else lanes[lane].among(kind)
        if kind != "keep" and not among:
            raise _Malformed(law.member("lane"))
        keep = to = span = within = weights = where = otherwise = None
        source = loop = again = like = None
        then, distances = [], {}
        for key, value in law.value:
            if key == "keep":
                keep = self._chance(value)
            elif key == "to":
                to = self._chance(value)
            elif key == "span":
                span = self._span(value)
                if not has_meter:
                    raise _Malformed(value)
            elif key == "in":
                within = self._accent(value)
            elif key == "loop":
                loop = self._bars(value)
                if not has_meter:
                    raise _Malformed(value.member("bars"))
            elif key == "again":
                again = self._declared(value, AGAIN)
            elif key == "like":
                like = self._declared(value, passages)
            elif key == "from":
                source = self._expression(value, 1)
            elif key == "then":
                then = self._then(value, "from", has_meter, among, distances)
            elif key == "origin":
                distances[None] = self._distance(value, lanes[lane].tuning)
                if not self._has_sieve(law):
                    raise _Malformed(value)
            elif key in ("voice", "length", "dynamic"):
                # A length is listed reduced, so a key that is not reduced is none of them.
                given = self._weights(value, set(among).__contains__)
                weights = {item: given[item] for item in among if given.get(item)}
            elif key == "pitch":
                if self.version >= 6 and value.kind == "string" and value.value == "any":
                    continue
                keys = value.keys() if value.kind == "object" else ()
                if self.version >= 9 and ("where" in keys or "else" in keys):
                    where, otherwise = self._weights_by_pattern(value, among, distances)
                    continue
                scaled = law.member("from") is not None
                given = self._weights(
                    value, lambda text: self._is_step(text, None if scaled else among)
                )
                weights = {int(step): weight for step, weight in given.items()}
        return Law(
            index,
            kind,
            lane,
            keep,
            to,
            span,
            within,
            weights,
            where,
            otherwise,
            source,
            loop,
            again,
            like,
            then,
            distances,
        )

    @staticmethod
    def _has_sieve(law):
        """Whether a law has something that its origin could count: a from, a then, or a where that
        gives weights."""
        if law.member("from") is not None or law.member("then") is not None:
            return True
        pitch = law.member("pitch")
        return pitch is not None and pitch.kind == "object" and pitch.member("where") is not None

    @staticmethod
    def _chance(value):
        chance = read_chance(value.value) if value.kind == "string" else None
        if chance is None:
            raise _Malformed(value)
        return chance

    def _weights(self, value, is_item):
        """The weights of a law, as written; is_item tells whether a key is something that the lane
        has, or a number that counts members."""
        if value.kind != "object":
            raise _Malformed(value)
        for key, weight in value.value:
            if not is_item(key) or not 0 <= self._integer(weight) <= GREATEST_WEIGHT:
                raise _Malformed(weight)
        if not 1 <= sum(weight.value for _, weight in value.value) <= GREATEST_WEIGHT:
            raise _Malformed(value)
        return {key: weight.value for key, weight in value.value}

    def _weights_by_pattern(self, value, tuning, distances):
        """The weights of a law for pitch given by pattern: ([(weight, Expr)], the weight of a step
        in none of them). What they add up to is found when the law is evaluated. tuning is its
        lane's, and distances that of the Law, to which each item with an origin adds its own."""
        self._both(value, "where", "else")
        where = otherwise = None
        for key, part in value.value:
            if key == "else":
                otherwise = self._weight(part)
                continue
            if part.kind != "array" or not part.value:
                raise _Malformed(part)
            where = []
            for position, item in enumerate(part.value):
                weight, chosen, distance = self._weight_where(item, tuning)
                where.append((weight, chosen))
                if distance is not None:
                    distances["pitch/where/%d/in" % position] = distance
        return where, otherwise

    def _weight_where(self, item, tuning):
        """A place in a where of weights: (the weight of the steps it contains, an Expr, the
        distance of its origin or None when it has none)."""
        if item.kind != "object":
            raise _Malformed(item)
        self._both(item, "weight", "in", "origin")
        weight = chosen = distance = None
        for key, value in item.value:
            if key == "weight":
                weight = self._weight(value)
            elif key == "origin":
                distance = self._distance(value, tuning)
            else:
                chosen = self._expression(value, 1)
        return weight, chosen, distance

    @staticmethod
    def _both(value, first, second, *others):
        """Refuse an object that has not the two keys, or has one that is neither they nor one of
        others."""
        for key, part in value.value:
            if key not in (first, second, *others):
                raise _Malformed(part)
        for key in (first, second):
            if value.member(key) is None:
                raise _Malformed(value)

    @staticmethod
    def _weight(value):
        if not _is_integer(value) or not 0 <= value.value <= GREATEST_WEIGHT:
            raise _Malformed(value)
        return value.value

    @staticmethod
    def _is_step(text, tuning):
        """Whether text writes a step in the range of a lane's tuning, or any when it is None."""
        step = read_step(text)
        return step is not None and (tuning is None or tuning.low <= step <= tuning.high)

    def _step(self, value, tuning):
        """An integer in the range of a lane's tuning."""
        if not tuning.low <= self._integer(value) <= tuning.high:
            raise _Malformed(value)
        return value.value

    def _where(self, item, read, among):
        """A place in a where: (the item it uses, an Expr or a LevelName)."""
        if item.kind != "object":
            raise _Malformed(item)
        for key, value in item.value:
            if key not in ("use", "in"):
                raise _Malformed(value)
        if len(item.value) != 2:
            raise _Malformed(item)
        use = chosen = None
        for key, value in item.value:
            if key == "use":
                use = read(value, among)
            else:
                chosen = self._accent(value)
        return use, chosen

    def _accent(self, value):
        """An accent alone, an item of a list, or the in of a choice or a law: a
        LevelName or an Expr."""
        if self.version < 2 or value.kind != "object" or value.member("meter") is None:
            return self._expression(value, 1)
        for key, item in value.value:
            if key != "meter":
                raise _Malformed(item)
        return LevelName(self._name(value.member("meter")))

    # -- passages and the arrangement --

    def _passages(self, passages_value, lanes, has_meter, has_seed):
        """{name: Passage} in the order written. has_meter is whether the document has
        a meter, and has_seed whether it has a seed."""
        if passages_value.kind != "object":
            raise _Malformed(passages_value)
        for name, value in passages_value.value:
            if not is_name(name):
                raise _Malformed(value)
        names = {name for name, _ in passages_value.value}
        return {
            name: self._passage(name, value, lanes, has_meter, names, has_seed)
            for name, value in passages_value.value
        }

    def _passage(self, name, passage, lanes, has_meter, names, has_seed):
        """names holds the names of all the document's passages."""
        if passage.kind != "object":
            raise _Malformed(passage)
        for key, value in passage.value:
            if key == "comment" and self.version >= 4:
                continue
            if key not in ("meter", "statements"):
                raise _Malformed(value)
        if passage.member("statements") is None:
            raise _Malformed(passage)
        has_meter = has_meter or passage.member("meter") is not None
        meter = statements = None
        for key, value in passage.value:
            if key == "meter":
                meter = self._meter(value)
            elif key == "comment":
                self._text(value)
            else:
                statements = self._statements(value, lanes, has_meter, names, has_seed)
        return Passage(name, meter, *statements)

    def _arrangement(self, arrangement, passages, lanes, meter):
        if arrangement.kind != "array" or not arrangement.value:
            raise _Malformed(arrangement)
        return [self._entry(entry, passages, lanes, meter) for entry in arrangement.value]

    def _entry(self, entry, passages, lanes, meter):
        """meter is the document's, or None."""
        if entry.kind != "object":
            raise _Malformed(entry)
        allowed = ("passage", "bars", "pulses", "of")
        allowed += ("length", "times") if self.version >= 8 else ()
        for key, value in entry.value:
            if key not in allowed:
                raise _Malformed(value)
        keys = set(entry.keys()) - {"times"}
        ways = ({"passage", "bars"}, {"passage", "pulses", "of"}, {"passage", "length"})
        if keys not in ways:
            raise _Malformed(entry)
        passage = count = of = length = None
        times = 1
        for key, value in entry.value:
            if key == "passage":
                passage = self._declared(value, passages)
            elif key == "of":
                of = self._declared(value, lanes)
            elif key == "length":
                length = self._pulse(value)
            else:
                number = self._integer(value)
                if number < 1:
                    raise _Malformed(value)
                if key == "times":
                    times = number
                else:
                    count = number
        if "bars" in keys and meter is None and passages[passage].meter is None:
            raise _Malformed(entry.member("bars"))
        return Entry(passage, count, of, length, times)

    def _grid(self, grid, lanes, passages, arrangement, has_seed):
        """arrangement is None in a document with statements, which can have no grid."""
        if arrangement is None or grid.kind != "object":
            raise _Malformed(grid)
        for key, value in grid.value:
            if key not in ("again", "keep"):
                raise _Malformed(value)
        if len(grid.value) != 2 or not has_seed:
            raise _Malformed(grid)
        again = None
        rows = {}
        # A short text can give a great many sections, so they are counted and not listed.
        sections = sum(entry.times for entry in arrangement)
        for key, value in grid.value:
            if key == "again":
                again = self._declared(value, AGAIN)
                continue
            if value.kind != "object":
                raise _Malformed(value)
            for lane, row in value.value:
                if lane not in lanes:
                    raise _Malformed(row)
                cells = iter(self._array(row, sections))
                rows[lane] = [
                    self._cell(cell, lane, passages[entry.passage])
                    for entry in arrangement
                    for cell in islice(cells, entry.times)
                ]
        return Grid(again, rows)

    def _cell(self, cell, lane, passage):
        """What a grid gives a lane in a section that plays the passage: see Grid."""
        if cell.kind == "null":
            return None
        if cell.kind == "array":
            keep, to = map(self._chance, self._array(cell, 2))
        else:
            keep, to = self._chance(cell), None
        if any(law.kind == "keep" and law.lane == lane for law in passage.laws):
            raise _Malformed(cell)
        return keep, to

    # -- expressions --

    def _expression(self, value, level):
        if level > MAX_EXPRESSION_LEVEL:
            raise _Malformed(value)
        if value.kind != "object":
            raise _Malformed(value)
        keys = value.keys()
        for key, item in value.value:
            if key in operators_of(self.version) or key == "archetype":
                continue
            if key == "steps" and "fixed" in keys:
                continue
            raise _Malformed(item)
        operators = [key for key in keys if key != "steps"]
        if len(operators) != 1:
            raise _Malformed(value)
        op = operators[0]
        if op == "fixed" and "steps" not in keys:
            raise _Malformed(value)
        if op == "archetype":
            self._report(value.member("archetype"), "archetype")
            return Expr("archetype", None)
        if op == "fixed":
            onsets = steps = None
            for key, item in value.value:
                if key == "fixed":
                    onsets = self._integers(item)
                else:
                    steps = self._integer(item)
            return Expr("fixed", (onsets, steps))
        argument = value.member(op)
        return Expr(op, self._arguments(op, argument, level))

    def _arguments(self, op, argument, level):
        if op == "euclid":
            k, n = self._array(argument, 2)
            return self._integer(k), self._integer(n)
        if op == "residue":
            m, remainders = self._array(argument, 2)
            return self._integer(m), self._integers(remainders)
        if op == "cells":
            return self._integers(argument)
        if op in ("union", "intersect"):
            if argument.kind != "array":
                raise _Malformed(argument)
            return [self._expression(item, level + 1) for item in argument.value]
        if op == "complement":
            return self._expression(argument, level + 1)
        if op == "rotate":
            inner, by = self._array(argument, 2)
            return self._expression(inner, level + 1), self._integer(by)
        if op == "moduli":
            if argument.kind != "array" or len(argument.value) not in (2, 3):
                raise _Malformed(argument)
            inner, changes, *room = argument.value
            expr = self._expression(inner, level + 1)
            if changes.kind != "object":
                raise _Malformed(changes)
            to = {}
            for key, new in changes.value:
                old = read_step(key)  # formed as a step that is a key of a law is
                if old is None:
                    raise _Malformed(new)
                to[old] = self._integer(new)
            for word in room:
                self._declared(word, ("wrap", "drop"))
            return expr, to, bool(room) and room[0].value == "drop"
        # ref
        return self._name(argument)

    @staticmethod
    def _name(value):
        if value.kind != "string" or not is_name(value.value):
            raise _Malformed(value)
        return value.value

    @staticmethod
    def _declared(value, names):
        """A string that is one of names: the lanes or the passages declared, a lane's voices, or
        words of the language."""
        if value.kind != "string" or value.value not in names:
            raise _Malformed(value)
        return value.value

    @staticmethod
    def _filled(value):
        """The items of an array that is not empty."""
        if value.kind != "array" or not value.value:
            raise _Malformed(value)
        return value.value

    @staticmethod
    def _array(value, length):
        if value.kind != "array" or len(value.value) != length:
            raise _Malformed(value)
        return value.value

    @staticmethod
    def _integer(value):
        if not _is_integer(value):
            raise _Malformed(value)
        return value.value

    def _integers(self, value):
        if value.kind != "array":
            raise _Malformed(value)
        return [self._integer(item) for item in value.value]


def _malformed(value):
    return {
        "kind": "malformed",
        "pointer": value.pointer,
        "line": value.line,
        "column": value.column,
    }


def read_document(text):
    """Return a Document, or the list of refusals reading gives."""
    try:
        root, fault = parse(text)
    except TextFault as error:
        return [{"kind": "malformed", "line": error.line, "column": error.column}]
    if fault is not None:
        return [_malformed(fault)]
    reader = _DocumentReader()
    try:
        document = reader.read(root)
    except _Malformed as error:
        return [_malformed(error.value)]
    if reader.unsupported:
        reader.unsupported.sort(key=lambda entry: entry[0])
        return [refusal for _, refusal in reader.unsupported]
    return document


__all__ = [
    "Break",
    "Change",
    "Choice",
    "Document",
    "Entry",
    "Expr",
    "Lane",
    "Law",
    "LevelName",
    "Meter",
    "NOTES",
    "Passage",
    "Play",
    "Shift",
    "Tuning",
    "is_name",
    "operators_of",
    "range_fault",
    "read_chance",
    "read_document",
    "read_origin",
    "read_pulse",
    "read_step",
    "read_unit",
]
