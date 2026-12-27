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
#include <map>
#include <set>
#include <string>
#include <utility>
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

// Voices that take 4, 0, 1 and 3 in 8, and steps that take 1, 5 and 2.
std::string choosing(const std::string& laws, std::int64_t seed) {
  return R"({"schemaVersion": 5, "seed": )" + std::to_string(seed) + R"(, "meter": "4/4", "ensemble": {"lanes": {
      "hat": {"pulse": "1/16", "voices": ["a", "b", "c", "d"], "pitch": {"unit": "1/12 octave", "range": [-12, 12]}},
      "kick": {"pulse": "1/16", "voices": ["a", "b", "c", "d"]}}},
    "statements": [{"play": {"lane": "hat", "pattern": {"euclid": [16, 16]}}}, {"play": {"lane": "kick", "pattern": {"euclid": [16, 16]}}})" +
         laws + "]}";
}
const std::string kVoices = R"(, {"law": {"lane": "hat", "voice": {"d": 3, "b": 0, "a": 4, "c": 1}}})";
const std::string kSteps = R"(, {"law": {"lane": "hat", "pitch": {"10": 2, "-3": 1, "2": 5}}})";

TEST(Law, DrawsVoicesAndStepsAsOftenAsTheirWeightsOverManySeeds) {
  const std::int64_t seeds = 1000, pulses = 64;
  const std::vector<std::int64_t> voiceWeights = {4, 0, 1, 3};
  const std::map<std::int64_t, std::int64_t> stepWeights = {{-3, 1}, {2, 5}, {10, 2}};
  std::vector<std::vector<std::int64_t>> voices(4, std::vector<std::int64_t>(64));
  std::map<std::int64_t, std::int64_t> steps;
  std::map<std::pair<std::int32_t, std::int64_t>, std::int64_t> together;
  std::int64_t alike = 0;
  for (std::int64_t seed = 0; seed < seeds; ++seed) {
    const auto r = perform(choosing(kVoices + kSteps, seed));
    const PerformedLane& lane = std::get<Performance>(r).lanes.at(0);
    std::int32_t before = -1;
    for (std::int64_t p = 0; p < pulses; ++p) {
      const Sounding hit = hitAt(lane, p).value();
      ++voices.at(static_cast<std::size_t>(hit.voice)).at(static_cast<std::size_t>(p));
      ++steps[hit.step];
      ++together[{hit.voice, hit.step}];
      alike += hit.voice == before;
      before = hit.voice;
    }
  }
  for (std::size_t v = 0; v < 4; ++v) {
    const double chance = static_cast<double>(voiceWeights[v]) / 8;
    std::int64_t all = 0;
    for (const std::int64_t count : voices[v]) {
      expectFollows(count, seeds, chance, "voice " + std::to_string(v) + " at one pulse");
      all += count;
    }
    expectFollows(all, seeds * pulses, chance, "voice " + std::to_string(v));
  }
  EXPECT_EQ(steps.size(), 3u);
  for (const auto& [step, weight] : stepWeights) {
    expectFollows(steps[step], seeds * pulses, static_cast<double>(weight) / 8, "step " + std::to_string(step));
    // The two draws have nothing to do with each other.
    for (std::size_t v = 0; v < 4; ++v)
      expectFollows(together[{static_cast<std::int32_t>(v), step}], seeds * pulses,
                    static_cast<double>(weight * voiceWeights[v]) / 64, "voice " + std::to_string(v) + " with step " + std::to_string(step));
  }
  expectFollows(alike, seeds * (pulses - 1), (16.0 + 1 + 9) / 64, "a voice twice");
}

