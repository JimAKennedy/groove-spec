# SPDX-License-Identifier: Apache-2.0
"""The pattern stratum, section 3.1 of the language design.

A pattern is a periodic set of integers. It is held here as its period as written
and the onsets in [0, period). Equality of patterns is equality of the sets they
denote; the period is carried for display and for the lane's period (section 3.5).
"""


def gcd(a, b):
    while b:
        a, b = b, a % b
    return a


def lcm(a, b):
    return a // gcd(a, b) * b


class Pattern:
    __slots__ = ("period", "onsets")

    def __init__(self, period, onsets):
        self.period = period
        self.onsets = frozenset(onsets)

    def over(self, length):
        """The onsets in [0, length), length a multiple of the period."""
        return {onset + start for start in range(0, length, self.period) for onset in self.onsets}

    def reduced_period(self):
        """The shortest period that repeats: the least d dividing the period
        for which shifting by d gives the same set."""
        for d in range(1, self.period + 1):
            if self.period % d == 0 and all(
                (onset + d) % self.period in self.onsets for onset in self.onsets
            ):
                return d
        return self.period


class EvaluationFault(Exception):
    """kind is invalid-argument, unknown-name or circular-name; name is set for
    the last two."""

    def __init__(self, kind, name=None):
        super().__init__(kind if name is None else "%s %s" % (kind, name))
        self.kind = kind
        self.name = name


def _invalid():
    return EvaluationFault("invalid-argument")


def bjorklund(k, n):
    """euclid [k, n] as a string of 1 and 0, by the sequence pairing that
    Toussaint (2005) describes for Bjorklund's algorithm."""
    if k == 0:
        return [0] * n
    leading = [[1] for _ in range(k)]
    remainder = [[0] for _ in range(n - k)]
    while len(remainder) > 1:
        paired = min(len(leading), len(remainder))
        new_leading = [leading[i] + remainder[i] for i in range(paired)]
        if len(leading) > paired:
            new_remainder = leading[paired:]
        else:
            new_remainder = remainder[paired:]
        leading, remainder = new_leading, new_remainder
    return [pulse for sequence in leading + remainder for pulse in sequence]


def _euclid(k, n):
    if n <= 0 or k < 0 or k > n:
        raise _invalid()
    pulses = bjorklund(k, n)
    return Pattern(n, [i for i, pulse in enumerate(pulses) if pulse])


def _residue(m, remainders):
    if m <= 0 or not remainders:
        raise _invalid()
    if len(set(remainders)) != len(remainders):
        raise _invalid()
    if any(not 0 <= r < m for r in remainders):
        raise _invalid()
    return Pattern(m, remainders)


def _cells(sizes):
    if not sizes or any(size <= 0 for size in sizes):
        raise _invalid()
    onsets, start = [], 0
    for size in sizes:
        onsets.append(start)
        start += size
    return Pattern(start, onsets)


def _fixed(onsets, steps):
    if steps <= 0:
        raise _invalid()
    if len(set(onsets)) != len(onsets):
        raise _invalid()
    if any(not 0 <= onset < steps for onset in onsets):
        raise _invalid()
    return Pattern(steps, onsets)


def _combine(parts, keep_all):
    period = 1
    for part in parts:
        period = lcm(period, part.period)
    sets = [part.over(period) for part in parts]
    combined = set.intersection(*sets) if keep_all else set.union(*sets)
    return Pattern(period, combined)


class Evaluator:
    """Evaluates expressions against a document's named patterns.

    The path is the list of names whose ref has been read and whose pattern is
    still being read; a ref to a name already on it is the cycle (section 3.1).
    """

    def __init__(self, patterns):
        self.patterns = patterns

    def evaluate(self, expr):
        return self._eval(expr, [])

    def _eval(self, expr, path):
        op, args = expr.op, expr.args
        if op == "euclid":
            return _euclid(*args)
        if op == "residue":
            return _residue(*args)
        if op == "cells":
            return _cells(args)
        if op == "fixed":
            return _fixed(*args)
        if op in ("union", "intersect"):
            parts = [self._eval(part, path) for part in args]
            if not parts:
                raise _invalid()
            return _combine(parts, keep_all=(op == "intersect"))
        if op == "complement":
            inner = self._eval(args, path)
            return Pattern(inner.period, set(range(inner.period)) - inner.onsets)
        if op == "rotate":
            inner_expr, by = args
            inner = self._eval(inner_expr, path)
            return Pattern(inner.period, {(onset + by) % inner.period for onset in inner.onsets})
        if op == "ref":
            if args not in self.patterns:
                raise EvaluationFault("unknown-name", args)
            if args in path:
                raise EvaluationFault("circular-name", args)
            return self._eval(self.patterns[args], path + [args])
        raise ValueError("cannot evaluate %r" % op)

    def operators(self, expr):
        """The operators an expression uses, depth first and left to right, a
        ref counting as ref and then read as its target. Repeats included."""
        found = []
        self._operators(expr, found)
        return found

    def _operators(self, expr, found):
        found.append(expr.op)
        if expr.op in ("union", "intersect"):
            for part in expr.args:
                self._operators(part, found)
        elif expr.op == "complement":
            self._operators(expr.args, found)
        elif expr.op == "rotate":
            self._operators(expr.args[0], found)
        elif expr.op == "ref":
            self._operators(self.patterns[expr.args], found)

    def names_reached(self, expr, reached):
        """Add to reached every named pattern expr refers to, directly or not."""
        if expr.op in ("union", "intersect"):
            for part in expr.args:
                self.names_reached(part, reached)
        elif expr.op == "complement":
            self.names_reached(expr.args, reached)
        elif expr.op == "rotate":
            self.names_reached(expr.args[0], reached)
        elif expr.op == "ref" and expr.args not in reached:
            reached.add(expr.args)
            if expr.args in self.patterns:
                self.names_reached(self.patterns[expr.args], reached)
