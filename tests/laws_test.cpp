// SPDX-License-Identifier: Apache-2.0
//
// The algebraic laws of docs/language-design.md §3.1, each held over patterns
// generated from a fixed seed and compared with sameRhythm, and those of §3.4 and §3.5 over
// what sounds in each bar, that of §3.8 over voices, those of §3.10 over what is drawn, and that of §3.11 over lengths and dynamics.
#include <groovespec/evaluate.h>
#include <groovespec/onsets.h>
#include <groovespec/pattern.h>
#include <groovespec/perform.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <numeric>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <tuple>
#include <variant>
#include <vector>

using namespace groovespec;

namespace {

constexpr std::uint64_t kSeed = 20261221;
constexpr int kCases = 200;
constexpr std::int64_t kMaxLeafPeriod = 12;
constexpr int kMaxDepth = 3;

using V = std::vector<std::int64_t>;

// Values come from the raw engine output with `%`, never from the standard
// distributions, whose results differ between standard libraries.
class Generator {
public:
    Generator() : engine_(kSeed) {}

    // A value in [lo, hi].
    std::int64_t between(std::int64_t lo, std::int64_t hi) {
        return lo + static_cast<std::int64_t>(engine_() % static_cast<std::uint64_t>(hi - lo + 1));
    }

    Pattern leaf() {
        switch (between(0, 3)) {
        case 0: {
            const auto n = between(1, kMaxLeafPeriod);
            return Pattern::euclid(between(0, n), n);
        }
        case 1: {
            const auto m = between(1, kMaxLeafPeriod);
            // Distinct remainders, drawn from those not yet taken: one draw each.
            V left;
            for (std::int64_t r = 0; r < m; ++r) {
                left.push_back(r);
            }
            V rs;
            const auto count = between(1, std::min<std::int64_t>(4, m));
            for (std::int64_t i = 0; i < count; ++i) {
                const auto at = between(0, static_cast<std::int64_t>(left.size()) - 1);
                rs.push_back(left[static_cast<std::size_t>(at)]);
                left.erase(left.begin() + at);
            }
            return Pattern::residue(m, rs);
        }
        case 2: {
            V lengths;
            std::int64_t left = kMaxLeafPeriod;
            const auto count = between(1, 5);
            for (std::int64_t i = 0; i < count && left > 0; ++i) {
                const auto len = between(1, std::min<std::int64_t>(left, 6));
                lengths.push_back(len);
                left -= len;
            }
            return Pattern::cells(lengths);
        }
        default: {
            const auto steps = between(1, kMaxLeafPeriod);
            V pulses;
            for (std::int64_t p = 0; p < steps; ++p) {
                if (between(0, 2) == 0) {
                    pulses.push_back(p);
                }
            }
            return Pattern::fixed(pulses, steps);
        }
        }
    }

    // Operators nest at most `depth` deep above the leaves.
    Pattern pattern(int depth = kMaxDepth) {
        if (depth == 0 || between(0, 3) == 0) {
            return leaf();
        }
        switch (between(0, 3)) {
        case 0:
        case 1: {
            std::vector<Pattern> operands;
            const auto count = between(2, 3);
            for (std::int64_t i = 0; i < count; ++i) {
                operands.push_back(pattern(depth - 1));
            }
            return between(0, 1) == 0 ? Pattern::unite(operands) : Pattern::intersect(operands);
        }
        case 2:
            return Pattern::complement(pattern(depth - 1));
        default:
        {
            // Two RNG-consuming calls must not share one expression: the order
            // of evaluating arguments is unspecified and differs between compilers.
            auto inner = pattern(depth - 1);
            const auto by = between(-40, 40);
            return Pattern::rotate(inner, by);
        }
        }
    }

private:
    std::mt19937_64 engine_;
};

std::string join(const V& v) {
    std::string out = "[";
    for (std::size_t i = 0; i < v.size(); ++i) {
        out += (i ? "," : "") + std::to_string(v[i]);
    }
    return out + "]";
}

std::string show(const Pattern& p) {
    auto operands = [&p] {
        std::string out;
        for (std::size_t i = 0; i < p.operands().size(); ++i) {
            out += (i ? "," : "") + show(p.operands()[i]);
        }
        return out;
    };
    switch (p.op()) {
    case Pattern::Op::Euclid:
        return "euclid(" + std::to_string(p.ints()[0]) + "," + std::to_string(p.ints()[1]) + ")";
    case Pattern::Op::Residue:
        return "residue(" + std::to_string(p.ints()[0]) + "," + join(p.list()) + ")";
    case Pattern::Op::Cells:
        return "cells" + join(p.list());
    case Pattern::Op::Fixed:
        return "fixed(" + join(p.list()) + "," + std::to_string(p.ints()[0]) + ")";
    case Pattern::Op::Union:
        return "union(" + operands() + ")";
    case Pattern::Op::Intersect:
        return "intersect(" + operands() + ")";
    case Pattern::Op::Complement:
        return "complement(" + operands() + ")";
    case Pattern::Op::Rotate:
        return "rotate(" + operands() + "," + std::to_string(p.ints()[0]) + ")";
    case Pattern::Op::Ref:
        return "ref(" + p.name() + ")";
    case Pattern::Op::Moduli:
        return "moduli(" + operands() + "," + join(p.list()) + (p.ints()[0] ? ",drop)" : ")");
    }
    return "?";
}

// Every generated pattern must evaluate; a generator fault is not a law failure.
Onsets onsetsOf(const Pattern& p) {
    const auto result = evaluate(p);
    EXPECT_TRUE(std::holds_alternative<Onsets>(result)) << "generated an invalid pattern: " << show(p);
    return std::holds_alternative<Onsets>(result) ? std::get<Onsets>(result) : Onsets{1, {}};
}

// Holds when both sides denote the same rhythm; names both formulas otherwise.
::testing::AssertionResult same(const Pattern& lhs, const Pattern& rhs) {
    if (sameRhythm(onsetsOf(lhs), onsetsOf(rhs))) {
        return ::testing::AssertionSuccess();
    }
    return ::testing::AssertionFailure() << "\n  " << show(lhs) << "\n  differs from\n  " << show(rhs);
}

}  // namespace

