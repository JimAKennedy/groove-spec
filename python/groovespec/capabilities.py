# SPDX-License-Identifier: Apache-2.0
"""An engine's declaration and the check against it, section 4.1 of the
language design."""

from .jsontext import TextFault, parse
from .reading import (
    LAWS,
    OPERATORS,
    PROCESSES,
    Break,
    Choice,
    Law,
    LevelName,
    Play,
    range_fault,
    read_pulse,
    read_unit,
)
from .patterns import (
    changes_repeat_after,
    cycle_repeats_after,
    lane_repeats_after,
    lcm,
    meeting_period,
    where_repeats_after,
)


class Declaration:
    def __init__(
        self,
        operators,
        accent,
        accent_levels,
        arrangement,
        processes,
        max_lanes,
        max_period,
        max_passages,
        max_entries,
        max_voices,
        pulses,
        tuning,
        laws,
    ):
        self.operators = operators
        self.accent = accent
        self.accent_levels = accent_levels
        self.arrangement = arrangement
        self.processes = processes
        self.max_lanes = max_lanes
        self.max_period = max_period
        self.max_passages = max_passages
        self.max_entries = max_entries
        self.max_voices = max_voices
        self.pulses = pulses
        self.tuning = tuning  # (the set of its units, low, high), or None when it tunes nothing
        self.laws = laws


# The keys each version of a declaration allows.
_KEYS_1 = ("capabilitiesVersion", "operators", "accent", "maxLanes", "maxPeriod", "pulses")
_KEYS_2 = _KEYS_1 + ("accentLevels", "arrangement")
_KEYS_3 = _KEYS_2 + ("processes", "maxPassages", "maxEntries")
_KEYS_4 = _KEYS_3 + ("maxVoices", "pitch")
_KEYS = {1: _KEYS_1, 2: _KEYS_2, 3: _KEYS_3, 4: _KEYS_4, 5: _KEYS_4 + ("laws",)}


def read_declaration(text):
    """Read a declaration from bytes. A declaration that is not one raises
    ValueError: it is the caller's input, not a document, so it has no refusal."""
    try:
        root, fault = parse(text)
    except TextFault as error:
        raise ValueError("capabilities: not JSON text at %d:%d" % (error.line, error.column))
    if fault is not None:
        raise ValueError("capabilities: bad value at %r" % fault.pointer)
    if root.kind != "object":
        raise ValueError("capabilities: not an object")
    version = root.member("capabilitiesVersion")
    if version is None or version.kind != "integer" or version.value not in _KEYS:
        raise ValueError("capabilities: capabilitiesVersion is not 1, 2, 3, 4 or 5")
    for key in root.keys():
        if key not in _KEYS[version.value]:
            raise ValueError(
                "capabilities: key %r is not allowed in version %d" % (key, version.value)
            )
    operators_value = root.member("operators")
    if operators_value is None or operators_value.kind != "array":
        raise ValueError("capabilities: operators is not an array")
    operators = set()
    for item in operators_value.value:
        if item.kind != "string" or item.value not in OPERATORS:
            raise ValueError("capabilities: %r is not an operator" % item.pointer)
        operators.add(item.value)
    processes = _listed(root.member("processes"), PROCESSES, "process type")
    laws = _listed(root.member("laws"), LAWS, "kind of law")
    # Each is the default when the key is absent.
    booleans = {"accent": True, "arrangement": False}
    for key in booleans:
        value = root.member(key)
        if value is not None:
            if value.kind != "boolean":
                raise ValueError("capabilities: %s is not a boolean" % key)
            booleans[key] = value.value
    limits = {}
    for key in (
        "accentLevels",
        "maxLanes",
        "maxPeriod",
        "maxPassages",
        "maxEntries",
        "maxVoices",
    ):
        value = root.member(key)
        if value is not None and (value.kind != "integer" or value.value < 1):
            raise ValueError("capabilities: %s is not a positive integer" % key)
        limits[key] = None if value is None else value.value
    pulses = None
    if root.member("pulses") is not None:
        pulses = _fractions(root.member("pulses"), read_pulse, "pulse")
    tuning = None
    if root.member("pitch") is not None:
        tuning = _tuning(root.member("pitch"))
    accent_levels = 1 if limits["accentLevels"] is None else limits["accentLevels"]
    max_voices = 1 if limits["maxVoices"] is None else limits["maxVoices"]
    return Declaration(
        operators,
        booleans["accent"],
        accent_levels,
        booleans["arrangement"],
        processes,
        limits["maxLanes"],
        limits["maxPeriod"],
        limits["maxPassages"],
        limits["maxEntries"],
        max_voices,
        pulses,
        tuning,
        laws,
    )


