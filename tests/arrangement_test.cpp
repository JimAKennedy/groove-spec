// SPDX-License-Identifier: Apache-2.0
//
// What a conformance case cannot show of an arrangement (design §3.7): the time of
// each hit, times and work beyond the evaluator's limits, and refusals in words.
#include <groovespec/perform.h>

#include <gtest/gtest.h>

#include <chrono>
#include <cstdint>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "times.h"

using namespace groovespec;

namespace {

using Outcome = std::variant<Performance, std::vector<Refusal>>;

std::string play(const std::string& lane, const std::string& pattern, const std::string& accent = "") {
    return R"({"play": {"lane": ")" + lane + R"(", "pattern": )" + pattern +
           (accent.empty() ? "" : R"(, "accent": )" + accent) + "}}";
}

// Lanes a (1/16), t (1/12) and w (1/1), under 4/4.
std::string document(const std::string& passages, const std::string& arrangement) {
    return R"({"schemaVersion": 2, "ensemble": {"lanes": {"a": {"pulse": "1/16"}, "t": {"pulse": "1/12"},
               "w": {"pulse": "1/1"}}}, "meter": "4/4", "passages": )" +
           passages + R"(, "arrangement": )" + arrangement + "}";
}

const Performance& performed(const Outcome& r) {
    if (const auto* refusals = std::get_if<std::vector<Refusal>>(&r)) {
        ADD_FAILURE() << refusals->front().kind << ": " << refusals->front().reason;
        static const Performance none;
        return none;
    }
    return std::get<Performance>(r);
}

Refusal refusal(const Outcome& r) {
    const auto* v = std::get_if<std::vector<Refusal>>(&r);
    if (v == nullptr || v->size() != 1) {
        ADD_FAILURE() << "expected one refusal";
        return {};
    }
    return (*v)[0];
}

}  // namespace

TEST(Arrangement, HitsOfAnEntry) {
    const auto r = perform(document(
        R"({"T": {"statements": [)" + play("t", R"({"residue": [2, [1]]})") + R"(]},
            "A": {"statements": [)" + play("a", R"({"residue": [6, [0, 5]]})", R"({"meter": "beat"})") + "]}}",
        R"([{"passage": "T", "pulses": 5, "of": "t"}, {"passage": "A", "pulses": 9, "of": "a"}])"));
    const Performance& p = performed(r);
    ASSERT_EQ(p.arrangement.size(), 2u);
    EXPECT_TRUE(p.lanes.empty());

    const auto t = hitsOf(p.arrangement[0], p.passages[0].lanes[0]);
    const auto& triplets = std::get<std::vector<TimedHit>>(t);
    ASSERT_EQ(triplets.size(), 2u);  // pulses 1 and 3 of five
    EXPECT_EQ(triplets[0].at, (Time{1, 12}));
    EXPECT_EQ(triplets[1].at, (Time{1, 4}));

    // The second entry starts at 5/12 and counts from its own pulse 0: pulses 0, 5, 6
    // of nine, the lane's period being 12, and only pulse 0 on a beat.
    const auto a = hitsOf(p.arrangement[1], p.passages[1].lanes[0]);
    const auto& hits = std::get<std::vector<TimedHit>>(a);
    ASSERT_EQ(hits.size(), 3u);
    EXPECT_EQ(hits[0].at, (Time{5, 12}));
    EXPECT_EQ(hits[1].at, (Time{35, 48}));
    EXPECT_EQ(hits[2].at, (Time{19, 24}));
    EXPECT_EQ(hits[0].level, 1);
    EXPECT_EQ(hits[1].level, 0);
    EXPECT_EQ(hits[2].level, 0);
}

TEST(Arrangement, HitsRepeatOverManyPeriods) {
    const auto r = perform(document(
        R"({"A": {"statements": [)" + play("a", R"({"residue": [3, [0, 2]]})") + "]}}",
        R"([{"passage": "A", "bars": 2}, {"passage": "A", "bars": 1}])"));
    const Performance& p = performed(r);
    for (const PlacedPassage& entry : p.arrangement) {
        const auto got = hitsOf(entry, p.passages[0].lanes[0]);
        const auto& hits = std::get<std::vector<TimedHit>>(got);
        const std::int64_t first = entry.start.num / entry.start.den * 16;
        std::vector<std::int64_t> expected;
        for (std::int64_t i = 0; i < entry.length.num * 16; ++i) {
            if (i % 3 != 1) {
                expected.push_back(first + i);
            }
        }
        ASSERT_EQ(hits.size(), expected.size());
        for (std::size_t i = 0; i < hits.size(); ++i) {
            EXPECT_EQ(hits[i].at.num * 16, expected[i] * hits[i].at.den);
        }
    }
}

