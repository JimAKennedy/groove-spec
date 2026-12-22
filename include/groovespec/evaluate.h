// SPDX-License-Identifier: Apache-2.0
//
// Evaluation: a Pattern, and the names it refers to, become Onsets.
//
// Evaluation allocates, in proportion to the period, and must not run on an audio
// thread. Evaluate when a document is loaded and play from the result.
//
// Names are resolved without recursion, and each is checked and built once per call
// however often it is referred to; the work is linear in the size of the
// expressions reached. Recursion depth is proportional to the nesting of one
// expression, not to the length of a chain of names.
//
// Memory, beyond the result: one bit per pulse of each name reached, so at most
// (names reached) x (maxPeriod / 8) bytes stored; and, while an expression is
// built, the onsets of the pattern being accumulated and of one operand at a time,
// at 8 bytes per onset, along the nesting of that expression.
//
// evaluateLane adds, beyond the above: the onsets of the hits and of the accent
// (each as evaluate holds them), one bit per pulse of the accent's period, and the
// result, whose period is at most maxPeriod, at 8 bytes per onset plus one bit.
//
// Errors are returned, never thrown. Whether a pattern is legal is decided here
// and nowhere else; the factories do not validate.
#pragma once

#include <groovespec/onsets.h>
#include <groovespec/pattern.h>

#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace groovespec {

// What this evaluator will accept. It belongs to the evaluator and is not a rule of
// the language; an engine with a smaller limit declares its own.
struct Limits {
    // The largest period of any step of an evaluation, intermediate or final.
    std::int64_t maxPeriod = 65536;
};

struct Error {
    enum class Kind { InvalidArgument, UnknownName, CircularName, PeriodTooLong };
    Kind kind = Kind::InvalidArgument;
    std::string message;
    // UnknownName, CircularName: the name concerned. Empty otherwise.
    std::string name;
    // PeriodTooLong: the period the evaluation needs, and the limit it exceeded.
    // `needs` saturates at the largest int64 when the true period would overflow.
    std::int64_t needs = 0;
    std::int64_t limit = 0;
};

template <class T>
using Result = std::variant<T, Error>;

// The onsets of `pattern` over its period, with the period as written (use
// sameRhythm to compare rhythms written over different periods). The period is
// checked against `limits` before any memory is allocated for onsets.
Result<Onsets> evaluate(const Pattern& pattern, const PatternTable& table = {}, Limits limits = {});

// A lane's onsets, and which of them are accented.
struct Hits {
    // The hits unrolled over the lane's period.
    Onsets onsets;
    // accented[i] says whether onsets.pulses[i] is accented. Same length as pulses.
    std::vector<bool> accented;
};

// The lane of `hits` with an optional `accent`. A hit is accented when its pulse is
// also in the accent; an accent never adds a hit, so one on a rest has no effect.
// The lane's period is the lcm of the two periods as written (the hits' alone
// without an accent), refused against `limits` as in evaluate, and the hits are
// unrolled over it. An invalid pattern is returned as that pattern's own Error.
// Allocates, in proportion to the period; not for an audio thread.
Result<Hits> evaluateLane(const Pattern& hits, const std::optional<Pattern>& accent,
                          const PatternTable& table = {}, Limits limits = {});

}  // namespace groovespec
