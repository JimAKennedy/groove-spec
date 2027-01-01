// SPDX-License-Identifier: Apache-2.0
//
// `groovespec roll`: a piece as a piano roll. What its script does is tested in a browser, by web/site/test/roll.mjs.
#include <gtest/gtest.h>

#include <groovespec/document.h>
#include <groovespec/perform.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <sstream>
#include <string>
#include <variant>
#include <vector>

#include "cases.h"
#include "command.h"

namespace {

struct Ran {
  int code;
  std::string out, err;
};

Ran run(const std::string& command, const std::string& spec, std::vector<std::string> options = {}) {
  options.insert(options.begin(), {command, "-"});
  std::istringstream in(spec);
  std::ostringstream out, err;
  const int code = groovespec::command::run(options, in, out, err);
  return Ran{code, out.str(), err.str()};
}

struct Hit {
  int lane = 0;
  double at = 0, lasts = 0, place = 0;
  int voice = 0, mark = 0, level = 0;
};

// The hits a roll has, lane by lane in the order of time.
std::vector<Hit> hitsOn(const std::string& html) {
  std::vector<Hit> out;
  std::size_t at = html.find("\"hits\": [");
  EXPECT_NE(at, std::string::npos);
  at += 9;
  while ((at = html.find_first_of("[]", at)) != std::string::npos && html[at] == '[') {
    double values[7] = {};
    const char* from = html.c_str() + at;
    for (double& value : values) {
      char* end = nullptr;
      value = std::strtod(from + 1, &end);  // past the bracket or the comma
      EXPECT_NE(end, from + 1);
      from = end;
    }
    EXPECT_EQ(*from, ']');
    const auto whole = [&](int i) { return static_cast<int>(values[i]); };
    out.push_back(Hit{whole(0), values[1], values[2], values[3], whole(4), whole(5), whole(6)});
    at = static_cast<std::size_t>(from - html.c_str()) + 1;
  }
  std::stable_sort(out.begin(), out.end(), [](const Hit& a, const Hit& b) { return a.lane != b.lane ? a.lane < b.lane : a.at < b.at; });
  return out;
}

double number(groovespec::Time t) { return static_cast<double>(t.num) / static_cast<double>(t.den); }

const std::string kFour = R"("ensemble": {"lanes": {"a": {"pulse": "1/4"}}})";

// Against the library's own list of hits, which the roll does not use.
TEST(CommandRoll, DrawsWhatIsHeard) {
  std::size_t compared = 0;
  for (const auto& c : groovespec::testing::performingCases()) {
    const Ran ran = run("roll", c.text);
    ASSERT_EQ(ran.code, 0) << c.name << ran.err;
    const auto performed = groovespec::perform(c.text);
    const auto& p = std::get<groovespec::Performance>(performed);
    if (p.arrangement.empty() || ran.out.find("\"whole\": true") == std::string::npos) continue;
    const auto document = std::get<groovespec::Document>(groovespec::read(c.text));
    std::vector<Hit> expected;
    for (std::size_t i = 0; i < document.lanes.size(); ++i) {
      const std::size_t first = expected.size();
      for (const auto& entry : p.arrangement) {
        const auto passage = std::find_if(p.passages.begin(), p.passages.end(), [&](const auto& each) { return each.name == entry.passage; });
        for (const auto& lane : passage->lanes) {
          if (lane.name != document.lanes[i].name) continue;
          const auto hits = groovespec::hitsOf(entry, lane);
          ASSERT_TRUE(std::holds_alternative<std::vector<groovespec::TimedHit>>(hits)) << c.name;
          for (const auto& h : std::get<std::vector<groovespec::TimedHit>>(hits)) {
            Hit e{static_cast<int>(i), number(h.at), h.length ? number({h.length->num, h.length->den}) : 0, static_cast<double>(h.step), h.voice,
                  h.dynamic ? static_cast<int>(*h.dynamic) : -1, h.level};
            if (lane.origin) e.place = *lane.origin + 12.0 * static_cast<double>(h.step * lane.unit->num) / static_cast<double>(lane.unit->den);
            expected.push_back(e);
          }
        }
      }
      const double end = number(p.arrangement.back().start) + number(p.arrangement.back().length);
      for (std::size_t h = first; h < expected.size(); ++h)
        expected[h].lasts = std::min(expected[h].lasts, (h + 1 < expected.size() ? expected[h + 1].at : end) - expected[h].at);
    }
    const auto drawn = hitsOn(ran.out);
    ASSERT_EQ(drawn.size(), expected.size()) << c.name;
    for (std::size_t h = 0; h < drawn.size(); ++h) {
      const Hit &a = drawn[h], &b = expected[h];
      const double near = 1e-8 * std::max(1.0, std::abs(b.at));
      ASSERT_TRUE(a.lane == b.lane && std::abs(a.at - b.at) < near && std::abs(a.lasts - b.lasts) < 2 * near && std::abs(a.place - b.place) < 1e-6 &&
                  a.voice == b.voice && a.mark == b.mark && a.level == b.level)
          << c.name << ", hit " << h;
    }
    ++compared;
  }
  EXPECT_GT(compared, 200u);
}

TEST(CommandRoll, ALoopHasSixteenBars) {
  const std::string plays = R"("statements": [{"play": {"lane": "a", "pattern": {"euclid": [1, 1]}}}]})";
  const Ran bars = run("roll", R"({"schemaVersion": 2, "meter": "3/4", )" + kFour + ", " + plays);
  EXPECT_EQ(hitsOn(bars.out).size(), 48u);
  EXPECT_NE(bars.out.find("\"loops\": true, \"whole\": true"), std::string::npos);
  EXPECT_EQ(hitsOn(run("roll", R"({"schemaVersion": 1, )" + kFour + ", " + plays).out).size(), 64u);  // whole notes
}

TEST(CommandRoll, ALongPieceIsDrawnAsFarAsARollHolds) {
  const auto piece = [](const std::string& bars) {
    return run("roll", R"({"schemaVersion": 2, "meter": "4/4", "ensemble": {"lanes": {"a": {"pulse": "1/4"}}}, "passages": {"A": {"statements": [
      {"play": {"lane": "a", "pattern": {"euclid": [1, 4]}}}]}}, "arrangement": [{"passage": "A", "bars": )" + bars + "}]}");
  };
  const Ran most = piece("104857"), more = piece("104858"), far = piece("1000000000000");
  EXPECT_EQ(hitsOn(most.out).size(), 104857u);  // four pulses a bar, and one for the bar
  EXPECT_NE(most.out.find("\"whole\": true"), std::string::npos);
  for (const Ran* each : {&more, &far}) {
    EXPECT_EQ(hitsOn(each->out).size(), 104857u);
    EXPECT_NE(each->out.find("\"whole\": false"), std::string::npos);
  }
}

