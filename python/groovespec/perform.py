# SPDX-License-Identifier: Apache-2.0
"""Performing a document, section 4.3 of the language design: read it, evaluate
it, and, when a declaration is given, check it. Each stage runs only when the one
before refused nothing."""

from bisect import bisect_left, bisect_right
from fractions import Fraction

from .capabilities import check, read_declaration
from .laws import chance_at, drawn, kept, law_key
from .meter import EvaluatedMeter, bar_length
from .patterns import (
    EvaluationFault,
    Evaluator,
    accent_levels,
    change_bars,
    cycle_period,
    lcm,
    shift_moments,
)
from .reading import CHOICES, GREATEST_WEIGHT, NOTES, Law, LevelName, read_document


def _evaluation_refusal(fault, pointer):
    refusal = {"kind": fault.kind, "pointer": pointer}
    if fault.name is not None:
        refusal["name"] = fault.name
    if fault.limit is not None:
        refusal["limit"] = fault.limit
    return refusal


def _evaluate_meter(meter, at, evaluator):
    """Return (EvaluatedMeter, None) or (None, refusal). The levels are evaluated in
    order, the bar's own rule with its level. at is the pointer of the passage the
    meter is written in, empty at the document's root."""
    levels = {}
    bar = None
    for position, (name, expr) in enumerate(meter.levels):
        try:
            levels[name] = evaluator.evaluate(expr)
            if name == "bar":
                bar = bar_length(levels[name])
        except EvaluationFault as fault:
            return None, _evaluation_refusal(fault, "%s/meter/levels/%d/pattern" % (at, position))
    return EvaluatedMeter(meter.pulse, bar, levels), None


def _numbers(choice):
    """[(number, where it stands in its statement)] for each number that a pitch, or a law for
    pitch that gives weights by number, gives, in the order in which they are judged (section 4)."""
    if isinstance(choice, Law):
        return [(number, "pitch/%d" % number) for number in choice.weights]
    if choice.cycle is not None:
        return [(number, "cycle/%d" % k) for k, number in enumerate(choice.cycle)]
    uses = [(use, "where/%d/use" % k) for k, (use, _) in enumerate(choice.where)]
    return uses + [(choice.otherwise, "else")]


def _members(statement, sieve, at, tuning, evaluator):
    """The steps in the lane's range that a sieve of a pitch or a law contains, ascending. at is
    where it stands in the statement, and so says which origin it is counted from: its own, or else
    the statement's, or else the lane's (section 3.9)."""
    distance = statement.distances.get(at, statement.distances.get(None, 0))
    members = evaluator.members(sieve, tuning.low + distance, tuning.high + distance)
    return [member - distance for member in members]


def _scale(choice, source, at, tuning, evaluator):
    """The members of source, a from of a pitch or a law or of its then, ascending, and
    {number: step} for the numbers that count them (section 3.9). at is where source stands in
    the statement. A fault has beside it, as at, where it is met."""
    try:
        members = _members(choice, source, at, tuning, evaluator)
        if not members:
            raise EvaluationFault("invalid-argument")
        steps = {}
        if not isinstance(choice, Law) or choice.weights is not None:
            zero = bisect_left(members, 0)  # where member 0 is, or would be
            for number, at in _numbers(choice):
                if not 0 <= zero + number < len(members):
                    raise EvaluationFault("invalid-argument")
                steps[number] = members[zero + number]
    except EvaluationFault as fault:
        fault.at = at
        raise
    return members, steps