TEST(Law, WeightsAreKeptAsWritten) {
  const auto doc = std::get<Document>(read(choosing(kVoices + kSteps, 7)));
  ASSERT_EQ(doc.laws.size(), 2u);
  const auto shown = [](const std::vector<Weight>& weights) {
    std::string out;
    for (const Weight& w : weights) out += std::to_string(w.of) + ":" + std::to_string(w.weight) + " ";
    return out;
  };
  EXPECT_EQ(doc.laws[0].kind, Law::Kind::Voice);
  EXPECT_EQ(shown(doc.laws[0].weights), "0:4 1:0 2:1 3:3 ");
  EXPECT_EQ(doc.laws[1].kind, Law::Kind::Pitch);
  EXPECT_EQ(shown(doc.laws[1].weights), "-3:1 2:5 10:2 ");
  const auto r = perform(choosing(kVoices, 7));
  EXPECT_EQ(shown(std::get<Performance>(r).lanes[0].laws.at(0).weights), "0:4 2:1 3:3 ");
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

TEST(Law, HitsOfAnEntryHaveTheVoicesAndStepsOfHitAt) {
  const auto r = perform(choosing(kVoices + kSteps + R"(, {"law": {"lane": "hat", "keep": "2/3"}},
      {"process": {"type": "phase-shift-lock", "lane": "hat", "span": [0, 5], "offset": 30}},
      {"process": {"type": "break", "lanes": ["hat"], "every": {"bars": 4}, "length": {"bars": 1}}})", 3));
  const PerformedLane& lane = std::get<Performance>(r).lanes.at(0);
  PlacedPassage entry;
  entry.length = Time{13, 1};
  const auto got = std::get<std::vector<TimedHit>>(hitsOf(entry, lane));
  std::size_t i = 0;
  std::set<std::pair<std::int32_t, std::int64_t>> taken;
  for (std::int64_t pulse = 0; pulse < 13 * 16; ++pulse) {
    const auto hit = hitAt(lane, pulse);
    if (!hit) continue;
    ASSERT_LT(i, got.size());
    EXPECT_EQ(got[i].at.num * 16, pulse * got[i].at.den);
    EXPECT_EQ(got[i].voice, hit->voice) << pulse;
    EXPECT_EQ(got[i].step, hit->step) << pulse;
    taken.emplace(hit->voice, hit->step);
    ++i;
  }
  EXPECT_EQ(i, got.size());
  EXPECT_GT(taken.size(), 5u);  // so that both vary
}

TEST(Law, WeightsBuiltInCode) {
  const Document good = std::get<Document>(read(choosing(kVoices + kSteps, 7)));
  Capabilities all;
  const auto fails = [&](const Document& doc) {
    const auto r = check(doc, all);
    const auto* e = std::get_if<Error>(&r);
    return e && e->kind == Error::Kind::InvalidArgument;
  };
  EXPECT_FALSE(fails(good));
  using Weights = std::vector<Weight>;
  const std::int64_t least = std::numeric_limits<std::int64_t>::min(), most = std::numeric_limits<std::int64_t>::max();
  for (const Weights& weights : {Weights{}, Weights{{0, 0}}, Weights{{0, -1}, {1, 3}}, Weights{{0, 2147483647}, {1, 1}}, Weights{{0, most}, {1, most}},
                                 Weights{{1, 1}, {0, 1}}, Weights{{1, 1}, {1, 1}}, Weights{{-13, 1}}, Weights{{13, 1}}, Weights{{least, 1}}, Weights{{most, 1}}})
    for (const std::size_t law : {0u, 1u}) {
      Document doc = good;
      doc.laws[law].weights = weights;
      EXPECT_TRUE(fails(doc)) << law << ": " << weights.size();
    }
  for (const std::size_t law : {0u, 1u}) {
    Document doc = good;
    doc.laws[law].in.emplace().level = "beat";
    EXPECT_TRUE(fails(doc));
  }
  Document doc = good;
  doc.laws[0].weights = {{4, 1}};  // of four voices, from 0
  EXPECT_TRUE(fails(doc));
  doc = good;
  doc.lanes[0].tuning.reset();
  EXPECT_TRUE(fails(doc));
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
            "a chance is a string such as \"1/3\", from \"0/1\" to \"1/1\", with whole numbers up to 2147483647");
  std::string before = text;
  before.replace(before.find(": 5"), 3, ": 4");
  before.replace(before.find("\"seed\": 7, "), 11, "");
  EXPECT_EQ(refused(before).reason, "law needs schemaVersion 5");
  EXPECT_EQ(refused(R"({"schemaVersion": 4, "seed": 7, "ensemble": {"lanes": {}}, "statements": []})").reason,
            "seed needs schemaVersion 5");
}

TEST(Law, TheRefusalsOfWeightsForAPerson) {
  const auto reason = [](const std::string& statements) { return refused(choosing(", " + statements, 7)).reason; };
  const auto law = [&](const std::string& what) { return reason("{\"law\": {\"lane\": \"hat\", " + what + "}}"); };
  EXPECT_EQ(law(R"("voice": {"a": 1}, "keep": "1/2")"), "a law needs a lane, and one of keep, voice and pitch");
  EXPECT_EQ(law(R"("voice": {"a": 1}, "in": {"residue": [2, [0]]})"), "in goes with keep alone");
  EXPECT_EQ(law(R"("voice": ["a"])"), "the weights of a law are an object, such as {\"open\": 1}");
  EXPECT_EQ(law(R"("pitch": 0)"), "the weights of a law are an object, such as {\"0\": 3, \"2\": 1}");
  EXPECT_EQ(law(R"("voice": {"e": 1})"), "lane 'hat' has no voice 'e'");
  EXPECT_EQ(law(R"("pitch": {"+1": 1})"), "a step of lane 'hat' is an integer from -12 to 12, written without + or leading zeros");
  EXPECT_EQ(law(R"("voice": {"a": -1})"), "a weight is an integer from 0 to 2147483647");
  EXPECT_EQ(law(R"("voice": {"a": 0})"), "a law needs a weight above 0");
  EXPECT_EQ(law(R"("voice": {"a": 2147483647, "b": 1})"), "the weights of a law add up to 2147483647 at most");
  const std::string drawn = R"({"law": {"lane": "hat", "voice": {"a": 1}}})", stated = R"({"voice": {"lane": "hat", "cycle": ["a"]}})";
  EXPECT_EQ(reason(stated + ", " + drawn), "a lane has at most one law with voice, or a voice statement in its place: hat");
  EXPECT_EQ(reason(drawn + ", " + stated), "a lane has at most one voice statement, or a law in its place: hat");
}

namespace {

// A passage that plays the hat, with a law that has `law` in it, in a meter if there is one.
std::string inPassage(const std::string& law, const std::string& meter = R"("meter": "4/4", )", const std::string& pulse = "1/16") {
  return R"({"schemaVersion": 5, "seed": 7, )" + meter + R"("ensemble": {"lanes": {"hat": {"pulse": ")" + pulse + R"("}}},
    "passages": {"A": {"statements": [{"play": {"lane": "hat", "pattern": {"euclid": [16, 16]}}}, {"law": {"lane": "hat", )" + law + R"(}}]}},
    "arrangement": [{"passage": "A", "pulses": 16, "of": "hat"}, {"passage": "A", "pulses": 16, "of": "hat"}]})";
}

}  // namespace