// Its only script is its own, it asks for nothing, and no text of a spec is markup or ends the script.
TEST(CommandRoll, StandsAlone) {
  const std::string text = "</script><script>alert(1)</script><!--";
  const Ran ran = run("roll", R"({"schemaVersion": 4, "title": ")" + text + R"(", "ensemble": {"lanes": {"a": {"pulse": "1/4"}}},
    "statements": [{"play": {"lane": "a", "pattern": {"euclid": [1, 4]}}}]})");
  ASSERT_EQ(ran.code, 0) << ran.err;
  EXPECT_EQ(ran.out.find("alert(1)</script>"), std::string::npos);
  EXPECT_EQ(ran.out.find("<!--"), std::string::npos);
  std::size_t scripts = 0;
  for (std::size_t at = 0; (at = ran.out.find("<script", at)) != std::string::npos; ++at) ++scripts;
  EXPECT_EQ(scripts, 2u);  // the piece, and what draws it
  EXPECT_NE(ran.out.find("default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'"), std::string::npos);
  for (const char* asks : {"url(", "@import", "http:", "https:", " src=", " href="}) EXPECT_EQ(ran.out.find(asks), std::string::npos) << asks;
}

TEST(CommandRoll, TakesASeedAndNothingElse) {
  const std::string spec = R"({"schemaVersion": 7, "seed": 5, "ensemble": {"lanes": {"a": {"pulse": "1/4"}}},
    "statements": [{"play": {"lane": "a", "pattern": {"euclid": [4, 4]}}}, {"law": {"lane": "a", "keep": "1/2"}}]})";
  const Ran five = run("roll", spec), eight = run("roll", spec, {"--seed", "8"});
  EXPECT_NE(five.out.find("\"seed\": 5"), std::string::npos);
  EXPECT_NE(eight.out.find("\"seed\": 8"), std::string::npos);
  EXPECT_NE(five.out, run("roll", spec, {"--seed", "8"}).out);
  EXPECT_EQ(run("roll", spec, {"--bars", "1-2"}).code, 2);
  EXPECT_EQ(run("roll", spec, {"--engine", "x"}).code, 2);
  const Ran refused = run("roll", "{}");
  EXPECT_EQ(refused.code, 1);
  EXPECT_EQ(refused.out, "");
  EXPECT_NE(refused.err, "");
}

}  // namespace