def _evaluate_statements(passage, lanes, meter, evaluator):
    """Return ({statement index: what it evaluates to}, None) or (None, refusal): for a play
    (pattern, accents, then), accents a list of Patterns in the lane's pulse, empty when the play
    has none; for a Choice (the list of its where's Patterns, likewise, {number: step}
    where its numbers count members of a from, or None, and then); and for a law (the Pattern of
    its in, its loop in the lane's pulses, its weights as a result gives them, and then), each None
    when it has none. then is [(bar, what is changed to)], a Pattern, a {number: step} or weights,
    empty when nothing changes.

    lanes maps each lane's name to its Lane; meter is the EvaluatedMeter whose levels the
    accents, the choices and the laws may name, or None. Each play is evaluated in statement
    order, its pattern, its accents in the order written and then its then, and then each choice
    and law together, in statement order: its from, its numbers, or for a law by pattern each in of
    its where and then what its weights add up to, its in, its loop, and then its then."""

    def pattern_of(expr, lane):
        if not isinstance(expr, LevelName):
            return evaluator.evaluate(expr)
        if meter is None:
            raise EvaluationFault("unknown-name", expr.name)
        return meter.accent(expr.name, lanes[lane].pulse)

    performed = {}
    for play in passage.plays:
        base = "%s/statements/%d/play/" % (passage.pointer, play.index)
        try:
            pattern = evaluator.evaluate(play.pattern)
        except EvaluationFault as fault:
            return None, _evaluation_refusal(fault, base + "pattern")
        accents = []
        for position, accent in enumerate(play.accents):
            try:
                accents.append(pattern_of(accent, play.lane))
            except EvaluationFault as fault:
                item = "/%d" % position if play.accent_is_list else ""
                return None, _evaluation_refusal(fault, base + "accent" + item)
        then = []
        for position, (bar, changed) in enumerate(play.then):
            try:
                then.append((bar, evaluator.evaluate(changed)))
            except EvaluationFault as fault:
                return None, _evaluation_refusal(fault, base + "then/%d/pattern" % position)
        performed[play.index] = (pattern, accents, then)
    for choice in sorted(passage.choices + passage.laws, key=lambda s: s.index):
        kind = "law" if isinstance(choice, Law) else choice.kind
        base = "%s/statements/%d/%s/" % (passage.pointer, choice.index, kind)
        members = steps = None
        tuning = lanes[choice.lane].tuning
        if choice.source is not None:
            try:
                members, steps = _scale(choice, choice.source, "from", tuning, evaluator)
            except EvaluationFault as fault:
                return None, _evaluation_refusal(fault, base + fault.at)
        if isinstance(choice, Law):
            within = loop = None
            weights = choice.weights
            places = []
            for position, (_, chosen) in enumerate(choice.where or []):
                # Steps are looked for in the whole range, and so are found once for every scale.
                at = "pitch/where/%d/in" % position
                try:
                    places.append(set(_members(choice, chosen, at, tuning, evaluator)))
                except EvaluationFault as fault:
                    return None, _evaluation_refusal(fault, base + at)
            if choice.kind == "pitch":
                try:
                    weights = _step_weights(choice, tuning, members, steps, places, evaluator)
                except EvaluationFault as fault:
                    return None, _evaluation_refusal(fault, base + "pitch")
            if choice.within is not None:
                try:
                    within = pattern_of(choice.within, choice.lane)
                except EvaluationFault as fault:
                    return None, _evaluation_refusal(fault, base + "in")
            if choice.loop is not None:
                time = choice.loop * meter.bar * Fraction(*meter.pulse)
                loop = time / Fraction(*lanes[choice.lane].pulse)
                if loop.denominator != 1:
                    return None, {"kind": "invalid-argument", "pointer": base + "loop"}
                loop = loop.numerator
            performed[choice.index] = (within, loop, weights)
        else:
            patterns = []
            for position, (_, chosen) in enumerate(choice.where or []):
                try:
                    patterns.append(pattern_of(chosen, choice.lane))
                except EvaluationFault as fault:
                    return None, _evaluation_refusal(fault, base + "where/%d/in" % position)
            performed[choice.index] = (patterns, steps)
        then = []
        for position, (bar, changed) in enumerate(choice.then):
            at = "then/%d/from" % position
            try:
                members, steps = _scale(choice, changed, at, tuning, evaluator)
            except EvaluationFault as fault:
                return None, _evaluation_refusal(fault, base + fault.at)
            if isinstance(choice, Law):
                try:
                    steps = _step_weights(choice, tuning, members, steps, places, evaluator)
                except EvaluationFault as fault:
                    return None, _evaluation_refusal(fault, base + "pitch")
            then.append((bar, steps))
        performed[choice.index] += (then,)
    return performed, None