TEST(Laws, GeneratorIsDeterministic) {
    Generator a;
    Generator b;
    for (int i = 0; i < kCases; ++i) {
        ASSERT_EQ(a.pattern(), b.pattern());
    }
}

TEST(Laws, RotateComposes) {
    Generator g;
    for (int i = 0; i < kCases; ++i) {
        const auto p = g.pattern();
        const auto a = g.between(-60, 60);
        const auto b = g.between(-60, 60);
        EXPECT_TRUE(same(Pattern::rotate(Pattern::rotate(p, a), b), Pattern::rotate(p, a + b)));
    }
}

TEST(Laws, RotateByPeriodIsNoChange) {
    Generator g;
    for (int i = 0; i < kCases; ++i) {
        const auto p = g.pattern();
        const auto period = onsetsOf(p).period;
        EXPECT_TRUE(same(Pattern::rotate(p, period), p));
        EXPECT_TRUE(same(Pattern::rotate(p, -period), p));
    }
}

TEST(Laws, DoubleComplement) {
    Generator g;
    for (int i = 0; i < kCases; ++i) {
        const auto p = g.pattern();
        EXPECT_TRUE(same(Pattern::complement(Pattern::complement(p)), p));
    }
}

TEST(Laws, DeMorgan) {
    Generator g;
    for (int i = 0; i < kCases; ++i) {
        const auto p = g.pattern();
        const auto q = g.pattern();
        EXPECT_TRUE(same(Pattern::complement(Pattern::unite({p, q})),
                         Pattern::intersect({Pattern::complement(p), Pattern::complement(q)})));
    }
}

TEST(Laws, RotationPassesThroughUnion) {
    Generator g;
    for (int i = 0; i < kCases; ++i) {
        const auto p = g.pattern();
        const auto q = g.pattern();
        const auto by = g.between(-60, 60);
        EXPECT_TRUE(same(Pattern::rotate(Pattern::unite({p, q}), by),
                         Pattern::unite({Pattern::rotate(p, by), Pattern::rotate(q, by)})));
    }
}

TEST(Laws, RotationPassesThroughIntersection) {
    Generator g;
    for (int i = 0; i < kCases; ++i) {
        const auto p = g.pattern();
        const auto q = g.pattern();
        const auto by = g.between(-60, 60);
        EXPECT_TRUE(same(Pattern::rotate(Pattern::intersect({p, q}), by),
                         Pattern::intersect({Pattern::rotate(p, by), Pattern::rotate(q, by)})));
    }
}

TEST(Laws, RotationPassesThroughComplement) {
    Generator g;
    for (int i = 0; i < kCases; ++i) {
        const auto p = g.pattern();
        const auto by = g.between(-60, 60);
        EXPECT_TRUE(same(Pattern::rotate(Pattern::complement(p), by),
                         Pattern::complement(Pattern::rotate(p, by))));
    }
}

TEST(Laws, CoprimeClassesMeetOnce) {
    int pairs = 0;
    for (std::int64_t m = 2; m <= 12; ++m) {
        for (std::int64_t n = 2; n <= 12; ++n) {
            if (std::gcd(m, n) != 1) {
                continue;
            }
            ++pairs;
            for (std::int64_t a = 0; a < m; ++a) {
                for (std::int64_t b = 0; b < n; ++b) {
                    const auto p = Pattern::intersect({Pattern::residue(m, {a}), Pattern::residue(n, {b})});
                    const auto got = onsetsOf(p);
                    ASSERT_EQ(got.period, m * n) << show(p);
                    ASSERT_EQ(got.pulses.size(), 1u) << show(p);
                }
            }
        }
    }
    EXPECT_GT(pairs, 0);

    // The worked example of §3.1.
    EXPECT_TRUE(same(Pattern::intersect({Pattern::residue(8, {3}), Pattern::residue(5, {1})}),
                     Pattern::residue(40, {11})));
}

// `p` with `changes` made by hand in each residue. A residue left without remainders becomes a silent
// `fixed` of the new modulus.
Pattern changedByHand(const Pattern& p, const std::map<std::int64_t, std::int64_t>& changes, bool drop) {
    std::vector<Pattern> parts;
    for (const Pattern& part : p.operands()) {
        parts.push_back(changedByHand(part, changes, drop));
    }
    switch (p.op()) {
    case Pattern::Op::Residue: {
        const auto to = changes.find(p.ints()[0]);
        if (to == changes.end()) {
            return p;
        }
        V left;
        for (const std::int64_t r : p.list()) {
            if (r < to->second || !drop) {
                left.push_back(r % to->second);
            }
        }
        std::sort(left.begin(), left.end());
        left.erase(std::unique(left.begin(), left.end()), left.end());
        return left.empty() ? Pattern::fixed({}, to->second) : Pattern::residue(to->second, left);
    }
    case Pattern::Op::Union:
        return Pattern::unite(parts);
    case Pattern::Op::Intersect:
        return Pattern::intersect(parts);
    case Pattern::Op::Complement:
        return Pattern::complement(parts[0]);
    case Pattern::Op::Rotate:
        return Pattern::rotate(parts[0], p.ints()[0]);
    default:
        return p;
    }
}

void collectModuli(const Pattern& p, std::set<std::int64_t>& out) {
    if (p.op() == Pattern::Op::Residue) {
        out.insert(p.ints()[0]);
    }
    for (const Pattern& part : p.operands()) {
        collectModuli(part, out);
    }
}

