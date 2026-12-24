// SPDX-License-Identifier: Apache-2.0
//
// The algebraic laws of docs/language-design.md §3.1, each held over patterns
// generated from a fixed seed and compared with sameRhythm, and those of §3.4 over
// what sounds in each bar.
#include <groovespec/evaluate.h>
#include <groovespec/onsets.h>
#include <groovespec/pattern.h>
#include <groovespec/perform.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <random>
#include <string>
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
