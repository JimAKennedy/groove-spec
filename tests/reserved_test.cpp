// SPDX-License-Identifier: Apache-2.0
//
// Every construct the design reserves is reported as unsupported, by name, and
// never as malformed or by silence (§4, §4.2). The reserved table of §4 drives
// the test: a name added to it is tested without editing this file.
#include <gtest/gtest.h>

#include <groovespec/document.h>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "documents.h"

namespace {

using groovespec::Document;
using groovespec::Problem;
using groovespec::testing::documentText;

using Result = std::variant<Document, std::vector<Problem>>;

const std::string kBase =
    R"({"schemaVersion": 1, "ensemble": {"lanes": {"kick": {"pulse": "1/16"}}}, )"
    R"("statements": [{"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]})";
const std::string kContent = R"([1.5, {"x": null}])";

std::string with(const std::string& from, const std::string& to) {
  std::string s = kBase;
  auto at = s.find(from);
  EXPECT_NE(at, std::string::npos) << from;
  if (at != std::string::npos) s.replace(at, from.size(), to);
  return s;
}

// kBase with `extra` as a second statement.
std::string withStatement(const std::string& extra) {
  return with(R"(}}}]})", "}}}, " + extra + "]}");
}

const std::vector<Problem>& problemsOf(const Result& r) {
  static const std::vector<Problem> none;
  const auto* p = std::get_if<std::vector<Problem>>(&r);
  if (!p) ADD_FAILURE() << "expected the document to be refused";
  return p ? *p : none;
}

void expectOne(const std::string& text, Problem::Kind kind, const std::string& construct) {
  SCOPED_TRACE(text);
  Result r = groovespec::read(text);
  const auto& ps = problemsOf(r);
  ASSERT_EQ(ps.size(), 1u);
  EXPECT_EQ(ps[0].kind, kind);
  EXPECT_EQ(ps[0].construct, construct);
}

std::string trim(const std::string& s) {
  const char* ws = " \t\r\n";
  auto a = s.find_first_not_of(ws);
  if (a == std::string::npos) return "";
  return s.substr(a, s.find_last_not_of(ws) - a + 1);
}

std::vector<std::string> split(const std::string& s, char sep) {
  std::vector<std::string> out;
  std::string cur;
  for (char c : s) {
    if (c == sep) {
      out.push_back(cur);
      cur.clear();
    } else {
      cur += c;
    }
  }
  out.push_back(cur);
  return out;
}

// Each backticked name in `s`.
std::vector<std::string> backticked(const std::string& s) {
  std::vector<std::string> out;
  for (std::size_t i = 0; (i = s.find('`', i)) != std::string::npos;) {
    auto end = s.find('`', i + 1);
    if (end == std::string::npos) break;
    out.push_back(s.substr(i + 1, end - i - 1));
    i = end + 1;
  }
  return out;
}

enum class Place { StatementKey, ProcessType, Place, ExpressionKey };

struct Reserved {
  Place place;
  std::string name;
  std::size_t row;  // which reserved row of the table it came from
};

bool startsWith(const std::string& s, const std::string& prefix) {
  return s.compare(0, prefix.size(), prefix) == 0;
}

