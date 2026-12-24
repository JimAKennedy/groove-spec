# SPDX-License-Identifier: Apache-2.0
"""Reading a document, section 4.2 of the language design.

read_document(text) returns a Document, or a list of refusals: one malformed
refusal alone, or every unsupported construct in text order.
"""

from .jsontext import TextFault, fits_int64, parse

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
)
RESERVED_STATEMENTS = (
    "role",
    "relation",
    "process",
    "section",
    "require",
    "prefer",
    "lock",
    "law",
)
MAX_EXPRESSION_LEVEL = 4
NEWEST_VERSION = 2
_LETTERS = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
_DIGITS = "0123456789"
_NAME_REST = _LETTERS + _DIGITS + "_-"


class Expr:
    """A pattern expression as written. args depend on op:

    euclid (k, n); residue (m, [r...]); cells [c...]; fixed ([o...], steps);
    union and intersect [Expr...]; complement Expr; rotate (Expr, r); ref name.
    """

    __slots__ = ("op", "args")

    def __init__(self, op, args):
        self.op = op
        self.args = args


class Play:
    """accents holds the accent patterns, strongest first, and is empty when the
    play has no accent. One pattern written alone means the same as a list of it
    (section 3.5); accent_is_list says which was written, since a refusal is
    located differently in each (section 4.3)."""

    __slots__ = ("index", "lane", "pattern", "accents", "accent_is_list")

    def __init__(self, index, lane, pattern, accents, accent_is_list):
        self.index = index
        self.lane = lane
        self.pattern = pattern
        self.accents = accents
        self.accent_is_list = accent_is_list


class Document:
    """lanes: [(name, (p, q) reduced, stratum or None)] in the order written;
    patterns: {name: Expr} as written; plays: [Play] in statement order."""

    def __init__(self, lanes, patterns, plays):
        self.lanes = lanes
        self.patterns = patterns
        self.plays = plays


class _Malformed(Exception):
    def __init__(self, value):
        super().__init__(value.pointer)
        self.value = value


def is_name(text):
    """A letter, then letters, digits, _ and -, all ASCII, and nothing else."""
    if not text or text[0] not in _LETTERS:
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


def _is_integer(value):
    return value.kind == "integer"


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
            if key not in ("schemaVersion", "ensemble", "patterns", "statements"):
                raise _Malformed(value)
        ensemble = root.member("ensemble")
        statements = root.member("statements")
        if ensemble is None or statements is None:
            raise _Malformed(root)
        for key, value in root.value:
            if key in ("style", "hints"):
                self._report(value, key)
        lanes = self._ensemble(ensemble)
        patterns_value = root.member("patterns")
        patterns = self._patterns(patterns_value) if patterns_value is not None else {}
        plays = self._statements(statements, lanes)
        played = {play.lane for play in plays}
        for name, (_, _, value) in lanes.items():
            if name not in played:
                self._report(value, "unconstrained lane")
        return Document(
            [(name, pulse, stratum) for name, (pulse, stratum, _) in lanes.items()],
            patterns,
            plays,
        )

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
        lanes = {}
        for name, value in lanes_value.value:
            lanes[name] = (*self._lane(value), value)
        return lanes

    def _lane(self, lane):
        """The lane's pulse, reduced, and its stratum, None when it states none."""
        if lane.kind != "object":
            raise _Malformed(lane)
        for key, value in lane.value:
            if key not in ("pulse", "stratum", "articulation"):
                raise _Malformed(value)
        if lane.member("pulse") is None:
            raise _Malformed(lane)
        pulse = stratum = None
        for key, value in lane.value:
            if key == "pulse":
                pulse = read_pulse(value.value) if value.kind == "string" else None
                if pulse is None:
                    raise _Malformed(value)
            elif key == "stratum":
                if value.kind != "string" or value.value not in ("low", "mid", "high"):
                    raise _Malformed(value)
                stratum = value.value
            else:
                self._report(value, "lanes.*.articulation")
        return pulse, stratum

    # -- patterns --

    def _patterns(self, patterns_value):
        if patterns_value.kind != "object":
            raise _Malformed(patterns_value)
        for name, value in patterns_value.value:
            if not is_name(name):
                raise _Malformed(value)
        return {name: self._expression(value, 1) for name, value in patterns_value.value}

    # -- statements --

    def _statements(self, statements, lanes):
        if statements.kind != "array":
            raise _Malformed(statements)
        plays = []
        played = set()
        for index, statement in enumerate(statements.value):
            if statement.kind != "object":
                raise _Malformed(statement)
            for key, value in statement.value:
                if key != "play" and key not in RESERVED_STATEMENTS:
                    raise _Malformed(value)
            if len(statement.value) != 1:
                raise _Malformed(statement)
            key, value = statement.value[0]
            if key == "process":
                kind = value.member("type") if value.kind == "object" else None
                transition = kind is not None and kind.kind == "string" and kind.value == "transition"
                self._report(value, "transition" if transition else "process")
            elif key != "play":
                self._report(value, key)
            else:
                plays.append(self._play(index, statement, value, lanes, played))
        return plays

    def _play(self, index, statement, play, lanes, played):
        if play.kind != "object":
            raise _Malformed(play)
        for key, value in play.value:
            if key not in ("lane", "pattern", "accent"):
                raise _Malformed(value)
        if play.member("lane") is None or play.member("pattern") is None:
            raise _Malformed(play)
        lane = pattern = None
        accents, accent_is_list = [], False
        for key, value in play.value:
            if key == "lane":
                if value.kind != "string" or value.value not in lanes:
                    raise _Malformed(value)
                if value.value in played:
                    raise _Malformed(statement)
                played.add(value.value)
                lane = value.value
            elif key == "pattern":
                pattern = self._expression(value, 1)
            elif self.version >= 2 and value.kind == "array":
                if not value.value:
                    raise _Malformed(value)
                accents = [self._expression(item, 1) for item in value.value]
                accent_is_list = True
            else:
                accents = [self._expression(value, 1)]
        return Play(index, lane, pattern, accents, accent_is_list)

    # -- expressions --

    def _expression(self, value, level):
        if level > MAX_EXPRESSION_LEVEL:
            raise _Malformed(value)
        if value.kind != "object":
            raise _Malformed(value)
        keys = value.keys()
        for key, item in value.value:
            if key in OPERATORS or key == "archetype":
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
        # ref
        if argument.kind != "string" or not is_name(argument.value):
            raise _Malformed(argument)
        return argument.value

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


__all__ = ["Document", "Expr", "Play", "is_name", "read_document", "read_pulse"]