TEST(Laws, ModuliChangeEachResidueAndNothingElse) {
    Generator g;
    int changed = 0;
    for (int i = 0; i < kCases; ++i) {
        const auto p = g.pattern();
        std::set<std::int64_t> there;
        collectModuli(p, there);
        std::map<std::int64_t, std::int64_t> changes;
        for (const std::int64_t m : there) {
            if (changes.empty() || g.between(0, 1) == 0) {
                changes[m] = g.between(1, 9);
            }
        }
        if (changes.empty()) {
            continue;
        }
        ++changed;
        const bool drop = g.between(0, 1) == 0;
        const Pattern turned = Pattern::moduli(p, {changes.begin(), changes.end()}, drop ? Pattern::Room::Drop : Pattern::Room::Wrap);
        const Pattern byHand = changedByHand(p, changes, drop);
        EXPECT_TRUE(same(turned, byHand));
        EXPECT_EQ(onsetsOf(turned).period, onsetsOf(byHand).period) << show(turned);
        // And the same looked for in a range, on both sides of 0.
        const groovespec::PatternTable none;
        groovespec::Evaluator evaluator(none);
        EXPECT_EQ(std::get<V>(evaluator.within(turned, -50, 50)), std::get<V>(evaluator.within(byHand, -50, 50))) << show(turned);
    }
    EXPECT_GT(changed, kCases / 4);
}

// What a pulse of a lane sounds as, to be compared.
std::tuple<bool, std::int32_t, std::int64_t> heardAt(const PerformedLane& lane, std::int64_t pulse) {
    const auto hit = groovespec::hitAt(lane, pulse);
    return hit ? std::tuple(true, hit->level, hit->step) : std::tuple(false, 0, std::int64_t{0});
}

TEST(Laws, AChangedLaneIsWhatItWouldHaveBeenFromTheStart) {
    Generator g;
    for (int i = 0; i < kCases; ++i) {
        const auto written = [](const Pattern& p) {
            const Onsets onsets = onsetsOf(p);
            return R"({"fixed": )" + join(onsets.pulses) + R"(, "steps": )" + std::to_string(onsets.period) + "}";
        };
        const std::string first = written(g.pattern(1)), later = written(g.pattern(1)), accent = written(g.leaf());
        const auto scaleOf = [&](std::int64_t from) { return R"({"residue": [)" + std::to_string(from) + ", [0, 1]]}"; };
        const auto bar = g.between(1, 6), turn = g.between(1, 6);
        const auto offset = g.between(-20, 20);
        const std::string rest = R"(}}, {"process": {"type": "construction", "lane": "a", "span": [0, 5]}},
            {"process": {"type": "phase-shift-lock", "lane": "a", "span": [1, 4], "offset": )" + std::to_string(offset) + R"(}},
            {"law": {"lane": "a", "keep": "2/3"}}, {"process": {"type": "break", "lanes": ["a"], "every": {"bars": 3}, "length": {"bars": 1}}}]})";
        const auto performed = [&](const std::string& pattern, const std::string& scale) {
            const std::string text = R"({"schemaVersion": 7, "seed": 5, "meter": "4/4", "ensemble": {"lanes": {"a": {"pulse": "1/16",
                "pitch": {"unit": "1/12 octave", "range": [-9, 9]}}}}, "statements": [{"play": {"lane": "a", "pattern": )" +
                pattern + R"(, "accent": )" + accent + R"(}}, {"pitch": {"lane": "a", "cycle": [0, 1, -1], "from": )" + scale + rest;
            const auto r = perform(text);
            if (!std::holds_alternative<Performance>(r)) {
                ADD_FAILURE() << text;
                return PerformedLane{};
            }
            return std::get<Performance>(r).lanes.at(0);
        };
        const auto whole = performed(first + R"(, "then": [{"at": )" + std::to_string(bar) + R"(, "pattern": )" + later + "}]",
                                     scaleOf(3) + R"(, "then": [{"at": )" + std::to_string(turn) + R"(, "from": )" + scaleOf(5) + "}]");
        for (std::int64_t from = 0; from < 7; ++from) {
            const auto alone = performed(from < bar ? first : later, scaleOf(from < turn ? 3 : 5));
            for (std::int64_t q = from * 16; q < (from + 1) * 16; ++q) {
                ASSERT_EQ(heardAt(whole, q), heardAt(alone, q)) << first << " then " << later << " at " << bar << ", pulse " << q;
                ASSERT_EQ(heardAt(groovespec::reduce(whole), q), heardAt(alone, q)) << q;
            }
        }
        // What an entry lists is what each pulse says.
        const auto listed = groovespec::hitsOf({"", {0, 1}, {7, 1}, 0}, whole);
        std::size_t next = 0;
        const auto& hits = std::get<std::vector<groovespec::TimedHit>>(listed);
        for (std::int64_t q = 0; q < 7 * 16; ++q) {
            const auto [sounding, level, step] = heardAt(whole, q);
            if (!sounding) {
                continue;
            }
            ASSERT_LT(next, hits.size());
            ASSERT_EQ(hits[next].at.num * 16, q * hits[next].at.den);
            ASSERT_EQ(hits[next].level, level);
            ASSERT_EQ(hits[next++].step, step);
        }
        ASSERT_EQ(next, hits.size());
    }
}

// The lane of `p` under one process, in a meter whose bar is one period of `p`.
PerformedLane performedUnder(const Pattern& p, const std::string& process) {
    const Onsets onsets = onsetsOf(p);
    const auto r = perform(
        R"({"schemaVersion": 3, "ensemble": {"lanes": {"a": {"pulse": "1/16"}}}, "meter": {"pulse": "1/16", "groups": [)" +
        std::to_string(onsets.period) + R"(]}, "statements": [{"play": {"lane": "a", "pattern": {"fixed": )" +
        join(onsets.pulses) + R"(, "steps": )" + std::to_string(onsets.period) +
        R"(}}}, {"process": )" + process + "}]}");
    if (!std::holds_alternative<Performance>(r)) {
        ADD_FAILURE() << process;
        return {};
    }
    return std::get<Performance>(r).lanes.at(0);
}

