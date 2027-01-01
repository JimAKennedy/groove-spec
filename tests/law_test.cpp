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
#include <optional>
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

// A cello over two octaves and a half, whose steps a law draws with `law` in it.
std::string byPattern(const std::string& law, int version = 9, const std::string& range = "[-9, 21]") {
  return R"({"schemaVersion": )" + std::to_string(version) + R"(, "seed": 7, "meter": "4/4",
    "ensemble": {"lanes": {"cello": {"pulse": "1/8", "pitch": {"unit": "1/12 octave", "range": )" + range + R"(}}}},
    "patterns": {"white": {"residue": [12, [0, 2, 4, 5, 7, 9, 11]]}, "triad": {"residue": [12, [0, 4, 7]]}, "far": {"fixed": [0], "steps": 60000}},
    "statements": [{"play": {"lane": "cello", "pattern": {"euclid": [8, 8]}}}, {"law": {"lane": "cello", )" + law + "}}]}";
}

const std::string kChord = R"("pitch": {"where": [{"weight": 2, "in": {"ref": "triad"}}], "else": 1})";

}  // namespace

TEST(Law, WeightsByPatternAreKeptAsWritten) {
  const auto doc = std::get<Document>(read(byPattern(kChord + R"(, "from": {"ref": "white"})")));
  ASSERT_EQ(doc.laws.size(), 1u);
  const Law& law = doc.laws[0];
  EXPECT_TRUE(law.weights.empty());
  EXPECT_FALSE(law.any);
  ASSERT_EQ(law.where.size(), 1u);
  EXPECT_EQ(law.where[0].weight, 2);
  EXPECT_EQ(law.where[0].in, Pattern::ref("triad"));
  EXPECT_GT(law.where[0].at.line, 0u);
  EXPECT_EQ(law.otherwise, 1);
  EXPECT_EQ(law.from, Pattern::ref("white"));
  const auto r = perform(byPattern(kChord + R"(, "from": {"ref": "white"})"));
  const auto& weights = std::get<Performance>(r).lanes[0].laws.at(0).weights;
  ASSERT_EQ(weights.size(), 18u);  // the white notes from -9 to 21
  EXPECT_EQ(weights[0].of, -8);
  EXPECT_EQ(weights[0].weight, 2);
  EXPECT_EQ(weights[1].of, -7);
  EXPECT_EQ(weights[1].weight, 1);
}

TEST(Law, WeightsByPatternBuiltInCode) {
  const Document good = std::get<Document>(read(byPattern(kChord)));
  const auto fails = [](const Document& doc) {
    const auto r = check(doc, Capabilities{});
    const auto* e = std::get_if<Error>(&r);
    return e && e->kind == Error::Kind::InvalidArgument;
  };
  EXPECT_FALSE(fails(good));
  const std::int64_t least = std::numeric_limits<std::int64_t>::min(), most = std::numeric_limits<std::int64_t>::max();
  for (const std::int64_t weight : {least, std::int64_t{-1}, std::int64_t{2147483648}, most}) {
    Document doc = good;
    doc.laws[0].where[0].weight = weight;
    EXPECT_TRUE(fails(doc)) << weight;
    doc = good;
    doc.laws[0].otherwise = weight;
    EXPECT_TRUE(fails(doc)) << weight;
  }
  Document doc = good;
  doc.laws[0].any = true;
  EXPECT_TRUE(fails(doc));
  doc = good;
  doc.laws[0].weights = {{0, 1}};
  EXPECT_TRUE(fails(doc));
  doc = good;
  doc.laws[0].kind = Law::Kind::Keep;
  EXPECT_TRUE(fails(doc));
  doc = good;
  doc.lanes[0].tuning.reset();
  EXPECT_TRUE(fails(doc));
}

