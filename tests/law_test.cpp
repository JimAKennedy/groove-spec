// SPDX-License-Identifier: Apache-2.0
//
// Laws (docs/language-design.md §3.10): what the conformance cases do not reach, which is whether
// the draws follow the law, and the library's own types and limits.
#include <groovespec/capabilities.h>
#include <groovespec/document.h>
#include <groovespec/perform.h>

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <variant>
#include <vector>

using namespace groovespec;

namespace {

std::string document(const std::string& law, const std::string& seed = "7") {
  return R"({"schemaVersion": 5, "seed": )" + seed + R"(, "ensemble": {"lanes": {"hat": {"pulse": "1/16"}}},
    "patterns": {"far": {"residue": [60000, [0]]}},
    "statements": [{"play": {"lane": "hat", "pattern": {"euclid": [16, 16]}}}, {"law": {"lane": "hat", )" + law + "}}]}";
}

Refusal refused(const std::string& text, Limits limits = {}) {
  const auto r = perform(text, {}, limits);
  const auto* refusals = std::get_if<std::vector<Refusal>>(&r);
  return refusals && refusals->size() == 1 ? refusals->front() : Refusal{};
}

PerformedLane performed(const std::string& law, std::int64_t seed) {
  auto r = perform(document(law, std::to_string(seed)));
  return std::get<Performance>(std::move(r)).lanes.at(0);
}

// Whether `count` of `of` is as likely as `chance` makes it: within five standard deviations.
void expectFollows(std::int64_t count, std::int64_t of, double chance, const std::string& what) {
  const double n = static_cast<double>(of);
  EXPECT_LE(std::abs(static_cast<double>(count) - n * chance), 5 * std::sqrt(n * chance * (1 - chance)))
      << what << ": " << count << " of " << of;
}

}  // namespace

// The seeds are fixed, so this cannot fail by chance.
TEST(Law, KeepsAsManyHitsAsItsChanceOverManySeeds) {
  const std::int64_t seeds = 1000, pulses = 64;
  for (const auto& [keep, chance] : std::vector<std::pair<std::string, double>>{
           {"1/2", 0.5}, {"3/4", 0.75}, {"1/3", 1.0 / 3}, {"1/16", 0.0625}, {"99/100", 0.99}}) {
    std::int64_t kept = 0, same = 0;
    std::vector<std::int64_t> at(static_cast<std::size_t>(pulses));
    for (std::int64_t seed = 0; seed < seeds; ++seed) {
      const PerformedLane lane = performed("\"keep\": \"" + keep + "\"", seed);
      bool before = false;
      for (std::int64_t p = 0; p < pulses; ++p) {
        const bool now = sounds(lane, p);
        kept += now;
        at[static_cast<std::size_t>(p)] += now;
        same += p > 0 && now == before;
        before = now;
      }
    }
    expectFollows(kept, seeds * pulses, chance, keep);
    // No pulse is favoured, and none follows the one before it.
    for (const std::int64_t count : at) expectFollows(count, seeds, chance, keep + " at one pulse");
    expectFollows(same, seeds * (pulses - 1), chance * chance + (1 - chance) * (1 - chance), keep + " twice alike");
  }
}

TEST(Law, IsKeptAsWritten) {
  const auto doc = std::get<Document>(read(document(R"("keep": "6/8", "in": {"residue": [2, [0]]})")));
  EXPECT_EQ(doc.version, 5);
  EXPECT_EQ(doc.seed, std::optional<std::int64_t>(7));
  ASSERT_EQ(doc.laws.size(), 1u);
  EXPECT_EQ(doc.laws[0].statement, 1u);
  EXPECT_EQ(doc.laws[0].lane, "hat");
  EXPECT_EQ(doc.laws[0].keep.num, 3);
  EXPECT_EQ(doc.laws[0].keep.den, 4);
  ASSERT_TRUE(doc.laws[0].in);
  EXPECT_TRUE(doc.laws[0].in->pattern);
}

TEST(Law, APeriodTooLongIsAtTheLaw) {
  Limits limits;
  limits.maxPeriod = 47;
  const std::string text = document(R"("keep": "1/2", "in": {"residue": [3, [0]]})");
  const std::string shorter = text.substr(0, text.find("\"patterns\"")) + text.substr(text.find("\"statements\""));
  const Refusal r = refused(shorter, limits);
  EXPECT_EQ(r.kind, "period-too-long");
  EXPECT_EQ(r.pointer, std::optional<std::string>("/statements/1/law"));
  EXPECT_EQ(r.needs, 48);
  limits.maxPeriod = 48;
  EXPECT_TRUE(std::holds_alternative<Performance>(perform(shorter, {}, limits)));
}