TEST(Laws, ReductionIsConstructionBackwards) {
    Generator g;
    for (int i = 0; i < kCases; ++i) {
        const auto p = g.pattern();
        const auto period = onsetsOf(p).period;
        const auto bars = g.between(1, 9);
        const std::string rest = R"(", "lane": "a", "span": [0, )" + std::to_string(bars) + "]}";
        const auto building = performedUnder(p, R"({"type": "construction)" + rest);
        const auto thinning = performedUnder(p, R"({"type": "reduction)" + rest);
        for (std::int64_t bar = 0; bar <= bars; ++bar) {
            for (std::int64_t q = 0; q < period; ++q) {
                ASSERT_EQ(sounds(building, bar * period + q), sounds(thinning, (bars - bar) * period + q))
                    << show(p) << " over " << bars << " bars, bar " << bar << ", pulse " << q;
            }
        }
    }
}

TEST(Laws, AShiftArrivesAtRotate) {
    Generator g;
    for (int i = 0; i < kCases; ++i) {
        const auto written = [](const Pattern& p) {
            const Onsets onsets = onsetsOf(p);
            return R"({"fixed": )" + join(onsets.pulses) + R"(, "steps": )" +
                   std::to_string(onsets.period) + "}";
        };
        const std::string hits = written(g.pattern()), accents = written(g.pattern());
        const auto offset = g.between(-60, 60);
        const auto bars = g.between(1, 9);
        const auto turned = [&](const std::string& p) {
            return R"({"rotate": [)" + p + ", " + std::to_string(offset) + "]}";
        };
        const auto r = perform(
            R"({"schemaVersion": 3, "ensemble": {"lanes": {"a": {"pulse": "1/16"}, "b": {"pulse": "1/16"}}}, "meter": "4/4",
                "statements": [{"play": {"lane": "a", "pattern": )" + hits + R"(, "accent": )" + accents +
            R"(}}, {"play": {"lane": "b", "pattern": )" + turned(hits) + R"(, "accent": )" + turned(accents) +
            R"(}}, {"process": {"type": "phase-shift-lock", "lane": "a", "span": [0, )" + std::to_string(bars) +
            R"(], "offset": )" + std::to_string(offset) + "}}]}");
        ASSERT_TRUE(std::holds_alternative<Performance>(r));
        const auto& lanes = std::get<Performance>(r).lanes;
        for (std::int64_t p = 16 * bars; p < 16 * bars + 200; ++p) {
            ASSERT_EQ(heard(lanes[0], p), heard(lanes[1], p))
                << hits << " accented by " << accents << " to " << offset << ", pulse " << p;
        }
    }
}

// A voice and a step are each chosen for the hits, and change nothing else (design §3.8, §3.9),
// whatever processes act.
TEST(Laws, AVoiceAndAStepChangeNothingElse) {
    Generator g;
    for (int i = 0; i < kCases; ++i) {
        const auto written = [&] {
            const Onsets onsets = onsetsOf(g.leaf());
            return std::pair(onsets, R"({"fixed": )" + join(onsets.pulses) + R"(, "steps": )" +
                                         std::to_string(onsets.period) + "}");
        };
        const auto [pattern, hits] = written();
        const auto [accent, accents] = written();
        const auto [place, in] = written();
        std::vector<std::int32_t> cycle;
        std::string names;
        for (auto n = g.between(1, 7); n > 0; --n) {
            cycle.push_back(static_cast<std::int32_t>(g.between(0, 2)));
            names += std::string(names.empty() ? "" : ", ") + "\"v" + std::to_string(cycle.back()) + "\"";
        }
        std::vector<std::int64_t> steps;
        std::string stepList;
        for (auto n = g.between(1, 5); n > 0; --n) {
            steps.push_back(g.between(-2, 2));
            stepList += (stepList.empty() ? "" : ", ") + std::to_string(steps.back());
        }
        const bool inTurn = g.between(0, 1) == 0, processed = g.between(0, 1) == 0;
        const std::string voice =
            inTurn ? R"("cycle": [)" + names + "]"
                   : R"("where": [{"use": "v2", "in": )" + in + R"(}], "else": "v1")";
        std::string statements, processes;
        for (const char* lane : {"a", "b"}) {
            statements += std::string(R"({"play": {"lane": ")") + lane + R"(", "pattern": )" + hits +
                          R"(, "accent": )" + accents + "}}, ";
            processes += std::string(R"(, {"process": {"type": "phase-shift-lock", "span": [0, 4], "offset": )") +
                         std::to_string(i % 41 - 20) + R"(, "lane": ")" + lane +
                         R"("}}, {"process": {"type": "construction", "span": [1, 6], "lane": ")" + lane +
                         R"("}}, {"process": {"type": "break", "every": {"bars": 3}, "length": {"bars": 1}, "lanes": [")" +
                         lane + "\"]}}";
        }
        const std::string text =
            R"({"schemaVersion": 4, "meter": "3/4", "ensemble": {"lanes": {
                "a": {"pulse": "1/16", "voices": ["v0", "v1", "v2"], "pitch": {"unit": "1/12 octave", "range": [-2, 2]}}, "b": {"pulse": "1/16"}}}, "statements": [)" +
            statements + R"({"voice": {"lane": "a", )" + voice + R"(}}, {"pitch": {"lane": "a", "cycle": [)" + stepList + "]}}" + (processed ? processes : "") + "]}";
        const auto r = perform(text);
        ASSERT_TRUE(std::holds_alternative<Performance>(r)) << text;
        const PerformedLane& a = std::get<Performance>(r).lanes[0];
        const PerformedLane& b = std::get<Performance>(r).lanes[1];
        const PerformedLane least = reduce(a);
        ASSERT_EQ(a.hits.voices.size(), a.hits.onsets.pulses.size()) << text;
        std::size_t counted = 0;
        for (std::int64_t p = 0; p < 250; ++p) {
            ASSERT_EQ(heard(a, p), heard(b, p)) << text << ", pulse " << p;
            const auto hit = hitAt(a, p), again = hitAt(least, p);
            ASSERT_EQ(hit.has_value(), again.has_value()) << text << ", pulse " << p;
            if (hit) {
                ASSERT_EQ(hit->voice, again->voice) << text << ", pulse " << p;
                ASSERT_EQ(hit->step, again->step) << text << ", pulse " << p;
            }
            const auto holds = [&](const Onsets& o) {
                return std::binary_search(o.pulses.begin(), o.pulses.end(), p % o.period);
            };
            if (processed || !holds(pattern)) continue;
            ASSERT_TRUE(hit) << text << ", pulse " << p;
            ASSERT_EQ(hit->voice, inTurn ? cycle[counted % cycle.size()] : holds(place) ? 2 : 1)
                << text << ", pulse " << p;
            ASSERT_EQ(hit->step, steps[counted % steps.size()]) << text << ", pulse " << p;
            ++counted;
        }
    }
}

// Lengths and dynamics change no hit, level, voice or step (design §3.11), listed alone, chosen or
// drawn, whatever processes act and over the shortest period too.
TEST(Laws, ALengthAndADynamicChangeNothingElse) {
    Generator g;
    std::size_t heardOf = 0;
    for (int i = 0; i < kCases; ++i) {
        const auto written = [&] {
            const Onsets onsets = onsetsOf(g.leaf());
            return R"({"fixed": )" + join(onsets.pulses) + R"(, "steps": )" + std::to_string(onsets.period) + "}";
        };
        const std::string hits = written(), accents = written(), place = written();
        const std::string seed = std::to_string(g.between(0, 9007199254740991));
        const bool processed = g.between(0, 1) == 0, drawnVoice = g.between(0, 1) == 0;
        std::string cycle;
        for (auto n = g.between(1, 7); n > 0; --n)
            cycle += std::string(cycle.empty() ? "" : ", ") + (g.between(0, 1) == 0 ? "\"pp\"" : "\"ff\"");
        const auto laneOf = [&](const std::string& lists, const std::string& more) {
            const auto r = perform(
                R"({"schemaVersion": 6, "seed": )" + seed + R"(, "meter": "3/4", "ensemble": {"lanes": {"a": {"pulse": "1/16",
                    "voices": ["shut", "open"], "pitch": {"unit": "1/12 octave", "range": [-2, 2]})" + lists +
                R"(}}}, "statements": [{"play": {"lane": "a", "pattern": )" + hits + R"(, "accent": )" + accents + "}}, " + more +
                R"({"pitch": {"lane": "a", "cycle": [0, 2, -1]}}, {"law": {"lane": "a", "keep": "2/3"}}, )" +
                (drawnVoice ? R"({"law": {"lane": "a", "voice": {"shut": 1, "open": 1}}})" : R"({"voice": {"lane": "a", "cycle": ["open", "shut", "open"]}})") +
                (processed ? R"(, {"process": {"type": "phase-shift-lock", "span": [0, 4], "offset": -7, "lane": "a"}}, {"process": {"type": "construction", "span": [1, 6], "lane": "a"}})" : "") + "]}");
            if (!std::holds_alternative<Performance>(r)) {
                ADD_FAILURE() << hits << more;
                return PerformedLane{};
            }
            return std::get<Performance>(r).lanes.at(0);
        };
        const std::string lists = R"(, "lengths": ["1/16", "1/4"], "dynamics": ["mf", "pp", "ff"])";
        const PerformedLane plain = laneOf("", "");
        for (const std::string& more :
             {std::string(), R"({"length": {"lane": "a", "where": [{"use": "1/4", "in": )" + place + R"(}], "else": "1/16"}}, {"dynamic": {"lane": "a", "cycle": [)" + cycle + "]}}, ",
              std::string(R"({"law": {"lane": "a", "length": {"1/16": 1, "1/4": 1}}}, {"law": {"lane": "a", "dynamic": {"pp": 1, "ff": 1}}}, )")}) {
            const PerformedLane lane = laneOf(lists, more), least = reduce(lane);
            for (std::int64_t p = 0; p < 250; ++p) {
                const std::string at = hits + more + " by " + seed + ", pulse " + std::to_string(p);
                const auto was = hitAt(plain, p), is = hitAt(lane, p), shorter = hitAt(least, p);
                ASSERT_EQ(was.has_value(), is.has_value()) << at;
                ASSERT_EQ(is.has_value(), shorter.has_value()) << at;
                if (!is) continue;
                ++heardOf;
                ASSERT_EQ(was->level, is->level) << at;
                ASSERT_EQ(was->voice, is->voice) << at;
                ASSERT_EQ(was->step, is->step) << at;
                ASSERT_FALSE(was->length || was->dynamic) << at;
                ASSERT_TRUE(is->length && is->dynamic) << at;
                ASSERT_EQ(is->length, shorter->length) << at;
                ASSERT_EQ(is->dynamic, shorter->dynamic) << at;
                ASSERT_EQ(*is->dynamic == Dynamic::mf, more.empty()) << at;
            }
        }
    }
    EXPECT_GT(heardOf, 1000u);
}