def _step_weights(law, tuning, members, steps, places, evaluator):
    """{step as a decimal string: weight} for a law for pitch, those above 0, from the lowest step
    up. members and steps are what _scale gives, or None where the law has no from, and places the
    set of the steps in the lane's range that each in of its where contains."""
    if law.weights is None:
        if members is None:
            evaluator.spend(tuning.high - tuning.low + 1)
            members = range(tuning.low, tuning.high + 1)
        if law.where is not None:
            return _weights_by_pattern(law, members, places, evaluator)
        return {str(step): 1 for step in members}
    weights = law.weights
    if steps is not None:
        weights = {steps[number]: weight for number, weight in weights.items()}
    return {str(step): weights[step] for step in sorted(weights) if weights[step] > 0}


def _weights_by_pattern(law, members, places, evaluator):
    """What _step_weights gives for a law whose weights are by pattern: each of members, the steps
    in question, has the weight of the first of places that contains it (section 3.10)."""
    evaluator.spend(len(members) * (len(places) + 1))
    tried = [(weight, place) for (weight, _), place in zip(law.where, places)]
    weights = {}
    for step in members:
        weight = next((weight for weight, place in tried if step in place), law.otherwise)
        if weight > 0:
            weights[str(step)] = weight
    total = sum(weights.values())
    if not 1 <= total <= GREATEST_WEIGHT:
        raise EvaluationFault("invalid-argument")
    return weights


def _evaluate(document, evaluator):
    """Return (meters, performed, entries, None) or (None, None, None, refusal).

    meters maps each passage's name to the EvaluatedMeter in force in it, or None;
    performed maps it to what _evaluate_statements gives; entries is what
    _evaluate_arrangement gives, or None for a document with statements, whose one
    passage is named None.

    Order (section 4): the document's meter, each passage's own meter and then its
    plays and then its choices and laws, each named pattern that none of them reaches, in
    the order written, and then the entries of the arrangement. A refusal is located where
    its evaluation started (section 4.3)."""
    document_meter = None
    if document.meter is not None:
        document_meter, refusal = _evaluate_meter(document.meter, "", evaluator)
        if refusal is not None:
            return None, None, None, refusal
    pulses = {name: lane.pulse for name, lane in document.lanes.items()}
    meters, performed = {}, {}
    for passage in document.passages:
        meter = document_meter
        if passage.meter is not None:
            meter, refusal = _evaluate_meter(passage.meter, passage.pointer, evaluator)
            if refusal is not None:
                return None, None, None, refusal
        meters[passage.name] = meter
        performed[passage.name], refusal = _evaluate_statements(
            passage, document.lanes, meter, evaluator
        )
        if refusal is not None:
            return None, None, None, refusal
    reached = set()
    for meter in [document.meter] + [passage.meter for passage in document.passages]:
        if meter is not None:
            for _, expr in meter.levels:
                evaluator.names_reached(expr, reached)
    for passage in document.passages:
        exprs = []
        for play in passage.plays:
            exprs += [play.pattern] + play.accents + [changed for _, changed in play.then]
        for choice in passage.choices:
            exprs += [chosen for _, chosen in choice.where or []]
        for law in passage.laws:
            exprs += [] if law.within is None else [law.within]
            exprs += [chosen for _, chosen in law.where or []]
        for statement in passage.choices + passage.laws:
            exprs += [] if statement.source is None else [statement.source]
            exprs += [changed for _, changed in statement.then]
        for expr in exprs:
            if not isinstance(expr, LevelName):
                evaluator.names_reached(expr, reached)
    for name, expr in document.patterns.items():
        if name in reached:
            continue
        try:
            evaluator.evaluate(expr)
        except EvaluationFault as fault:
            # A name holds only ASCII letters, digits, _ and -, so it needs no escaping.
            return None, None, None, _evaluation_refusal(fault, "/patterns/" + name)
    entries = None
    if document.arrangement is not None:
        entries, refusal = _evaluate_arrangement(document, pulses, meters)
        if refusal is not None:
            return None, None, None, refusal
    return meters, performed, entries, None


