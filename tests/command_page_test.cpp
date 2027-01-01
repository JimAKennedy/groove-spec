// SPDX-License-Identifier: Apache-2.0
//
// `groovespec page`: a spec laid out as one web page.
#include <gtest/gtest.h>

#include <groovespec/document.h>
#include <groovespec/perform.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "cases.h"
#include "command.h"

namespace {

using groovespec::Document;
using groovespec::PerformedLane;
using groovespec::Performance;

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

// One element of a page, with the text of all it holds.
struct Element {
  std::string tag;
  std::map<std::string, std::string> attributes;
  std::string text;
  std::size_t end = 0;  // the elements it holds are those after it, up to this one
};

std::string decoded(const std::string& s) {
  static const std::map<std::string, std::string> kNames = {
      {"amp", "&"}, {"lt", "<"}, {"gt", ">"}, {"quot", "\""}, {"#39", "'"}, {"#13", "\r"}};
  std::string out;
  for (std::size_t i = 0; i < s.size(); ++i) {
    if (s[i] != '&') {
      out += s[i];
      continue;
    }
    const std::size_t end = s.find(';', i);
    if (end == std::string::npos) throw std::runtime_error("a bare & in " + s);
    out += kNames.at(s.substr(i + 1, end - i - 1));
    i = end;
  }
  return out;
}

// A page as its elements, in the order they open. Stricter than a browser: whatever is opened is closed, in
// order, and every attribute has a quoted value.
class Page {
 public:
  explicit Page(const std::string& html) {
    const std::string doctype = "<!DOCTYPE html>\n";
    if (html.compare(0, doctype.size(), doctype) != 0) throw std::runtime_error("no doctype");
    std::vector<std::size_t> open;
    for (std::size_t i = doctype.size(); i < html.size();) {
      if (html[i] != '<') {
        const std::size_t end = std::min(html.find('<', i), html.size());
        const std::string raw = html.substr(i, end - i);
        if (raw.find('>') != std::string::npos && all_.at(open.back()).tag != "style") throw std::runtime_error("a bare > in " + raw);
        const std::string text = decoded(raw);
        for (const std::size_t each : open) all_[each].text += text;
        i = end;
        continue;
      }
      const std::size_t end = endOf(html, i);
      if (html[i + 1] == '/') {
        const std::string tag = html.substr(i + 2, end - i - 2);
        if (open.empty() || all_[open.back()].tag != tag) throw std::runtime_error("</" + tag + "> closes nothing");
        all_[open.back()].end = all_.size();
        open.pop_back();
      } else {
        const bool empty = html[end - 1] == '/';
        Element e = element(html.substr(i + 1, end - i - 1 - (empty ? 1 : 0)));
        const bool isVoid = e.tag == "meta";
        all_.push_back(std::move(e));
        all_.back().end = all_.size();
        if (!empty && !isVoid) open.push_back(all_.size() - 1);
      }
      i = end + 1;
    }
    if (!open.empty()) throw std::runtime_error(all_[open.back()].tag + " is left open");
  }

  const std::vector<Element>& all() const { return all_; }

  // Those of a class, or with "tag" those of a tag, inside `in`, or anywhere.
  std::vector<const Element*> of(const std::string& what, const Element* in = nullptr) const {
    std::vector<const Element*> out;
    const std::size_t from = in ? static_cast<std::size_t>(in - all_.data()) + 1 : 0, to = in ? in->end : all_.size();
    for (std::size_t i = from; i < to; ++i) {
      const auto its = all_[i].attributes.find("class");
      const std::string classes = its == all_[i].attributes.end() ? "" : " " + its->second + " ";
      if (all_[i].tag == what || classes.find(" " + what + " ") != std::string::npos) out.push_back(&all_[i]);
    }
    return out;
  }
  const Element* id(const std::string& id) const {
    for (const Element& e : all_)
      if (const auto its = e.attributes.find("id"); its != e.attributes.end() && its->second == id) return &e;
    return nullptr;
  }

 private:
  static std::size_t endOf(const std::string& html, std::size_t i) {
    bool quoted = false;
    for (; i < html.size(); ++i) {
      if (html[i] == '"') quoted = !quoted;
      if (html[i] == '>' && !quoted) return i;
    }
    throw std::runtime_error("a tag has no end");
  }
  static Element element(const std::string& s) {
    Element e;
    std::size_t i = std::min(s.find(' '), s.size());
    e.tag = s.substr(0, i);
    while (i < s.size()) {
      const std::size_t equals = s.find("=\"", i);
      if (equals == std::string::npos) throw std::runtime_error("an attribute without a value: " + s);
      const std::size_t end = s.find('"', equals + 2);
      if (!e.attributes.emplace(s.substr(i + 1, equals - i - 1), decoded(s.substr(equals + 2, end - equals - 2))).second)
        throw std::runtime_error("an attribute twice: " + s);
      i = end + 1;
    }
    return e;
  }
  std::vector<Element> all_;
};

std::vector<std::string> texts(const std::vector<const Element*>& elements) {
  std::vector<std::string> out;
  for (const Element* e : elements) out.push_back(e->text);
  return out;
}

template <class Items, class Text>
std::string joined(const Items& items, Text text) {
  std::string out;
  for (const auto& item : items) out += (out.empty() ? "" : ", ") + text(item);
  return out;
}

std::string fraction(std::int64_t num, std::int64_t den) {
  return den == 1 ? std::to_string(num) : std::to_string(num) + "/" + std::to_string(den);
}

const std::vector<groovespec::testing::Case>& cases() {
  static const auto all = groovespec::testing::performingCases();
  return all;
}

Document documentOf(const std::string& text) { return std::get<Document>(groovespec::read(text)); }

TEST(CommandPage, EveryCaseThatPerformsHasOne) {
  for (const auto& c : cases()) {
    const Ran page = run("page", c.text);
    ASSERT_EQ(page.code, 0) << c.name << page.err;
    EXPECT_EQ(page.err, "") << c.name;
    ASSERT_NO_THROW(Page{page.out}) << c.name;
  }
  EXPECT_GT(cases().size(), 900u);
}

TEST(CommandPage, ARefusedSpecHasNone) {
  for (const char* spec : {"[", "{}", R"({"schemaVersion": 1, "ensemble": {"lanes": {"a": {"pulse": "1/4"}}}, "statements": []})",
                           R"({"schemaVersion": 1, "ensemble": {"lanes": {"a": {"pulse": "1/4"}}},
                               "statements": [{"play": {"lane": "a", "pattern": {"euclid": [5, 4]}}}]})"}) {
    const Ran page = run("page", spec), show = run("show", spec);
    EXPECT_EQ(page.code, 1) << spec;
    EXPECT_EQ(page.out, "") << spec;
    EXPECT_EQ(page.err, show.err) << spec;
    EXPECT_NE(page.err, "") << spec;
  }
}

TEST(CommandPage, TakesASeedAndNothingElse) {
  const std::string spec = R"({"schemaVersion": 7, "seed": 5, "ensemble": {"lanes": {"a": {"pulse": "1/4"}}},
    "statements": [{"play": {"lane": "a", "pattern": {"euclid": [4, 4]}}}, {"law": {"lane": "a", "keep": "1/2"}}]})";
  EXPECT_NE(Page(run("page", spec).out).of("facts")[0]->text.find("seed 5"), std::string::npos);
  EXPECT_NE(Page(run("page", spec, {"--seed", "8"}).out).of("facts")[0]->text.find("seed 8"), std::string::npos);
  for (const std::vector<std::string>& options : std::vector<std::vector<std::string>>{{"--engine", "x"}, {"--bars", "1-2"}})
    EXPECT_EQ(run("page", spec, options).code, 2);
}

// The file asks for nothing and runs nothing, whatever the spec.
TEST(CommandPage, StandsAlone) {
  const std::set<std::string> kTags = {"html", "head", "meta", "title", "style", "body", "main", "section", "header", "h1", "h2", "h3", "h4", "p", "div", "span", "b", "i",
                                       "table", "thead", "tbody", "tr", "th", "td", "ul", "li", "svg", "path", "polygon"};
  for (const auto& c : cases()) {
    const std::string html = run("page", c.text).out;
    const Page page(html);
    for (const Element& e : page.all()) {
      EXPECT_EQ(kTags.count(e.tag), 1u) << c.name << ": " << e.tag;
      for (const auto& [name, value] : e.attributes) {
        EXPECT_NE(name.compare(0, 2, "on"), 0) << c.name << ": " << name;
        EXPECT_TRUE(name != "href" && name != "src" && name != "xmlns") << c.name << ": " << name;
      }
    }
    const auto styles = page.of("style");
    ASSERT_EQ(styles.size(), 1u) << c.name;
    for (const char* asks : {"url(", "@import", "//"}) EXPECT_EQ(styles[0]->text.find(asks), std::string::npos) << asks;
    EXPECT_NE(html.find("content=\"default-src 'none'; style-src 'unsafe-inline'\""), std::string::npos) << c.name;
  }
}

// Text that would be markup is text, wherever a spec may hold it.
TEST(CommandPage, NoTextOfASpecIsMarkup) {
  const auto spec = [](const std::string& text) {
    return R"({"schemaVersion": 7, "title": ")" + text + R"(", "comment": ")" + text + R"(",
      "ensemble": {"lanes": {"a": {"pulse": "1/4", "comment": ")" + text + R"("}}},
      "passages": {"A": {"comment": ")" + text + R"(", "statements": [{"play": {"lane": "a", "pattern": {"euclid": [1, 4]}}}]}},
      "arrangement": [{"passage": "A", "pulses": 4, "of": "a"}]})";
  };
  const Page plain(run("page", spec("words")).out);
  // In bytes, since MSVC turns a character given by its number into its own character set.
  for (const std::string& text : {std::string("<script>alert(1)</script>"), std::string("</title></style><img src=x onerror=y>"),
                                  std::string("'&amp; &lt; -->]]>"), std::string("\xE2\x80\x9Cna\xC3\xAFve\xE2\x80\x9D \xF0\x9F\xA5\x81")}) {
    const Page page(run("page", spec(text)).out);
    ASSERT_EQ(page.all().size(), plain.all().size()) << text;
    std::size_t found = 0;
    for (std::size_t i = 0; i < page.all().size(); ++i) {
      EXPECT_EQ(page.all()[i].tag, plain.all()[i].tag) << text;
      if (plain.all()[i].text == "words") {
        EXPECT_EQ(page.all()[i].text, text);
        ++found;
      }
    }
    EXPECT_GE(found, 4u) << text;  // <title>, the heading and the comments of the piece and the lane
  }
  // A quoted text keeps to its attribute, and a control character that HTML has no place for is told apart from nothing.
  EXPECT_EQ(Page(run("page", spec("say \\\"go\\\"")).out).of("h1")[0]->text, "say \"go\"");
  EXPECT_EQ(Page(run("page", spec("a\\u0000b")).out).of("h1")[0]->text, "a\xEF\xBF\xBD" "b");
  EXPECT_EQ(Page(run("page", spec("a\\r\\nb")).out).of("h1")[0]->text, "a\r\nb");
}