// Drawing voices and steps changes no hit and no level, takes only what has a weight, and leaves
// another lane alone (design §3.10), whatever processes act and over the shortest period too.
TEST(Laws, DrawingAVoiceChangesNoHit) {
    Generator g;
    std::size_t heardOf = 0;
    for (int i = 0; i < kCases; ++i) {
        const auto written = [&] {
            const Onsets onsets = onsetsOf(g.leaf());
            return R"({"fixed": )" + join(onsets.pulses) + R"(, "steps": )" + std::to_string(onsets.period) + "}";
        };
        const std::string hits = written(), accents = written();
        const bool processed = g.between(0, 1) == 0;
        const std::int64_t offset = g.between(-20, 20);
        const std::string seed = std::to_string(g.between(0, 9007199254740991));
        const std::int64_t shut = g.between(0, 3), open = g.between(1, 3), low = g.between(1, 3), high = g.between(0, 3);
        const auto lanesOf = [&](bool drawn) {
            std::string statements;
            for (const char* lane : {"a", "b"}) {
                const std::string name = std::string("\"lane\": \"") + lane + "\"";
                statements += "{\"play\": {" + name + ", \"pattern\": " + hits + ", \"accent\": " + accents + "}}, ";
                statements += "{\"law\": {" + name + ", \"keep\": \"2/3\"}}, ";
                if (processed)
                    statements += R"({"process": {"type": "phase-shift-lock", "span": [0, 4], "offset": )" +
                                  std::to_string(offset) + ", " + name +
                                  R"(}}, {"process": {"type": "construction", "span": [1, 6], )" + name + "}}, ";
            }
            if (drawn)
                statements += R"({"law": {"lane": "a", "voice": {"shut": )" + std::to_string(shut) + R"(, "open": )" + std::to_string(open) +
                              R"(}}}, {"law": {"lane": "a", "pitch": {"2": )" + std::to_string(high) + R"(, "-1": )" + std::to_string(low) + "}}}, ";
            const std::string lane = R"({"pulse": "1/16", "voices": ["shut", "open"], "pitch": {"unit": "1/12 octave", "range": [-2, 2]}})";
            const auto r = perform(R"({"schemaVersion": 5, "seed": )" + seed + R"(, "meter": "3/4", "ensemble": {"lanes": {"a": )" + lane +
                                   R"(, "b": )" + lane + R"(}}, "statements": [)" + statements +
                                   R"({"law": {"lane": "b", "voice": {"shut": 1, "open": 1}}}]})");
            if (!std::holds_alternative<Performance>(r)) {
                ADD_FAILURE() << statements;
                return std::vector<PerformedLane>(2);
            }
            return std::get<Performance>(r).lanes;
        };
        const auto without = lanesOf(false), with = lanesOf(true);
        const PerformedLane least = reduce(with[0]);
        ASSERT_EQ(least.hits.onsets.period, reduce(without[0]).hits.onsets.period);
        for (std::int64_t p = 0; p < 250; ++p) {
            const std::string at = hits + " by " + seed + ", pulse " + std::to_string(p);
            ASSERT_EQ(heard(with[0], p), heard(without[0], p)) << at;
            const auto other = hitAt(with[1], p), same = hitAt(without[1], p);
            ASSERT_EQ(other.has_value(), same.has_value()) << at;
            if (other) {
                ASSERT_EQ(other->voice, same->voice) << at;
            }
            const auto hit = hitAt(with[0], p), shorter = hitAt(least, p);
            ASSERT_EQ(hit.has_value(), shorter.has_value()) << at;
            if (!hit) continue;
            ++heardOf;
            ASSERT_EQ(hit->voice, shorter->voice) << at;
            ASSERT_EQ(hit->step, shorter->step) << at;
            ASSERT_GT(hit->voice == 0 ? shut : open, 0) << at;
            ASSERT_TRUE(hit->step == -1 || (hit->step == 2 && high > 0)) << at;
        }
    }
    EXPECT_GT(heardOf, 1000u);
}