def _evaluate_arrangement(document, pulses, meters):
    """Return ([(passage name, start, length, times)], None) or (None, refusal), an item for
    each entry as it is written: when its first section starts and how long each of its
    sections lasts, Fractions of a whole note, and how many they are (section 3.7).

    meters maps each passage's name to the EvaluatedMeter in force in it. An entry is
    refused for the first lane its passage plays, in statement order, that the length
    is no whole number of pulses of."""
    lanes_played = {
        passage.name: [play.lane for play in passage.plays] for passage in document.passages
    }
    entries = []
    start = Fraction(0)
    for position, entry in enumerate(document.arrangement):
        if entry.length is not None:
            length = Fraction(*entry.length)
        elif entry.of is None:
            meter = meters[entry.passage]
            length = entry.count * meter.bar * Fraction(*meter.pulse)
        else:
            length = entry.count * Fraction(*pulses[entry.of])
        for lane in lanes_played[entry.passage]:
            if (length / Fraction(*pulses[lane])).denominator != 1:
                return None, {
                    "kind": "passage-length",
                    "pointer": "/arrangement/%d" % position,
                    "name": entry.passage,
                    "lane": lane,
                }
        entries.append((entry.passage, start, length, entry.times))
        start += entry.times * length
    return entries, None


def _changes(onsets, pattern, changes, bar):
    """What a result says of a lane's changes, in the order their spans begin. onsets
    are the lane's hits in order, and bar the length of a bar in whole notes."""
    order = {onset: position for position, onset in enumerate(sorted(pattern.onsets))}
    told = []
    for change in sorted(changes, key=lambda c: c.begin):
        bars = change_bars(change.type, len(order), change.end - change.begin)
        times = [_time((change.begin + b) * bar) for b in bars]
        told.append(
            {
                "type": change.type,
                "start": _time(change.begin * bar),
                "at": [times[order[onset % pattern.period]] for onset in onsets],
            }
        )
    return told


def _shifts(shifts, bar):
    """The moments at which a lane's offset changes, in order. Each shift starts from
    where the one before it in time ends, the first from 0 (section 3.4)."""
    told = []
    offset = 0
    for shift in sorted(shifts, key=lambda s: s.begin):
        for bars, reached in shift_moments(offset, shift.offset, shift.end - shift.begin):
            told.append({"at": _time((shift.begin + bars) * bar), "offset": reached})
        offset = shift.offset
    return told


def _taken(onsets, choice, chosen, steps):
    """The item of a choice that each of a lane's hits takes, onsets being all of them in order
    from pulse 0; chosen holds the Patterns of the choice's where, and steps maps its numbers to
    steps where they count members, None otherwise (sections 3.8 and 3.9)."""
    if choice.cycle is not None:
        items = [choice.cycle[k % len(choice.cycle)] for k in range(len(onsets))]
    else:
        # As with accents, the first that contains the hit is the one that counts.
        first = accent_levels(set(onsets), chosen)
        uses = [choice.otherwise] + [use for use, _ in choice.where]
        items = [uses[first.get(onset, 0)] for onset in onsets]
    return items if steps is None else [steps[number] for number in items]


def _keep(keep, to, span):
    """What a result says of a chance: keep and to are (p, q), and span the two times between which
    the one becomes the other. to is None where it does not move."""
    told = {"keep": "%d/%d" % keep}
    if to is not None:
        told["to"] = "%d/%d" % to
        told["span"] = [_time(time) for time in span]
    return told