TEST(Law, WorkIsCounted) {
  // The pattern `in` names is evaluated, and then the lane is played over its period and each hit
  // of that is asked whether the law concerns it.
  const std::string text = document(R"("keep": "1/2", "in": {"ref": "far"})");
  Limits limits;
  limits.maxWork = 230000;
  const Refusal r = refused(text, limits);
  EXPECT_EQ(r.kind, "too-much-work");
  EXPECT_EQ(r.pointer, std::optional<std::string>("/statements/1/law"));
  limits.maxWork = 250000;
  EXPECT_TRUE(std::holds_alternative<Performance>(perform(text, {}, limits)));
}

// The list of an entry's hits asks the laws of the lane it is given, as hitAt does.
TEST(Law, HitsOfAnEntryAreAsHitAt) {
  const auto r = perform(R"({"schemaVersion": 5, "seed": 3, "meter": "4/4", "ensemble": {"lanes": {"hat": {"pulse": "1/16"}}}, "statements": [
      {"play": {"lane": "hat", "pattern": {"euclid": [13, 16]}, "accent": {"residue": [8, [0]]}}},
      {"law": {"lane": "hat", "keep": "2/3", "in": {"residue": [3, [0, 1]]}}},
      {"process": {"type": "phase-shift-lock", "lane": "hat", "span": [0, 5], "offset": 30}},
      {"process": {"type": "break", "lanes": ["hat"], "every": {"bars": 4}, "length": {"bars": 1}}}]})");
  const PerformedLane& lane = std::get<Performance>(r).lanes.at(0);
  PlacedPassage entry;
  entry.length = Time{13, 1};
  const auto got = std::get<std::vector<TimedHit>>(hitsOf(entry, lane));
  std::size_t i = 0;
  for (std::int64_t pulse = 0; pulse < 13 * 16; ++pulse) {
    const auto hit = hitAt(lane, pulse);
    if (!hit) continue;
    ASSERT_LT(i, got.size());
    EXPECT_EQ(got[i].at.num * 16, pulse * got[i].at.den);
    EXPECT_EQ(got[i].level, hit->level) << pulse;
    ++i;
  }
  EXPECT_EQ(i, got.size());
  EXPECT_GT(i, 50u);
}

TEST(Law, BuiltInCode) {
  const Document good = std::get<Document>(read(document(R"("keep": "1/2")")));
  const auto fails = [](const Document& doc) {
    const auto r = check(doc, Capabilities{});
    const auto* e = std::get_if<Error>(&r);
    return e && e->kind == Error::Kind::InvalidArgument;
  };
  EXPECT_FALSE(fails(good));
  for (const Chance chance : {Chance{-1, 2}, Chance{3, 2}, Chance{0, 0}, Chance{1, 0}, Chance{1, 2147483648},
                              Chance{1, std::numeric_limits<std::int64_t>::min()}}) {
    Document doc = good;
    doc.laws[0].keep = chance;
    EXPECT_TRUE(fails(doc)) << chance.num << "/" << chance.den;
  }
  Document doc = good;
  doc.seed.reset();
  EXPECT_TRUE(fails(doc));
  doc = good;
  doc.laws[0].lane = "cowbell";
  EXPECT_TRUE(fails(doc));
}

TEST(Law, TheRefusalsForAPerson) {
  const std::string text = document(R"("keep": "1/2")");
  std::string seedless = text;
  seedless.replace(seedless.find("\"seed\": 7, "), 11, "");
  EXPECT_EQ(refused(seedless).reason,
            "a law draws from the document's seed: add \"seed\", an integer, beside schemaVersion");
  EXPECT_EQ(refused(document(R"("keep": "50%")")).reason,
            "a chance is a string \"p/q\" from \"0/1\" to \"1/1\", with q at most 2147483647");
  std::string before = text;
  before.replace(before.find(": 5"), 3, ": 4");
  before.replace(before.find("\"seed\": 7, "), 11, "");
  EXPECT_EQ(refused(before).reason, "law needs schemaVersion 5");
  EXPECT_EQ(refused(R"({"schemaVersion": 4, "seed": 7, "ensemble": {"lanes": {}}, "statements": []})").reason,
            "seed needs schemaVersion 5");
}

TEST(Law, AKeyIsWrittenWithItsZeros) {
  EXPECT_EQ(keyText(0), "0000000000000000");
  EXPECT_EQ(keyText(0x0123456789abcdefu), "0123456789abcdef");
}