TEST(Law, OriginsOfSievesAreKeptAsWritten) {
  std::string text = byPattern(R"("pitch": {"where": [{"weight": 2, "in": {"ref": "triad"}, "origin": "Db4"}, {"weight": 3, "in": {"ref": "far"}}], "else": 1}, "from": {"ref": "white"}, "origin": "C4",
    "then": [{"at": 1, "from": {"ref": "white"}}, {"at": 2, "from": {"ref": "triad"}, "origin": "B3"}])");
  text.replace(text.find(R"("range")"), 7, R"("origin": "E2", "range")");
  const Document good = std::get<Document>(read(text));
  const Law& law = good.laws.at(0);
  using Note = std::optional<std::int32_t>;
  EXPECT_EQ(law.origin, Note(0));
  EXPECT_EQ(law.from, Pattern::ref("white"));  // which is not turned
  EXPECT_EQ(law.where.at(0).origin, Note(1));
  EXPECT_EQ(law.where.at(1).origin, Note());
  EXPECT_EQ(law.then.at(0).origin, Note());
  EXPECT_EQ(law.then.at(1).origin, Note(-1));
  // Built in code, a lane that cannot count from a note is refused for it, wherever it is.
  const auto fails = [](const Document& doc) {
    const auto r = check(doc, Capabilities{});
    const auto* e = std::get_if<Error>(&r);
    return e && e->kind == Error::Kind::InvalidArgument;
  };
  EXPECT_FALSE(fails(good));
  Document doc = good;
  doc.lanes[0].tuning->origin.reset();
  EXPECT_TRUE(fails(doc));
  doc = good;
  doc.lanes[0].tuning->unit = Pulse{1, 6};  // in whole tones from E2 there is no Db4, but there is a C4
  EXPECT_TRUE(fails(doc));
  doc.laws[0].where[0].origin = 0;
  EXPECT_TRUE(fails(doc));  // for the B3 of its `then`
  doc.laws[0].then[1].origin = 2;
  EXPECT_FALSE(fails(doc));
  for (const std::int32_t note : {std::numeric_limits<std::int32_t>::min(), std::numeric_limits<std::int32_t>::max()}) {
    doc = good;
    doc.laws[0].origin = note;
    EXPECT_FALSE(fails(doc)) << note;  // far off, and counted all the same
  }
  doc = good;
  doc.lanes[0].tuning->unit = Pulse{1, 12 * (std::numeric_limits<std::int64_t>::max() / 12)};
  EXPECT_TRUE(fails(doc));
}

// However many steps have them, the greatest weights only add up to too much.
TEST(Law, WeightsByPatternAddUpOverAWideRange) {
  const Refusal r = refused(byPattern(R"("pitch": {"where": [{"weight": 2147483647, "in": {"ref": "triad"}}], "else": 2147483647})", 9, "[-300000, 300000]"));
  EXPECT_EQ(r.kind, "invalid-argument");
  EXPECT_EQ(r.pointer, std::optional<std::string>("/statements/1/law/pitch"));
}

TEST(Law, WorkOfWeightsByPatternIsCounted) {
  std::string items;
  for (int i = 0; i < 50; ++i) items += (i == 0 ? "" : ", ") + std::string(R"({"weight": 1, "in": {"ref": "far"}})");
  const std::string text = byPattern(R"("pitch": {"where": [)" + items + R"(], "else": 1})", 9, "[0, 999]");
  Limits limits;
  limits.maxWork = 50000;
  const Refusal r = refused(text, limits);
  EXPECT_EQ(r.kind, "too-much-work");
  ASSERT_TRUE(r.pointer);
  EXPECT_EQ(r.pointer->rfind("/statements/1/law", 0), 0u) << *r.pointer;
  limits.maxWork = 400000;
  EXPECT_TRUE(std::holds_alternative<Performance>(perform(text, {}, limits)));
}

TEST(Law, TheRefusalsOfWeightsByPatternForAPerson) {
  const auto reason = [](const std::string& law, int version = 9) { return refused(byPattern(law, version)).reason; };
  EXPECT_EQ(reason(R"("pitch": "any", "from": {"ref": "white"}, "origin": "C4")"), "lane 'cello' has no origin to count from: give its pitch one, such as \"C3\", if it plays notes");
  const auto noted = [](const std::string& law, const std::string& unit = "1/12") {
    std::string text = byPattern(law);
    text.replace(text.find("1/12 octave"), 4, unit);
    return refused(text.replace(text.find(R"("range")"), 7, R"("origin": "E2", "range")")).reason;
  };
  EXPECT_EQ(noted(R"("pitch": "any", "origin": "C4")"), "an origin says from which note a sieve is counted, and there is none here: steps are counted from the lane's own origin");
  EXPECT_EQ(noted(R"("pitch": "any", "from": {"ref": "white"}, "origin": "Db4")", "1/6"),
            "lane 'cello' has no step on Db4: from its origin, E2, that is no whole number of its units that 64 bits hold");
  EXPECT_EQ(reason(kChord, 8), "where in the weights of a law needs schemaVersion 9");
  EXPECT_EQ(reason(R"("pitch": {"else": 1})"), "weights by pattern need where, a list, and else, the weight of every other step");
  EXPECT_EQ(reason(R"("pitch": {"else": 1, "0": 2})"), "weights are given either by pattern, with where and else, or step by step");
  EXPECT_EQ(reason(R"("pitch": {"else": 1, "where": {}})"), "where is a list, not empty, of objects such as {\"weight\": 2, \"in\": {\"residue\": [12, [0, 4, 7]]}}");
  EXPECT_EQ(reason(R"("pitch": {"else": 1, "where": [{"weight": 1}]})"), "an item of where needs weight, and in, a pattern of steps");
  EXPECT_EQ(reason(R"("pitch": {"else": 0, "where": [{"weight": 0, "in": {"ref": "triad"}}]})"), "no step that the law may draw has a weight above 0");
  EXPECT_EQ(reason(R"("pitch": {"else": 0, "where": [{"weight": 1, "in": {"ref": "triad"}}]}, "then": [{"at": 4, "from": {"residue": [12, [1]]}}])"),
            "no step that the law may draw has a weight above 0, from bar 5 on");
  EXPECT_EQ(reason(R"("pitch": {"else": 2147483647, "where": [{"weight": 1, "in": {"ref": "triad"}}]})"), "the weights of the steps add up to more than 2147483647");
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

namespace {

std::string moving(const std::string& law) {
  return R"({"schemaVersion": 7, "seed": 7, "meter": "4/4", "ensemble": {"lanes": {"hat": {"pulse": "1/16"}}},
    "statements": [{"play": {"lane": "hat", "pattern": {"euclid": [16, 16]}}}, {"law": {"lane": "hat", )" + law + "}}]}";
}

