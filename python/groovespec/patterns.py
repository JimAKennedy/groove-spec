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
        for which shifting by d gives the same set.

        The shifts that change nothing are the multiples of that d, so it is
        found by dividing the period by its prime factors while the set still
        repeats."""
        least, rest, factor = self.period, self.period, 2
        while rest > 1:
            if factor * factor > rest:
                factor = rest
            if rest % factor:
                factor += 1
                continue
            rest //= factor
            if self._repeats_after(least // factor):
                least //= factor
        return least

    def _repeats_after(self, d):
        return all((onset + d) % self.period in self.onsets for onset in self.onsets)


def accent_levels(hits, accents):
    """{hit: level} for the accented hits: the position, counting from 1, of the
    first of accents that contains the hit (section 3.5)."""
    levels = {}
    rest = hits
    for level, accent in enumerate(accents, 1):
        met = {hit for hit in rest if hit % accent.period in accent.onsets}
        levels.update(dict.fromkeys(met, level))
        rest = rest - met
    return levels


def lane_repeats_after(pattern, accents):
    """The shortest period after which a lane repeats, every hit at the same accent
    level (section 4.1); accents is empty when the lane has none.

    A shift keeps every hit's level exactly when, for each level, it keeps the hits
    of that level or a stronger one, which are the hits that meet the union of the
    accents so far. So the period is the lcm of the hits' and of each of those
    sets'. The unions are written out over the accents' own periods only."""
    needs = pattern.reduced_period()
    stronger = None
    for accent in accents:
        stronger = accent if stronger is None else _combine([stronger, accent], keep_all=False)
        needs = lcm(needs, meeting_period(pattern, stronger))
    return needs


def cycle_period(pattern, items):
    """How many pulses it takes for a count of the hits of pattern, taken by turns of
    items, to start again together with the pattern, both as written (section 3.8); 1
    when there is no hit to count."""
    hits = len(pattern.onsets)
    return pattern.period * items // gcd(hits, items) if hits else 1


def cycle_repeats_after(pattern, cycle):
    """The shortest period after which the hits of pattern repeat, each with the same
    item of cycle, taken in turn (section 4.1).

    A shift that keeps the hits moves the count on by the hits it passes, and keeps the
    items exactly when that is a multiple of the shortest period of the cycle itself."""
    if not pattern.onsets:
        return 1
    places = {}
    for place, item in enumerate(cycle):
        places.setdefault(item, []).append(place)
    turns = 1
    for part in places.values():
        turns = lcm(turns, Pattern(len(cycle), part).reduced_period())
    least = pattern.reduced_period()
    return cycle_period(Pattern(least, [o for o in pattern.onsets if o < least]), turns)


def where_repeats_after(pattern, uses, chosen, otherwise):
    """The shortest period after which the hits of pattern repeat, each with the same
    voice, a hit taking the first of uses whose Pattern in chosen contains it, or
    otherwise (section 4.1).

    A shift that keeps the hits keeps their voices exactly when it keeps the hits of
    each voice. Those of otherwise need no look: they are the rest of the hits."""
    period = 1
    for part in chosen:
        period = lcm(period, part.period)
    taken = {}
    rest = set(range(period))
    for use, part in zip(uses, chosen):
        met = rest & part.over(period)
        taken.setdefault(use, set()).update(met)
        rest -= met
    needs = pattern.reduced_period()
    for use, pulses in taken.items():
        if use != otherwise:
            needs = lcm(needs, meeting_period(pattern, Pattern(period, pulses)))
    return needs


def change_bars(kind, hits, bars):
    """When each hit of a pattern comes in a construction, or goes in a reduction, in the
    order of their pulses: the bars passed since the span began. hits is the number of
    hits in one period of the pattern and bars the length of the span (section 3.4).

    Hit k is there in a construction from the first i for which hits * i / bars is k or
    more. A reduction is the same backwards: hit k is there while bars - i is at least
    that, so it goes one bar later than the last such i."""
    comes = [-(-k * bars // hits) for k in range(1, hits + 1)]
    return comes if kind == "construction" else [bars - bar + 1 for bar in comes]


def shift_moments(start, end, bars):
    """[(bars passed, offset)]: when a lane that moves from the offset start to end over
    a span of bars is at a new offset, and which (section 3.4).

    After i bars it has moved by the whole part of moves * i / bars pulses. So it reaches
    pulse m of them at the first i for which that is m, and where it moves more pulses
    than there are bars, it is somewhere new at every bar."""
    moves, way = abs(end - start), 1 if end > start else -1
    if moves > bars:
        return [(i, start + way * (moves * i // bars)) for i in range(1, bars + 1)]
    return [(-(-m * bars // moves), start + way * m) for m in range(1, moves + 1)]


def changes_repeat_after(pattern, changes):
    """The shortest period after which the hits of pattern repeat, each with the same
    times in every one of changes (section 4.1), which are (kind, bars of the span).

    A shift keeps the times exactly when it keeps each set of hits that share all of
    them, so the period is the lcm of those sets'."""
    onsets = sorted(pattern.onsets)
    times = zip(*(change_bars(kind, len(onsets), bars) for kind, bars in changes))
    together = {}
    for onset, key in zip(onsets, times):
        together.setdefault(key, []).append(onset)
    needs = 1
    for part in together.values():
        needs = lcm(needs, Pattern(pattern.period, part).reduced_period())
    return needs