TEST(CommandPage, HeadsWithWhatThePieceIs) {
  const std::string lanes = R"("ensemble": {"lanes": {"a": {"pulse": "1/4"}}}, )";
  const std::string play = R"([{"play": {"lane": "a", "pattern": {"euclid": [1, 4]}}}])";
  const auto facts = [&](const std::string& meter, const std::string& rest) {
    return Page(run("page", R"({"schemaVersion": 7, )" + (meter.empty() ? "" : "\"meter\": " + meter + ", ") + lanes + rest + "}").out).of("facts")[0]->text;
  };
  const std::string loops = "\"statements\": " + play;
  EXPECT_EQ(facts("", loops), "no meter · goes round for ever");
  EXPECT_EQ(facts("\"4/4\"", loops), "meter 4/4 · goes round for ever");
  EXPECT_EQ(facts("\"3/4\"", loops), "meter 3/4 · goes round for ever");
  EXPECT_EQ(facts("\"6/8\"", loops), "meter 6/8 · goes round for ever");
  EXPECT_EQ(facts(R"({"pulse": "1/8", "groups": [2, 2, 3]})", loops),
            "meter counted in 1/8: bar on count 0 of every 7, beat on cells of 2 + 2 + 3 · goes round for ever");
  EXPECT_EQ(facts(R"({"pulse": "1/4", "levels": [{"name": "bar", "pattern": {"residue": [5, [0]]}}, {"name": "odd", "pattern": {"euclid": [2, 5]}}]})", loops),
            "meter counted in 1/4: bar on count 0 of every 5, odd on 2 in 5, spread evenly · goes round for ever");
  const std::string placed = R"("passages": {"A": {"statements": )" + play + R"(}}, "arrangement": [{"passage": "A", )";
  EXPECT_EQ(facts("\"4/4\"", placed + "\"bars\": 3}]"), "meter 4/4 · 1 entry · 3 bars");
  EXPECT_EQ(facts("\"4/4\"", placed + "\"bars\": 1}, {\"passage\": \"A\", \"pulses\": 5, \"of\": \"a\"}]"), "meter 4/4 · 2 entries · 9/4 whole notes");
  EXPECT_EQ(facts("", placed + "\"pulses\": 4, \"of\": \"a\"}]"), "no meter · 1 entry · 1 whole note");
  EXPECT_EQ(facts("", R"("passages": {"A": {"meter": "3/4", "statements": )" + play + R"(}}, "arrangement": [{"passage": "A", "bars": 2}])"), "meters within its passages · 1 entry · 2 bars");
  // Without a title the name of the file stands for one, and standard input has none.
  EXPECT_EQ(Page(run("page", R"({"schemaVersion": 1, )" + lanes + loops + "}").out).of("h1")[0]->text, "Groove spec");
}

// Every key that a lane of the spec has is in its row, and a column that no lane needs is not there.
TEST(CommandPage, PartsAreTheLanes) {
  std::map<std::string, int> met;
  for (const auto& c : cases()) {
    const Document d = documentOf(c.text);
    const Page page(run("page", c.text).out);
    const Element* section = page.id("parts");
    ASSERT_NE(section, nullptr) << c.name;
    const auto rows = page.of("tbody", section);
    ASSERT_EQ(rows.size(), 1u) << c.name;
    const auto lanes = page.of("tr", rows[0]);
    ASSERT_EQ(lanes.size(), d.lanes.size()) << c.name;
    std::set<std::string> columns;
    for (std::size_t i = 0; i < lanes.size(); ++i) {
      const groovespec::Lane& lane = d.lanes[i];
      EXPECT_EQ(texts(page.of("th", lanes[i])), std::vector<std::string>{lane.name}) << c.name;
      std::map<std::string, std::string> want = {{"pulse", toString(lane.pulse)}};
      if (!lane.voices.empty()) want["voices"] = joined(lane.voices, [](const std::string& s) { return s; });
      if (lane.tuning)
        want["pitch"] = std::to_string(lane.tuning->low) + " to " + std::to_string(lane.tuning->high) + ", in steps of " + toString(lane.tuning->unit) + " octave" +
                        (lane.tuning->origin ? " from " + groovespec::noteName(*lane.tuning->origin) : "");
      if (!lane.lengths.empty()) want["lengths"] = joined(lane.lengths, [](const groovespec::Pulse& p) { return toString(p); });
      if (!lane.dynamics.empty()) want["dynamics"] = joined(lane.dynamics, [](groovespec::Dynamic m) { return toString(m); });
      if (lane.stratum) want["stratum"] = *lane.stratum;
      if (lane.comment) want["comment"] = *lane.comment;
      for (const Element* cell : page.of("td", lanes[i])) {
        const std::string& kind = cell->attributes.at("class");
        columns.insert(kind);
        const auto its = want.find(kind);
        EXPECT_EQ(cell->text, its == want.end() ? "" : its->second) << c.name << ", " << lane.name << ", " << kind;
      }
      for (const auto& [kind, text] : want) {
        EXPECT_EQ(page.of(kind, lanes[i]).size(), 1u) << c.name << ", " << kind;
        ++met[kind];
      }
    }
    for (const std::string& kind : columns)
      EXPECT_TRUE(std::any_of(lanes.begin(), lanes.end(), [&](const Element* row) { return page.of(kind, row)[0]->text != ""; }) || kind == "comment")
          << c.name << ": nothing in " << kind;
  }
  EXPECT_EQ(met.size(), 7u);
}

// Every entry has its passage and its length, its bars counted as `show --bars` counts them.
TEST(CommandPage, TheArrangementIsInOrder) {
  std::size_t several = 0;
  for (const auto& c : cases()) {
    const Performance p = std::get<Performance>(groovespec::perform(c.text));
    const Page page(run("page", c.text).out);
    const Element* section = page.id("arrangement");
    ASSERT_NE(section, nullptr) << c.name;
    if (p.arrangement.empty()) {
      EXPECT_TRUE(page.of("table", section).empty()) << c.name;
      EXPECT_NE(section->text.find("It goes round for ever."), std::string::npos) << c.name;
      continue;
    }
    several += p.arrangement.size() > 1;
    const auto rows = page.of("tr", page.of("tbody", section).at(0));
    ASSERT_EQ(rows.size(), p.arrangement.size()) << c.name;
    const auto blocks = page.of("block", section);
    ASSERT_EQ(blocks.size(), rows.size()) << c.name;
    // The numbers that `show` gives its units through the piece.
    std::int64_t before = 0;
    for (std::size_t i = 0; i < rows.size(); ++i) {
      const auto& entry = p.arrangement[i];
      const auto cell = [&](const char* kind) { return page.of(kind, rows[i]).at(0)->text; };
      EXPECT_EQ(page.of("th", rows[i]).at(0)->text, std::to_string(i + 1)) << c.name;
      EXPECT_EQ(cell("passage"), entry.passage) << c.name;
      EXPECT_EQ(cell("start"), fraction(entry.start.num, entry.start.den)) << c.name;
      EXPECT_EQ(cell("notes"), fraction(entry.length.num, entry.length.den)) << c.name;
      EXPECT_NE(blocks[i]->text.find(std::to_string(i + 1) + " " + entry.passage), std::string::npos) << c.name;
      const auto passage = std::find_if(p.passages.begin(), p.passages.end(), [&](const auto& each) { return each.name == entry.passage; });
      using Wide = long double;
      const Wide unit = passage->meter ? Wide(passage->meter->pulse.num) / Wide(passage->meter->pulse.den) * Wide(passage->meter->bar) : Wide(1);
      const Wide exact = Wide(entry.length.num) / Wide(entry.length.den) / unit;
      if (exact > 1e6L) break;  // too many for this way of counting
      auto units = static_cast<std::int64_t>(exact + 0.5L);
      const Wide off = exact - Wide(units);
      const bool cut = off > 1e-9L || off < -1e-9L;
      if (off > 1e-9L) ++units;
      const std::string kind = passage->meter ? "bar" : "whole note";
      EXPECT_EQ(cell("units"), kind + (units == 1 ? " " + std::to_string(before + 1) : "s " + std::to_string(before + 1) + " to " + std::to_string(before + units)) +
                                   (cut ? ", cut short" : "")) << c.name;
      before += units;
    }
  }
  EXPECT_GT(several, 60u);
}

// Each cell of a grid in figures, with its shape as high as its chances.
TEST(CommandPage, TheDensityTableIsTheGrid) {
  std::size_t moving = 0, still = 0, asWritten = 0, idle = 0;
  for (const auto& c : cases()) {
    const Document d = documentOf(c.text);
    const Page page(run("page", c.text).out);
    const Element* section = page.id("density");
    ASSERT_EQ(section != nullptr, d.grid.has_value()) << c.name;
    if (!d.grid) continue;
    EXPECT_NE(section->text.find(d.grid->again == groovespec::Law::Again::Redraw ? "chosen anew each time" : "the same each time"), std::string::npos) << c.name;
    const auto heads = page.of("tr", page.of("thead", section).at(0));
    std::vector<std::string> sections;  // the passage of each
    for (const groovespec::Entry& entry : d.arrangement) sections.insert(sections.end(), static_cast<std::size_t>(entry.times), entry.passage);
    const auto titles = page.of("th", heads.at(0));
    ASSERT_EQ(titles.size(), sections.size() + 1) << c.name;
    for (std::size_t e = 0; e < sections.size(); ++e) EXPECT_EQ(titles[e + 1]->text, std::to_string(e + 1) + " " + sections[e]) << c.name;
    const auto rows = page.of("tr", page.of("tbody", section).at(0));
    ASSERT_EQ(rows.size(), d.grid->rows.size()) << c.name;
    for (std::size_t r = 0; r < rows.size(); ++r) {
      const groovespec::Grid::Row& row = d.grid->rows[r];
      EXPECT_EQ(page.of("th", rows[r]).at(0)->text, row.lane) << c.name;
      const auto cells = page.of("td", rows[r]);
      ASSERT_EQ(cells.size(), row.cells.size()) << c.name;
      for (std::size_t e = 0; e < cells.size(); ++e) {
        const groovespec::Passage& passage = *std::find_if(d.passages.begin(), d.passages.end(), [&](const auto& p) { return p.name == sections[e]; });
        const bool plays = std::any_of(passage.plays.begin(), passage.plays.end(), [&](const auto& p) { return p.lane == row.lane; });
        idle += !plays;
        const std::string silent = plays ? "" : "not played here";
        if (!row.cells[e]) {
          EXPECT_EQ(cells[e]->text, plays ? "as written" : silent) << c.name;
          EXPECT_TRUE(page.of("svg", cells[e]).empty()) << c.name;
          ++asWritten;
          continue;
        }
        const auto figures = [](const groovespec::Chance& q) {
          return q.num == 0 ? std::string("none") : q.num == q.den ? std::string("all") : std::to_string(q.num) + "/" + std::to_string(q.den);
        };
        const auto height = [](const groovespec::Chance& q) { return std::to_string(1000 - (q.num * 1000 + q.den / 2) / q.den); };
        const groovespec::Chance from = row.cells[e]->keep, to = row.cells[e]->to.value_or(from);
        EXPECT_EQ(cells[e]->text, figures(from) + (row.cells[e]->to ? " → " + figures(to) : "") + silent) << c.name;
        EXPECT_EQ(page.of("polygon", cells[e]).at(0)->attributes.at("points"), "0,1000 0," + height(from) + " 1000," + height(to) + " 1000,1000") << c.name;
        ++(row.cells[e]->to ? moving : still);
      }
    }
  }
  EXPECT_GT(moving, 20u);
  EXPECT_GT(still, 20u);
  EXPECT_GT(asWritten, 10u);
  EXPECT_GT(idle, 0u);
}

