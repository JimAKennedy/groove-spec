// SPDX-License-Identifier: Apache-2.0
//
// `groovespec page`: a spec laid out as one web page.
#include <gtest/gtest.h>

#include <groovespec/document.h>
#include <groovespec/perform.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include "cases.h"
#include "command.h"

namespace {

using groovespec::Document;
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
  const std::set<std::string> kTags = {"html", "head", "meta", "title", "style", "body", "main", "section", "header", "h1", "h2", "h3", "p", "div", "span", "b", "i",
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
  for (const std::string& text : {std::string("<script>alert(1)</script>"), std::string("</title></style><img src=x onerror=y>"),
                                  std::string("'&amp; &lt; -->]]>"), std::string("\u201cna\u00efve\u201d \U0001F941")}) {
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
  EXPECT_EQ(Page(run("page", spec("a\\u0000b")).out).of("h1")[0]->text, "a\uFFFDb");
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
            "meter counted in 1/8: bar on 0 of every 7, beat on cells of 2 + 2 + 3 · goes round for ever");
  EXPECT_EQ(facts(R"({"pulse": "1/4", "levels": [{"name": "bar", "pattern": {"residue": [5, [0]]}}, {"name": "odd", "pattern": {"euclid": [2, 5]}}]})", loops),
            "meter counted in 1/4: bar on 0 of every 5, odd on 2 in 5, spread evenly · goes round for ever");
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
    EXPECT_NE(section->text.find(d.grid->again == groovespec::Law::Again::Redraw ? "drawn anew each time" : "the same each time"), std::string::npos) << c.name;
    const auto heads = page.of("tr", page.of("thead", section).at(0));
    EXPECT_EQ(page.of("th", heads.at(0)).size(), d.arrangement.size() + 1) << c.name;
    const auto rows = page.of("tr", page.of("tbody", section).at(0));
    ASSERT_EQ(rows.size(), d.grid->rows.size()) << c.name;
    for (std::size_t r = 0; r < rows.size(); ++r) {
      const groovespec::Grid::Row& row = d.grid->rows[r];
      EXPECT_EQ(page.of("th", rows[r]).at(0)->text, row.lane) << c.name;
      const auto cells = page.of("td", rows[r]);
      ASSERT_EQ(cells.size(), row.cells.size()) << c.name;
      for (std::size_t e = 0; e < cells.size(); ++e) {
        const groovespec::Passage& passage = *std::find_if(d.passages.begin(), d.passages.end(), [&](const auto& p) { return p.name == d.arrangement[e].passage; });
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

}  // namespace
