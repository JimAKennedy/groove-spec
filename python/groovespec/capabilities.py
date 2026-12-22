# SPDX-License-Identifier: Apache-2.0
"""An engine's declaration and the check against it, section 4.1 of the
language design."""

from .jsontext import TextFault, parse
from .reading import OPERATORS, read_pulse
from .patterns import lcm


class Declaration:
    def __init__(self, operators, accent, max_lanes, max_period, pulses):
        self.operators = operators
        self.accent = accent
        self.max_lanes = max_lanes
        self.max_period = max_period
        self.pulses = pulses


_KEYS = ("capabilitiesVersion", "operators", "accent", "maxLanes", "maxPeriod", "pulses")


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
    for key in root.keys():
        if key not in _KEYS:
            raise ValueError("capabilities: key %r is not allowed" % key)
    version = root.member("capabilitiesVersion")
    if version is None or version.kind != "integer" or version.value != 1:
        raise ValueError("capabilities: capabilitiesVersion is not 1")
    operators_value = root.member("operators")
    if operators_value is None or operators_value.kind != "array":
        raise ValueError("capabilities: operators is not an array")
    operators = set()
    for item in operators_value.value:
        if item.kind != "string" or item.value not in OPERATORS:
            raise ValueError("capabilities: %r is not an operator" % item.pointer)
        operators.add(item.value)
    accent = True
    accent_value = root.member("accent")
    if accent_value is not None:
        if accent_value.kind != "boolean":
            raise ValueError("capabilities: accent is not a boolean")
        accent = accent_value.value
    limits = []
    for key in ("maxLanes", "maxPeriod"):
        value = root.member(key)
        if value is not None and (value.kind != "integer" or value.value < 1):
            raise ValueError("capabilities: %s is not a positive integer" % key)
        limits.append(None if value is None else value.value)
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
    return Declaration(operators, accent, limits[0], limits[1], pulses)


def _missing(unsupported, name="", needs=0, limit=0, play=None):
    refusal = {"kind": "missing-capability"}
    if play is not None:
        refusal["statement"] = play.index
        refusal["lane"] = play.lane
    refusal.update({"unsupported": unsupported, "name": name, "needs": needs, "limit": limit})
    return refusal


def check(document, evaluator, performed, declaration):
    """Every missing capability, in section 4.1's order.

    performed maps a play's index to its (pattern, accent) Patterns, accent None
    when the play has none."""
    refusals = []
    if declaration.max_lanes is not None and len(document.lanes) > declaration.max_lanes:
        refusals.append(
            _missing("lanes", needs=len(document.lanes), limit=declaration.max_lanes)
        )
    pulses = dict(document.lanes)
    for play in document.plays:
        used = evaluator.operators(play.pattern)
        if play.accent is not None:
            used += evaluator.operators(play.accent)
        reported = []
        for op in used:
            if op not in declaration.operators and op not in reported:
                reported.append(op)
                refusals.append(_missing("operator", name=op, play=play))
        if play.accent is not None and not declaration.accent:
            refusals.append(_missing("accent", play=play))
        pulse = pulses[play.lane]
        if declaration.pulses is not None and pulse not in declaration.pulses:
            refusals.append(_missing("pulse", name="%d/%d" % pulse, play=play))
        if declaration.max_period is not None:
            pattern, accent = performed[play.index]
            needs = pattern.reduced_period()
            if accent is not None:
                needs = lcm(needs, accent.reduced_period())
            if needs > declaration.max_period:
                refusals.append(
                    _missing("period", needs=needs, limit=declaration.max_period, play=play)
                )
    return refusals