// Each pulse over many playings, as over many seeds: a redraw is as good a draw as the first.
TEST(Law, RedrawsAsOftenAsItsChanceOverManyPlayings) {
  const auto r = perform(inPassage(R"("keep": "1/3", "again": "redraw")"));
  const PerformedLane& lane = std::get<Performance>(r).passages.at(0).lanes.at(0);
  const std::int64_t playings = 3000, pulses = 32;
  std::int64_t kept = 0, same = 0;
  for (std::int64_t p = 0; p < pulses; ++p) {
    std::int64_t at = 0;
    for (std::int64_t n = 0; n < playings; ++n) {
      const bool now = sounds(lane, p, n);
      at += now;
      same += now == sounds(lane, p, n + 1);
    }
    expectFollows(at, playings, 1.0 / 3, "pulse " + std::to_string(p));
    kept += at;
  }
  expectFollows(kept, playings * pulses, 1.0 / 3, "every pulse");
  expectFollows(same, playings * pulses, 5.0 / 9, "a playing and the next");
}

TEST(Law, HitsOfAnEntryAreThoseOfItsPlaying) {
  const auto r = perform(inPassage(R"("keep": "1/2", "again": "redraw")"));
  const auto& p = std::get<Performance>(r);
  const PerformedLane& lane = p.passages.at(0).lanes.at(0);
  std::set<std::vector<std::int64_t>> different;
  for (const PlacedPassage& entry : p.arrangement) {
    std::vector<std::int64_t> want, got;
    for (std::int64_t pulse = 0; pulse < 16; ++pulse)
      if (hitAt(lane, pulse, entry.playing)) want.push_back(pulse);
    const auto listed = std::get<std::vector<TimedHit>>(hitsOf(entry, lane));
    for (const TimedHit& hit : listed)
      got.push_back((hit.at.num * entry.start.den - entry.start.num * hit.at.den) * 16 / (hit.at.den * entry.start.den));
    EXPECT_EQ(got, want) << entry.playing;
    different.insert(got);
  }
  EXPECT_EQ(different.size(), 2u);
}