// Two passages, `A` twice and `B` with a law of its own, under `grid`.
std::string gridded(const std::string& grid, const std::string& seed = R"("seed": 7, )") {
  return R"({"schemaVersion": 7, )" + seed + R"("meter": "4/4", "ensemble": {"lanes": {"hat": {"pulse": "1/16"}, "rim": {"pulse": "1/8"}}},
    "passages": {"A": {"statements": [{"play": {"lane": "hat", "pattern": {"euclid": [16, 16]}}}]},
                 "B": {"statements": [{"play": {"lane": "hat", "pattern": {"euclid": [16, 16]}}}, {"law": {"lane": "hat", "keep": "1/2", "again": "repeat"}}]}},
    "arrangement": [{"passage": "A", "bars": 2}, {"passage": "B", "bars": 1}, {"passage": "A", "bars": 2}], "grid": )" + grid + "}";
}

bool invalid(const Document& doc) {
  const auto r = check(doc, Capabilities{});
  const auto* e = std::get_if<Error>(&r);
  return e && e->kind == Error::Kind::InvalidArgument;
}

}  // namespace

TEST(Law, AMovingChanceIsKeptAsWritten) {
  const Document doc = std::get<Document>(read(moving(R"("keep": "2/8", "to": "3/4", "span": [1, 5])")));
  const ::groovespec::Law& law = doc.laws.at(0);
  EXPECT_EQ(law.keep.den, 4);
  ASSERT_TRUE(law.to && law.span);
  EXPECT_EQ(law.to->num, 3);
  EXPECT_EQ(law.span->from, 1);
  EXPECT_EQ(law.span->to, 5);
  const auto r = perform(moving(R"("keep": "2/8", "to": "3/4", "span": [1, 5])"));
  const PerformedLaw& performed = std::get<Performance>(r).lanes.at(0).laws.at(0);
  ASSERT_TRUE(performed.moving);
  EXPECT_EQ(performed.moving->from, (Time{1, 1}));
  EXPECT_EQ(performed.moving->until, (Time{5, 1}));
}

// The hits at each pulse over many seeds, as often as the line between the two chances says.
TEST(Law, AMovingChanceFollowsItsLine) {
  constexpr std::int64_t kSeeds = 1000;
  std::vector<std::int64_t> at(80);
  for (std::int64_t seed = 0; seed < kSeeds; ++seed) {
    const auto r = perform(moving(R"("keep": "1/8", "to": "7/8", "span": [1, 4])"), {}, {}, seed);
    const PerformedLane& lane = std::get<Performance>(r).lanes.at(0);
    for (std::size_t p = 0; p < at.size(); ++p) at[p] += sounds(lane, static_cast<std::int64_t>(p)) ? 1 : 0;
  }
  for (std::size_t p = 0; p < at.size(); ++p) {
    const double way = p < 16 ? 0 : p >= 64 ? 1 : (static_cast<double>(p) - 16) / 48;
    expectFollows(at[p], kSeeds, 0.125 + 0.75 * way, "pulse " + std::to_string(p));
  }
}