def _listed(value, known, noun):
    """The set of the names in a list, each one of known and there once; empty when value is
    None, the key being absent."""
    listed = set()
    if value is None:
        return listed
    if value.kind != "array":
        raise ValueError("capabilities: %r is not an array" % value.pointer)
    for item in value.value:
        if item.kind != "string" or item.value not in known or item.value in listed:
            raise ValueError(
                "capabilities: %r is not a %s, or is one listed twice" % (item.pointer, noun)
            )
        listed.add(item.value)
    return listed


def _fractions(value, read, noun):
    """The set of the fractions in a list, each reduced; read gives one, or None for a text
    that is not one."""
    if value.kind != "array":
        raise ValueError("capabilities: %r is not an array" % value.pointer)
    fractions = set()
    for item in value.value:
        fraction = read(item.value) if item.kind == "string" else None
        if fraction is None:
            raise ValueError("capabilities: %r is not a %s" % (item.pointer, noun))
        fractions.add(fraction)
    return fractions


def _tuning(value):
    if value.kind != "object" or set(value.keys()) != {"units", "range"}:
        raise ValueError("capabilities: pitch is not an object of units and range alone")
    fault = range_fault(value.member("range"))
    if fault is not None:
        raise ValueError("capabilities: %r is not a range of steps, or its end" % fault.pointer)
    low, high = (end.value for end in value.member("range").value)
    return _fractions(value.member("units"), read_unit, "unit"), low, high


def _missing(unsupported, name="", needs=0, limit=0, statement=None, passage=None):
    """statement is a Play, a process, a Choice or a Law, and passage the name of the passage
    it is in, None at the document's root. A Break may name several lanes, so its refusal has
    none."""
    refusal = {"kind": "missing-capability"}
    if passage is not None:
        refusal["passage"] = passage
    if statement is not None:
        refusal["statement"] = statement.index
        if not isinstance(statement, Break):
            refusal["lane"] = statement.lane
    refusal.update({"unsupported": unsupported, "name": name, "needs": needs, "limit": limit})
    return refusal


def check(document, evaluator, performed, declaration):
    """Every missing capability, in section 4.1's order.

    performed maps a passage's name, None for the document's own statements, to
    {statement index: Patterns}: for a play (pattern, accents), the hits' Pattern and the
    list of its accents' Patterns, empty when the play has none, for a voice or a pitch the
    list of its where's, and for a law (its in's Pattern or None, its loop or None). A meter's
    level is among them like any other accent, but uses no operator (section 4.1)."""
    refusals = []
    if declaration.max_lanes is not None and len(document.lanes) > declaration.max_lanes:
        refusals.append(
            _missing("lanes", needs=len(document.lanes), limit=declaration.max_lanes)
        )
    if document.arrangement is not None:
        if declaration.arrangement:
            held = (
                ("passages", len(document.passages), declaration.max_passages),
                ("entries", len(document.arrangement), declaration.max_entries),
            )
            for unsupported, needs, limit in held:
                if limit is not None and needs > limit:
                    refusals.append(_missing(unsupported, needs=needs, limit=limit))
        else:
            refusals.append(_missing("arrangement"))
    for passage in document.passages:
        refusals += _check_statements(
            passage, evaluator, performed[passage.name], document.lanes, declaration
        )
    return refusals


