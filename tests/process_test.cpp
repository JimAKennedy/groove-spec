// SPDX-License-Identifier: Apache-2.0
//
// What a conformance case cannot show of a process (design §3.4): the hits an entry
// lists, times and work beyond the evaluator's limits, a document built in code, and
// refusals in words.
#include <groovespec/capabilities.h>
#include <groovespec/document.h>
#include <groovespec/perform.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <string>
#include <variant>
#include <vector>

using namespace groovespec;

namespace {

constexpr std::int64_t kMost = std::numeric_limits<std::int64_t>::max();

std::string breakOf(const std::string& lanes, std::int64_t every, std::int64_t length) {
  return R"({"process": {"type": "break", "lanes": )" + lanes + R"(, "every": {"bars": )" +
         std::to_string(every) + R"(}, "length": {"bars": )" + std::to_string(length) + "}}}";
}

// One lane `a` that hits every pulse, under `meter`, and the statements after its play.
std::string document(const std::string& more, const std::string& pulse = "1/16",
                     const std::string& meter = R"("4/4")") {
  return R"({"schemaVersion": 3, "ensemble": {"lanes": {"a": {"pulse": ")" + pulse +
         R"("}}}, "meter": )" + meter +
         R"(, "statements": [{"play": {"lane": "a", "pattern": {"residue": [1, [0]]}}}, )" + more +
         "]}";
}

Performance performed(const std::string& text) {
  auto r = perform(text);
  if (const auto* refusals = std::get_if<std::vector<Refusal>>(&r)) {
    ADD_FAILURE() << refusals->front().kind << ": " << refusals->front().reason;
    return {};
  }
  return std::get<Performance>(std::move(r));
}

Refusal refused(const std::string& text, const std::optional<Capabilities>& caps = {},
                Limits limits = {}) {
  const auto r = perform(text, caps, limits);
  const auto* refusals = std::get_if<std::vector<Refusal>>(&r);
  if (refusals == nullptr || refusals->size() != 1) {
    ADD_FAILURE() << "expected one refusal";
    return {};
  }
  return refusals->front();
}

}  // namespace

