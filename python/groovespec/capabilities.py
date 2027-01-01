# SPDX-License-Identifier: Apache-2.0
"""An engine's declaration and the check against it, section 4.1 of the
language design."""

import math
from fractions import Fraction

from .jsontext import INT64_MAX, INT64_MIN, TextFault, parse
from .reading import (
    LAWS,
    PROCESSES,
    Break,
    Choice,
    Law,
    LevelName,
    Play,
    operators_of,
    range_fault,
    read_origin,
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
        lengths,
        dynamics,
        laws,
        max_changes,
        moving_keep,
        grid,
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
        self.tuning = tuning  # None when it tunes nothing
        self.lengths = lengths
        self.dynamics = dynamics
        self.laws = laws
        self.max_changes = max_changes
        self.moving_keep = moving_keep
        self.grid = grid


class EngineTuning:
    """What an engine can tune: units, the set of its units, steps, the lowest and the highest
    step of a drum, and notes, the lowest and the highest note, in semitones above C0. Without
    units or steps there is no such limit, and without notes it plays no lane with an origin.
    What it does not have is None."""

    def __init__(self, units, steps, notes):
        self.units = units
        self.steps = steps
        self.notes = notes


# The keys each version of a declaration allows.
_KEYS_1 = ("capabilitiesVersion", "operators", "accent", "maxLanes", "maxPeriod", "pulses")
_KEYS_2 = _KEYS_1 + ("accentLevels", "arrangement")
_KEYS_3 = _KEYS_2 + ("processes", "maxPassages", "maxEntries")
_KEYS_4 = _KEYS_3 + ("maxVoices", "pitch")
_KEYS_5 = _KEYS_4 + ("laws",)
_KEYS_6 = _KEYS_5 + ("lengths", "dynamics")
_KEYS_7 = _KEYS_6 + ("maxChanges", "movingKeep", "grid")
_KEYS = dict(enumerate((_KEYS_1, _KEYS_2, _KEYS_3, _KEYS_4, _KEYS_5, _KEYS_6, _KEYS_7), 1))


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
        raise ValueError("capabilities: capabilitiesVersion is not from 1 to 7")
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
        if item.kind != "string" or item.value not in operators_of(version.value):
            raise ValueError("capabilities: %r is not an operator" % item.pointer)
        operators.add(item.value)
    processes = _listed(root.member("processes"), PROCESSES, "process type")
    kinds = LAWS if version.value >= 6 else LAWS[:3]
    laws = _listed(root.member("laws"), kinds, "kind of law")
    # Each is the default when the key is absent.
    booleans = {"accent": True, "arrangement": False, "lengths": False, "dynamics": False}
    booleans.update({"movingKeep": False, "grid": False})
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
    max_changes = 0
    if root.member("maxChanges") is not None:
        max_changes = root.member("maxChanges").value
        if root.member("maxChanges").kind != "integer" or max_changes < 0:
            raise ValueError("capabilities: maxChanges is not an integer of at least 0")
    pulses = None
    if root.member("pulses") is not None:
        pulses = _fractions(root.member("pulses"), read_pulse, "pulse")
    tuning = None
    if root.member("pitch") is not None:
        tuning = _tuning(root.member("pitch"), version.value)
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
        booleans["lengths"],
        booleans["dynamics"],
        laws,
        max_changes,
        booleans["movingKeep"],
        booleans["grid"],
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


def _tuning(value, version):
    if value.kind != "object":
        raise ValueError("capabilities: pitch is not an object")
    keys = set(value.keys())
    if version < 6 and keys != {"units", "range"}:
        raise ValueError("capabilities: pitch is not an object of units and range alone")
    if not keys <= {"units", "range", "notes"}:
        raise ValueError("capabilities: pitch has a key that is not units, range or notes")
    units = steps = notes = None
    if "units" in keys:
        units = _fractions(value.member("units"), read_unit, "unit")
    if "range" in keys:
        fault = range_fault(value.member("range"))
        if fault is not None:
            raise ValueError("capabilities: %r is not a range of steps, or its end" % fault.pointer)
        steps = tuple(end.value for end in value.member("range").value)
    if "notes" in keys:
        notes = _notes(value.member("notes"))
    return EngineTuning(units, steps, notes)


def _notes(value):
    """The lowest and the highest note, in semitones above C0."""
    if value.kind != "array" or len(value.value) != 2:
        raise ValueError("capabilities: %r is not two notes" % value.pointer)
    notes = []
    for item in value.value:
        note = read_origin(item.value) if item.kind == "string" else None
        if note is None:
            raise ValueError("capabilities: %r is not a note" % item.pointer)
        notes.append(note)
    if notes[0] > notes[1]:
        raise ValueError("capabilities: %r has its highest note first" % value.pointer)
    return tuple(notes)


def _steps_allowed(tuning, notes):
    """The lowest and the highest step of a lane with an origin whose notes are no lower than the
    first of notes and no higher than the second, found exactly, and then the nearest that 64 bits
    hold (section 4.1). A lane's range is within them, so it is beyond the one as the other."""
    unit = 12 * Fraction(*tuning.unit)  # in semitones
    low, high = ((note - tuning.origin) / unit for note in notes)
    steps = math.ceil(low), math.floor(high)
    return tuple(max(INT64_MIN, min(step, INT64_MAX)) for step in steps)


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
    {statement index: what it evaluates to}: for a play (pattern, accents, then), the hits'
    Pattern, the list of its accents' Patterns, empty when the play has none, and [(bar, the
    Pattern it changes to)], for a Choice the
    list of its where's first, and for a law its in's Pattern first, or None. A meter's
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
                (
                    "entries",
                    sum(entry.times for entry in document.arrangement),
                    declaration.max_entries,
                ),
            )
            for unsupported, needs, limit in held:
                if limit is not None and needs > limit:
                    refusals.append(_missing(unsupported, needs=needs, limit=limit))
            if document.grid is not None:
                refusals += _check_grid(document.grid, declaration)
        else:
            refusals.append(_missing("arrangement"))
    for passage in document.passages:
        refusals += _check_statements(
            passage, evaluator, performed[passage.name], document.lanes, declaration
        )
    return refusals