// An entry with `times` is that many entries, and its page the page of them. The cases come in pairs.
TEST(CommandPage, AnEntryWithTimesIsThatManyEntries) {
  const std::string after = "-written-out";
  std::map<std::string, std::string> texts;
  for (const auto& c : cases()) texts[c.name] = c.text;
  std::size_t pairs = 0;
  for (const auto& [name, text] : texts) {
    if (name.compare(0, 6, "entry-") != 0) continue;
    if (name.size() <= after.size() || name.compare(name.size() - after.size(), after.size(), after) != 0) continue;
    const auto shorter = texts.find(name.substr(0, name.size() - after.size()));
    if (shorter == texts.end()) continue;
    ++pairs;
    EXPECT_EQ(run("page", shorter->second).out, run("page", text).out) << name;
    EXPECT_EQ(run("show", shorter->second).out, run("show", text).out) << name;
    EXPECT_EQ(run("json", shorter->second).out, run("json", text).out) << name;
    EXPECT_EQ(run("needs", shorter->second).out, run("needs", text).out) << name;
  }
  EXPECT_GT(pairs, 10u);
}

// A grid of one lane and `entries` entries, whose chances are `keep`.
std::string gridOf(std::size_t entries, const std::string& keep) {
  std::string arrangement, chances;
  for (std::size_t e = 0; e < entries; ++e) {
    arrangement += std::string(e ? ", " : "") + R"({"passage": "A", "bars": 1})";
    chances += std::string(e ? ", " : "") + "\"" + keep + "\"";
  }
  return R"({"schemaVersion": 7, "seed": 1, "meter": "4/4", "ensemble": {"lanes": {"a": {"pulse": "1/4"}}}, "passages": {"A": {"statements": [{"play": {"lane": "a", "pattern": {"euclid": [1, 4]}}}]}}, "arrangement": [)" +
         arrangement + R"(], "grid": {"again": "repeat", "keep": {"a": [)" + chances + "]}}}";
}

// Paper does not scroll. A table with more entries than a sheet has room for is there again for it, in pieces.
TEST(CommandPage, ADensityTableTooWideForPaperIsPrintedInPieces) {
  const auto pieces = [](std::size_t entries, const std::string& keep) {
    const Ran ran = run("page", gridOf(entries, keep));
    EXPECT_EQ(ran.code, 0) << ran.err;
    const Page page(ran.out);
    std::vector<std::size_t> out;
    std::size_t at = 0;
    for (const Element* sheets : page.of("sheets"))
      for (const Element* table : page.of("table", sheets)) {
        const auto heads = page.of("th", page.of("thead", table).at(0));
        const Element* body = page.of("tbody", table).at(0);
        const auto cells = page.of("td", body);
        EXPECT_EQ(page.of("th", body).at(0)->text, "a");
        EXPECT_EQ(heads.size(), cells.size() + 1);
        for (std::size_t i = 1; i < heads.size(); ++i) EXPECT_EQ(heads[i]->text, std::to_string(++at) + " A");
        for (const Element* cell : cells) EXPECT_EQ(cell->text, keep);
        out.push_back(cells.size());
      }
    if (!out.empty()) {
      EXPECT_EQ(at, entries);
    }
    return out;
  };
  using Sizes = std::vector<std::size_t>;
  EXPECT_EQ(pieces(8, "9/64"), Sizes{});
  EXPECT_EQ(pieces(9, "9/64"), (Sizes{5, 4}));
  EXPECT_EQ(pieces(28, "9/64"), (Sizes{7, 7, 7, 7}));
  EXPECT_EQ(pieces(6, "123/1000"), (Sizes{3, 3}));
  EXPECT_EQ(pieces(3, "1000000000/2000000001"), (Sizes{2, 1}));
}


// The rule of a lane that is only there because a spec with statements plays every lane it has.
const std::string kPlain = "Plays 1 in 9, spread evenly";

// The rules on a page but for those, as "lane: rule | rule", lanes and passages apart by " || ".
std::string rulesOn(const std::string& html) {
  const Page page(html);
  std::string out;
  for (const Element* lane : page.of("lane")) {
    std::string its;
    for (const Element* rule : page.of("rule", lane)) {
      if (rule->text == kPlain) continue;
      its += its.empty() ? " " : " | ";
      for (const char c : rule->text) its += c == '\n' ? std::string(" / ") : std::string(1, c);
    }
    if (!its.empty()) out += (out.empty() ? "" : " || ") + page.of("name", lane).at(0)->text + ":" + its;
  }
  return out;
}

// Everything on a page that is words about the spec, and none of what is drawn or told of a drawing.
std::string wordsOn(const std::string& html) {
  const Page page(html);
  std::string out = rulesOn(html);
  for (const char* what : {"h1", "facts", "comment", "h3"})
    for (const Element* e : page.of(what)) out += "\n" + e->text;
  for (const char* id : {"parts", "arrangement", "density", "patterns"})
    if (const Element* e = page.id(id)) out += "\n" + e->text;
  return out;
}

// A statement about lane a, the words it has on the page, and the same for another value of what it is there to show.
struct Told {
  std::vector<std::string> keys;  // of the schema, as KeysOfTheSchema names them
  std::string before, words, after, others;
};

const std::string kLanes = R"("ensemble": {"lanes": {
  "a": {"pulse": "1/8", "voices": ["rim", "bell", "body"], "pitch": {"unit": "1/12 octave", "origin": "E3", "range": [-9, 9]}, "lengths": ["1/8", "1/4", "1/2"], "dynamics": ["mf", "f", "pp"]},
  "b": {"pulse": "1/8", "voices": ["rim", "bell", "body"], "pitch": {"unit": "1/12 octave", "origin": "E3", "range": [-9, 9]}, "lengths": ["1/8", "1/4", "1/2"], "dynamics": ["mf", "f", "pp"]}}},
 "patterns": {"f": {"residue": [12, [0, 3, 7]]}, "g": {"residue": [12, [0, 2, 5]]}})";

