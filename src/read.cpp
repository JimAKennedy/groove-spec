// SPDX-License-Identifier: Apache-2.0
//
// Reading a whole document. Reading checks shape only; it never evaluates, so
// an invalid pattern nothing uses still reads. The order of checks is the one
// documented in groovespec/document.h and in the language design §4.2.
#include <set>
#include <string>
#include <utility>

#include "expression.h"
#include "groovespec/document.h"
#include "json.h"

namespace groovespec {
namespace {

using detail::isName;
using json::Member;
using json::Value;

struct Reader {
  Problem problem;
  bool failed = false;

  bool fail(const Value& at, const std::string& pointer, std::string reason) {
    problem = Problem{};
    problem.kind = Problem::Kind::Malformed;
    problem.pointer = pointer;
    problem.line = at.line;
    problem.column = at.column;
    problem.reason = std::move(reason);
    failed = true;
    return false;
  }

  static std::string child(const std::string& pointer, std::string_view key) {
    return pointer + "/" + json::pointerToken(key);
  }

  // `v` is an object at `pointer`, whose keys are all among `allowed`.
  bool keys(const Value& v, const std::string& pointer, std::initializer_list<const char*> allowed,
            const char* what) {
    if (v.type != Value::Type::Object) return fail(v, pointer, std::string(what) + " is an object");
    for (const Member& m : v.members) {
      bool ok = false;
      for (const char* a : allowed) ok = ok || m.key == a;
      if (!ok) return fail(m.value, child(pointer, m.key), "key not allowed: " + m.key);
    }
    return true;
  }

  // The value of `key` in `v`, or null.
  static const Value* find(const Value& v, std::string_view key) {
    for (const Member& m : v.members)
      if (m.key == key) return &m.value;
    return nullptr;
  }

  // An object of names; every name is checked before any value is read.
  bool names(const Value& v, const std::string& pointer, const char* what) {
    if (v.type != Value::Type::Object) return fail(v, pointer, std::string(what) + " is an object");
    for (const Member& m : v.members)
      if (!isName(m.key))
        return fail(m.value, child(pointer, m.key),
                    "a name is a letter, then letters, digits, _ and -: " + m.key);
    return true;
  }

  bool lane(const Member& m, const std::string& pointer, Document& doc) {
    const Value& v = m.value;
    if (!keys(v, pointer, {"pulse", "stratum"}, "a lane")) return false;
    const Value* pulse = find(v, "pulse");
    if (!pulse) return fail(v, pointer, "a lane needs a pulse");
    Lane l;
    l.name = m.key;
    for (const Member& f : v.members) {
      const std::string at = child(pointer, f.key);
      if (f.key == "pulse") {
        std::optional<Pulse> p;
        if (f.value.type == Value::Type::String) p = detail::parsePulse(f.value.text);
        if (!p) return fail(f.value, at, "a pulse is a string \"p/q\" of positive integers");
        l.pulse = *p;
      } else {
        const std::string* s = f.value.type == Value::Type::String ? &f.value.text : nullptr;
        if (!s || (*s != "low" && *s != "mid" && *s != "high"))
          return fail(f.value, at, "stratum is low, mid or high");
        l.stratum = *s;
      }
    }
    doc.lanes.push_back(std::move(l));
    return true;
  }

  bool ensemble(const Value& v, Document& doc) {
    if (!keys(v, "/ensemble", {"lanes"}, "ensemble")) return false;
    const Value* lanes = find(v, "lanes");
    if (!lanes) return fail(v, "/ensemble", "ensemble needs lanes");
    const std::string at = "/ensemble/lanes";
    if (!names(*lanes, at, "lanes")) return false;
    for (const Member& m : lanes->members)
      if (!lane(m, child(at, m.key), doc)) return false;
    return true;
  }

  bool patterns(const Value& v, Document& doc) {
    if (!names(v, "/patterns", "patterns")) return false;
    for (const Member& m : v.members) {
      detail::Reading reading;
      auto p = detail::readExpression(m.value, child("/patterns", m.key), 1, reading);
      if (!p) {
        if (!reading.malformed) continue;  // Task 4 collects reserved constructs here
        problem = *reading.malformed;
        failed = true;
        return false;
      }
      doc.patterns.emplace(m.key, std::move(*p));
      doc.patternOrder.push_back(m.key);
    }
    return true;
  }