TEST(Arrangement, HitsAreLimited) {
    const auto r = perform(document(
        R"({"A": {"statements": [)" + play("a", R"({"residue": [1, [0]]})") + ", " +
            play("w", R"({"fixed": [], "steps": 4})") + "]}}",
        R"([{"passage": "A", "bars": 1000000000000000000}])"));
    const Performance& p = performed(r);
    const auto many = hitsOf(p.arrangement[0], p.passages[0].lanes[0]);
    ASSERT_TRUE(std::holds_alternative<Error>(many));
    EXPECT_EQ(std::get<Error>(many).kind, Error::Kind::TooMuchWork);
    // A silent lane costs nothing, however long the entry.
    EXPECT_TRUE(std::get<std::vector<TimedHit>>(hitsOf(p.arrangement[0], p.passages[0].lanes[1])).empty());
    Limits few;
    few.maxWork = 15;
    PlacedPassage bar{"A", {}, Time{1, 1}};
    EXPECT_TRUE(std::holds_alternative<Error>(hitsOf(bar, p.passages[0].lanes[0], few)));
    few.maxWork = 16;
    EXPECT_EQ(std::get<std::vector<TimedHit>>(hitsOf(bar, p.passages[0].lanes[0], few)).size(), 16u);
    // An entry that is not this lane's.
    bar.length = Time{1, 24};
    EXPECT_TRUE(std::holds_alternative<Error>(hitsOf(bar, p.passages[0].lanes[0])));
}

TEST(Arrangement, TimesBeyond64Bits) {
    const std::string a = R"({"A": {"statements": [)" + play("a", R"({"residue": [1, [0]]})") + "]}}";
    const std::string big = std::to_string(INT64_MAX);
    Refusal r = refusal(perform(document(a, R"([{"passage": "A", "bars": )" + big + R"(}, {"passage": "A", "bars": 1}])")));
    EXPECT_EQ(r.kind, "period-too-long");
    EXPECT_EQ(r.pointer, std::optional<std::string>("/arrangement/1"));
    EXPECT_EQ(r.needs, 0);
    EXPECT_NE(r.line, 0u);
    // The last whole note that fits.
    EXPECT_EQ(performed(perform(document(a, R"([{"passage": "A", "bars": )" + big + "}]"))).arrangement[0].length,
              (Time{INT64_MAX, 1}));
}

TEST(Arrangement, WorkIsCounted) {
    // Each passage holds a copy of the meter in force, and each entry looks at each play.
    std::string passages = "{", entries = "[";
    for (int i = 0; i < 200; ++i) {
        const std::string name = "p" + std::to_string(i);
        passages += (i > 0 ? ", \"" : "\"") + name + R"(": {"statements": []})";
        entries += (i > 0 ? ", " : "") + (R"({"passage": ")" + name) + R"(", "bars": 1})";
    }
    Limits limits;
    limits.maxWork = 500;
    const Refusal r = refusal(perform(document(passages + "}", entries + "]"), {}, limits));
    EXPECT_EQ(r.kind, "too-much-work");
    // Four for each copy of 4/4's weights and twelve to evaluate them, so in the passages.
    EXPECT_EQ(r.pointer.value_or("").rfind("/passages/p", 0), 0u);
    EXPECT_EQ(r.pointer.value_or("").find("meter"), std::string::npos);
    EXPECT_TRUE(std::holds_alternative<Performance>(perform(document(passages + "}", entries + "]"))));
}

TEST(Arrangement, LongNamesAreCounted) {
    // Every refusal of a passage's statement names the passage, so a long name used by
    // many statements is work, whatever the statements are. No document that is read has
    // one (§4.2), but a document built in code may.
    std::string lanes, plays;
    for (int i = 0; i < 1000; ++i) {
        const std::string lane = "l" + std::to_string(i);
        lanes += (i > 0 ? ", \"" : "\"") + lane + R"(": {"pulse": "1/16"})";
        plays += (i > 0 ? ", " : "") + play(lane, R"({"cells": [1]})");
    }
    auto read = groovespec::read(R"({"schemaVersion": 2, "ensemble": {"lanes": {)" + lanes +
                                 R"(}}, "passages": {"A": {"statements": [)" + plays +
                                 R"(]}}, "arrangement": [{"passage": "A", "pulses": 1, "of": "l0"}]})");
    ASSERT_TRUE(std::holds_alternative<Document>(read));
    Document d = std::get<Document>(std::move(read));
    EXPECT_TRUE(std::holds_alternative<std::vector<Missing>>(check(d, Capabilities{})));
    d.passages[0].name = d.arrangement[0].passage = std::string(20000, 'n');
    const auto r = check(d, Capabilities{});
    ASSERT_TRUE(std::holds_alternative<Error>(r));
    EXPECT_EQ(std::get<Error>(r).kind, Error::Kind::TooMuchWork);
}