std::string inPassage(const std::string& statement) {
  return R"({"schemaVersion": 9, "seed": 1, "meter": "4/4", )" + kLanes + R"(, "passages": {"A": {"statements": [)" + statement +
         R"(]}, "B": {"statements": []}}, "arrangement": [{"passage": "A", "bars": 8}]})";
}
std::string atRoot(const std::string& statement) {
  std::string plain;
  for (const std::string lane : {"a", "b"})
    if (statement.find(R"("play": {"lane": ")" + lane) == std::string::npos) plain += R"(, {"play": {"lane": ")" + lane + R"(", "pattern": {"euclid": [1, 9]}}})";
  return R"({"schemaVersion": 9, "seed": 1, "meter": "4/4", )" + kLanes + R"(, "statements": [)" + statement + plain + "]}";
}

std::string play(const std::string& pattern) { return R"({"play": {"lane": "a", "pattern": )" + pattern + "}}"; }
std::string plays(const std::string& words) { return "a: Plays " + words; }

const std::vector<Told>& patternsTold() {
  static const std::vector<Told> kTold = {
      {{"pattern.euclid"}, R"({"euclid": [5, 16]})", "5 in 16, spread evenly", R"({"euclid": [3, 8]})", "3 in 8, spread evenly"},
      {{"pattern.residue"}, R"({"residue": [8, [3, 4]]})", "counts 3 and 4 of every 8", R"({"residue": [8, [1, 3, 4]]})", "counts 1, 3 and 4 of every 8"},
      {{"pattern.residue"}, R"({"residue": [1, [0]]})", "every pulse", R"({"union": [{"ref": "f"}, {"residue": [1, [0]]}]})", "f or (every count)"},
      {{"pattern.cells"}, R"({"cells": [3, 3, 2]})", "cells of 3 + 3 + 2", R"({"cells": [4]})", "cells of 4"},
      {{"pattern.fixed"}, R"({"fixed": [0, 6, 10], "steps": 16})", "0, 6, 10 of 16 steps", R"({"fixed": [], "steps": 16})", "none of 16 steps"},
      {{"pattern.steps"}, R"({"fixed": [0], "steps": 1})", "0 of 1 step", R"({"fixed": [0], "steps": 2})", "0 of 2 steps"},
      {{"pattern.ref"}, R"({"ref": "f"})", "f", R"({"ref": "g"})", "g"},
      {{"pattern.union"}, R"({"union": [{"ref": "f"}, {"residue": [5, [1]]}]})", "f or (count 1 of every 5)", R"({"union": [{"ref": "f"}, {"ref": "g"}, {"cells": [2, 1]}]})", "f or g or (cells of 2 + 1)"},
      {{"pattern.intersect"}, R"({"intersect": [{"ref": "f"}, {"residue": [5, [1]]}]})", "f and (count 1 of every 5)", R"({"intersect": [{"ref": "f"}, {"ref": "g"}]})", "f and g"},
      {{"pattern.complement"}, R"({"complement": {"ref": "f"}})", "all but f", R"({"complement": {"euclid": [3, 8]}})", "all but (3 in 8, spread evenly)"},
      {{"pattern.rotate"}, R"({"rotate": [{"euclid": [3, 8]}, -1]})", "(3 in 8, spread evenly) turned by -1", R"({"rotate": [{"ref": "f"}, 2]})", "f turned by 2"},
      {{"pattern.moduli"}, R"({"moduli": [{"ref": "f"}, {"12": 9}]})", "f with 9 in place of 12", R"({"moduli": [{"ref": "f"}, {"12": 9}, "drop"]})", "f with 9 in place of 12, dropping what has no room"},
  };
  return kTold;
}

const std::vector<Told>& statementsTold() {
  static const std::vector<Told> kTold = {
      {{"play.lane"}, R"({"play": {"lane": "a", "pattern": {"ref": "f"}}})", "a: Plays f", R"({"play": {"lane": "b", "pattern": {"ref": "f"}}})", "b: Plays f"},
      {{"play.pattern"}, play(R"({"ref": "f"})"), "a: Plays f", play(R"({"ref": "g"})"), "a: Plays g"},
      {{"play.accent"}, R"({"play": {"lane": "a", "pattern": {"ref": "f"}, "accent": {"residue": [8, [0]]}}})", "a: Plays f; accent on count 0 of every 8",
       R"({"play": {"lane": "a", "pattern": {"ref": "f"}, "accent": [{"ref": "g"}, {"residue": [8, [0]]}]}})", "a: Plays f; strongest accent on g, then on count 0 of every 8"},
      {{"accentItem.meter"}, R"({"play": {"lane": "a", "pattern": {"ref": "f"}, "accent": {"meter": "bar"}}})", "a: Plays f; accent on the start of each bar",
       R"({"play": {"lane": "a", "pattern": {"ref": "f"}, "accent": {"meter": "beat"}}})", "a: Plays f; accent on the start of each beat"},
      {{"play.then", "thenPattern.at", "thenPattern.pattern"}, R"({"play": {"lane": "a", "pattern": {"ref": "f"}, "then": [{"at": 4, "pattern": {"ref": "g"}}]}})", "a: Plays f / from bar 5: g",
       R"({"play": {"lane": "a", "pattern": {"ref": "f"}, "then": [{"at": 1, "pattern": {"cells": [2]}}, {"at": 6, "pattern": {"ref": "f"}}]}})", "a: Plays f / from bar 2: cells of 2 / from bar 7: f"},
      {{"process.type=break", "break.type", "break.type=break", "break.length"}, R"({"process": {"type": "break", "lanes": ["a"], "every": {"bars": 4}, "length": {"bars": 1}}})", "a: Break: silent for the last 1 of every 4 bars",
       R"({"process": {"type": "break", "lanes": ["a"], "every": {"bars": 4}, "length": {"bars": 2}}})", "a: Break: silent for the last 2 of every 4 bars"},
      {{"break.every", "break.lanes", "bars.bars"}, R"({"process": {"type": "break", "lanes": ["a"], "every": {"bars": 4}, "length": {"bars": 1}}})", "a: Break: silent for the last 1 of every 4 bars",
       R"({"process": {"type": "break", "lanes": ["b", "a"], "every": {"bars": 5}, "length": {"bars": 1}}})", "a: Break: silent for the last 1 of every 5 bars || b: Break: silent for the last 1 of every 5 bars"},
      {{"process.type=construction", "change.type", "change.type=construction", "change.span"}, R"({"process": {"type": "construction", "lane": "a", "span": [0, 8]}})", "a: Fills in hit by hit over bars 1 to 8",
       R"({"process": {"type": "construction", "lane": "a", "span": [3, 4]}})", "a: Fills in hit by hit over bar 4"},
      {{"process.type", "process.type=reduction", "change.type=reduction", "change.lane"}, R"({"process": {"type": "reduction", "lane": "a", "span": [2, 8]}})", "a: Thins out hit by hit over bars 3 to 8",
       R"({"process": {"type": "reduction", "lane": "b", "span": [2, 8]}})", "b: Thins out hit by hit over bars 3 to 8"},
      {{"process.type=phase-shift-lock", "shift.type", "shift.type=phase-shift-lock", "shift.offset"}, R"({"process": {"type": "phase-shift-lock", "lane": "a", "span": [4, 8], "offset": 3}})", "a: Shifts to 3 pulses later than written, over bars 5 to 8",
       R"({"process": {"type": "phase-shift-lock", "lane": "a", "span": [4, 8], "offset": -1}})", "a: Shifts to 1 pulse earlier than written, over bars 5 to 8"},
      {{"shift.lane", "shift.span"}, R"({"process": {"type": "phase-shift-lock", "lane": "a", "span": [4, 8], "offset": -2}})", "a: Shifts to 2 pulses earlier than written, over bars 5 to 8",
       R"({"process": {"type": "phase-shift-lock", "lane": "b", "span": [0, 1], "offset": 0}})", "b: Shifts back to where it is written, over bar 1"},
      {{"voice.lane", "voice.cycle"}, R"({"voice": {"lane": "a", "cycle": ["rim", "bell"]}})", "a: Sound, in turn: rim, bell", R"({"voice": {"lane": "b", "cycle": ["body"]}})", "b: Sound, in turn: body"},
      {{"voice.where", "voice.where.use", "voice.where.in", "voice.else"}, R"({"voice": {"lane": "a", "where": [{"use": "rim", "in": {"meter": "bar"}}], "else": "bell"}})", "a: Sound: rim on the start of each bar; else bell",
       R"({"voice": {"lane": "a", "where": [{"use": "body", "in": {"ref": "f"}}, {"use": "rim", "in": {"residue": [8, [0]]}}], "else": "rim"}})", "a: Sound: body on f; rim on count 0 of every 8; else rim"},
      {{"pitch.lane", "pitch.cycle"}, R"({"pitch": {"lane": "a", "cycle": [3, 0, -2]}})", "a: Pitch, in steps, in turn: 3, 0, -2", R"({"pitch": {"lane": "b", "cycle": [1]}})", "b: Pitch, in steps, in turn: 1"},
      {{"pitch.where", "pitch.where.use", "pitch.where.in", "pitch.else"}, R"({"pitch": {"lane": "a", "where": [{"use": -3, "in": {"meter": "bar"}}], "else": 1}})", "a: Pitch, in steps: -3 on the start of each bar; else 1",
       R"({"pitch": {"lane": "a", "where": [{"use": 4, "in": {"ref": "g"}}], "else": 0}})", "a: Pitch, in steps: 4 on g; else 0"},
      {{"pitch.origin"}, R"({"pitch": {"lane": "a", "cycle": [0, 1], "from": {"ref": "f"}, "origin": "B4"}})", "a: Pitch, by place in the scale f counted from B4, where 0 is its first step from step 0 up, in turn: 0, 1",
       R"({"pitch": {"lane": "a", "cycle": [0, 1], "origin": "C4", "then": [{"at": 4, "from": {"euclid": [3, 8]}}]}})", "a: Pitch, in steps, in turn: 0, 1 / from bar 5: the scale (3 in 8, spread evenly) counted from C4"},
      {{"pitch.from", "pitch.then", "thenFrom.at", "thenFrom.from"}, R"({"pitch": {"lane": "a", "cycle": [0, 1], "from": {"ref": "f"}}})", "a: Pitch, by place in the scale f, where 0 is its first step from step 0 up, in turn: 0, 1",
       R"({"pitch": {"lane": "a", "cycle": [0, 1], "from": {"residue": [2, [0]]}, "then": [{"at": 2, "from": {"ref": "g"}}]}})", "a: Pitch, by place in the scale (count 0 of every 2), where 0 is its first step from step 0 up, in turn: 0, 1 / from bar 3: the scale g"},
      {{"length.lane", "length.cycle"}, R"({"length": {"lane": "a", "cycle": ["1/8", "1/4"]}})", "a: Length, in turn: 1/8, 1/4", R"({"length": {"lane": "b", "cycle": ["1/2"]}})", "b: Length, in turn: 1/2"},
      {{"length.where", "length.where.use", "length.where.in", "length.else"}, R"({"length": {"lane": "a", "where": [{"use": "1/2", "in": {"meter": "bar"}}], "else": "1/8"}})", "a: Length: 1/2 on the start of each bar; else 1/8",
       R"({"length": {"lane": "a", "where": [{"use": "1/4", "in": {"ref": "f"}}], "else": "1/2"}})", "a: Length: 1/4 on f; else 1/2"},
      {{"dynamic.lane", "dynamic.cycle"}, R"({"dynamic": {"lane": "a", "cycle": ["mf", "f"]}})", "a: Loudness, in turn: mf, f", R"({"dynamic": {"lane": "b", "cycle": ["pp"]}})", "b: Loudness, in turn: pp"},
      {{"dynamic.where", "dynamic.where.use", "dynamic.where.in", "dynamic.else"}, R"({"dynamic": {"lane": "a", "where": [{"use": "f", "in": {"meter": "bar"}}], "else": "pp"}})", "a: Loudness: f on the start of each bar; else pp",
       R"({"dynamic": {"lane": "a", "where": [{"use": "mf", "in": {"ref": "f"}}], "else": "f"}})", "a: Loudness: mf on f; else f"},
  };
  return kTold;
}

// Laws, told alike at the root and in a passage but for what is only in one of them.
std::vector<Told> lawsTold(bool passage) {
  const auto law = [&](const std::string& rest) { return R"({"law": {"lane": "a", )" + rest + (passage ? R"(, "again": "repeat"}})" : "}}"); };
  const std::string same = passage ? "; the same choices each time the passage plays" : "";
  std::vector<Told> told = {
      {{"keep"}, law(R"("keep": "1/2")"), "a: Chance 1/2 that a hit sounds" + same, law(R"("keep": "1/3")"), "a: Chance 1/3 that a hit sounds" + same},
      {{"to", "span"}, law(R"("keep": "0/1", "to": "1/1", "span": [0, 6])"), "a: Chance 0/1 moving to 1/1 over bars 1 to 6 that a hit sounds" + same,
       law(R"("keep": "0/1", "to": "1/2", "span": [2, 6])"), "a: Chance 0/1 moving to 1/2 over bars 3 to 6 that a hit sounds" + same},
      {{"in"}, law(R"("keep": "1/2", "in": {"ref": "f"})"), "a: Chance 1/2 that a hit sounds, for the hits on f" + same, law(R"("keep": "1/2", "in": {"meter": "beat"})"), "a: Chance 1/2 that a hit sounds, for the hits on the start of each beat" + same},
      {{"loop"}, law(R"("keep": "1/2", "loop": {"bars": 1})"), "a: Chance 1/2 that a hit sounds; in a loop of 1 bar" + same, law(R"("keep": "1/2", "loop": {"bars": 2})"), "a: Chance 1/2 that a hit sounds; in a loop of 2 bars" + same},
      {{"voice"}, law(R"("voice": {"rim": 2, "body": 1})"), "a: Sound, by chance: rim (weight 2), body (weight 1)" + same, law(R"("voice": {"bell": 3})"), "a: Sound, by chance: bell (weight 3)" + same},
      {{"pitch"}, law(R"("pitch": "any")"), "a: Pitch, in steps, by chance: any step, each as likely as the others" + same, law(R"("pitch": {"-3": 1, "4": 0})"), "a: Pitch, in steps, by chance: -3 (weight 1), 4 (weight 0)" + same},
      {{"from", "then"}, law(R"("pitch": {"1": 5}, "from": {"ref": "f"})"), "a: Pitch, by place in the scale f, where 0 is its first step from step 0 up, by chance: 1 (weight 5)" + same,
       law(R"("pitch": "any", "from": {"ref": "g"}, "then": [{"at": 4, "from": {"ref": "f"}}])"), "a: Pitch, from the scale g, by chance: any step, each as likely as the others" + same + " / from bar 5: the scale f"},
      {{"origin", "thenFrom.origin"}, law(R"("pitch": "any", "from": {"ref": "g"}, "origin": "C4", "then": [{"at": 4, "from": {"ref": "f"}}, {"at": 5, "from": {"ref": "f"}, "origin": "Db4"}])"),
       "a: Pitch, from the scale g counted from C4, by chance: any step, each as likely as the others" + same + " / from bar 5: the scale f counted from C4 / from bar 6: the scale f counted from C#4",
       law(R"("pitch": "any", "origin": "A3", "then": [{"at": 4, "from": {"ref": "f"}}])"), "a: Pitch, in steps, by chance: any step, each as likely as the others" + same + " / from bar 5: the scale f counted from A3"},
      {{"weightsByPattern.where.origin"}, law(R"("pitch": {"where": [{"weight": 2, "in": {"ref": "f"}, "origin": "D4"}, {"weight": 3, "in": {"ref": "g"}}], "else": 1}, "from": {"ref": "g"})"),
       "a: Pitch, from the scale g, by chance: those in f counted from D4 (weight 2), those in g (weight 3), the others (weight 1)" + same,
       law(R"("pitch": {"where": [{"weight": 2, "in": {"ref": "f"}, "origin": "D4"}, {"weight": 3, "in": {"ref": "g"}}], "else": 1}, "origin": "C4")"),
       "a: Pitch, in steps, by chance: those in f counted from D4 (weight 2), those in g counted from C4 (weight 3), the others (weight 1)" + same},
      {{"weightsByPattern.where", "weightsByPattern.else", "weightsByPattern.where.weight", "weightsByPattern.where.in"},
       law(R"("pitch": {"where": [{"weight": 2, "in": {"ref": "f"}}], "else": 1}, "from": {"ref": "g"})"), "a: Pitch, from the scale g, by chance: those in f (weight 2), the others (weight 1)" + same,
       law(R"("pitch": {"else": 0, "where": [{"weight": 5, "in": {"euclid": [3, 8]}}, {"weight": 3, "in": {"ref": "g"}}]})"), "a: Pitch, in steps, by chance: those in (3 in 8, spread evenly) (weight 5), those in g (weight 3), the others (weight 0)" + same},
      {{"length"}, law(R"("length": {"1/4": 2, "1/2": 7})"), "a: Length, by chance: 1/4 (weight 2), 1/2 (weight 7)" + same, law(R"("length": {"1/8": 1})"), "a: Length, by chance: 1/8 (weight 1)" + same},
      {{"dynamic"}, law(R"("dynamic": {"mf": 2, "pp": 7})"), "a: Loudness, by chance: mf (weight 2), pp (weight 7)" + same, law(R"("dynamic": {"f": 1})"), "a: Loudness, by chance: f (weight 1)" + same},
  };
  if (passage)
    told.push_back({{"again", "again=repeat", "again=redraw", "like"}, law(R"("keep": "1/2")"), "a: Chance 1/2 that a hit sounds" + same,
                    R"({"law": {"lane": "a", "keep": "1/2", "again": "redraw", "like": "B"}})", "a: Chance 1/2 that a hit sounds; chosen anew each time the passage plays; chosen as in passage B"});
  for (Told& each : told)
    for (std::string& key : each.keys)
      if (key.find('.') == std::string::npos) key = (passage ? "passageLaw." : "law.") + key;
  told[0].keys.push_back(passage ? "passageLaw.lane" : "law.lane");
  return told;
}

TEST(CommandPage, EveryRuleHasItsWords) {
  const auto check = [](const std::string& spec, const std::string& words) {
    const Ran page = run("page", spec);
    ASSERT_EQ(page.code, 0) << spec << "\n" << page.err;
    EXPECT_EQ(rulesOn(page.out), words) << spec;
  };
  const auto both = [&](const std::string& statement, const std::string& words) {
    check(inPassage(statement), words);
    check(atRoot(statement), words);
  };
  for (const Told& each : patternsTold()) {
    both(play(each.before), plays(each.words));
    both(play(each.after), plays(each.others));
  }
  for (const Told& each : statementsTold()) {
    both(each.before, each.words);
    both(each.after, each.others);
  }
  for (const bool passage : {false, true})
    for (const Told& each : lawsTold(passage)) {
      check(passage ? inPassage(each.before) : atRoot(each.before), each.words);
      check(passage ? inPassage(each.after) : atRoot(each.after), each.others);
    }
}

// What is not a statement: a whole spec, and two texts in it that change places.
struct Changed {
  std::vector<std::string> keys;
  std::string before, after;
};

const std::string kWhole = R"({"schemaVersion": 9, "title": "A title", "comment": "A comment", "seed": 5, "meter": {"pulse": "1/4", "levels": [{"name": "bar", "pattern": {"residue": [4, [0]]}}, {"name": "beat", "pattern": {"residue": [2, [0]]}}]},
 "ensemble": {"lanes": {"a": {"pulse": "1/8", "stratum": "low", "comment": "Of a", "voices": ["rim", "bell"], "pitch": {"unit": "1/12 octave", "range": [-9, 9], "origin": "C4"}, "lengths": ["1/8", "1/4"], "dynamics": ["mf", "f"]}}},
 "patterns": {"f": {"euclid": [3, 8]}},
 "passages": {"A": {"meter": {"pulse": "1/8", "groups": [3, 5]}, "comment": "Of A", "statements": [{"play": {"lane": "a", "pattern": {"ref": "f"}}}]}, "B": {"statements": []}},
 "arrangement": [{"passage": "A", "bars": 2}, {"passage": "A", "pulses": 16, "of": "a"}, {"passage": "B", "length": "3/8"}, {"passage": "B", "bars": 4, "times": 1}],
 "grid": {"again": "repeat", "keep": {"a": ["1/2", null, null, null]}}})";