// What the word of a law says of every passage (design §3.10): with `repeat` every playing is the first;
// the first is the same with both words; entries of another passage change nothing; and a loop comes round.
TEST(Laws, ARepeatIsTheSameAndARedrawStartsTheSame) {
    Generator g;
    std::size_t redrawn = 0, heardOf = 0;
    for (int i = 0; i < kCases; ++i) {
        const auto written = [&] {
            const Onsets onsets = onsetsOf(g.leaf());
            return R"({"fixed": )" + join(onsets.pulses) + R"(, "steps": )" + std::to_string(onsets.period) + "}";
        };
        const std::string hits = written(), other = written();
        const std::string seed = std::to_string(g.between(0, 9007199254740991));
        const std::int64_t bars = g.between(1, 4), offset = g.between(-20, 20);
        const bool looped = g.between(0, 1) == 0, processed = g.between(0, 1) == 0;
        // Passage A plays lane `a` three times, and B between them as often as `between` says.
        const auto played = [&](const std::string& again, int between) {
            const std::string law = std::string(R"({"law": {"lane": "a", )") +
                                    (looped ? "\"loop\": {\"bars\": " + std::to_string(bars) + "}, " : "") + "\"again\": \"" + again + "\", ";
            std::string order;
            for (int n = 0; n < 3; ++n) {
                for (int b = 0; b < between; ++b) order += R"({"passage": "B", "bars": 1}, )";
                order += std::string(n ? R"(, {"passage": "A", "bars": 9})" : R"({"passage": "A", "bars": 9})") + (n < 2 && between ? ", " : "");
            }
            for (std::size_t at; (at = order.find(", , ")) != std::string::npos;) order.erase(at, 2);
            const auto r = perform(
                R"({"schemaVersion": 5, "seed": )" + seed +
                R"(, "meter": "3/4", "ensemble": {"lanes": {"a": {"pulse": "1/16", "voices": ["shut", "open"]}}}, "passages": {"A": {"statements": [)" +
                (processed ? R"({"process": {"type": "phase-shift-lock", "span": [0, 4], "lane": "a", "offset": )" + std::to_string(offset) + "}}, " : "") +
                R"({"play": {"lane": "a", "pattern": )" + hits + "}}, " + law + R"("keep": "1/2"}}, )" + law +
                R"("voice": {"shut": 2, "open": 1}}}]}, "B": {"statements": [{"play": {"lane": "a", "pattern": )" + other +
                R"(}}, {"law": {"lane": "a", "keep": "1/2", "again": "redraw"}}]}}, "arrangement": [)" + order + "]}");
            std::vector<std::vector<TimedHit>> playings;
            const auto* p = std::get_if<Performance>(&r);
            if (!p) {
                ADD_FAILURE() << std::get<std::vector<Refusal>>(r).front().reason << order;
                return std::vector<std::vector<TimedHit>>(3);
            }
            for (PlacedPassage entry : p->arrangement) {
                if (entry.passage != "A") continue;
                EXPECT_EQ(entry.playing, static_cast<std::int64_t>(playings.size()));
                entry.start = Time{};
                playings.push_back(std::get<std::vector<TimedHit>>(hitsOf(entry, p->passages.at(0).lanes.at(0))));
            }
            return playings;
        };
        const auto same = [](const std::vector<TimedHit>& a, const std::vector<TimedHit>& b) {
            return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](const TimedHit& x, const TimedHit& y) {
                return x.at.num == y.at.num && x.at.den == y.at.den && x.voice == y.voice;
            });
        };
        const std::string at = hits + " by " + seed;
        const auto repeat = played("repeat", 0), redraw = played("redraw", 0), apart = played("redraw", 2);
        ASSERT_EQ(repeat.size(), 3u) << at;
        for (std::size_t n = 0; n < 3; ++n) {
            ASSERT_TRUE(same(repeat[n], repeat[0])) << at;
            ASSERT_TRUE(same(redraw[n], apart[n])) << at;
        }
        ASSERT_TRUE(same(redraw[0], repeat[0])) << at;
        heardOf += repeat[0].size();
        redrawn += same(redraw[1], redraw[0]) ? 0 : 1;
    }
    EXPECT_GT(heardOf, 1000u);
    EXPECT_GT(redrawn, static_cast<std::size_t>(kCases) / 2);
}