def _laws(onsets, laws, passage, name, seed, bar):
    """What a result says of the laws of the lane of that name in the passage of that name, None
    at the root: laws holds (the Law, the Pattern of its in or None, its loop in the lane's
    pulses or None, its weights or None), onsets are the lane's hits in order (section 4.3), and
    bar is that of _lane."""
    told = []
    for law, within, loop, weights in laws:
        if law.kind == "keep":
            one = _keep(law.keep, law.to, [bars * bar for bars in law.span or ()])
        else:
            one = {law.kind: weights}
        if within is not None:
            one["in"] = [onset for onset in onsets if onset % within.period in within.onsets]
        if loop is not None:
            one["loop"] = loop
        if law.again is not None:
            one["again"] = law.again
        one["key"] = "%016x" % law_key(seed, law.like or passage, name, law.kind)
        told.append(one)
    return told


def _in_force(first, then, bar):
    """What is in force at a bar: first, or the last of then, [(bar, what is changed to)], that has
    begun."""
    return [first, *(changed for at, changed in then if at <= bar)][-1]


def _stretches(passage, name, seed, declared, played, choices, laws, breaks, changes, shifts, bar):
    """A lane as a result gives it: as it starts, with then, what it is from each bar on at which
    a statement changes it (sections 3.5 and 4.3). The arguments are those of _lane, but that
    played is (pattern, accents, then) and that each choice and each law has its then last, as
    _evaluate_statements gives them."""
    pattern, accents, then = played

    def lane_at(at):
        return _lane(
            passage,
            name,
            seed,
            declared,
            _in_force(pattern, then, at),
            accents,
            {
                choice.kind: (choice, chosen, _in_force(steps, scales, at))
                for choice, chosen, steps, scales in choices
            },
            [
                (law, within, loop, _in_force(weights, scales, at))
                for law, within, loop, weights, scales in laws
            ],
            breaks,
            changes,
            shifts,
            bar,
        )

    lane = lane_at(0)
    bars = {at for changing in [played, *choices, *laws] for at, _ in changing[-1]}
    if bars:
        lane["then"] = [{"at": _time(at * bar), "lane": lane_at(at)} for at in sorted(bars)]
    return lane