const std::vector<Changed>& wholesChanged() {
  static const std::vector<Changed> kChanged = {
      {{"document.title"}, R"("title": "A title")", R"("title": "Another")"},
      {{"document.comment"}, R"("comment": "A comment")", R"("comment": "Another")"},
      {{"document.seed"}, R"("seed": 5)", R"("seed": 6)"},
      {{"document.meter", "meter.pulse"}, R"("meter": {"pulse": "1/4", "levels")", R"("meter": {"pulse": "1/8", "levels")"},
      {{"meter.levels", "meterLevel.pattern"}, R"("levels": [{"name": "bar", "pattern": {"residue": [4, [0]]}})", R"("levels": [{"name": "bar", "pattern": {"residue": [6, [0]]}})"},
      {{"meterLevel.name"}, R"("name": "beat")", R"("name": "step")"},
      {{"passage.meter", "meter.groups"}, R"("groups": [3, 5])", R"("groups": [5, 3])"},
      {{"document.ensemble", "document.ensemble.lanes", "lane.pulse"}, R"("ensemble": {"lanes": {"a": {"pulse": "1/8")", R"("ensemble": {"lanes": {"a": {"pulse": "1/16")"},
      {{"lane.stratum", "lane.stratum=low", "lane.stratum=mid"}, R"("stratum": "low")", R"("stratum": "mid")"},
      {{"lane.stratum=high"}, R"("stratum": "low")", R"("stratum": "high")"},
      {{"lane.comment"}, R"("comment": "Of a")", R"("comment": "Another")"},
      {{"lane.voices"}, R"("voices": ["rim", "bell"])", R"("voices": ["bell", "rim"])"},
      {{"lane.pitch", "tuning.unit"}, R"("pitch": {"unit": "1/12 octave")", R"("pitch": {"unit": "1/24 octave")"},
      {{"tuning.range"}, R"("range": [-9, 9])", R"("range": [-9, 8])"},
      {{"tuning.origin"}, R"("origin": "C4")", R"("origin": "D4")"},
      {{"lane.lengths"}, R"("lengths": ["1/8", "1/4"])", R"("lengths": ["1/4", "1/8"])"},
      {{"lane.dynamics"}, R"("dynamics": ["mf", "f"])", R"("dynamics": ["f", "mf"])"},
      {{"document.patterns"}, R"("patterns": {"f": {"euclid": [3, 8]}})", R"("patterns": {"f": {"euclid": [5, 8]}})"},
      {{"document.passages", "passage.statements"}, R"("statements": [{"play")", R"("statements": [{"law": {"lane": "a", "voice": {"rim": 1}, "again": "repeat"}}, {"play")"},
      {{"passage.comment"}, R"("comment": "Of A")", R"("comment": "Another")"},
      {{"document.arrangement", "entry.passage"}, R"("arrangement": [{"passage": "A", "bars": 2})", R"("arrangement": [{"passage": "B", "bars": 2})"},
      {{"entry.bars"}, R"("bars": 2)", R"("bars": 3)"},
      {{"entry.pulses"}, R"("pulses": 16)", R"("pulses": 24)"},
      {{"entry.of"}, R"("pulses": 16, "of": "a"})", R"("bars": 5})"},  // there is one lane; that the count is of it is in the lengths
      {{"entry.length"}, R"("length": "3/8")", R"("length": "5/8")"},
      {{"entry.times"}, R"("times": 1}],
 "grid": {"again": "repeat", "keep": {"a": ["1/2")", R"("times": 2}],
 "grid": {"again": "repeat", "keep": {"a": [null, "1/2")"},
      {{"document.grid", "grid.keep"}, R"("grid": {"again": "repeat", "keep": {"a": ["1/2")", R"("grid": {"again": "repeat", "keep": {"a": [["1/2", "1/1"])"},
      {{"grid.again", "grid.again=repeat", "grid.again=redraw"}, R"("again": "repeat")", R"("again": "redraw")"},
  };
  return kChanged;
}

TEST(CommandPage, EveryPartOfASpecIsTold) {
  const Ran whole = run("page", kWhole);
  ASSERT_EQ(whole.code, 0) << whole.err;
  for (const Changed& each : wholesChanged()) {
    const std::size_t at = kWhole.find(each.before);
    ASSERT_NE(at, std::string::npos) << each.before;
    const Ran other = run("page", kWhole.substr(0, at) + each.after + kWhole.substr(at + each.before.size()));
    ASSERT_EQ(other.code, 0) << each.after << other.err;
    EXPECT_NE(wordsOn(other.out), wordsOn(whole.out)) << each.after;
  }
}

// Every key that the schema allows in the newest version, as "break.every", with the values of a key that has a few as
// "break.type=break". The names of versions are left out, and so is what is reserved.
class KeysOfTheSchema {
 public:
  explicit KeysOfTheSchema(const groovespec::json::Value& schema) : definitions_(*groovespec::testing::member(schema, "$defs")) {
    int newest = 0;
    for (const auto& m : definitions_.members)
      if (m.key.compare(0, 8, "document") == 0) newest = std::max(newest, std::atoi(m.key.c_str() + 8));
    walk(*groovespec::testing::member(definitions_, "document" + std::to_string(newest)), "document");
  }
  std::set<std::string> all;

 private:
  using Value = groovespec::json::Value;
  static std::string plain(const std::string& name) { return name.substr(0, std::min(name.find_first_of("0123456789"), name.size())); }
  static std::string referred(const Value& v) {
    const Value* ref = groovespec::testing::member(v, "$ref");
    return ref ? ref->text.substr(ref->text.rfind('/') + 1) : "";
  }
  void walk(const Value& v, const std::string& name) {
    for (const Value& item : v.items) walk(item, name);
    if (const std::string to = referred(v); !to.empty() && seen_.insert(to).second) walk(*groovespec::testing::member(definitions_, to), plain(to));
    for (const auto& m : v.members) {
      if (m.key == "properties") {
        for (const auto& p : m.value.members) {
          if (p.value.type == Value::Type::Bool || referred(p.value) == "reserved") continue;
          const std::string key = name + "." + p.key;
          all.insert(key);
          if (const Value* values = groovespec::testing::member(p.value, "enum"))
            for (const Value& each : values->items) all.insert(key + "=" + each.text);
          if (const Value* value = groovespec::testing::member(p.value, "const")) all.insert(key + "=" + value->text);
          walk(p.value, key);
        }
      } else if (m.key != "not" && m.key != "contains") {
        walk(m.value, name);
      }
    }
  }
  const Value& definitions_;
  std::set<std::string> seen_;
};

// A key that the language gains has no words until a row above says what they are.
TEST(CommandPage, NoKeyOfTheLanguageIsLeftOut) {
  std::ifstream file(std::string(GROOVESPEC_SOURCE_DIR) + "/schema/groove-spec.schema.json", std::ios::binary);
  const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
  const auto parsed = groovespec::json::parse(text);
  std::set<std::string> keys = KeysOfTheSchema(std::get<groovespec::json::Value>(parsed)).all;
  std::set<std::string> told;
  const auto tell = [&](const std::vector<std::string>& which, const std::string& texts) {
    for (const std::string& key : which) {
      const std::size_t value = key.find('='), last = key.rfind('.', value);
      const std::string word = value == std::string::npos ? "\"" + key.substr(last + 1) + "\":" : "\"" + key.substr(value + 1) + "\"";
      EXPECT_NE(texts.find(word), std::string::npos) << "the row of " << key << " has none";
      told.insert(key);
    }
  };
  for (const auto& rows : {patternsTold(), statementsTold(), lawsTold(false), lawsTold(true)})
    for (const Told& each : rows) tell(each.keys, each.before + each.after);
  for (const Changed& each : wholesChanged()) tell(each.keys, each.keys[0].compare(0, 13, "document.pass") == 0 || each.keys[0] == "passage.meter" ? kWhole : each.before + each.after);
  // Each kind of statement, at the root and in a passage, is one that EveryRuleHasItsWords has in both.
  for (const char* kind : {"play", "voice", "pitch", "process", "law", "length", "dynamic"})
    for (const char* where : {"statement.", "passageStatement."}) told.insert(std::string(where) + kind);
  told.insert("document.statements");
  // A kind of process that is reserved is refused, and has no page.
  for (auto key = keys.begin(); key != keys.end();) {
    const std::string type = key->compare(0, 13, "process.type=") == 0 ? key->substr(13) : "";
    const auto read = groovespec::read(atRoot(R"({"process": {"type": ")" + type + R"(", "lane": "a"}})"));
    const auto* problems = std::get_if<std::vector<groovespec::Problem>>(&read);
    const bool reserved = !type.empty() && problems && problems->at(0).kind == groovespec::Problem::Kind::Unsupported;
    key = reserved ? keys.erase(key) : std::next(key);
  }
  EXPECT_GT(keys.size(), 100u);
  for (const std::string& key : keys) EXPECT_EQ(told.count(key), 1u) << key << " has no row";
  for (const std::string& key : told) EXPECT_EQ(keys.count(key), 1u) << key << " is not in the schema";
}

// Every number and name of a value, as the page would write them, but for the lane, which is a heading.
void saidBy(const groovespec::json::Value& v, const std::string& key, std::vector<std::string>& out) {
  using Type = groovespec::json::Value::Type;
  if (key == "lane" || key == "lanes" || key == "type" || key == "again") return;
  if (key == "origin") {  // the page gives a note the one name that results do, here without its sharp, as tokensOf has it
    const auto doc = groovespec::read(R"({"schemaVersion": 6, "ensemble": {"lanes": {"a": {"pulse": "1/4", "pitch": {"unit": "1/12 octave", "origin": ")" + v.text +
                                      R"(", "range": [0, 0]}}}}, "statements": [{"play": {"lane": "a", "pattern": {"euclid": [1, 1]}}}]})");
    const std::string name = groovespec::noteName(*std::get<groovespec::Document>(doc).lanes.at(0).tuning->origin);
    out.push_back(name.size() == 3 ? name.substr(2) : name);
    return;
  }
  if (v.type == Type::Integer) out.push_back(std::to_string(key == "at" ? v.integer + 1 : v.integer));
  if (v.type == Type::String && v.text != "wrap" && v.text != "drop") {
    const std::size_t slash = v.text.find('/');
    if (slash == std::string::npos) {
      out.push_back(v.text);
    } else {
      const std::int64_t num = std::stoll(v.text), den = std::stoll(v.text.substr(slash + 1)), by = std::gcd(num, den);
      out.push_back(std::to_string(num / by) + "/" + std::to_string(den / by));
    }
  }
  for (std::size_t i = 0; i < v.items.size(); ++i) {
    if (key == "span") out.push_back(std::to_string(v.items[i].integer + (i == 0 ? 1 : 0)));
    else saidBy(v.items[i], "", out);
  }
  for (const auto& m : v.members) {
    // Keys that are a spec's own: the moduli changed, and what a law weighs, but for the word else.
    if (key != "" && (key == "changes" || key == "voice" || key == "pitch" || key == "length" || key == "dynamic") && m.key != "else" && m.value.type == Type::Integer) {
      groovespec::json::Value name;
      name.type = Type::String;
      name.text = m.key;
      saidBy(name, "", out);
      saidBy(m.value, "", out);
    } else if (m.key == "moduli") {
      saidBy(m.value.items.at(0), "", out);
      saidBy(m.value.items.at(1), "changes", out);
    } else {
      saidBy(m.value, m.key, out);
    }
  }
}