def _check_statements(passage, evaluator, performed, lanes, declaration):
    """What each statement of a passage lacks, in statement order; performed holds the
    passage's Patterns and lanes maps each lane's name to its Lane."""
    refusals = []

    def refuse(unsupported, **fields):
        refusals.append(_missing(unsupported, statement=statement, passage=passage.name, **fields))

    def refuse_operators(exprs):
        reported = []
        for expr in exprs:
            if isinstance(expr, LevelName):
                continue
            for op in evaluator.operators(expr):
                if op not in declaration.operators and op not in reported:
                    reported.append(op)
                    refuse("operator", name=op)

    def refuse_sounds(kind, lane):
        """What a statement or a law that gives a lane's hits their voices or steps lacks."""
        if kind == "voice":
            if len(lane.voices) > declaration.max_voices:
                refuse("voices", needs=len(lane.voices), limit=declaration.max_voices)
        elif declaration.tuning is None:
            refuse("pitch")
        else:
            units, low, high = declaration.tuning
            if lane.tuning.unit not in units:
                refuse("pitch-unit", name="%d/%d octave" % lane.tuning.unit)
            if lane.tuning.low < low:
                refuse("pitch-range", needs=lane.tuning.low, limit=low)
            if lane.tuning.high > high:
                refuse("pitch-range", needs=lane.tuning.high, limit=high)

    processes = passage.breaks + passage.changes + passage.shifts
    statements = passage.plays + processes + passage.choices + passage.laws
    for statement in sorted(statements, key=lambda s: s.index):
        if isinstance(statement, Law):
            if statement.within is not None:
                refuse_operators([statement.within])
            if statement.kind != "keep":
                refuse_sounds(statement.kind, lanes[statement.lane])
            if statement.kind not in declaration.laws:
                refuse("law", name=statement.kind)
            continue
        if isinstance(statement, Choice):
            refuse_operators(chosen for _, chosen in statement.where or [])
            refuse_sounds(statement.kind, lanes[statement.lane])
            continue
        if not isinstance(statement, Play):
            if statement.type not in declaration.processes:
                refuse("process", name=statement.type)
            continue
        play = statement
        refuse_operators([play.pattern] + play.accents)
        levels = len(play.accents)
        if levels and not declaration.accent:
            refuse("accent")
        elif levels > declaration.accent_levels:
            refuse("accent-levels", needs=levels, limit=declaration.accent_levels)
        pulse = lanes[play.lane].pulse
        if declaration.pulses is not None and pulse not in declaration.pulses:
            refuse("pulse", name="%d/%d" % pulse)
        if declaration.max_period is not None:
            pattern, accents = performed[play.index]
            changes = [(c.type, c.end - c.begin) for c in passage.changes if c.lane == play.lane]
            needs = lcm(
                lane_repeats_after(pattern, accents), changes_repeat_after(pattern, changes)
            )
            for choice in passage.choices:
                if choice.lane == play.lane:
                    needs = lcm(needs, _repeats_after(pattern, choice, performed[choice.index]))
            for law in passage.laws:
                # One that concerns every hit tells none of them from another, and what is drawn,
                # in a loop or not, has no part in the period.
                if law.lane == play.lane and law.within is not None:
                    needs = lcm(needs, meeting_period(pattern, performed[law.index][0]))
            if needs > declaration.max_period:
                refuse("period", needs=needs, limit=declaration.max_period)
    return refusals


def _repeats_after(pattern, choice, chosen):
    """The shortest period after which the hits of pattern repeat, each with the same
    voice or step; chosen holds the Patterns of the choice's where."""
    if choice.cycle is not None:
        return cycle_repeats_after(pattern, choice.cycle)
    return where_repeats_after(pattern, [use for use, _ in choice.where], chosen, choice.otherwise)