// The reserved rows of the table under the heading that starts `## 4.`.
std::vector<Reserved> reservedTable(std::size_t& rows) {
  rows = 0;
  std::ifstream in(std::string(GROOVESPEC_SOURCE_DIR) + "/docs/language-design.md",
                   std::ios::binary);
  std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  std::vector<Reserved> out;
  bool inSection = false;
  for (const std::string& raw : split(text, '\n')) {
    const std::string line = trim(raw);
    if (startsWith(line, "## 4.")) {
      inSection = true;
      continue;
    }
    if (!inSection) continue;
    if (startsWith(line, "#")) break;
    if (line.empty() || line[0] != '|') continue;
    std::vector<std::string> cells;
    for (const std::string& c : split(line, '|')) cells.push_back(trim(c));
    // `| a | b |` splits into "", "a", "b", "".
    if (cells.size() < 4 || cells[cells.size() - 2] != "reserved") continue;
    const std::size_t row = rows++;
    for (const std::string& part : split(cells[1], ';')) {
      const std::string p = trim(part);
      const std::size_t colon = p.find(':');
      if (startsWith(p, "`statements`:")) {
        for (const auto& n : backticked(p.substr(colon))) out.push_back({Place::StatementKey, n, row});
      } else if (startsWith(p, "process type")) {
        for (const auto& n : backticked(p)) out.push_back({Place::ProcessType, n, row});
      } else if (startsWith(p, "pattern expressions:")) {
        for (const auto& n : backticked(p.substr(colon))) out.push_back({Place::ExpressionKey, n, row});
      } else {
        for (const auto& n : backticked(p)) out.push_back({Place::Place, n, row});
      }
    }
  }
  return out;
}

TEST(Reserved, EachIsUnsupportedByName) {
  std::size_t rows = 0;
  const auto table = reservedTable(rows);
  // Every reserved row of the §4 table contributed at least one name.
  EXPECT_GE(table.size(), 14u);
  EXPECT_GE(rows, 4u);
  for (std::size_t row = 0; row < rows; ++row) {
    bool found = false;
    for (const auto& r : table) found = found || r.row == row;
    EXPECT_TRUE(found) << "reserved row " << row << " contributed no name";
  }
  std::vector<std::string> names;
  for (const auto& r : table) {
    names.push_back(r.name);
    if (r.name == "transition") {
      EXPECT_EQ(r.place, Place::ProcessType);
    }
  }
  for (const char* expected :
       {"role", "relation", "section", "require", "prefer", "lock", "law",
        "transition", "construction", "reduction", "phase-shift-lock", "konnakol-transform",
        "korvai-cadence", "ensemble.template", "lanes.*.articulation", "style", "hints",
        "archetype"})
    EXPECT_NE(std::find(names.begin(), names.end(), expected), names.end()) << expected;

  for (const auto& r : table) {
    SCOPED_TRACE(r.name);
    std::string text;
    switch (r.place) {
      case Place::StatementKey:
        text = withStatement("{\"" + r.name + "\": " + kContent + "}");
        break;
      case Place::ProcessType:
        // A type has a name of its own from version 3; before it, only `transition` has.
        text = withStatement("{\"process\": {\"type\": \"" + r.name + "\"}}");
        text.replace(text.find("\"schemaVersion\": 1"), 18, "\"schemaVersion\": 3");
        break;
      case Place::ExpressionKey:
        text = with(R"({"euclid": [4, 16]})", "{\"" + r.name + "\": " + kContent + "}");
        break;
      case Place::Place:
        if (startsWith(r.name, "ensemble.")) {
          text = with(R"({"lanes")", "{\"" + r.name.substr(9) + "\": " + kContent + ", \"lanes\"");
        } else if (startsWith(r.name, "lanes.*.")) {
          text = with(R"({"pulse": "1/16"})",
                      "{\"pulse\": \"1/16\", \"" + r.name.substr(8) + "\": " + kContent + "}");
        } else {
          text = with(R"({"schemaVersion": 1,)",
                      "{\"" + r.name + "\": " + kContent + ", \"schemaVersion\": 1,");
        }
        break;
    }
    expectOne(text, Problem::Kind::Unsupported, r.name);
  }
}

TEST(Reserved, NewerSchemaVersionStopsReading) {
  Result r = groovespec::read(documentText("unsupported/newer-version.json"));
  const auto& ps = problemsOf(r);
  ASSERT_EQ(ps.size(), 1u);
  EXPECT_EQ(ps[0].kind, Problem::Kind::Unsupported);
  EXPECT_EQ(ps[0].construct, "schemaVersion 4");
  EXPECT_EQ(ps[0].pointer, std::optional<std::string>("/schemaVersion"));
}