TEST(Process, HitsOfAnEntryLeaveOutTheSilent) {
  const Performance p = performed(
      R"({"schemaVersion": 3, "ensemble": {"lanes": {"a": {"pulse": "1/4"}}}, "meter": "4/4",
          "passages": {"A": {"statements": [{"play": {"lane": "a", "pattern": {"residue": [1, [0]]},
                                                       "accent": {"meter": "bar"}}}, )" +
      breakOf(R"(["a"])", 2, 1) + R"(]}}, "arrangement": [{"passage": "A", "bars": 3}, {"passage": "A", "bars": 3}]})");
  ASSERT_EQ(p.arrangement.size(), 2u);
  for (const PlacedPassage& entry : p.arrangement) {
    const auto got = hitsOf(entry, p.passages[0].lanes[0]);
    const auto& hits = std::get<std::vector<TimedHit>>(got);
    // Bars 1 and 3 sound, and bar 2 is silent, each time the passage is played.
    ASSERT_EQ(hits.size(), 8u);
    for (std::size_t i = 0; i < 8; ++i) {
      const std::int64_t quarters =
          entry.start.num * 4 + static_cast<std::int64_t>(i < 4 ? i : i + 4);
      EXPECT_EQ(hits[i].at.num * 4, quarters * hits[i].at.den) << i;
      EXPECT_EQ(hits[i].level, i % 4 == 0 ? 1 : 0) << i;
    }
  }
}

TEST(Process, SoundsAsFarAsPulsesCount) {
  // A bar of 4/4 is 7/3 pulses of 3/7, so no edge but the first meets a pulse for seven bars.
  const Performance p = performed(document(breakOf(R"(["a"])", 2, 1), "3/7"));
  ASSERT_EQ(p.lanes.size(), 1u);
  const std::int64_t round = 14;  // pulses in three times two bars
  for (std::int64_t i = 0; i < round; ++i) {
    // Pulse i falls 3i/7 of a bar after the start, and the second bar of each two is silent.
    const bool heard = 3 * i % 14 < 7;
    EXPECT_EQ(sounds(p.lanes[0], i), heard) << i;
    EXPECT_EQ(sounds(p.lanes[0], kMost / round * round - round + i), heard) << i;
  }
}

TEST(Process, LongBreaksAreExact) {
  // The cycle, in the lane's pulses, is close to the most that 64 bits hold.
  const std::int64_t every = kMost / 16;
  const Performance p = performed(document(breakOf(R"(["a"])", every, 1)));
  ASSERT_EQ(p.lanes.size(), 1u);
  EXPECT_TRUE(sounds(p.lanes[0], 16 * (every - 1) - 1));
  EXPECT_FALSE(sounds(p.lanes[0], 16 * (every - 1)));
  EXPECT_FALSE(sounds(p.lanes[0], 16 * every - 1));
  EXPECT_TRUE(sounds(p.lanes[0], 16 * every));
}

TEST(Process, TimesBeyond64BitsAreRefused) {
  for (const std::string& text :
       {document(breakOf(R"(["a"])", kMost / 16 + 1, 1)),
        document(breakOf(R"(["a"])", kMost, 1), "1/16", R"({"groups": [3], "pulse": "1/2"})")}) {
    const Refusal r = refused(text);
    EXPECT_EQ(r.kind, "period-too-long");
    EXPECT_EQ(r.pointer, std::optional<std::string>("/statements/1/process"));
    EXPECT_EQ(r.needs, 0);
    EXPECT_GT(r.line, 0u);
  }
}

TEST(Process, LanesOfABreakAreCounted) {
  // One break costs one for itself and one for its lane, so a hundred cost 200 beyond the rest.
  const auto workOf = [](int breaks) {
    std::string more = breakOf(R"(["a"])", 2, 1);
    for (int i = 1; i < breaks; ++i) more += ", " + breakOf(R"(["a"])", 2, 1);
    Limits limits;
    for (limits.maxWork = 1;; ++limits.maxWork) {
      if (std::holds_alternative<Performance>(perform(document(more), {}, limits)))
        return limits.maxWork;
      if (limits.maxWork > 1000) break;
    }
    return std::int64_t{0};
  };
  EXPECT_EQ(workOf(100) - workOf(1), 198);
}

TEST(Process, BuiltInCode) {
  auto read = groovespec::read(document(breakOf(R"(["a"])", 2, 1)));
  Document doc = std::get<Document>(read);
  ASSERT_EQ(doc.processes.size(), 1u);
  EXPECT_EQ(doc.processes[0].statement, 1u);
  Capabilities caps;
  caps.operators = {"residue"};
  caps.processes = {"break"};
  const auto errorOf = [&](const Document& d) {
    const auto r = check(d, caps);
    return std::holds_alternative<Error>(r) ? std::optional<Error::Kind>(std::get<Error>(r).kind)
                                            : std::nullopt;
  };
  EXPECT_FALSE(errorOf(doc));
  Document changed = doc;
  changed.processes[0].lanes = {"nobody"};  // nothing to silence
  EXPECT_FALSE(errorOf(changed));
  changed = doc;
  changed.meter.reset();
  EXPECT_EQ(errorOf(changed), Error::Kind::InvalidArgument);
  changed = doc;
  changed.processes[0].length = 2;
  EXPECT_EQ(errorOf(changed), Error::Kind::InvalidArgument);
  changed.processes[0].length = 0;
  EXPECT_EQ(errorOf(changed), Error::Kind::InvalidArgument);
}

TEST(Process, RefusalNamesTheStatementInWords) {
  Capabilities caps;
  caps.operators = {"residue"};
  const Refusal r = refused(document(breakOf(R"(["a"])", 2, 1)), caps);
  EXPECT_EQ(r.reason, "statement 1 is a process of type 'break', which this engine does not support");
  EXPECT_EQ(r.lane, "");
}
