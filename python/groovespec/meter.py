# SPDX-License-Identifier: Apache-2.0
"""The meter, section 3.6 of the language design: what a level's pattern denotes in
time, the bar and the metric weights. Every time is a ratio of integers, never a
float."""

from .patterns import EvaluationFault, Pattern, gcd, lcm


class EvaluatedMeter:
    """pulse is (p, q) reduced; bar is the bar's length in that pulse; levels is
    {name: Pattern}, strongest first, counted in that pulse."""

    def __init__(self, pulse, bar, levels):
        self.pulse = pulse
        self.bar = bar
        self.levels = levels

    def weights(self):
        """The number of levels that contain each pulse from 0 to the end of the
        meter's period, the lcm of its levels' periods as written."""
        period = 1
        for level in self.levels.values():
            period = lcm(period, level.period)
        weights = [0] * period
        for level in self.levels.values():
            for pulse in level.over(period):
                weights[pulse] += 1
        return weights

    def accent(self, name, lane_pulse):
        """The level of that name as an accent pattern counted in a lane's pulse. A
        name the meter has no level for is an unknown-name fault."""
        if name not in self.levels:
            raise EvaluationFault("unknown-name", name)
        return _in_lane_pulses(self.levels[name], self.pulse, lane_pulse)


def bar_length(pattern):
    """The number whose multiples, 0 among them, are exactly the pattern's onsets;
    an invalid-argument fault when there is none.

    n onsets in a period are all the multiples of d in it only when d is the period
    over n, and n different multiples of that d are all of them."""
    count = len(pattern.onsets)
    if count and pattern.period % count == 0:
        length = pattern.period // count
        if all(onset % length == 0 for onset in pattern.onsets):
            return length
    raise EvaluationFault("invalid-argument")


def _reduced(a, b):
    divisor = gcd(a, b)
    return a // divisor, b // divisor


def _in_lane_pulses(level, meter_pulse, lane_pulse):
    """A level's pattern counted in a lane's pulse instead of the meter's.

    One lane pulse lasts step/every of the meter's pulses, in lowest terms, so the
    lane's pulses that fall on a pulse of the meter are the multiples of every, and
    pulse i * every falls on the meter's pulse i * step. The period is the least
    number of lane pulses that lasts a whole number of the level's periods: one
    level period lasts a/b lane pulses, in lowest terms, so it is a."""
    step, every = _reduced(lane_pulse[0] * meter_pulse[1], lane_pulse[1] * meter_pulse[0])
    period, _ = _reduced(level.period * every, step)
    return Pattern(
        period,
        [p for p in range(0, period, every) if p // every * step % level.period in level.onsets],
    )