def _lane(
    passage, name, seed, declared, pattern, accents, choices, laws, breaks, changes, shifts, bar
):
    """passage is the passage's name, None at the root, name the lane's, seed the document's or
    None, and declared its Lane; choices maps the kind of each Choice that names it to (the
    Choice, the Patterns of its where, its {number: step} or None), and laws holds (the Law, the
    Pattern of its in or None, its loop or None, its weights or None) for each Law that does;
    breaks, changes and shifts are the Breaks, the Changes and the Shifts that name it; bar is the
    length of a bar as a Fraction of a whole note, None where no meter is in force and
    there are none of them."""
    period = pattern.period
    for accent in accents:
        period = lcm(period, accent.period)
    for choice, chosen, _ in choices.values():
        for part in chosen:
            period = lcm(period, part.period)
        if choice.cycle is not None:
            period = lcm(period, cycle_period(pattern, len(choice.cycle)))
    for _, within, _, _ in laws:
        if within is not None:
            period = lcm(period, within.period)
    onsets = pattern.over(period)
    levels = accent_levels(onsets, accents)
    accented = sorted(levels)
    lane = {"pulse": "%d/%d" % declared.pulse}
    if declared.stratum is not None:
        lane["stratum"] = declared.stratum
    lane.update(
        period=period,
        onsets=sorted(onsets),
        accented=accented,
        levels=[levels[hit] for hit in accented],
    )
    if "voice" in choices:
        lane["voice"] = _taken(lane["onsets"], *choices["voice"])
    drawn_steps = any(law.kind == "pitch" for law, *_ in laws)
    origin = None if declared.tuning is None else declared.tuning.origin
    if "pitch" in choices or drawn_steps or origin is not None:
        lane["pitchUnit"] = "%d/%d" % declared.tuning.unit
    if origin is not None:
        lane["origin"] = "%s%d" % (NOTES[origin % 12], origin // 12)
    if "pitch" in choices:
        lane["pitch"] = _taken(lane["onsets"], *choices["pitch"])
    elif origin is not None and not drawn_steps:
        lane["pitch"] = [0] * len(onsets)
    for kind in ("length", "dynamic"):
        if kind in choices:
            lane[kind] = _taken(lane["onsets"], *choices[kind])
        elif declared.among(kind) and all(law.kind != kind for law, *_ in laws):
            lane[kind] = [declared.among(kind)[0]] * len(onsets)
    if laws:
        lane["laws"] = _laws(lane["onsets"], laws, passage, name, seed, bar)
    if changes:
        lane["changes"] = _changes(lane["onsets"], pattern, changes, bar)
    moments = _shifts(shifts, bar)
    if moments:
        lane["shifts"] = moments
    if breaks:
        lane["breaks"] = [
            {"every": _time(b.every * bar), "length": _time(b.length * bar)} for b in breaks
        ]
    return lane


def _passage(document, passage, meter, performed):
    """A passage's result: the lanes it plays, in the order the document declares
    them, and the meter in force when there is one."""
    played = {play.lane: performed[play.index] for play in passage.plays}
    bar = None if meter is None else meter.bar * Fraction(*meter.pulse)
    result = {
        "lanes": {
            name: _stretches(
                passage.name,
                name,
                document.seed,
                lane,
                played[name],
                [(c, *performed[c.index]) for c in passage.choices if c.lane == name],
                [(law, *performed[law.index]) for law in passage.laws if law.lane == name],
                [b for b in passage.breaks if name in b.lanes],
                [c for c in passage.changes if c.lane == name],
                [s for s in passage.shifts if s.lane == name],
                bar,
            )
            for name, lane in document.lanes.items()
            if name in played
        }
    }
    if meter is not None:
        result["meter"] = {
            "pulse": "%d/%d" % meter.pulse,
            "bar": meter.bar,
            "weights": meter.weights(),
        }
    return result


def _time(time):
    return "%d/%d" % (time.numerator, time.denominator)


def perform(text, capabilities=None):
    """Perform a document given as bytes.

    Returns {"lanes": {name: {"pulse", "stratum", "period", "onsets", "accented",
    "levels"}}}, the lanes in the order the document writes them, pulse a reduced
    "p/q", stratum there only when the document states one, and levels the accent
    level of each hit in accented, in the same order, 1 the strongest, with "meter":
    {"pulse", "bar", "weights"} beside "lanes" only when the document has a meter.

    For a document with an arrangement, returns instead {"passages": {name: {"lanes",
    "meter"}}, "arrangement": [{"passage", "start", "length"}]}: every passage in the
    order written, with the lanes it plays and only those, and with "meter" only when
    one is in force in it; then each section in order, start and length in whole notes
    as a reduced "p/q". An entry with times is that many sections (section 3.7).

    A lane that a voice statement names has beside those "voice": the voice of each of its
    onsets, by name, an empty list when it has none. One that a pitch statement names has
    "pitch", the step of each, an int, likewise, and "pitchUnit", the unit they count, as a
    reduced "p/q" of an octave. One that has an origin has both whether or not anything names it,
    but for "pitch" where a law draws the steps, and "origin", the note that step 0 is. One that
    lists lengths has "length", that of each hit in whole notes as a reduced "p/q", and one that
    lists dynamics "dynamic", the mark of each, but where a law draws them.

    A lane that a law names has beside those "laws", one for each in statement order: {"keep",
    "in", "key"}, keep a reduced "p/q" and in the hits the law concerns, there only when the law
    has an in, and where the chance moves also "to", written as keep is, and "span", the two times
    between which it does, in whole notes as a reduced "p/q"; or {"voice", "key"}, {"length",
    "key"}, {"dynamic", "key"} or {"pitch", "key"}, the weights above 0, an int for each item in
    the order the lane lists them, or for each step, a decimal string, from the lowest up: hit_at
    counts them in the order of the dictionary. key is the law's key as 16 hexadecimal digits:
    with the number of a pulse it gives its draw. A lane whose steps a law draws has "pitchUnit"
    too, and no "pitch". A law with a loop has "loop", the number of the lane's pulses in it, and
    one in a passage "again", "repeat" or "redraw".

    A section of the arrangement in which a grid gives lanes of its passage a chance has "laws",
    {lane: a law with keep, as above}, to be given to hit_at beside the lane, whose own laws are
    without it. One with a law that redraws, there or in its passage, has "playing", how many
    sections before it name the same passage, to be given to hit_at too.

    A lane that breaks name has beside those "breaks": [{"every", "length"}], one for
    each in statement order, in whole notes as a reduced "p/q". One with constructions
    or reductions has "changes": [{"type", "start", "at"}], in the order their spans
    begin, at holding for each of the lane's onsets when it comes or goes. One that
    phase-shift-locks move has "shifts": [{"at", "offset"}], each moment at which it
    moves and where it is from then on. Its hits are given as if there were none of
    these; hit_at, heard and sounds take them into account.

    A lane that changes is given as it starts, and has beside all that "then": [{"at", "lane"}],
    in order, at the time of the change in whole notes as a reduced "p/q" and lane the whole lane
    as it is from then on, as if it had been so from the start, with no "then" of its own.
    hit_at, heard and sounds are given the lane itself and find the stretch.

    A refused document gives {"refused": [refusal, ...]}, each refusal holding its
    kind and the fields its kind carries in section 4.3. capabilities, when given, is
    a declaration in section 4.1's JSON form, as bytes."""
    declaration = read_declaration(capabilities) if capabilities is not None else None
    document = read_document(text)
    if isinstance(document, list):
        return {"refused": document}
    evaluator = Evaluator(document.patterns)
    meters, performed, entries, refusal = _evaluate(document, evaluator)
    if refusal is not None:
        return {"refused": [refusal]}
    if declaration is not None:
        refusals = check(document, evaluator, performed, declaration)
        if refusals:
            return {"refused": refusals}
    passages = {
        passage.name: _passage(
            document, passage, meters[passage.name], performed[passage.name]
        )
        for passage in document.passages
    }
    if entries is None:
        # Every lane has exactly one play: reading refuses a document otherwise.
        return passages[None]
    return {"passages": passages, "arrangement": _arrangement(document, entries, passages)}


def _cells(document, position, lanes, name, length):
    """{lane: the law that a grid gives it in the section at that position} for those of lanes, the
    ones that the section plays, whose cell is not null (section 3.10). name is the section's
    passage, and length its length."""
    laws = {}
    for lane in lanes if document.grid is not None else ():
        cell = document.grid.rows.get(lane, {position: None})[position]
        if cell is not None:
            laws[lane] = {
                **_keep(*cell, (Fraction(0), length)),
                "again": document.grid.again,
                "key": "%016x" % law_key(document.seed, name, lane, "keep"),
            }
    return laws


def _arrangement(document, entries, passages):
    """What a result says of each section; entries are what _evaluate_arrangement gives, and
    passages are those of the result."""
    redrawn = {
        name
        for name, passage in passages.items()
        for lane in passage["lanes"].values()
        if any(law["again"] == "redraw" for law in lane.get("laws", []))
    }
    told = []
    played = {}  # how many sections so far name each passage
    sections = (
        (name, start + before * length, length)
        for name, start, length, times in entries
        for before in range(times)
    )
    for position, (name, start, length) in enumerate(sections):
        section = {"passage": name, "start": _time(start), "length": _time(length)}
        laws = _cells(document, position, passages[name]["lanes"], name, length)
        if laws:
            section["laws"] = laws
        if name in redrawn or (laws and document.grid.again == "redraw"):
            section["playing"] = played.get(name, 0)
        played[name] = played.get(name, 0) + 1
        told.append(section)
    return told


def _offset(shifts, time):
    """Where a lane is at a time: the offset of the last of its shifts by then."""
    begun = bisect_right(shifts, time, key=lambda shift: Fraction(shift["at"]))
    return shifts[begun - 1]["offset"] if begun else 0


def _place(ordered, item):
    """Where item stands in a list in ascending order, or None when it is not there."""
    place = bisect_left(ordered, item)
    return place if place < len(ordered) and ordered[place] == item else None


def hit_at(lane, pulse, playing=0, law=None):
    """What a pulse of a lane sounds as (sections 3.4, 3.8 to 3.10 and 4.3), or None when it does
    not sound: {"level"}, the accent level, 1 the strongest and 0 for a hit that is not
    accented, with "voice", a name, where a statement or a law gives the lane's hits their voices,
    "pitch", a step, where one gives them steps or the lane has an origin, and "length", a
    reduced "p/q" of a whole note, and "dynamic", a mark, where the lane lists any.

    lane is a lane of a result of perform, at its root or in a passage; pulse is an
    int of 0 or more, counted from where the lane's pulses do. playing is how many times the
    lane's passage has played before, which only a law that redraws takes into account.
    law is what the laws of an entry give the lane, or None: it is one more law of the lane."""
    time = pulse * Fraction(lane["pulse"])
    # The lane is what it is in the stretch of the time at which the pulse is heard (section 3.5).
    lane = _in_force(lane, [(Fraction(c["at"]), c["lane"]) for c in lane.get("then", [])], time)
    for silence in lane.get("breaks", []):
        every, length = Fraction(silence["every"]), Fraction(silence["length"])
        if time % every >= every - length:
            return None
    unshifted = pulse - _offset(lane.get("shifts", []), time)
    onset = unshifted % lane["period"]
    hit = _place(lane["onsets"], onset)
    if hit is None:
        return None
    if "changes" in lane:
        # The change whose span began last decides, or the first before any has begun.
        begun = [c for c in lane["changes"] if Fraction(c["start"]) <= time]
        change = begun[-1] if begun else lane["changes"][0]
        came_or_went = time >= Fraction(change["at"][hit])
        if came_or_went != (change["type"] == "construction"):
            return None
    taken = {field: lane[field][hit] for field in CHOICES if field in lane}
    for law in lane.get("laws", []) + ([] if law is None else [law]):
        # The draw is the pulse's own and not its repeat's, so it is of unshifted (section 3.10).
        key = int(law["key"], 16)
        redraw = playing if law.get("again") == "redraw" else 0
        at = unshifted % law["loop"] if "loop" in law else unshifted
        kind = next((kind for kind in CHOICES if kind in law), None)
        if kind is not None:
            item = drawn(key, redraw, at, list(law[kind].items()))
            taken[kind] = int(item) if kind == "pitch" else item
        elif "in" not in law or _place(law["in"], onset) is not None:
            chance = Fraction(law["keep"])
            if "to" in law:
                # A shift carries the chance with the hit, and a loop repeats the draws alone.
                when = unshifted * Fraction(lane["pulse"])
                chance = chance_at(chance, Fraction(law["to"]), *map(Fraction, law["span"]), when)
            if not kept(key, redraw, at, chance):
                return None
    accent = _place(lane["accented"], onset)
    return {"level": 0 if accent is None else lane["levels"][accent], **taken}


def heard(lane, pulse, playing=0, law=None):
    """The accent level at which a pulse of a lane sounds, 0 for a hit that is not
    accented, or None when it does not sound: see hit_at."""
    hit = hit_at(lane, pulse, playing, law)
    return None if hit is None else hit["level"]


def sounds(lane, pulse, playing=0, law=None):
    """Whether a pulse of a lane sounds, at any level: see heard."""
    return hit_at(lane, pulse, playing, law) is not None
