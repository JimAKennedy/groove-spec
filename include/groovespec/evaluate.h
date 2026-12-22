// SPDX-License-Identifier: Apache-2.0
//
// Evaluation: a Pattern, and the names it refers to, become Onsets.
//
// Evaluation allocates, in proportion to the period, and must not run on an audio
// thread. Evaluate when a document is loaded and play from the result.
//
// Names are resolved without recursion, and each is evaluated once per call
// however often it is referred to. Memory is the onsets of the pattern, plus one
// bit per pulse of each name reached, so at most (names reached) x (maxPeriod / 8)
// bytes more. Recursion depth is proportional to the nesting of one expression,
// not to the length of a chain of names.
//
// Errors are returned, never thrown. Whether a pattern is legal is decided here
// and nowhere else; the factories do not validate.
#pragma once

#include <groovespec/onsets.h>
#include <groovespec/pattern.h>

#include <cstdint>
#include <string>
#include <variant>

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

}  // namespace groovespec