def _check_grid(grid, declaration):
    """What a grid lacks, which belongs to no statement (section 4.1)."""
    if not declaration.grid:
        return [_missing("grid")]
    refusals = []
    cells = [cell for row in grid.rows.values() for cell in row if cell is not None]
    if cells and "keep" not in declaration.laws:
        refusals.append(_missing("law", name="keep"))
    if any(to is not None for _, to in cells) and not declaration.moving_keep:
        refusals.append(_missing("moving-keep"))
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
        """What a statement or a law that gives a lane's hits their voices or steps lacks. One for
        lengths or dynamics lacks nothing here, since the lane's play has that already."""
        if kind in ("keep", "length", "dynamic"):
            return
        if kind == "voice":
            if len(lane.voices) > declaration.max_voices:
                refuse("voices", needs=len(lane.voices), limit=declaration.max_voices)
        elif lane.tuning.origin is not None:
            return  # Its play has these already, since each of its hits is a note.
        elif declaration.tuning is None:
            refuse("pitch")
        else:
            refuse_tuning(lane.tuning, declaration.tuning.steps)

    def refuse_notes(tuning):
        """What the play of a lane with an origin lacks."""
        if declaration.tuning is None or declaration.tuning.notes is None:
            refuse("pitch-origin")
        else:
            refuse_tuning(tuning, _steps_allowed(tuning, declaration.tuning.notes))

    def refuse_tuning(tuning, steps):
        """steps is the lowest and the highest step allowed, or None where any is."""
        units = declaration.tuning.units
        if units is not None and tuning.unit not in units:
            refuse("pitch-unit", name="%d/%d octave" % tuning.unit)
        if steps is not None:
            low, high = steps
            if tuning.low < low:
                refuse("pitch-range", needs=tuning.low, limit=low)
            if tuning.high > high:
                refuse("pitch-range", needs=tuning.high, limit=high)

    processes = passage.breaks + passage.changes + passage.shifts
    statements = passage.plays + processes + passage.choices + passage.laws
    for statement in sorted(statements, key=lambda s: s.index):
        if isinstance(statement, Law):
            # It has at most one of the two: an in goes with keep, and a from with pitch.
            exprs = [e for e in (statement.within, statement.source) if e is not None]
            exprs += [chosen for _, chosen in statement.where or []]
            refuse_operators(exprs + [changed for _, changed in statement.then])
            refuse_sounds(statement.kind, lanes[statement.lane])
            if statement.kind not in declaration.laws:
                refuse("law", name=statement.kind)
            if statement.to is not None and not declaration.moving_keep:
                refuse("moving-keep")
            continue
        if isinstance(statement, Choice):
            source = [] if statement.source is None else [statement.source]
            places = [chosen for _, chosen in statement.where or []]
            refuse_operators(source + places + [changed for _, changed in statement.then])
            refuse_sounds(statement.kind, lanes[statement.lane])
            continue
        if not isinstance(statement, Play):
            if statement.type not in declaration.processes:
                refuse("process", name=statement.type)
            continue
        play = statement
        refuse_operators([play.pattern] + play.accents + [changed for _, changed in play.then])
        levels = len(play.accents)
        if levels and not declaration.accent:
            refuse("accent")
        elif levels > declaration.accent_levels:
            refuse("accent-levels", needs=levels, limit=declaration.accent_levels)
        pulse = lanes[play.lane].pulse
        if declaration.pulses is not None and pulse not in declaration.pulses:
            refuse("pulse", name="%d/%d" % pulse)
        if declaration.max_period is not None:
            pattern, accents, then = performed[play.index]
            patterns = [pattern] + [changed for _, changed in then]
            needs = max(_lane_needs(passage, play.lane, p, accents, performed) for p in patterns)
            if needs > declaration.max_period:
                refuse("period", needs=needs, limit=declaration.max_period)
        changing = [s for s in passage.choices + passage.laws if s.lane == play.lane]
        bars = {bar for s in [play, *changing] for bar, _ in s.then}
        if len(bars) > declaration.max_changes:
            refuse("changes", needs=len(bars), limit=declaration.max_changes)
        tuning = lanes[play.lane].tuning
        if tuning is not None and tuning.origin is not None:
            refuse_notes(tuning)
        if lanes[play.lane].lengths and not declaration.lengths:
            refuse("lengths")
        if lanes[play.lane].dynamics and not declaration.dynamics:
            refuse("dynamics")
    return refusals


def _lane_needs(passage, lane, pattern, accents, performed):
    """The shortest period after which a lane repeats while it has that pattern, the hits and what
    each of them has (section 4.1)."""
    changes = [(c.type, c.end - c.begin) for c in passage.changes if c.lane == lane]
    needs = lcm(lane_repeats_after(pattern, accents), changes_repeat_after(pattern, changes))
    for choice in passage.choices:
        if choice.lane == lane:
            needs = lcm(needs, _repeats_after(pattern, choice, performed[choice.index][0]))
    for law in passage.laws:
        # One that concerns every hit tells none of them from another, and what is drawn, in a loop
        # or not, has no part in the period.
        if law.lane == lane and law.within is not None:
            needs = lcm(needs, meeting_period(pattern, performed[law.index][0]))
    return needs


def _repeats_after(pattern, choice, chosen):
    """The shortest period after which the hits of pattern repeat, each with the same
    voice, step, length or dynamic; chosen holds the Patterns of the choice's where. Different
    members of a from are different steps, so the numbers that count them tell the hits
    apart as well."""
    if choice.cycle is not None:
        return cycle_repeats_after(pattern, choice.cycle)
    return where_repeats_after(pattern, [use for use, _ in choice.where], chosen, choice.otherwise)