TEST(Law, ASpanTooLongIsAtTheLaw) {
  // 2^59 bars of sixteen pulses are 2^63 pulses, one more than 64 bits hold, and one bar less fits.
  const Refusal r = refused(moving(R"("keep": "0/1", "to": "1/1", "span": [0, 576460752303423488])"));
  EXPECT_EQ(r.kind, "period-too-long");
  EXPECT_EQ(r.pointer, std::optional<std::string>("/statements/1/law"));
  EXPECT_EQ(r.needs, 0);
  const auto fits = perform(moving(R"("keep": "0/1", "to": "1/1", "span": [0, 576460752303423487])"));
  ASSERT_TRUE(std::holds_alternative<Performance>(fits));
  const PerformedLane& lane = std::get<Performance>(fits).lanes.at(0);
  EXPECT_FALSE(sounds(lane, 0));
  // Past the span every hit is there, as far as pulses go.
  for (std::int64_t back = 0; back < 16; ++back) EXPECT_TRUE(sounds(lane, std::numeric_limits<std::int64_t>::max() - back));
}

TEST(Law, MovingChancesBuiltInCode) {
  const Document good = std::get<Document>(read(moving(R"("keep": "1/2", "to": "1/1", "span": [0, 4])")));
  EXPECT_FALSE(invalid(good));
  Document doc = good;
  doc.laws[0].to.reset();
  EXPECT_TRUE(invalid(doc));
  doc = good;
  doc.laws[0].span.reset();
  EXPECT_TRUE(invalid(doc));
  doc = good;
  doc.laws[0].to = Chance{3, 2};
  EXPECT_TRUE(invalid(doc));
  for (const Span span : {Span{-1, 4}, Span{4, 4}, Span{5, 4}}) {
    doc = good;
    doc.laws[0].span = span;
    EXPECT_TRUE(invalid(doc)) << span.from;
  }
  doc = good;
  doc.meter.reset();
  EXPECT_TRUE(invalid(doc));
}

TEST(Law, TheRefusalsOfAMovingChanceForAPerson) {
  EXPECT_EQ(refused(moving(R"("keep": "1/2", "to": "1/1")")).reason, "a chance moves to another over a span: add \"span\", such as [0, 8], in bars");
  EXPECT_EQ(refused(moving(R"("keep": "1/2", "span": [0, 8])")).reason, "a chance moves over a span to another: add \"to\", a chance");
  std::string before = moving(R"("keep": "1/2", "to": "1/1", "span": [0, 8])");
  before.replace(before.find(": 7"), 3, ": 6");
  EXPECT_EQ(refused(before).reason, "to needs schemaVersion 7");
}

TEST(Grid, IsKeptAsWritten) {
  const Document doc = std::get<Document>(read(gridded(R"({"again": "redraw", "keep": {"rim": [null, null, "1/4"], "hat": ["2/4", null, ["0/1", "1/1"]]}})")));
  ASSERT_TRUE(doc.grid);
  EXPECT_EQ(doc.grid->again, ::groovespec::Law::Again::Redraw);
  ASSERT_EQ(doc.grid->rows.size(), 2u);
  EXPECT_EQ(doc.grid->rows[0].lane, "rim");
  const auto& cells = doc.grid->rows[1].cells;
  ASSERT_EQ(cells.size(), 3u);
  ASSERT_TRUE(cells[0] && !cells[1] && cells[2]);
  EXPECT_EQ(cells[0]->keep.den, 2);
  EXPECT_FALSE(cells[0]->to);
  EXPECT_EQ(cells[2]->to->num, 1);
}

TEST(Grid, GivesAnEntryItsLaws) {
  const auto r = perform(gridded(R"({"again": "redraw", "keep": {"rim": ["1/4", null, "1/4"], "hat": ["1/2", null, ["0/1", "1/1"]]}})"));
  const auto& entries = std::get<Performance>(r).arrangement;
  // `A` does not play the rim.
  ASSERT_EQ(entries.at(0).laws.size(), 1u);
  EXPECT_EQ(lawOf(entries[0], "hat"), &entries[0].laws[0].law);
  EXPECT_EQ(lawOf(entries[0], "rim"), nullptr);
  EXPECT_TRUE(entries.at(1).laws.empty());
  const PerformedLaw* last = lawOf(entries.at(2), "hat");
  ASSERT_TRUE(last && last->moving);
  EXPECT_EQ(last->moving->until, (Time{2, 1}));
}