// The words and numbers of a text, each once.
std::set<std::string> tokensOf(const std::string& text) {
  std::set<std::string> out;
  // The words for count 0 of every 1.
  if (text.find("every pulse") != std::string::npos || text.find("every count") != std::string::npos) out = {"0", "1"};
  std::string token;
  for (const char c : text + " ") {
    if (std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '/' || c == '-' || static_cast<unsigned char>(c) > 0x7f) {
      token += c;
    } else if (!token.empty()) {
      out.insert(token);
      token.clear();
    }
  }
  return out;
}

// Whatever a statement holds stands on the page beside each lane it is about, for every case that performs.
TEST(CommandPage, NothingAStatementSaysIsLeftOut) {
  using groovespec::testing::member;
  std::size_t checked = 0;
  for (const auto& c : cases()) {
    const auto parsed = groovespec::json::parse(c.text);
    const auto& spec = std::get<groovespec::json::Value>(parsed);
    const Page page(run("page", c.text).out);
    const auto blocks = page.of("passage", page.id("passages"));
    std::vector<const groovespec::json::Value*> holders;
    if (const auto* passages = member(spec, "passages")) {
      for (const auto& m : passages->members) holders.push_back(&m.value);
    } else {
      holders.push_back(&spec);
    }
    ASSERT_EQ(blocks.size(), holders.size()) << c.name;
    for (std::size_t i = 0; i < holders.size(); ++i) {
      std::map<std::string, std::vector<const Element*>> rules;
      for (const Element* lane : page.of("lane", blocks[i])) rules[page.of("name", lane).at(0)->text] = page.of("rule", lane);
      std::map<std::string, std::size_t> next;
      for (const auto& statement : member(*holders[i], "statements")->items) {
        const auto& body = statement.members.at(0).value;
        std::vector<std::string> lanes, said;
        if (const auto* lane = member(body, "lane")) lanes.push_back(lane->text);
        if (const auto* several = member(body, "lanes"))
          for (const auto& each : several->items) lanes.push_back(each.text);
        saidBy(body, "", said);
        for (const std::string& lane : lanes) {
          ASSERT_LT(next[lane], rules[lane].size()) << c.name << ", " << lane;
          const std::string& text = rules[lane][next[lane]++]->text;
          const std::set<std::string> tokens = tokensOf(text);
          for (std::string each : said) {
            // A shift says its direction in a word, and one to nowhere says so.
            if (text.compare(0, 6, "Shifts") == 0 && each[0] == '-') each = each.substr(1);
            if (text.compare(0, 11, "Shifts back") == 0 && each == "0") continue;
            // One bar is said once, by its own number.
            if (text.find("over bar ") != std::string::npos) continue;
            EXPECT_EQ(tokens.count(each), 1u) << c.name << ", " << lane << ": no " << each << " in " << text;
            ++checked;
          }
        }
      }
      for (const auto& [lane, its] : rules) EXPECT_EQ(next[lane], its.size()) << c.name << ", " << lane;
    }
    if (const auto* patterns = member(spec, "patterns")) {
      if (patterns->members.empty()) continue;
      const auto rows = page.of("tr", page.of("tbody", page.id("patterns")).at(0));
      ASSERT_EQ(rows.size(), patterns->members.size()) << c.name;
      for (std::size_t i = 0; i < rows.size(); ++i) {
        EXPECT_EQ(page.of("th", rows[i]).at(0)->text, patterns->members[i].key) << c.name;
        std::vector<std::string> said;
        saidBy(patterns->members[i].value, "", said);
        const std::set<std::string> tokens = tokensOf(page.of("td", rows[i]).at(0)->text);
        for (const std::string& each : said) EXPECT_EQ(tokens.count(each), 1u) << c.name << ": no " << each;
      }
    }
  }
  EXPECT_GT(checked, 5000u);
}