// What a drawn law says of every pattern (design §3.10): a greater chance only adds hits, none are
// added to those of the pattern, one at 1/1 changes nothing, and it leaves another lane alone.
// All hold whatever processes act, and over the shortest period too.
TEST(Laws, AGreaterChanceOnlyAddsHits) {
    Generator g;
    std::size_t kept = 0, dropped = 0;
    for (int i = 0; i < kCases; ++i) {
        const auto written = [&] {
            const Onsets onsets = onsetsOf(g.leaf());
            return std::pair(onsets, R"({"fixed": )" + join(onsets.pulses) + R"(, "steps": )" +
                                         std::to_string(onsets.period) + "}");
        };
        const std::string hits = written().second, accents = written().second;
        const auto of = written();
        const Onsets& place = of.first;
        const std::string& in = of.second;
        const bool within = g.between(0, 1) == 0, processed = g.between(0, 1) == 0;
        const std::int64_t offset = g.between(-20, 20), q = g.between(1, 30);
        const std::int64_t less = g.between(0, q), more = g.between(less, q);
        const std::string seed = std::to_string(g.between(0, 9007199254740991));
        // Lane `a` under the law, or without one, beside lane `b`, which has its own.
        const auto lanesAt = [&](const std::string& keep) {
            std::string statements;
            for (const char* lane : {"a", "b"}) {
                const std::string name = std::string("\"lane\": \"") + lane + "\"";
                statements += "{\"play\": {" + name + ", \"pattern\": " + hits + ", \"accent\": " + accents + "}}, ";
                if (processed)
                    statements += R"({"process": {"type": "phase-shift-lock", "span": [0, 4], "offset": )" +
                                  std::to_string(offset) + ", " + name +
                                  R"(}}, {"process": {"type": "construction", "span": [1, 6], )" + name + "}}, ";
            }
            if (!keep.empty())
                statements += R"({"law": {"lane": "a", "keep": ")" + keep + "\"" + (within ? ", \"in\": " + in : "") + "}}, ";
            const auto r = perform(R"({"schemaVersion": 5, "seed": )" + seed +
                                   R"(, "meter": "3/4", "ensemble": {"lanes": {"a": {"pulse": "1/16"}, "b": {"pulse": "1/16"}}}, "statements": [)" +
                                   statements + R"({"law": {"lane": "b", "keep": "1/2"}}]})");
            if (!std::holds_alternative<Performance>(r)) {
                ADD_FAILURE() << statements;
                return std::vector<PerformedLane>(2);
            }
            return std::get<Performance>(r).lanes;
        };
        const std::string over = "/" + std::to_string(q);
        const auto none = lanesAt(""), low = lanesAt(std::to_string(less) + over),
                   high = lanesAt(std::to_string(more) + over), every = lanesAt("1/1"), never = lanesAt("0/1");
        const PerformedLane least = reduce(low[0]);
        ASSERT_LE(least.hits.onsets.period, low[0].hits.onsets.period);
        for (std::int64_t p = 0; p < 250; ++p) {
            const auto at = [&] { return hits + " in " + in + " by " + seed + ", pulse " + std::to_string(p); };
            const auto plain = heard(none[0], p), l = heard(low[0], p), h = heard(high[0], p);
            ASSERT_EQ(heard(every[0], p), plain) << at();
            ASSERT_EQ(heard(low[1], p), heard(none[1], p)) << at();
            ASSERT_EQ(heard(least, p), l) << at();
            if (l) {
                ASSERT_EQ(h, l) << at();
            }
            if (h) {
                ASSERT_EQ(plain, h) << at();
            }
            // At 0/1 only the hits it does not concern are left.
            if (!processed && plain) {
                ASSERT_EQ(heard(never[0], p).has_value(),
                          within && !std::binary_search(place.pulses.begin(), place.pulses.end(), p % place.period))
                    << at();
            }
            (h ? kept : dropped) += plain ? 1 : 0;
        }
    }
    EXPECT_GT(kept, 1000u);
    EXPECT_GT(dropped, 1000u);
}

