// SPDX-License-Identifier: Apache-2.0
//
// Evaluation: a Pattern, and the names it refers to, become Onsets.
//
// Evaluation allocates, in proportion to the period, and must not run on an audio
// thread. Evaluate when a document is loaded and play from the result.
//
// Names are resolved without recursion, and each is checked and built once however
// often it is referred to: once per call of the free functions, and once in the life
// of an Evaluator, which is what to use for more than one pattern of a document.
// Recursion depth is proportional to the nesting of one expression, not to the
// length of a chain of names.
//
// Memory, beyond the result, grows in proportion to: one bit per pulse of each name
// reached, so to (names reached) x maxPeriod at most; and, while an expression is
// built, the onsets of the pattern being accumulated and of one operand at a time,
// along the nesting of that expression.
//
// evaluateLane adds, beyond the above, memory in proportion to: the onsets of the
// hits and of the accent (each as evaluate holds them), the accent's period, and
// the result, whose period is at most maxPeriod.
//
// evaluate checks only the patterns reached from the one it is given: an invalid
// named pattern that nothing refers to is not reported.
//
// Errors are returned, never thrown. Whether a pattern is legal is decided here
// and nowhere else; the factories do not validate.
#pragma once

#include <groovespec/onsets.h>
#include <groovespec/pattern.h>
#include <groovespec/pulse.h>

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace groovespec {

// What this evaluator will accept. It belongs to the evaluator and is not a rule of
// the language; an engine with a smaller limit declares its own.
struct Limits {
    // The largest period of any step of an evaluation, intermediate or final. It
    // must be positive and small enough that a period of that many pulses can be
    // allocated; the guarantee that evaluation throws nothing holds within that.
    std::int64_t maxPeriod = 65536;
    // The most work one Evaluator does, so that a small document cannot ask for
    // minutes of it. Work is counted in pulses: each expression counts its period,
    // each part of a union or an intersection counts the period so far once more, and
    // each lane counts its period. A meter's level counts its own once more for each accent
    // that names it, and a passage's name counts its length for each play. `within` counts its range once for each part. An expression under changes of moduli counts 64 more, and what it reads once for each of them. The default allows 4,096 expressions of 4,096 pulses.
    // Counted before memory is allocated for onsets, so it bounds memory too.
    // INT64_MAX means no limit.
    std::int64_t maxWork = std::int64_t{1} << 24;
};

// Why something cannot be evaluated.
struct Error {
    enum class Kind {
        InvalidArgument,
        UnknownName,
        CircularName,
        PeriodTooLong,
        TooMuchWork,
        PassageLength,  // from a document's arrangement, never from a pattern
    };
    Kind kind = Kind::InvalidArgument;
    std::string message;
    // UnknownName, CircularName: the name concerned. PassageLength: the passage. Empty
    // otherwise.
    std::string name;
    // PeriodTooLong: the period of the first step that exceeded the limit (not
    // necessarily the period of the whole expression), and the limit it exceeded.
    // `needs` is 0 when that period does not fit in 64 bits, on every path.
    // TooMuchWork: `limit` is Limits::maxWork, and `needs` is 0, since evaluation
    // stops before it knows how much was needed.
    std::int64_t needs = 0;
    std::int64_t limit = 0;
    // PassageLength: the lane whose pulses the passage's length does not fit.
    std::string lane = {};
};

// What a function gives when it can fail: the value, or an `Error`.
template <class T>
using Result = std::variant<T, Error>;

// The onsets of `pattern` over its period, with the period as written (use
// sameRhythm to compare rhythms written over different periods). The period is
// checked against `limits` before any memory is allocated for onsets.
Result<Onsets> evaluate(const Pattern& pattern, const PatternTable& table = {}, Limits limits = {});

// A lane's onsets, and how strongly each is accented.
struct Hits {
    // The hits unrolled over the lane's period.
    Onsets onsets;
    // levels[i] is the accent level of onsets.pulses[i]: 1 for the strongest, higher
    // for weaker, and 0 for a hit that is not accented. Same length as pulses.
    std::vector<std::int32_t> levels;
    // voices[i] is the voice of onsets.pulses[i], its place in the lane's list from 0 (design
    // §3.8). Empty when no statement chooses one, and every hit then has the first.
    std::vector<std::int32_t> voices = {};
    // steps[i] is how many steps onsets.pulses[i] is from the lane's own sound (design §3.9).
    // Empty when no statement chooses one, and every hit is then at 0.
    std::vector<std::int64_t> steps = {};
    // lengths[i] and dynamics[i] are what onsets.pulses[i] takes of the lane's lists, from 0 (design §3.11).
    // Empty for a lane that lists none, and where a law draws them.
    std::vector<std::int32_t> lengths = {};
    std::vector<std::int32_t> dynamics = {};
};

// The lane of `hits` with an optional `accent`. A hit is accented when its pulse is
// also in the accent; an accent never adds a hit, so one on a rest has no effect.
// The lane's period is the lcm of the two periods as written (the hits' alone
// without an accent), refused against `limits` as in evaluate, and the hits are
// unrolled over it. An invalid pattern is returned as that pattern's own Error;
// the hits are checked before the accent, so when both are invalid the hits' Error
// is returned.
// Allocates, in proportion to the period; not for an audio thread.
Result<Hits> evaluateLane(const Pattern& hits, const std::optional<Pattern>& accent,
                          const PatternTable& table = {}, Limits limits = {});

// The same lane over the shortest period after which it repeats, hits, accents, voices and steps
// together (design §4.1). A lane with no hits reduces to period 1. An engine that
// fills a fixed number of steps fills them from this, since a lane's own period is
// the period as written and may be longer than its rhythm.
// Allocates, in proportion to the period; not for an audio thread.
Hits reduce(const Hits& hits);

// A meter, evaluated (design §3.6).
struct EvaluatedMeter {
    Pulse pulse;
    std::int64_t bar = 1;               // the bar's length, in the meter's pulses
    std::vector<std::int64_t> weights;  // of each pulse in the meter's period
};

// The metric weight of pulse `p`, 0 or later, of a lane whose pulse is `lane`: the
// number of levels it falls in, and 0 when it falls between the meter's pulses.
std::int64_t weightAt(const EvaluatedMeter& meter, Pulse lane, std::int64_t p);

// Evaluates many patterns against one table, keeping each name's value, so that a
// chain of names costs its length once and not once for each pattern that reaches it.
// `Limits::maxWork` is for the whole life of an Evaluator. The table must outlive it.
// After an Error an Evaluator may still be used, and has forgotten only what it was
// in the middle of; work already counted stays counted.
class Evaluator {
public:
    explicit Evaluator(const PatternTable& table, Limits limits = {});
    ~Evaluator();
    Evaluator(const Evaluator&) = delete;
    Evaluator& operator=(const Evaluator&) = delete;

    // As the free function `evaluate`.
    Result<Onsets> evaluate(const Pattern& pattern);

    // The numbers from `low` to `high`, both included, that `pattern` contains, in order, those
    // below 0 as well, since a pattern repeats both ways (design §3.9). It refuses what `evaluate`
    // does and for the same reason, but works no period out, so none is too long, but for that of a
    // `euclid`. More than 2147483647 numbers are too much work to look through. With `beyond`, a number is there
    // when the pattern contains the one that is that much above it, though no 64 bits hold that.
    Result<std::vector<std::int64_t>> within(const Pattern& pattern, std::int64_t low, std::int64_t high, std::int64_t beyond = 0);

    // The lane of evaluated `hits` and `accents`, strongest first. A hit's level is the
    // position, from 1, of the first accent that holds its pulse. The lane's period is
    // the lcm of them all, taken and refused against the limits in that order.
    Result<Hits> lane(const Onsets& hits, const std::vector<Onsets>& accents);

    // The same `lane` over the lcm of its period and all of `periods`, taken and refused
    // against the limits in that order.
    Result<Hits> over(const Hits& lane, const std::vector<std::int64_t>& periods);

    // The weight of each pulse in the lcm of the periods of a meter's evaluated `levels`.
    Result<std::vector<std::int64_t>> weights(const std::vector<Onsets>& levels);

    // The pulses of a lane whose pulse is `lane` that fall in `level`, an evaluated
    // level of a meter whose pulse is `meter`. The period is the least number of the
    // lane's pulses that lasts a whole number of the level's periods.
    Result<Onsets> inLanePulses(const Onsets& level, Pulse meter, Pulse lane);

    // Counts work the caller does for the same document, in pulses, against maxWork.
    std::optional<Error> countWork(std::int64_t pulses);

    // Evaluates the pattern the table names `name`, which must be in the table,
    // unless it has been already, or `within` has found it right. As §3.1 says, the name itself is met only when a
    // ref to it is read. Empty when it evaluates.
    std::optional<Error> evaluateName(const std::string& name);

    // The names evaluated so far, or met by `within`, each after every name it refers to.
    const std::vector<std::string>& evaluatedNames() const;

private:
    struct State;
    std::unique_ptr<State> state_;
};

}  // namespace groovespec