// The numbers in "Entries 1, 3 to 5 and 9".
std::vector<std::size_t> numbersIn(const std::string& text) {
  std::vector<std::size_t> out;
  bool through = false;
  std::istringstream words(text);
  for (std::string word; words >> word;) {
    if (word == "to") through = true;
    if (!std::isdigit(static_cast<unsigned char>(word[0]))) continue;
    const std::size_t n = std::stoul(word);
    if (through)
      for (std::size_t each = out.back() + 1; each < n; ++each) out.push_back(each);
    through = false;
    out.push_back(n);
  }
  return out;
}

struct Box {
  std::int64_t x, y, width, height;
};

// The marks of a kind in a drawing, by where they start.
std::map<std::int64_t, Box> marksOf(const Page& page, const Element* svg, const char* kind) {
  std::map<std::int64_t, Box> out;
  for (const Element* path : page.of(kind, svg)) {
    std::istringstream d(path->attributes.at("d"));
    for (char m = 0; d >> m;) {
      Box b{};
      char h = 0, v = 0, back = 0, minus = 0, z = 0;
      std::int64_t again = 0;
      d >> b.x >> b.y >> h >> b.width >> v >> b.height >> back >> minus >> again >> z;
      EXPECT_TRUE(d && m == 'M' && h == 'h' && v == 'v' && back == 'h' && minus == '-' && again == b.width && z == 'z') << path->attributes.at("d");
      EXPECT_TRUE(out.emplace(b.x, b).second) << "two marks in one place";
    }
  }
  return out;
}

// The lane with nothing to silence its hits.
PerformedLane unsilenced(PerformedLane lane) {
  std::vector<groovespec::PerformedLaw> laws;
  for (const auto& law : lane.laws)
    if (law.kind != groovespec::Law::Kind::Keep) laws.push_back(law);
  lane.laws = laws;
  lane.breaks.clear();
  lane.changes.clear();
  for (auto& each : lane.then) each.lane = unsilenced(each.lane);
  return lane;
}

// A row of bars on the page, for every time it comes.
struct Stretch {
  std::int64_t from, units, across, times;
  std::map<std::string, const Element*> drawings;  // by lane
};

std::vector<Stretch> stretchesOf(const Page& page, const Element* playing) {
  std::vector<Stretch> out;
  std::int64_t next = 0;
  for (const Element* e : page.of("stretch", playing)) {
    Stretch s{next, 0, 0, 1, {}};
    for (const Element* count : page.of("span", page.of("counts", e).at(0))) {
      ++s.across;
      if (count->text.empty()) continue;
      const std::vector<std::size_t> n = numbersIn(count->text);
      EXPECT_EQ(n, std::vector<std::size_t>{static_cast<std::size_t>(next + s.units + 1)});
      ++s.units;
    }
    if (const auto times = page.of("times", e); !times.empty()) {
      const std::vector<std::size_t> n = numbersIn(times[0]->text.substr(0, times[0]->text.find(',')) + times[0]->text.substr(times[0]->text.rfind(' ')));
      s.times = static_cast<std::int64_t>(n.at(0));
      EXPECT_EQ(static_cast<std::int64_t>(n.at(1)), next + s.times * s.units);
    }
    for (const Element* row : page.of("row", e)) {
      const auto svg = page.of("svg", row);
      if (svg.empty()) continue;
      const auto name = page.of("name", row), of = page.of("of", row);
      EXPECT_TRUE(s.drawings.emplace((name.empty() ? of : name).at(0)->text, svg[0]).second);
    }
    next += s.times * s.units;
    out.push_back(std::move(s));
  }
  return out;
}

struct Looked {
  std::size_t sounding = 0, silent = 0;
};

using Wide = long double;

// Whether what is drawn of a lane is what sounds, as far as `end` of its pulses, and all of it.
void expectDrawn(const std::string& where, const Page& page, const std::vector<Stretch>& stretches, const PerformedLane& lane, const std::optional<groovespec::EvaluatedMeter>& meter,
                 std::int64_t playing, const groovespec::PerformedLaw* law, Wide units, Looked& looked) {
  const PerformedLane whole = unsilenced(lane);
  const Wide unit = meter ? Wide(meter->pulse.num) / Wide(meter->pulse.den) * Wide(meter->bar) : Wide(1);
  const Wide pulse = Wide(lane.pulse.num) / Wide(lane.pulse.den) / unit;  // in units
  std::map<std::pair<int, int>, std::int64_t> heights;                    // by accent, the weakest first, and loudness
  std::map<std::int64_t, std::int64_t, std::greater<>> middles;           // by step, twice over
  for (const Stretch& s : stretches) {
    const Element* svg = s.drawings.at(lane.name);
    std::int64_t left = 0, top = 0, width = 0, height = 0;
    std::istringstream box(svg->attributes.at("viewBox"));
    box >> left >> top >> width >> height;
    const auto on = marksOf(page, svg, "on"), off = marksOf(page, svg, "off");
    const Wide wide = Wide(width) / Wide(s.across);  // of a unit
    for (std::int64_t time = 0; time < s.times; ++time) {
      const Wide from = Wide(s.from + time * s.units), to = std::min(from + Wide(s.units), units);
      std::size_t sounding = 0, silent = 0;
      for (auto p = static_cast<std::int64_t>(std::ceil(from / pulse - 1e-9L)); Wide(p) * pulse < to - 1e-9L; ++p) {
        const auto heard = groovespec::heard(lane, p, playing, law);
        const auto hit = heard ? groovespec::hitAt(lane, p, playing, law) : groovespec::hitAt(whole, p, playing);
        const Wide at = (Wide(p) * pulse - from) * wide;
        const auto& marks = heard ? on : off;
        const auto found = marks.lower_bound(static_cast<std::int64_t>(std::ceil(at - 1.001L)));
        const bool there = found != marks.end() && Wide(found->first) < at + 0.001L;
        ASSERT_EQ(there, hit.has_value()) << where << ", " << lane.name << ", pulse " << p << (heard ? ", heard" : ", not heard");
        if (!hit) continue;
        ++(heard ? sounding : silent);
        const Box& b = found->second;
        EXPECT_TRUE(b.y >= 0 && b.width > 0 && b.height > 0 && b.y + b.height <= height && b.x + b.width <= width) << where << ", " << lane.name << ", pulse " << p;
        const std::pair<int, int> loudness{hit->level == 0 ? 0 : 4 - std::min(3, static_cast<int>(hit->level)), hit->dynamic ? static_cast<int>(*hit->dynamic) : 0};
        EXPECT_EQ(heights.emplace(loudness, b.height).first->second, b.height) << where;
        if (lane.unit) {
          EXPECT_LE(std::abs(middles.emplace(hit->step, 2 * b.y + b.height).first->second - 2 * b.y - b.height), 1) << where;
          if (!hit->length) continue;
          // As long as the note, or until the next that sounds, for a silent one any next, or the end of the row, with a gap of a tenth of a pulse.
          Wide lasts = Wide(hit->length->num) / Wide(hit->length->den) / unit / pulse;
          std::int64_t next = p + 1;
          const auto ends = [&](std::int64_t q) { return heard ? groovespec::heard(lane, q, playing, law).has_value() : groovespec::hitAt(whole, q, playing).has_value(); };
          while (Wide(next) < Wide(p) + lasts && Wide(next) * pulse < to - 1e-9L && !ends(next)) ++next;
          lasts = std::min(lasts, Wide(next - p));
          const Wide is = Wide(b.width) / wide / pulse;
          EXPECT_TRUE(is <= lasts && (is > lasts - 0.21L || b.x + b.width == width || b.width == 1)) << where << ", " << lane.name << ", pulse " << p << " is " << static_cast<double>(is) << " long and not " << static_cast<double>(lasts);
        } else {
          EXPECT_EQ(b.y + b.height, 110 * (lane.voices.empty() ? 1 : hit->voice + 1)) << where << ", " << lane.name << ", pulse " << p;
        }
      }
      // And nothing else is. A shorter entry under a longer one's drawing ends before it.
      if (to == from + Wide(s.units)) { EXPECT_EQ(on.size() + off.size(), sounding + silent) << where << ", " << lane.name; }
      if (to == from + Wide(s.units)) {
        const std::string told = ": " + std::to_string(sounding) + (sounding == 1 ? " hit sounds" : " hits sound") + (silent == 0 ? "" : ", " + std::to_string(silent) + (silent == 1 ? " is left out" : " are left out"));
        const std::string& label = svg->attributes.at("aria-label");
        EXPECT_EQ(label.substr(label.rfind(": ")), told) << where;
      }
      looked.sounding += sounding;
      looked.silent += silent;
    }
  }
  for (const auto& a : heights)
    for (const auto& b : heights) {
      if (a.first.first == b.first.first && a.first.second < b.first.second) { EXPECT_LT(a.second, b.second) << where << ": a louder hit is no taller"; }
      if (a.first.second == b.first.second && a.first.first < b.first.first) { EXPECT_LT(a.second, b.second) << where << ": an accented hit is no taller"; }
    }
  std::int64_t above = -1000;
  for (const auto& [step, middle] : middles) {
    EXPECT_GT(middle, above + 1) << where << ": step " << step << " is no lower";
    above = middle;
  }
}

Wide unitsOf(const groovespec::PlacedPassage& entry, const std::optional<groovespec::EvaluatedMeter>& meter) {
  const Wide unit = meter ? Wide(meter->pulse.num) / Wide(meter->pulse.den) * Wide(meter->bar) : Wide(1);
  return Wide(entry.length.num) / Wide(entry.length.den) / unit;
}