// What a chance that moves says of every pattern (design §3.10): between two chances there is every hit of
// the lesser one and none but those of the greater, whichever it starts from.
TEST(Laws, ARisingChanceLosesNoHit) {
    Generator g;
    std::size_t between = 0;
    for (int i = 0; i < kCases; ++i) {
        const Onsets onsets = onsetsOf(g.leaf());
        const std::string hits = R"({"fixed": )" + join(onsets.pulses) + R"(, "steps": )" + std::to_string(onsets.period) + "}";
        const std::int64_t q = g.between(1, 30), less = g.between(0, q), more = g.between(less, q);
        const std::int64_t from = g.between(0, 4), to = from + g.between(1, 6), offset = g.between(-20, 20);
        const std::string seed = std::to_string(g.between(0, 9007199254740991)), over = "/" + std::to_string(q) + "\"";
        const std::string low = "\"" + std::to_string(less) + over, high = "\"" + std::to_string(more) + over;
        const std::string span = R"(, "span": [)" + std::to_string(from) + ", " + std::to_string(to) + "]";
        const auto laneWith = [&](const std::string& keep) {
            const auto r = perform(R"({"schemaVersion": 7, "seed": )" + seed +
                                   R"(, "meter": "3/4", "ensemble": {"lanes": {"a": {"pulse": "1/16"}}}, "statements": [{"play": {"lane": "a", "pattern": )" + hits +
                                   R"(}}, {"process": {"type": "phase-shift-lock", "lane": "a", "span": [0, 4], "offset": )" + std::to_string(offset) +
                                   R"(}}, {"law": {"lane": "a", "keep": )" + keep + "}}]}");
            return std::get<Performance>(r).lanes.at(0);
        };
        const PerformedLane sparse = laneWith(low), dense = laneWith(high);
        const PerformedLane rising = laneWith(low + ", \"to\": " + high + span), falling = laneWith(high + ", \"to\": " + low + span);
        for (std::int64_t p = 0; p < 200; ++p) {
            const bool s = sounds(sparse, p), d = sounds(dense, p), r = sounds(rising, p), f = sounds(falling, p);
            ASSERT_TRUE((!s || (r && f)) && ((!r && !f) || d)) << hits << " by " << seed << ", pulse " << p;
            between += r != f ? 1 : 0;
        }
    }
    EXPECT_GT(between, 1000u);
}

// Each cell of a grid gives an entry the hits it would have with the law written in its passage.
TEST(Laws, ACellIsTheLawItStandsFor) {
    Generator g;
    std::size_t compared = 0;
    for (int i = 0; i < kCases; ++i) {
        const Onsets onsets = onsetsOf(g.leaf());
        const std::string hits = R"({"fixed": )" + join(onsets.pulses) + R"(, "steps": )" + std::to_string(onsets.period) + "}";
        const std::string seed = std::to_string(g.between(0, 9007199254740991)), again = g.between(0, 1) ? "redraw" : "repeat";
        const auto chance = [&] {
            const std::int64_t q = g.between(1, 30);
            return "\"" + std::to_string(g.between(0, q)) + "/" + std::to_string(q) + "\"";
        };
        std::string entries, cells;
        std::vector<std::string> laws;
        for (int k = 0; k < 4; ++k) {
            const std::string bars = std::to_string(g.between(1, 5)), first = chance(), second = chance();
            const std::string comma = k ? ", " : "";
            entries += comma + R"({"passage": ")" + (g.between(0, 2) ? "A" : "B") + R"(", "bars": )" + bars + "}";
            const std::int64_t kind = g.between(0, 3);
            cells += comma + (kind == 0 ? "null" : kind == 1 ? first : "[" + first + ", " + second + "]");
            const std::string rest = R"(, "again": ")" + again + "\"";
            laws.push_back(kind == 0 ? "" : R"("keep": )" + first + (kind == 1 ? "" : R"(, "to": )" + second + R"(, "span": [0, )" + bars + "]") + rest);
        }
        const auto performance = [&](const std::string& law, const std::string& grid) {
            const std::string statements = R"({"statements": [{"play": {"lane": "a", "pattern": )" + hits + "}}" +
                                           (law.empty() ? "" : R"(, {"law": {"lane": "a", )" + law + "}}") + "]}";
            auto r = perform(R"({"schemaVersion": 7, "seed": )" + seed + R"(, "meter": "3/4", "ensemble": {"lanes": {"a": {"pulse": "1/16"}}}, "passages": {"A": )" +
                             statements + R"(, "B": )" + statements + R"(}, "arrangement": [)" + entries + "]" + grid + "}");
            return std::get<Performance>(std::move(r));
        };
        const Performance under = performance("", R"(, "grid": {"again": ")" + again + R"(", "keep": {"a": [)" + cells + "]}}");
        for (std::size_t k = 0; k < laws.size(); ++k) {
            const Performance written = performance(laws[k], "");
            const PlacedPassage &one = under.arrangement.at(k), &other = written.arrangement.at(k);
            const auto of = [](const Performance& p, const PlacedPassage& entry) {
                std::vector<Time> at;
                const auto timed = hitsOf(entry, p.passages.at(entry.passage == "A" ? 0 : 1).lanes.at(0));
                for (const TimedHit& hit : std::get<std::vector<TimedHit>>(timed)) at.push_back(hit.at);
                return at;
            };
            const std::vector<Time> got = of(under, one);
            ASSERT_EQ(got, of(written, other)) << cells << " by " << seed << ", entry " << k;
            compared += got.size();
        }
    }
    EXPECT_GT(compared, 1000u);
}
