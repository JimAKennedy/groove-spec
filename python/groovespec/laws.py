# SPDX-License-Identifier: Apache-2.0
"""How a law draws, section 3.10 of the language design. Everything is on whole numbers
modulo 2^64."""

_MASK = 2**64 - 1


def fnv_1a(data):
    """The 64-bit FNV-1a hash of some bytes."""
    value = 0xCBF29CE484222325
    for byte in data:
        value = (value ^ byte) * 0x100000001B3 & _MASK
    return value


def split_mix(start, i):
    """Output i, counting from 0, of SplitMix64 started from start. i may be negative: it is
    counted modulo 2^64."""
    z = start + (i + 1) * 0x9E3779B97F4A7C15 & _MASK
    z = (z ^ z >> 30) * 0xBF58476D1CE4E5B9 & _MASK
    z = (z ^ z >> 27) * 0x94D049BB133111EB & _MASK
    return z ^ z >> 31


def law_key(seed, passage, lane, kind):
    """The key of a law of that kind on the lane of that name, in the passage of that name, or
    None at the document's root."""
    # A name is ASCII only (section 4.2), and so is a kind.
    return fnv_1a(
        seed.to_bytes(8, "little")
        + (passage or "").encode("ascii")
        + b"\0"
        + lane.encode("ascii")
        + b"\0"
        + kind.encode("ascii")
    )


def _upper(key, playing, pulse):
    """The upper 32 bits of the draw of a pulse of the lane, before any shift of it and within any
    loop. playing is that of the law's passage, 0 for a law that never redraws."""
    return split_mix(split_mix(key, playing), pulse) >> 32


def chance_at(keep, to, begin, end, time):
    """The chance, exact, at a time of a law whose chance moves from keep to to from begin to end,
    all of them Fractions."""
    if time <= begin:
        return keep
    if time >= end:
        return to
    return keep + (to - keep) * (time - begin) / (end - begin)


def kept(key, playing, pulse, chance):
    """Whether the hit at a pulse is kept by a law that keeps it with that chance, a Fraction."""
    return _upper(key, playing, pulse) < chance * 2**32


def drawn(key, playing, pulse, weights):
    """The item the hit at a pulse takes by a law with weights, [(item, weight)] in the order
    in which the items are counted."""
    left = _upper(key, playing, pulse) * sum(weight for _, weight in weights) >> 32
    for item, weight in weights:
        if left < weight:
            return item
        left -= weight
    raise ValueError("the weights of a law are all 0")
