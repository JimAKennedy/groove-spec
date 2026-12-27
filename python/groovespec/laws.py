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


def _choice(key, playing, pulse, w):
    """The choice among w at a pulse of the lane, before any shift of it and within any loop:
    from 0 to w - 1. playing is that of the law's passage, 0 for a law that never redraws."""
    upper = split_mix(split_mix(key, playing), pulse) >> 32
    return upper * w >> 32


def kept(key, playing, pulse, p, q):
    """Whether the hit at a pulse is kept by a law that keeps p in q."""
    return _choice(key, playing, pulse, q) < p


def drawn(key, playing, pulse, weights):
    """The item the hit at a pulse takes by a law with weights, [(item, weight)] in the order
    in which the items are counted."""
    left = _choice(key, playing, pulse, sum(weight for _, weight in weights))
    for item, weight in weights:
        if left < weight:
            return item
        left -= weight
    raise ValueError("the weights of a law are all 0")