TEST(Arrangement, UnlimitedHitsStillReturnAnError) {
    const auto r = perform(document(
        R"({"A": {"statements": [)" + play("a", R"({"residue": [1, [0]]})") + "]}}",
        R"([{"passage": "A", "bars": 500000000000000000}])"));
    const Performance& p = performed(r);
    Limits none;
    none.maxWork = INT64_MAX;
    const auto hits = hitsOf(p.arrangement[0], p.passages[0].lanes[0], none);
    ASSERT_TRUE(std::holds_alternative<Error>(hits));
    EXPECT_EQ(std::get<Error>(hits).kind, Error::Kind::TooMuchWork);
}

TEST(Arrangement, PatternOrderOfADocumentBuiltInCode) {
    Document d;
    d.patternOrder = {"zz"};
    const auto r = check(d, Capabilities{});
    ASSERT_TRUE(std::holds_alternative<Error>(r));
    EXPECT_EQ(std::get<Error>(r).kind, Error::Kind::UnknownName);
    EXPECT_EQ(std::get<Error>(r).name, "zz");
}

TEST(Arrangement, RefusalsSayWhere) {
    const std::string dotted = R"({"A": {"statements": [)" + play("a", R"({"residue": [1, [0]]})") + "]}}";
    const Refusal r = refusal(perform(document(dotted, R"([{"passage": "A", "pulses": 1, "of": "t"}])")));
    EXPECT_EQ(r.kind, "passage-length");
    EXPECT_EQ(r.name, "A");
    EXPECT_EQ(r.lane, "a");
    EXPECT_EQ(r.reason, "the passage 'A' lasts 1/12 of a whole note, which is not a whole number of "
                        "pulses of lane 'a'");
    Capabilities loops;
    loops.accent = false;
    loops.operators = {"residue"};
    const auto refused = perform(
        document(R"({"A": {"statements": [)" + play("a", R"({"residue": [1, [0]]})", R"({"meter": "bar"})") + "]}}",
                 R"([{"passage": "A", "bars": 1}])"),
        loops);
    const auto& both = std::get<std::vector<Refusal>>(refused);
    ASSERT_EQ(both.size(), 2u);
    EXPECT_EQ(both[0].reason, "the document has an arrangement, which this engine does not support");
    EXPECT_EQ(both[1].reason, "in passage 'A', lane 'a' has accents, which this engine does not support");
}

// A short text can ask for any number of sections. Nothing is laid out before they are counted.
TEST(Arrangement, TimesAreCountedBeforeAnythingIsLaidOut) {
    const auto spec = [](const std::string& times, const std::string& grid = "") {
        return R"({"schemaVersion": 8, "seed": 1, "ensemble": {"lanes": {"a": {"pulse": "1/16"}}},
                   "passages": {"A": {"statements": [{"play": {"lane": "a", "pattern": {"residue": [1, [0]]}}}]}},
                   "arrangement": [{"passage": "A", "length": "1/1"}, {"passage": "A", "length": "1/1", "times": )" + times + "}]" + grid + "}";
    };
    const auto start = std::chrono::steady_clock::now();
    for (const char* times : {"70000", "1000000000", "9223372036854775807"}) {
        const Refusal r = refusal(perform(spec(times)));
        EXPECT_EQ(r.kind, "too-much-work") << times;
        EXPECT_EQ(r.pointer, std::optional<std::string>("/arrangement/1")) << times;
        // A row is compared with their number, which no row reaches.
        const Refusal row = refusal(perform(spec(times, R"(, "grid": {"again": "repeat", "keep": {"a": ["1/2", "1/2"]}})")));
        EXPECT_EQ(row.kind, "malformed") << times;
        EXPECT_EQ(row.pointer, std::optional<std::string>("/grid/keep/a")) << times;
    }
    EXPECT_LT(std::chrono::steady_clock::now() - start, std::chrono::seconds(5));
    const auto many = perform(spec("60000"));
    ASSERT_EQ(performed(many).arrangement.size(), 60001u);
    EXPECT_EQ(performed(many).arrangement.back().start, (Time{60000, 1}));
    EXPECT_EQ(performed(many).arrangement.back().playing, 60000);
    // Where the last of them ends may be beyond 64 bits though the first is not.
    std::string late = spec("4");
    late.replace(late.rfind("1/1"), 3, "4611686018427387904/1");
    EXPECT_EQ(refusal(perform(late)).kind, "period-too-long");
    EXPECT_EQ(refusal(perform(late)).pointer, std::optional<std::string>("/arrangement/1"));
}