TEST(Reserved, UnconstrainedLane) {
  Result r = groovespec::read(
      with(R"({"kick": {"pulse": "1/16"}})", R"({"kick": {"pulse": "1/16"}, "hat": {"pulse": "1/16"}})"));
  const auto& ps = problemsOf(r);
  ASSERT_EQ(ps.size(), 1u);
  EXPECT_EQ(ps[0].kind, Problem::Kind::Unsupported);
  EXPECT_EQ(ps[0].construct, "unconstrained lane");
  EXPECT_EQ(ps[0].pointer, std::optional<std::string>("/ensemble/lanes/hat"));
}

TEST(Reserved, AllInDocumentOrder) {
  Result r = groovespec::read(documentText("unsupported/reserved-everywhere.json"));
  const auto& ps = problemsOf(r);
  const std::vector<std::pair<std::string, std::string>> expected = {
      {"style", "/style"},
      {"ensemble.template", "/ensemble/template"},
      {"lanes.*.articulation", "/ensemble/lanes/kick/articulation"},
      {"unconstrained lane", "/ensemble/lanes/hat"},
      {"archetype", "/statements/0/play/pattern/archetype"},
      {"role", "/statements/1/role"},
      {"transition", "/statements/2/process"},
      {"hints", "/hints"}};
  ASSERT_EQ(ps.size(), expected.size());
  for (std::size_t i = 0; i < ps.size(); ++i) {
    EXPECT_EQ(ps[i].kind, Problem::Kind::Unsupported) << i;
    EXPECT_EQ(ps[i].construct, expected[i].first) << i;
    EXPECT_EQ(ps[i].pointer, std::optional<std::string>(expected[i].second)) << i;
  }
}

TEST(Reserved, MalformedWins) {
  std::string text = withStatement("{\"role\": {}}");
  text.replace(text.find("\"1/16\""), 6, "\"1/0\"");
  Result bad = groovespec::read(text);
  const auto& ps = problemsOf(bad);
  ASSERT_EQ(ps.size(), 1u);
  EXPECT_EQ(ps[0].kind, Problem::Kind::Malformed);
  EXPECT_EQ(ps[0].pointer, std::optional<std::string>("/ensemble/lanes/kick/pulse"));
}

TEST(Reserved, ContentIsNotRead) {
  expectOne(withStatement(R"({"require": {"descriptor": "lane.kick.pattern", )"
                          R"("is": {"archetype": "four-on-floor"}}})"),
            Problem::Kind::Unsupported, "require");
  expectOne(withStatement(R"({"process": 5})"), Problem::Kind::Unsupported, "process");
}

TEST(Reserved, LargestVersion) {
  expectOne(with(R"("schemaVersion": 1)", R"("schemaVersion": 9223372036854775807)"),
            Problem::Kind::Unsupported, "schemaVersion 9223372036854775807");
}

TEST(Reserved, PlayedLaneWhateverItsPatternYields) {
  // pattern written before lane, and reserved: the lane is still played.
  expectOne(with(R"({"lane": "kick", "pattern": {"euclid": [4, 16]}})",
                 R"({"pattern": {"archetype": 1}, "lane": "kick"})"),
            Problem::Kind::Unsupported, "archetype");
}

TEST(Reserved, ReservedInsideNamedPatternsAndOperands) {
  Result r = groovespec::read(with(
      R"("statements")",
      R"("patterns": {"a": {"union": [{"archetype": 1}, {"complement": {"archetype": 2}}]}}, "statements")"));
  const auto& ps = problemsOf(r);
  ASSERT_EQ(ps.size(), 2u);
  EXPECT_EQ(ps[0].pointer, std::optional<std::string>("/patterns/a/union/0/archetype"));
  EXPECT_EQ(ps[1].pointer, std::optional<std::string>("/patterns/a/union/1/complement/archetype"));
}

}  // namespace
