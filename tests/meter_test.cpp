// SPDX-License-Identifier: Apache-2.0
//
// What a conformance case cannot show of a meter (design §3.6): the weight of a time
// between its pulses, pulses near 64 bits, and the evaluator's own limits.
#include <groovespec/evaluate.h>
#include <groovespec/perform.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <variant>
#include <vector>

#include "documents.h"
#include "steps.h"

using namespace groovespec;

namespace {

std::variant<Performance, std::vector<Refusal>> withMeter(const std::string& meter,
                                                          const std::string& accent,
                                                          const std::string& pulse = "1/16",
                                                          Limits limits = {}) {
    return perform(R"({"schemaVersion": 2, "ensemble": {"lanes": {"a": {"pulse": ")" + pulse +
                       R"("}}}, "meter": )" + meter +
                       R"(, "statements": [{"play": {"lane": "a", "pattern": {"euclid": [4, 4]})" +
                       (accent.empty() ? "" : R"(, "accent": )" + accent) + "}}]}",
                   {}, limits);
}

Refusal refusal(const std::variant<Performance, std::vector<Refusal>>& r) {
    const auto* v = std::get_if<std::vector<Refusal>>(&r);
    if (v == nullptr || v->size() != 1) {
        ADD_FAILURE() << "expected one refusal";
        return {};
    }
    return (*v)[0];
}

}  // namespace

TEST(Meter, WeightAtATime) {
    const auto r = withMeter(R"("4/4")", "");
    const auto& meter = std::get<Performance>(r).meter;
    ASSERT_TRUE(meter.has_value());
    const std::vector<std::int64_t> sixteenths = {3, 0, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 1, 0, 0, 0};
    for (std::int64_t p = 0; p < 64; ++p) {
        EXPECT_EQ(weightAt(*meter, Pulse{1, 16}, p), sixteenths[static_cast<std::size_t>(p % 16)]) << p;
        EXPECT_EQ(weightAt(*meter, Pulse{1, 12}, p), p % 12 == 0 ? 3 : p % 6 == 0 ? 2 : p % 3 == 0 ? 1 : 0) << p;
    }
    // Two whole notes fall on every other bar.
    EXPECT_EQ(weightAt(*meter, Pulse{2, 1}, 5), 3);
}

TEST(Meter, PulsesNear64Bits) {
    const std::string big = std::to_string(INT64_MAX);
    // A lane pulse this odd meets the beat only once in more pulses than 64 bits count.
    const Refusal r = refusal(withMeter(R"({"pulse": ")" + big + R"(/4", "groups": [4]})",
                                        R"({"meter": "beat"})", "1/" + big));
    EXPECT_EQ(r.kind, "period-too-long");
    EXPECT_EQ(r.needs, 0);
    EXPECT_EQ(r.pointer, std::optional<std::string>("/statements/0/play/accent"));
    // And one this long is a whole number of beats, whatever the product of the two.
    const auto whole = withMeter(R"({"pulse": "1/4", "groups": [4]})", R"({"meter": "beat"})", big + "/1");
    ASSERT_TRUE(std::holds_alternative<Performance>(whole));
    EXPECT_EQ(std::get<Performance>(whole).lanes[0].hits.levels, (std::vector<std::int32_t>{1, 1, 1, 1}));
}

TEST(Meter, MulModulo) {
    const std::int64_t m = INT64_MAX;
    EXPECT_EQ(detail::mulModulo(m - 1, m - 1, m), 1);
    EXPECT_EQ(detail::mulModulo(m - 1, 2, m), m - 2);
    EXPECT_EQ(detail::mulModulo(0, 5, 7), 0);
    EXPECT_EQ(detail::mulModulo(6, 6, 7), 1);
}

TEST(Meter, LimitsAreLocated) {
    // The bar alone is beyond the limit, in a form with no levels to point at.
    Refusal r = refusal(withMeter(R"({"pulse": "1/4", "groups": [40, 40]})", "", "1/16", Limits{64}));
    EXPECT_EQ(r.kind, "period-too-long");
    EXPECT_EQ(r.pointer, std::optional<std::string>("/meter"));
    EXPECT_EQ(r.needs, 80);
    EXPECT_NE(r.line, 0u);
    // Groups whose sum 64 bits do not hold.
    const std::string big = std::to_string(INT64_MAX);
    r = refusal(withMeter(R"({"pulse": "1/4", "groups": [)" + big + ", " + big + "]}", ""));
    EXPECT_EQ(r.kind, "period-too-long");
    EXPECT_EQ(r.pointer, std::optional<std::string>("/meter"));
    // Each level fits, and the meter they make together does not.
    r = refusal(withMeter(R"({"pulse": "1/4", "levels": [{"name": "bar", "pattern": {"residue": [9, [0]]}},
                                                        {"name": "x", "pattern": {"residue": [8, [0]]}}]})",
                          "", "1/16", Limits{64}));
    EXPECT_EQ(r.pointer, std::optional<std::string>("/meter"));
    EXPECT_EQ(r.needs, 72);
    // A level that fits the meter and not the lane.
    r = refusal(withMeter(R"("4/4")", R"([{"meter": "beat"}, {"meter": "bar"}])", "1/64", Limits{32}));
    EXPECT_EQ(r.pointer, std::optional<std::string>("/statements/0/play/accent/1"));
    EXPECT_EQ(r.needs, 64);
}

TEST(Meter, ReadingALevelIsCounted) {
    // Each use of a level reads all of it, however few pulses it gives a slow lane.
    std::string accents = "[";
    for (int i = 0; i < 400; ++i) {
        accents += i > 0 ? R"(, {"meter": "b"})" : R"({"meter": "b"})";
    }
    const std::string meter = R"({"pulse": "1/1", "levels": [
        {"name": "bar", "pattern": {"residue": [65536, [0]]}},
        {"name": "b", "pattern": {"euclid": [65535, 65536]}}]})";
    EXPECT_EQ(refusal(withMeter(meter, accents + "]", "65536/1")).kind, "too-much-work");
}

TEST(Meter, UnknownLevelSaysWhy) {
    EXPECT_EQ(refusal(withMeter(R"("3/4")", R"({"meter": "half"})")).reason,
              "the meter has no level named 'half'");
}