TEST(Arrangement, LengthsAndTimesOfADocumentBuiltInCode) {
    Document d;
    d.lanes = {Lane{"a", Pulse{1, 16}, {}}};
    d.passages.push_back(Passage{"A", {}, {}});
    Entry entry;
    entry.passage = "A";
    entry.length = Pulse{26, 4};
    entry.times = 2;
    d.arrangement = {entry};
    EXPECT_TRUE(std::holds_alternative<std::vector<Missing>>(check(d, Capabilities{})));
    for (const auto& [length, times] : {std::pair{Pulse{0, 1}, 1}, std::pair{Pulse{1, 0}, 1}, std::pair{Pulse{-1, 2}, 1}, std::pair{Pulse{1, 2}, 0}, std::pair{Pulse{1, 2}, -1}}) {
        d.arrangement[0].length = length;
        d.arrangement[0].times = times;
        const auto r = check(d, Capabilities{});
        ASSERT_TRUE(std::holds_alternative<Error>(r)) << length.num << "/" << length.den << " " << times;
        EXPECT_EQ(std::get<Error>(r).kind, Error::Kind::InvalidArgument);
    }
}

TEST(Arrangement, WhatIsWrongWithALengthOrTimesInWords) {
    const auto reason = [](const std::string& version, const std::string& entry, const std::string& grid = "") {
        return refusal(perform(R"({"schemaVersion": )" + version + R"(, "seed": 1, "meter": "4/4", "ensemble": {"lanes": {"a": {"pulse": "1/16"}}}, "passages": {"A": {"statements": []}},
            "arrangement": [{"passage": "A", )" + entry + "}]" + grid + "}")).reason;
    };
    EXPECT_EQ(reason("7", R"("length": "1/2")"), "length needs schemaVersion 8");
    EXPECT_EQ(reason("7", R"("bars": 1, "times": 2)"), "times needs schemaVersion 8");
    EXPECT_EQ(reason("7", R"("pulses": 1)"), "an entry has either bars, or pulses and of");
    EXPECT_EQ(reason("8", R"("pulses": 1)"), "an entry has one of bars, length, or pulses and of");
    EXPECT_EQ(reason("8", R"("length": 6)"), "a length is \"p/q\" of a whole note, two integers of at least 1, such as \"13/2\" or \"6/1\"");
    EXPECT_EQ(reason("8", R"("bars": 1, "times": 0)"), "times is how often the entry is played, an integer of at least 1");
    EXPECT_EQ(reason("8", R"("bars": 1, "times": 3)", R"(, "grid": {"again": "repeat", "keep": {"a": ["1/2"]}})"),
              "a row is an array with a cell for each section of the arrangement, counting an entry with times as that many: 3");
}

TEST(Arrangement, TimeArithmetic) {
    using detail::added;
    using detail::repeated;
    EXPECT_EQ(added(Time{29, 48}, Time{21, 16}), (Time{23, 12}));
    EXPECT_EQ(added(Time{}, Time{3, 8}), (Time{3, 8}));
    EXPECT_EQ(added(Time{1, 6}, Time{1, 3}), (Time{1, 2}));
    EXPECT_EQ(added(Time{INT64_MAX, 1}, Time{1, 1}), std::nullopt);
    EXPECT_EQ(added(Time{1, INT64_MAX}, Time{1, INT64_MAX - 1}), std::nullopt);
    // A sum of numerators beyond 64 bits whose reduced value is within them.
    EXPECT_EQ(added(Time{4611686018427387903, 4}, Time{4611686018427387905, 4}),
              (Time{std::int64_t{1} << 61, 1}));
    EXPECT_EQ(repeated(Time{3, 16}, 0), (Time{0, 1}));
    EXPECT_EQ(repeated(Time{3, 16}, 8), (Time{3, 2}));
    EXPECT_EQ(repeated(Time{2, 1}, INT64_MAX), std::nullopt);
}
