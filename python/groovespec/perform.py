# SPDX-License-Identifier: Apache-2.0
"""Performing a document, section 4.3 of the language design: read it, evaluate
it, and, when a declaration is given, check it. Each stage runs only when the one
before refused nothing."""

from .capabilities import check, read_declaration
from .patterns import EvaluationFault, Evaluator, accent_levels, lcm
from .reading import read_document


def _evaluation_refusal(fault, pointer):
    refusal = {"kind": fault.kind, "pointer": pointer}
    if fault.name is not None:
        refusal["name"] = fault.name
    return refusal


def _evaluate(document, evaluator):
    """Return ({play index: (pattern, accents)}, None) or (None, refusal),
    accents a list, empty when the play has none.

    Order (section 4): each play in statement order, its pattern and then its
    accents in the order written; then each named pattern no statement reaches, in the order written.
    A refusal is located where its evaluation started (section 4.3)."""
    performed = {}
    for play in document.plays:
        base = "/statements/%d/play/" % play.index
        try:
            pattern = evaluator.evaluate(play.pattern)
        except EvaluationFault as fault:
            return None, _evaluation_refusal(fault, base + "pattern")
        accents = []
        for position, accent in enumerate(play.accents):
            try:
                accents.append(evaluator.evaluate(accent))
            except EvaluationFault as fault:
                item = "/%d" % position if play.accent_is_list else ""
                return None, _evaluation_refusal(fault, base + "accent" + item)
        performed[play.index] = (pattern, accents)
    reached = set()
    for play in document.plays:
        evaluator.names_reached(play.pattern, reached)
        for accent in play.accents:
            evaluator.names_reached(accent, reached)
    for name, expr in document.patterns.items():
        if name in reached:
            continue
        try:
            evaluator.evaluate(expr)
        except EvaluationFault as fault:
            # A name holds only ASCII letters, digits, _ and -, so it needs no escaping.
            return None, _evaluation_refusal(fault, "/patterns/" + name)
    return performed, None


def _lane(pulse, stratum, pattern, accents):
    period = pattern.period
    for accent in accents:
        period = lcm(period, accent.period)
    onsets = pattern.over(period)
    levels = accent_levels(onsets, accents)
    accented = sorted(levels)
    lane = {"pulse": "%d/%d" % pulse}
    if stratum is not None:
        lane["stratum"] = stratum
    lane.update(
        period=period,
        onsets=sorted(onsets),
        accented=accented,
        levels=[levels[hit] for hit in accented],
    )
    return lane


def perform(text, capabilities=None):
    """Perform a document given as bytes.

    Returns {"lanes": {name: {"pulse", "stratum", "period", "onsets", "accented",
    "levels"}}}, the lanes in the order the document writes them, pulse a reduced
    "p/q", stratum there only when the document states one, and levels the accent
    level of each hit in accented, in the same order, 1 the strongest; or
    {"refused": [refusal, ...]}, each refusal holding its kind and the fields its
    kind carries in section 4.3. capabilities, when given, is a declaration in
    section 4.1's JSON form, as bytes."""
    declaration = read_declaration(capabilities) if capabilities is not None else None
    document = read_document(text)
    if isinstance(document, list):
        return {"refused": document}
    evaluator = Evaluator(document.patterns)
    performed, refusal = _evaluate(document, evaluator)
    if refusal is not None:
        return {"refused": [refusal]}
    if declaration is not None:
        refusals = check(document, evaluator, performed, declaration)
        if refusals:
            return {"refused": refusals}
    # Every lane has exactly one play: reading refuses a document otherwise.
    played = {play.lane: performed[play.index] for play in document.plays}
    lanes = {
        name: _lane(pulse, stratum, *played[name]) for name, pulse, stratum in document.lanes
    }
    return {"lanes": lanes}
