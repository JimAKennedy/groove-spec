# SPDX-License-Identifier: Apache-2.0
"""An engine's declaration and the check against it, section 4.1 of the
language design."""

from .jsontext import TextFault, parse
from .reading import OPERATORS, PROCESSES, Break, LevelName, Play, Voice, read_pulse
from .patterns import (
    changes_repeat_after,
    cycle_repeats_after,
    lane_repeats_after,
    lcm,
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


# The keys each version of a declaration allows.
_KEYS_1 = ("capabilitiesVersion", "operators", "accent", "maxLanes", "maxPeriod", "pulses")
_KEYS_2 = _KEYS_1 + ("accentLevels", "arrangement")
_KEYS_3 = _KEYS_2 + ("processes", "maxPassages", "maxEntries")
_KEYS = {1: _KEYS_1, 2: _KEYS_2, 3: _KEYS_3, 4: _KEYS_3 + ("maxVoices",)}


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
        raise ValueError("capabilities: capabilitiesVersion is not 1, 2, 3 or 4")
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
    processes = set()
    processes_value = root.member("processes")
    if processes_value is not None:
        if processes_value.kind != "array":
            raise ValueError("capabilities: processes is not an array")
        for item in processes_value.value:
            if item.kind != "string" or item.value not in PROCESSES or item.value in processes:
                raise ValueError(
                    "capabilities: %r is not a process type, or is one listed twice" % item.pointer
                )
            processes.add(item.value)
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
    pulses_value = root.member("pulses")
    if pulses_value is not None:
        if pulses_value.kind != "array":
            raise ValueError("capabilities: pulses is not an array")
        pulses = set()
        for item in pulses_value.value:
            pulse = read_pulse(item.value) if item.kind == "string" else None
            if pulse is None:
                raise ValueError("capabilities: %r is not a pulse" % item.pointer)
            pulses.add(pulse)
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
    )


def _missing(unsupported, name="", needs=0, limit=0, statement=None, passage=None):
    """statement is a Play, a process or a Voice, and passage the name of the passage it is in,
    None at the document's root. A Break may name several lanes, so its refusal has none."""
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
    list of its accents' Patterns, empty when the play has none, and for a voice the list
    of its where's. A meter's level is among them like any other accent, but uses no
    operator (section 4.1)."""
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
    lanes = {name: (pulse, voices) for name, pulse, _, voices in document.lanes}
    for passage in document.passages:
        refusals += _check_statements(
            passage, evaluator, performed[passage.name], lanes, declaration
        )
    return refusals


def _check_statements(passage, evaluator, performed, lanes, declaration):
    """What each statement of a passage lacks, in statement order; performed holds the
    passage's Patterns and lanes maps each lane to its pulse and its voices."""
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

    voices = {voice.lane: voice for voice in passage.voices}
    processes = passage.breaks + passage.changes + passage.shifts
    for statement in sorted(passage.plays + processes + passage.voices, key=lambda s: s.index):
        if isinstance(statement, Voice):
            refuse_operators(chosen for _, chosen in statement.where or [])
            named = len(lanes[statement.lane][1])
            if named > declaration.max_voices:
                refuse("voices", needs=named, limit=declaration.max_voices)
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
        pulse = lanes[play.lane][0]
        if declaration.pulses is not None and pulse not in declaration.pulses:
            refuse("pulse", name="%d/%d" % pulse)
        if declaration.max_period is not None:
            pattern, accents = performed[play.index]
            changes = [(c.type, c.end - c.begin) for c in passage.changes if c.lane == play.lane]
            needs = lcm(
                lane_repeats_after(pattern, accents), changes_repeat_after(pattern, changes)
            )
            voice = voices.get(play.lane)
            if voice is not None:
                needs = lcm(needs, _voices_repeat_after(pattern, voice, performed[voice.index]))
            if needs > declaration.max_period:
                refuse("period", needs=needs, limit=declaration.max_period)
    return refusals


def _voices_repeat_after(pattern, voice, chosen):
    """The shortest period after which the hits of pattern repeat, each with the same
    voice; chosen holds the Patterns of the voice's where."""
    if voice.cycle is not None:
        return cycle_repeats_after(pattern, voice.cycle)
    return where_repeats_after(pattern, [use for use, _ in voice.where], chosen, voice.otherwise)