// Reads every drawing of a page back, and gives how many marks of each kind it found.
Looked expectHitsAsHeard(const std::string& name, const std::string& spec) {
  Looked looked;
  const Performance p = std::get<Performance>(groovespec::perform(spec));
  const Page page(run("page", spec).out);
  const auto blocks = page.of("passage", page.id("passages"));
  if (p.passages.empty()) {
    EXPECT_EQ(blocks.size(), 1u) << name;
    const auto playings = page.of("playing", blocks.at(0));
    EXPECT_EQ(playings.size(), p.lanes.empty() ? 0u : 1u) << name;
    for (const Element* playing : playings)
      for (const PerformedLane& lane : p.lanes) expectDrawn(name, page, stretchesOf(page, playing), lane, p.meter, 0, nullptr, 1e18L, looked);
    return looked;
  }
  for (std::size_t i = 0; i < p.passages.size(); ++i) {
    const auto& passage = p.passages[i];
    std::set<std::size_t> met;
    for (const Element* playing : page.of("playing", blocks.at(i))) {
      const auto stretches = stretchesOf(page, playing);
      const auto titles = page.of("entries", playing);
      if (titles.empty()) {
        for (const PerformedLane& lane : passage.lanes) expectDrawn(name, page, stretches, lane, passage.meter, 0, nullptr, 1e18L, looked);
        continue;
      }
      EXPECT_EQ(titles.size(), 1u) << name;
      for (const std::size_t number : numbersIn(titles[0]->text)) {
        const auto& entry = p.arrangement.at(number - 1);
        EXPECT_EQ(entry.passage, passage.name) << name;
        EXPECT_TRUE(met.insert(number).second) << name;
        for (const PerformedLane& lane : passage.lanes)
          expectDrawn(name + ", entry " + std::to_string(number), page, stretches, lane, passage.meter, entry.playing, groovespec::lawOf(entry, lane.name), unitsOf(entry, passage.meter), looked);
      }
    }
    // An entry has its place under its passage once, or the page says that it is not drawn.
    for (const Element* out : page.of("left-out", blocks.at(i)))
      if (out->text.compare(0, 3, "Of ") != 0) {
        for (const std::size_t number : numbersIn(out->text.substr(0, out->text.find(" not drawn")))) EXPECT_TRUE(met.insert(number).second) << name;
      }
    for (std::size_t e = 0; e < p.arrangement.size(); ++e) EXPECT_EQ(met.count(e + 1) != 0, p.arrangement[e].passage == passage.name) << name << ", entry " << e + 1;
  }
  return looked;
}

TEST(CommandPage, TheHitsAreThoseThatAreHeard) {
  std::size_t sounding = 0, silent = 0;
  for (const auto& c : cases()) {
    const Looked looked = expectHitsAsHeard(c.name, c.text);
    sounding += looked.sounding;
    silent += looked.silent;
  }
  // Pulses and steps that whole numbers of a fair size cannot place exactly.
  const Looked odd = expectHitsAsHeard("odd", R"({"schemaVersion": 7, "seed": 1, "meter": "4/4", "ensemble": {"lanes": {
     "a": {"pulse": "1000/100003", "lengths": ["1/50"]}, "b": {"pulse": "1/8", "pitch": {"unit": "1/12 octave", "range": [-40000, 30000]}, "lengths": ["1/3", "1/8"]}}},
   "statements": [{"play": {"lane": "a", "pattern": {"euclid": [7, 9]}}}, {"play": {"lane": "b", "pattern": {"euclid": [5, 8]}}}, {"law": {"lane": "a", "keep": "1/2"}},
     {"pitch": {"lane": "b", "cycle": [-40000, 0, 17, 30000]}}, {"length": {"lane": "b", "cycle": ["1/3", "1/8", "1/8"]}}]})");
  EXPECT_GT(odd.sounding, 500u);
  EXPECT_GT(sounding, 20000u);
  EXPECT_GT(silent, 1000u);
}

// The entries of each drawing of passage A, and the notes beside them.
std::vector<std::string> playingsOn(const std::string& spec) {
  const Page page(run("page", spec).out);
  std::vector<std::string> out;
  for (const Element* playing : page.of("playing", page.of("passage", page.id("passages")).at(0))) {
    std::string its;
    for (const Element* e : page.of("entries", playing)) its += e->text;
    for (const Element* e : page.of("note", page.of("heads", playing).at(0))) its += " | " + e->text;
    for (const Element* e : page.of("times", playing)) its += " | " + e->text;
    out.push_back(its);
  }
  for (const Element* e : page.of("left-out", page.of("passage", page.id("passages")).at(0))) out.push_back(e->text);
  return out;
}

TEST(CommandPage, PlayingsThatSoundAlikeAreDrawnOnce) {
  using Said = std::vector<std::string>;
  const auto spec = [](const std::string& statements, const std::string& arrangement, const std::string& rest = "") {
    return R"({"schemaVersion": 7, "seed": 3, "meter": "4/4", "ensemble": {"lanes": {"a": {"pulse": "1/8"}}}, "passages": {"A": {"statements": [{"play": {"lane": "a", "pattern": {"euclid": [8, 8]}}})" + statements +
           R"(]}, "B": {"statements": []}}, "arrangement": [)" + arrangement + "]" + rest + "}";
  };
  const auto bars = [](std::vector<int> each) {
    std::string out;
    for (const int n : each) out += (out.empty() ? "" : ", ") + (n == 0 ? std::string(R"({"passage": "B", "bars": 1})") : R"({"passage": "A", "bars": )" + std::to_string(n) + "}");
    return out;
  };
  const std::string again = R"(, {"law": {"lane": "a", "keep": "1/2", "again": ")";
  // Without a law, or with one that repeats, every playing is the start of the longest.
  EXPECT_EQ(playingsOn(spec("", bars({2, 0, 4, 2, 1}))), (Said{"Entries 1 and 3 to 5 | Entry 5 ends after 1 bar. | Entries 1 and 4 end after 2 bars."}));
  EXPECT_EQ(playingsOn(spec("", bars({2, 2, 2, 2, 0, 2}))), (Said{"Entries 1 to 4 and 6"}));
  EXPECT_EQ(playingsOn(spec(again + "repeat\"}}", bars({4, 2}))), (Said{"Entries 1 and 2 | Entry 2 ends after 2 bars."}));
  // A law that redraws makes each its own, in the order they first come.
  EXPECT_EQ(playingsOn(spec(again + "redraw\"}}", bars({2, 4, 2}))), (Said{"Entry 1", "Entry 2", "Entry 3"}));
  // But for those that come out the same, whatever their laws.
  EXPECT_EQ(playingsOn(spec(R"(, {"law": {"lane": "a", "keep": "1/1", "again": "redraw"}})", bars({2, 4, 2}))), (Said{"Entries 1 to 3 | Entries 1 and 3 end after 2 bars."}));
  EXPECT_EQ(playingsOn(spec("", bars({2, 1, 1, 2}), R"(, "grid": {"again": "redraw", "keep": {"a": [null, "1/1", "0/1", "0/1"]}})")), (Said{"Entries 1 and 2 | Entry 2 ends after 1 bar.", "Entries 3 and 4 | Entry 3 ends after 1 bar."}));
  // An entry that ends within a bar says so.
  EXPECT_EQ(playingsOn(spec("", R"({"passage": "A", "bars": 2}, {"passage": "A", "pulses": 9, "of": "a"}, {"passage": "A", "pulses": 17, "of": "a"})")),
            (Said{"Entries 1 to 3 | Entry 1 ends after 2 bars. | Entry 2 ends within bar 2. | The last bar is cut short."}));
  // Rows that are the same are drawn once.
  EXPECT_EQ(playingsOn(spec("", bars({24}))), (Said{"Entry 1 | 3 times, to bar 24"}));
  EXPECT_EQ(playingsOn(spec("", bars({19}))), (Said{"Entry 1 | 2 times, to bar 16"}));
}

TEST(CommandPage, WhatNoEntryPlaysIsDrawnAsItStarts) {
  const auto spec = [](const std::string& statements) {
    return R"({"schemaVersion": 7, "seed": 3, "meter": "4/4", "ensemble": {"lanes": {"a": {"pulse": "1/8"}, "b": {"pulse": "1/16"}}}, "statements": [)" + statements + "]}";
  };
  const std::string a = R"({"play": {"lane": "a", "pattern": {"euclid": [3, 12]}}})", b = R"(, {"play": {"lane": "b", "pattern": {"euclid": [3, 8]}}})";
  EXPECT_EQ(playingsOn(spec(a + b)), std::vector<std::string>{" | After 3 bars it comes round again."});
  EXPECT_EQ(playingsOn(spec(a + b + R"(, {"process": {"type": "break", "lanes": ["b"], "every": {"bars": 4}, "length": {"bars": 1}}})")), std::vector<std::string>{" | After 12 bars it comes round again."});
  EXPECT_EQ(playingsOn(spec(a + b + R"(, {"law": {"lane": "a", "keep": "1/2"}})")), std::vector<std::string>{" | The first 16 bars."});
  const Page page(run("page", R"({"schemaVersion": 2, "ensemble": {"lanes": {"a": {"pulse": "1/4"}}}, "passages": {"A": {"statements": [{"play": {"lane": "a", "pattern": {"euclid": [1, 4]}}}]}, "B": {"statements": []}},
    "arrangement": [{"passage": "B", "pulses": 4, "of": "a"}]})").out);
  EXPECT_NE(page.of("passage", page.id("passages")).at(0)->text.find("No entry plays this passage."), std::string::npos);
  EXPECT_EQ(page.of("on", page.of("passage", page.id("passages")).at(0)).size(), 1u);
}

// A piece too long for a page has a page of a bounded size, which says what is not on it.
TEST(CommandPage, ALongPieceIsDrawnAsFarAsAPageHolds) {
  const auto spec = [](const std::string& arrangement) {
    return R"({"schemaVersion": 7, "seed": 3, "meter": "4/4", "ensemble": {"lanes": {"a": {"pulse": "1/16"}, "b": {"pulse": "1/16"}}}, "passages": {"A": {"statements": [
      {"play": {"lane": "a", "pattern": {"euclid": [16, 16]}}}, {"law": {"lane": "a", "keep": "1/2", "again": "redraw"}}, {"play": {"lane": "b", "pattern": {"euclid": [5, 16]}}}]}}, "arrangement": [)" + arrangement + "]}";
  };
  const std::string why = " not drawn, to keep the page small. groovespec show prints any bars that it is asked for.";
  const std::string one = spec(R"({"passage": "A", "bars": 1000000000})");
  EXPECT_LT(run("page", one).out.size(), 4000000u);
  EXPECT_EQ(playingsOn(one).at(1), "Of entry 1, bars 1986 to 1000000000 are" + why);
  EXPECT_GT(expectHitsAsHeard("one", one).sounding, 25000u);
  const std::string two = spec(R"({"passage": "A", "bars": 1000}, {"passage": "A", "bars": 1500}, {"passage": "A", "bars": 7}, {"passage": "A", "bars": 7})");
  EXPECT_EQ(playingsOn(two), (std::vector<std::string>{"Entry 1", "Entry 2", "Of entry 2, bars 986 to 1500 are" + why, "Entries 3 and 4 are" + why}));
  expectHitsAsHeard("two", two);
}

}  // namespace