TEST(Law, ALoopIsKeptAsWritten) {
  const Document doc = std::get<Document>(read(inPassage(R"("keep": "1/2", "loop": {"bars": 3}, "again": "redraw")")));
  const ::groovespec::Law& law = doc.passages.at(0).laws.at(0);
  EXPECT_EQ(law.loop, std::optional<std::int64_t>(3));
  EXPECT_EQ(law.again, std::optional(::groovespec::Law::Again::Redraw));
  EXPECT_EQ(std::get<Document>(read(document(R"("keep": "1/2")"))).laws.at(0).again, std::nullopt);
}

TEST(Law, ALoopTooLongIsAtTheLaw) {
  // 2^59 bars of sixteen pulses are 2^63 pulses, one more than 64 bits hold, and one bar less fits.
  const Refusal r = refused(inPassage(R"("keep": "1/2", "loop": {"bars": 576460752303423488}, "again": "repeat")"));
  EXPECT_EQ(r.kind, "period-too-long");
  EXPECT_EQ(r.pointer, std::optional<std::string>("/passages/A/statements/1/law"));
  EXPECT_EQ(r.needs, 0);
  EXPECT_TRUE(std::holds_alternative<Performance>(perform(inPassage(R"("keep": "1/2", "loop": {"bars": 576460752303423487}, "again": "repeat")"))));
}

TEST(Law, LoopsAndPassagesBuiltInCode) {
  const Document good = std::get<Document>(read(inPassage(R"("keep": "1/2", "loop": {"bars": 1}, "again": "repeat")")));
  const auto fails = [](const Document& doc) {
    const auto r = check(doc, Capabilities{});
    const auto* e = std::get_if<Error>(&r);
    return e && e->kind == Error::Kind::InvalidArgument;
  };
  EXPECT_FALSE(fails(good));
  for (const std::int64_t bars : {std::int64_t{0}, std::int64_t{-1}, std::numeric_limits<std::int64_t>::min()}) {
    Document doc = good;
    doc.passages[0].laws[0].loop = bars;
    EXPECT_TRUE(fails(doc)) << bars;
  }
  Document doc = good;
  doc.meter.reset();
  EXPECT_TRUE(fails(doc));
  doc = good;
  doc.passages[0].laws[0].again.reset();
  EXPECT_TRUE(fails(doc));
  doc = std::get<Document>(read(document(R"("keep": "1/2")")));
  doc.laws[0].again = ::groovespec::Law::Again::Repeat;
  EXPECT_TRUE(fails(doc));
}

TEST(Law, TheRefusalsOfAgainAndLoopForAPerson) {
  EXPECT_EQ(refused(inPassage(R"("keep": "1/2")")).reason,
            "a law in a passage says what happens when the passage plays again: \"again\": \"repeat\" plays the same each time, and "
            "\"again\": \"redraw\" draws anew each time");
  EXPECT_EQ(refused(inPassage(R"("keep": "1/2", "again": "loop")")).reason,
            "again is \"repeat\", to play the same each time, or \"redraw\", to draw anew each time");
  EXPECT_EQ(refused(document(R"("keep": "1/2", "again": "repeat")")).reason,
            "again goes with a law in a passage: these statements are not a passage, and nothing plays them again");
  EXPECT_EQ(refused(inPassage(R"("keep": "1/2", "again": "repeat", "loop": {"bars": 1})", "")).reason,
            "there is no meter to say how long a bar is");
  EXPECT_EQ(refused(inPassage(R"("keep": "1/2", "again": "repeat", "loop": 2)")).reason, "a length is an object such as {\"bars\": 2}");
  EXPECT_EQ(refused(inPassage(R"("keep": "1/2", "again": "repeat", "loop": {})")).reason, "a length is an object such as {\"bars\": 2}");
  EXPECT_EQ(refused(inPassage(R"("keep": "1/2", "again": "repeat", "loop": {"bars": 1})", R"("meter": "3/4", )", "1/2")).reason,
            "a loop of 1 bar is not a whole number of pulses of lane 'hat'");
}

TEST(Law, AKeyIsWrittenWithItsZeros) {
  EXPECT_EQ(keyText(0), "0000000000000000");
  EXPECT_EQ(keyText(0x0123456789abcdefu), "0123456789abcdef");
}