TEST(Grid, BuiltInCode) {
  const Document good = std::get<Document>(read(gridded(R"({"again": "repeat", "keep": {"hat": ["1/2", null, ["0/1", "1/1"]]}})")));
  EXPECT_FALSE(invalid(good));
  const auto spoilt = [&](const auto& spoil) {
    Document doc = good;
    spoil(doc);
    return invalid(doc);
  };
  EXPECT_TRUE(spoilt([](Document& d) { d.seed.reset(); }));
  EXPECT_TRUE(spoilt([](Document& d) { d.grid->rows[0].lane = "cowbell"; }));
  EXPECT_TRUE(spoilt([](Document& d) { d.grid->rows[0].cells.pop_back(); }));
  EXPECT_TRUE(spoilt([](Document& d) { d.grid->rows.push_back(d.grid->rows[0]); }));
  EXPECT_TRUE(spoilt([](Document& d) { d.grid->rows[0].cells[0]->keep = Chance{2, 1}; }));
  EXPECT_TRUE(spoilt([](Document& d) { d.grid->rows[0].cells[2]->to = Chance{1, 0}; }));
  // `B` has a law of its own that keeps the hat's hits.
  EXPECT_TRUE(spoilt([](Document& d) { d.grid->rows[0].cells[1] = Grid::Cell{}; }));
  Document statements = std::get<Document>(read(moving(R"("keep": "1/2")")));
  statements.grid.emplace();
  EXPECT_TRUE(invalid(statements));
}

TEST(Grid, WorkIsCounted) {
  // Each entry holds a law, and the text of one is a few bytes.
  std::string entries, cells;
  for (int i = 0; i < 1000; ++i) {
    entries += std::string(i ? ", " : "") + R"({"passage": "A", "bars": 1})";
    cells += std::string(i ? ", " : "") + "\"1/2\"";
  }
  const std::string text = R"({"schemaVersion": 7, "seed": 7, "meter": "4/4", "ensemble": {"lanes": {"hat": {"pulse": "1/16"}}},
    "passages": {"A": {"statements": [{"play": {"lane": "hat", "pattern": {"euclid": [16, 16]}}}]}}, "arrangement": [)" + entries +
                           R"(], "grid": {"again": "repeat", "keep": {"hat": [)" + cells + "]}}}";
  EXPECT_TRUE(std::holds_alternative<Performance>(perform(text)));
  Limits few;
  few.maxWork = 10000;
  EXPECT_EQ(refused(text, few).kind, "too-much-work");
}

TEST(Grid, TheRefusalsForAPerson) {
  const std::string good = R"({"again": "repeat", "keep": {"hat": ["1/2", null, "1/2"]}})";
  std::string seedless = gridded(good, "");
  const std::string law = R"(, {"law": {"lane": "hat", "keep": "1/2", "again": "repeat"}})";
  seedless.replace(seedless.find(law), law.size(), "");  // which would be told of first
  EXPECT_EQ(refused(seedless).reason, "a grid draws from the document's seed: add \"seed\", an integer, beside schemaVersion");
  EXPECT_EQ(refused(gridded(R"({"keep": {}})")).reason,
            "a grid needs keep, its rows, and again, which says what happens when a passage plays again: \"repeat\" or \"redraw\"");
  EXPECT_EQ(refused(gridded(R"({"again": "repeat", "keep": {"hat": ["1/2"]}})")).reason,
            "a row is an array with a cell for each entry of the arrangement, which has 3");
  EXPECT_EQ(refused(gridded(R"({"again": "repeat", "keep": {"hat": [["1/2"], null, null]}})")).reason,
            "a cell is a chance such as \"1/3\", two to move between, or null");
  EXPECT_EQ(refused(gridded(R"({"again": "repeat", "keep": {"hat": [null, "1/2", null]}})")).reason,
            "passage 'B' has a law with keep for lane 'hat' already: use null here, or take the law away");
  std::string before = gridded(good);
  before.replace(before.find(": 7"), 3, ": 6");
  EXPECT_EQ(refused(before).reason, "grid needs schemaVersion 7");
  EXPECT_EQ(describe(Missing{std::nullopt, "", "grid", "", 0, 0}), "the document has a grid of chances, which this engine does not support");
  EXPECT_EQ(describe(Missing{std::nullopt, "", "law", "keep", 0, 0}), "the document's grid is of laws of the kind 'keep', which this engine does not support");
  EXPECT_EQ(describe(Missing{std::nullopt, "", "moving-keep", "", 0, 0}), "the document's grid has a cell whose chance moves, which this engine does not support");
  EXPECT_EQ(describe(Missing{2, "hat", "moving-keep", "", 0, 0}), "lane 'hat' has a law whose chance moves, which this engine does not support");
}