  bool expression(const Value& v, const std::string& pointer, std::optional<Pattern>& out) {
    detail::Reading reading;
    out = detail::readExpression(v, pointer, 1, reading);
    if (!out) {
      if (!reading.malformed) return true;  // Task 4 collects reserved constructs here
      problem = *reading.malformed;
      failed = true;
      return false;
    }
    return true;
  }

  bool play(const Value& statement, std::size_t index, const std::string& at, Document& doc,
            std::set<std::string>& played) {
    if (!keys(statement, at, {"play"}, "a statement")) return false;
    if (statement.members.empty()) return fail(statement, at, "a statement has exactly one key");
    const std::string pointer = at + "/play";
    const Value& v = statement.members[0].value;
    if (!keys(v, pointer, {"lane", "pattern", "accent"}, "play")) return false;
    if (!find(v, "lane") || !find(v, "pattern"))
      return fail(v, pointer, "a play needs a lane and a pattern");
    Play p{index, "", Pattern::ref("x"), std::nullopt};
    std::optional<Pattern> pattern, accent;
    for (const Member& m : v.members) {
      const std::string where = child(pointer, m.key);
      if (m.key == "lane") {
        if (m.value.type != Value::Type::String)
          return fail(m.value, where, "a lane is named by a string");
        bool declared = false;
        for (const Lane& l : doc.lanes) declared = declared || l.name == m.value.text;
        if (!declared) return fail(m.value, where, "undeclared lane: " + m.value.text);
        if (!played.insert(m.value.text).second)
          return fail(statement, at, "a lane has at most one play: " + m.value.text);
        p.lane = m.value.text;
      } else if (m.key == "pattern") {
        if (!expression(m.value, where, pattern)) return false;
      } else if (!expression(m.value, where, accent)) {
        return false;
      }
    }
    if (!pattern) return true;  // Task 4: reserved construct, nothing to record yet
    p.pattern = std::move(*pattern);
    p.accent = std::move(accent);
    doc.plays.push_back(std::move(p));
    return true;
  }

  bool statements(const Value& v, Document& doc) {
    if (v.type != Value::Type::Array) return fail(v, "/statements", "statements is an array");
    std::set<std::string> played;
    for (std::size_t i = 0; i < v.items.size(); ++i)
      if (!play(v.items[i], i, "/statements/" + std::to_string(i), doc, played)) return false;
    return true;
  }

  bool document(const Value& root, Document& doc) {
    if (root.type != Value::Type::Object) return fail(root, "", "the document is an object");
    const Value* version = find(root, "schemaVersion");
    if (!version) return fail(root, "", "schemaVersion is required");
    if (version->type != Value::Type::Integer || version->integer < 1)
      return fail(*version, "/schemaVersion", "schemaVersion is an integer, 1 or greater");
    if (!keys(root, "", {"schemaVersion", "ensemble", "patterns", "statements"}, "the document"))
      return false;
    const Value* ens = find(root, "ensemble");
    if (!ens) return fail(root, "", "ensemble is required");
    const Value* stmts = find(root, "statements");
    if (!stmts) return fail(root, "", "statements is required");
    if (!ensemble(*ens, doc)) return false;
    if (const Value* pats = find(root, "patterns"))
      if (!patterns(*pats, doc)) return false;
    return statements(*stmts, doc);
  }
};

}  // namespace

std::variant<Document, std::vector<Problem>> read(std::string_view text) {
  auto parsed = json::parse(text);
  if (auto* err = std::get_if<json::ParseError>(&parsed)) {
    Problem p;
    p.kind = Problem::Kind::Malformed;
    p.pointer = err->pointer;
    p.line = err->line;
    p.column = err->column;
    p.reason = err->reason;
    return std::vector<Problem>{std::move(p)};
  }
  Reader reader;
  Document doc;
  if (!reader.document(std::get<Value>(parsed), doc))
    return std::vector<Problem>{std::move(reader.problem)};
  return doc;
}

}  // namespace groovespec