def meeting_period(pattern, accent):
    """The shortest period of the hits of pattern that accent contains.

    A hit and an accent ever meet when they agree modulo the gcd of the two
    periods. Leave out of each pattern the onsets that never meet one of the
    other's: a shift then keeps the accented hits exactly when it keeps both
    remainders, so their shortest period is the lcm of the remainders' and the lane
    need not be written out in full."""
    common = gcd(pattern.period, accent.period)
    meeting = {o % common for o in pattern.onsets} & {o % common for o in accent.onsets}
    needs = 1
    for part in (pattern, accent):
        met = Pattern(part.period, [o for o in part.onsets if o % common in meeting])
        needs = lcm(needs, met.reduced_period())
    return needs


class EvaluationFault(Exception):
    """kind is invalid-argument, unknown-name or circular-name, or this evaluator's own
    too-much-work; name is set for the second and the third, and limit for the last."""

    def __init__(self, kind, name=None, limit=None):
        super().__init__(kind if name is None else "%s %s" % (kind, name))
        self.kind = kind
        self.name = name
        self.limit = limit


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


def _check_euclid(k, n):
    if n <= 0 or k < 0 or k > n:
        raise _invalid()


def _euclid(k, n):
    _check_euclid(k, n)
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


def _children(expr):
    """The sub-expressions an expression reads, in order; a ref has none here."""
    if expr.op in ("union", "intersect"):
        return expr.args
    if expr.op == "complement":
        return [expr.args]
    if expr.op in ("rotate", "moduli"):
        return [expr.args[0]]
    return []


def _apply(expr, parts):
    """An expression's pattern from its arguments and its parts' patterns."""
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
        if not parts:
            raise _invalid()
        return _combine(parts, keep_all=(op == "intersect"))
    if op == "complement":
        inner = parts[0]
        return Pattern(inner.period, set(range(inner.period)) - inner.onsets)
    if op == "rotate":
        inner, by = parts[0], args[1]
        return Pattern(inner.period, {(onset + by) % inner.period for onset in inner.onsets})
    raise ValueError("cannot evaluate %r" % op)


# A word is a run of pulses written short: (its length, [(word, times)...]), the parts one after
# another. These two are the words of one pulse.
_HIT, _REST = (1, None), (1, [])


