// SPDX-License-Identifier: Apache-2.0
//
// The onsets of a pattern: which pulses of one period are hit.
//
// This is what a pattern evaluates to. It is computed from a Pattern and never
// replaces it (design principle 9); the formula stays the value of record.
//
// Reducing and comparing allocate, in proportion to the period. They must not
// run on an audio thread.
#pragma once

#include <cstdint>
#include <vector>

namespace groovespec {

// Which pulses of one period are hit.
struct Onsets {
    // At least 1.
    std::int64_t period;
    // Sorted ascending, each in [0, period), without repeats.
    std::vector<std::int64_t> pulses;
};

// Exact equality: the same period and the same pulses. Two onset sets that
// describe the same rhythm over different periods are not equal here; use
// sameRhythm for that.
bool operator==(const Onsets& a, const Onsets& b);
bool operator!=(const Onsets& a, const Onsets& b);

// The same rhythm over its shortest repeating period. All silent onsets reduce
// to period 1 with no pulses; all pulses hit reduce to period 1 with pulse 0.
Onsets reduce(const Onsets& onsets);

// True when both reduce to the same period and pulses. Cost is proportional to
// the two periods, not to their product.
bool sameRhythm(const Onsets& a, const Onsets& b);

}  // namespace groovespec
