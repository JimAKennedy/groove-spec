// SPDX-License-Identifier: Apache-2.0
//
// The documents of the conformance cases, as text (conformance/README.md).
#pragma once

#include <groovespec/perform.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "json.h"

#ifndef GROOVESPEC_SOURCE_DIR
#error "GROOVESPEC_SOURCE_DIR must name the source tree"
#endif

namespace groovespec::testing {

// A case file that is itself wrong: reported as a failure of that case.
struct CaseFileError : std::runtime_error {
  using std::runtime_error::runtime_error;
};

inline void writeString(std::string& out, const std::string& s) {
  static const char* kHex = "0123456789abcdef";
  out += '"';
  for (const char ch : s) {
    const auto c = static_cast<unsigned char>(ch);
    if (ch == '"') {
      out += "\\\"";
    } else if (ch == '\\') {
      out += "\\\\";
    } else if (c < 0x20) {
      out += "\\u00";
      out += kHex[c >> 4];
      out += kHex[c & 15];
    } else {
      out += ch;
    }
  }
  out += '"';
}

inline void writeValue(std::string& out, const json::Value& v) {
  switch (v.type) {
    case json::Value::Type::Null:
      out += "null";
      break;
    case json::Value::Type::Bool:
      out += v.boolean ? "true" : "false";
      break;
    case json::Value::Type::Integer:
      out += std::to_string(v.integer);
      break;
    case json::Value::Type::Number:
      throw CaseFileError("`document` holds a number that is not an integer");
    case json::Value::Type::String:
      writeString(out, v.text);
      break;
    case json::Value::Type::Array: {
      out += '[';
      for (std::size_t i = 0; i < v.items.size(); ++i) {
        if (i > 0) {
          out += ", ";
        }
        writeValue(out, v.items[i]);
      }
      out += ']';
      break;
    }
    case json::Value::Type::Object: {
      out += '{';
      for (std::size_t i = 0; i < v.members.size(); ++i) {
        if (i > 0) {
          out += ", ";
        }
        writeString(out, v.members[i].key);
        out += ": ";
        writeValue(out, v.members[i].value);
      }
      out += '}';
      break;
    }
  }
}

inline std::string toText(const json::Value& v) {
  std::string out;
  writeValue(out, v);
  return out;
}

inline const json::Value* member(const json::Value& object, std::string_view key) {
  if (object.type != json::Value::Type::Object) {
    return nullptr;
  }
  for (const auto& m : object.members) {
    if (m.key == key) {
      return &m.value;
    }
  }
  return nullptr;
}

// The text of a document of version `oldest` to 6 with its version raised to 7, which must change
// nothing that it plays (design §4). Empty for one of any other version.
inline std::string raised(const std::string& text, char oldest = '1') {
  const std::string key = "\"schemaVersion\"";
  const std::size_t at = text.find(key);
  if (at == std::string::npos) return "";
  const std::size_t from = text.find_first_not_of(": \t\r\n", at + key.size());
  const std::size_t to = text.find_first_not_of("0123456789", from);
  const std::string version = text.substr(from, to - from);
  if (version.size() != 1 || version[0] < oldest || version[0] > '6') return "";
  return text.substr(0, from) + "7" + text.substr(to);
}

struct Case {
  std::string name, text;
};

// The document of every case that performs, the README's among them. Whether the files are
// good cases is for conformance_test.cpp to say.
inline std::vector<Case> performingCases() {
  const std::filesystem::path root = GROOVESPEC_SOURCE_DIR;
  const auto read = [](const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
  };
  std::vector<Case> cases;
  const auto add = [&](std::string name, std::string text) {
    if (std::holds_alternative<Performance>(perform(text)))
      cases.push_back(Case{std::move(name), std::move(text)});
  };
  for (const auto& entry : std::filesystem::directory_iterator(root / "conformance")) {
    if (entry.path().extension() != ".json") continue;
    const auto parsed = json::parse(read(entry.path()));
    const auto* value = std::get_if<json::Value>(&parsed);
    if (!value) throw CaseFileError(entry.path().string());
    if (const json::Value* document = member(*value, "document"))
      add(entry.path().stem().string(), toText(*document));
    else if (const json::Value* text = member(*value, "documentText"))
      add(entry.path().stem().string(), text->text);
  }
  const std::string readme = read(root / "README.md");
  const std::string marker = "<!-- case: ", document = " document -->", open = "```json";
  for (std::size_t at = readme.find(marker); at != std::string::npos;
       at = readme.find(marker, at + 1)) {
    const std::size_t name = at + marker.size(), line = readme.find('\n', at);
    const std::size_t end = readme.find(document, name);
    if (end == std::string::npos || end > line) continue;  // what the case expects
    const std::size_t from = readme.find(open, at) + open.size();
    add(readme.substr(name, end - name), readme.substr(from, readme.find("```", from) - from));
  }
  std::sort(cases.begin(), cases.end(),
            [](const Case& a, const Case& b) { return a.name < b.name; });
  return cases;
}

}  // namespace groovespec::testing