def _euclid_word(k, n):
    """euclid [k, n] as a word, by the pairing that bjorklund does, but with alike sequences
    counted and not listed, so that n may be of any size.

    While there are at least as many remainders as leading sequences, each round puts one
    remainder on the end of each leading sequence, so those rounds are done together."""
    leading, remainder, count, left = _HIT, _REST, k, n - k
    while k and left > 1:
        each = max(left // count, 1)
        paired = leading[0] + each * remainder[0], [(leading, 1), (remainder, each)]
        if left >= count:
            left %= count
        else:
            remainder, count, left = leading, left, count - left
        leading = paired
    return n, [(leading, count), (remainder, left)]


def _word_steps(word, by, low, high):
    """The steps from low to high at which a word that repeats both ways, moved by by, has a
    hit."""
    size = word[0]
    first = (low - by) // size
    steps = set()
    stack = [((0, [(word, (high - by) // size - first + 1)]), by + first * size)]
    while stack:
        (_, parts), start = stack.pop()
        if parts is None:
            steps.add(start)
            continue
        for part, times in parts:
            size = part[0]
            if part is not _REST:
                met = range(max((low - start) // size, 0), min((high - start) // size + 1, times))
                stack.extend((part, start + i * size) for i in met)
            start += size * times
    return steps


def _euclid_steps(k, n, by, low, high):
    """The steps from low to high that euclid [k, n] contains when it is moved by by, found
    without listing its period, which may be of any length (section 3.9)."""
    _check_euclid(k, n)
    return _word_steps(_euclid_word(k, n), by, low, high)


def _pattern_steps(pattern, by, low, high):
    """The steps from low to high that a pattern contains when it is moved by by, found likewise."""
    return {
        step
        for onset in pattern.onsets
        for step in range(low + (onset + by - low) % pattern.period, high + 1, pattern.period)
    }


def _change_of(expr):
    """What a moduli does to a formula, to be compared and kept: ({old modulus: new}, as a
    frozenset of pairs, whether a remainder without room is dropped)."""
    return frozenset(expr.args[1].items()), expr.args[2]


# This evaluator's own limit on what finding the scales of one document and changing its moduli may
# take (section 4.3), in steps looked at, one for each step of a range and each part of an
# expression, and in expressions read again with other moduli.
MOST_WORK = 2**22


class _Frame:
    """by is how far the rotations round an expression move it, 0 where that is not followed, and
    within the number of the changes of moduli round it, 0 where there are none. parts holds for
    each part read its value and its moduli, None where within is 0."""

    __slots__ = ("expr", "parts", "next", "name", "by", "within")

    def __init__(self, expr, by, within):
        self.expr = expr
        self.parts = []
        self.next = 0
        self.name = None
        self.by = by
        self.within = within


class Evaluator:
    """Evaluates expressions against a document's named patterns.

    The path is the set of names whose ref has been read and whose pattern is
    still being read; a ref to a name already on it is the cycle (section 3.1).

    The language bounds no chain of refs and a named pattern has one value however
    often it is referred to (section 3.1), so expressions are read with an explicit
    stack rather than recursion, and each name's value is kept once it is read. A
    name whose pattern was read whole met no cycle and no fault, so reading it
    again would give the same value and could meet neither.

    A moduli acts on the formula (section 3.1), so what is inside one is read with the changes
    round it, and a name has a value for each such changes. A residue takes them from the
    innermost out. The moduli a formula has once its own changes are made do not depend on
    those round it: they go up beside the value, to be judged by the moduli that they are in.
    """

    def __init__(self, patterns):
        self.patterns = patterns
        self.values = {}  # {(name, 0, within): (Pattern, moduli)}
        self.scales = {}  # {(low, high): {(name, by, within): (set of steps, moduli)}}
        self.work = 0
        # Each changes of moduli has a number, so that a long chain of them is compared at once:
        # numbers maps (a change, the number of those round it) to it, and changes is the list of
        # those pairs by number. 0 is for none.
        self.numbers = {}
        self.changes = [None]
        self.residues = {}  # {(modulus, remainders, within): the same once changed}

    def evaluate(self, expr):
        """The Pattern of an expression."""

        def pattern_of(e, parts, by, within):
            return self._residue(e, within) if e.op == "residue" else _apply(e, parts)

        return self._read(expr, self.values, False, pattern_of)

    def members(self, expr, low, high):
        """The steps from low to high that an expression contains, ascending (section 3.9).

        Only those steps are looked at, whatever the period. Each part gives the steps at which
        it has an onset once the rotations round it have moved it, so the same name may be read
        once for each way it is moved, which spend keeps within bounds."""

        def steps_of(e, parts, by, within):
            if e.op in ("union", "intersect"):
                if not parts:
                    raise _invalid()
                self.spend(len(parts) * (high - low + 1))
                return set.union(*parts) if e.op == "union" else set.intersection(*parts)
            if e.op == "rotate":
                return parts[0]
            self.spend(high - low + 1 + (0 if e.op == "complement" else len(e.args)))
            if e.op == "complement":
                return set(range(low, high + 1)) - parts[0]
            if e.op == "euclid":
                return _euclid_steps(*e.args, by, low, high)
            leaf = self._residue(e, within) if e.op == "residue" else _apply(e, [])
            return _pattern_steps(leaf, by, low, high)

        kept = self.scales.setdefault((low, high), {})
        return sorted(self._read(expr, kept, True, steps_of))

    def spend(self, work):
        """Count work done, and refuse the document when it is more than MOST_WORK in all."""
        self.work += work
        if self.work > MOST_WORK:
            raise EvaluationFault("too-much-work", limit=MOST_WORK)

    def _number(self, change, within):
        """The number of a change of moduli and then those that within is the number of."""
        if (change, within) not in self.numbers:
            self.numbers[change, within] = len(self.changes)
            self.changes.append((change, within))
        return self.numbers[change, within]

    def _residue(self, expr, within):
        """The Pattern of a residue once the changes round it are made, the innermost first."""
        written = _residue(*expr.args)
        modulus, remainders = written.period, written.onsets
        met = []
        while within and (modulus, remainders, within) not in self.residues:
            met.append((modulus, remainders, within))
            self.spend(1 + len(remainders))
            (moduli, drop), within = self.changes[within]
            new = dict(moduli).get(modulus, modulus)
            if new != modulus and new >= 1:  # one below 1 is refused once this is read
                if drop:
                    remainders = frozenset(r for r in remainders if r < new)
                else:
                    remainders = frozenset(r % new for r in remainders)
                modulus = new
        if within:
            modulus, remainders = self.residues[modulus, remainders, within]
        for one in met:
            self.residues[one] = modulus, remainders
        return Pattern(modulus, remainders)

    def _moduli(self, expr, parts, within):
        """The moduli that the residues of an expression have, once the changes in it are made and
        none of those round it; parts are those of its parts. A moduli is judged by those of its
        pattern, which has been read by now. None where nothing round it asks."""
        if expr.op == "moduli":
            to = expr.args[1]
            if not to or any(new < 1 or old not in parts[0] for old, new in to.items()):
                raise _invalid()
            return frozenset(to.get(m, m) for m in parts[0]) if within else None
        if not within:
            return None
        if expr.op == "residue":
            return frozenset(expr.args[:1])
        moduli = max(parts, key=len, default=frozenset())
        if all(part <= moduli for part in parts):
            return moduli  # the same set, so that a chain of names does not copy it at each
        self.spend(sum(map(len, parts)))
        return moduli.union(*parts)

    def _read(self, expr, values, moving, value_of):
        """The value of an expression, value_of(expression, its parts' values, by, within) giving
        that of each but a ref and a moduli. values keeps those of names. moving is whether to
        follow in by how far rotations move a part; if not it is 0."""
        path = set()
        stack = [_Frame(expr, 0, 0)]
        while True:
            frame = stack[-1]
            value = None
            if frame.expr.op == "ref":
                name = frame.expr.args
                if frame.name is None:
                    if name not in self.patterns:
                        raise EvaluationFault("unknown-name", name)
                    if (name, frame.by, frame.within) in values:
                        value = values[name, frame.by, frame.within]
                    elif name in path:
                        raise EvaluationFault("circular-name", name)
                    else:
                        path.add(name)
                        frame.name = name
                        stack.append(_Frame(self.patterns[name], frame.by, frame.within))
                        continue
                else:
                    value = frame.parts[0]
                    path.discard(name)
                    values[name, frame.by, frame.within] = value
            else:
                children = _children(frame.expr)
                if frame.next < len(children):
                    frame.next += 1
                    turned = moving and frame.expr.op == "rotate"
                    by = frame.by + (frame.expr.args[1] if turned else 0)
                    within = frame.within
                    if frame.expr.op == "moduli":
                        within = self._number(_change_of(frame.expr), within)
                    stack.append(_Frame(children[frame.next - 1], by, within))
                    continue
                parts = [part for part, _ in frame.parts]
                if frame.within:
                    self.spend(1)
                if frame.expr.op == "moduli":
                    of_parts = parts[0]
                else:
                    of_parts = value_of(frame.expr, parts, frame.by, frame.within)
                moduli = [moduli for _, moduli in frame.parts]
                value = of_parts, self._moduli(frame.expr, moduli, frame.within)
            stack.pop()
            if not stack:
                return value[0]
            stack[-1].parts.append(value)

    def _walk(self, expr, visit):
        """Read expr depth first and left to right, calling visit(e) on each
        expression met and reading a ref as its target, each name once. Only for
        a document that evaluated, so every name exists and there is no cycle."""
        seen = set()
        stack = [expr]
        while stack:
            current = stack.pop()
            visit(current)
            if current.op == "ref":
                if current.args not in seen:
                    seen.add(current.args)
                    stack.append(self.patterns[current.args])
            else:
                stack.extend(reversed(_children(current)))

    def operators(self, expr):
        """The operators an expression uses, in the order first met, depth first
        and left to right, a ref counting as ref and then read as its target.

        A name read a second time adds no operator not already met, so it is not
        read again."""
        found = []
        self._walk(expr, lambda e: found.append(e.op))
        return found

    def names_reached(self, expr, reached):
        """Add to reached every named pattern expr refers to, directly or not."""
        self._walk(expr, lambda e: reached.add(e.args) if e.op == "ref" else None)
