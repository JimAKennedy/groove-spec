// SPDX-License-Identifier: Apache-2.0
//
// Reads the record lines of a fixture file under tests/fixtures. A fixture holds
// one record per line, so the tests need no JSON parser.
#pragma once

#include <cctype>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

namespace fixture {

// The lines of tests/fixtures/<name> whose first non-blank characters are `{"`
// followed by `key`, such as {"k". The source directory comes from a compile
// definition, so this works wherever ctest runs from.
inline std::vector<std::string> recordLines(const std::string& name, const std::string& key) {
    std::ifstream in(std::string(GROOVESPEC_SOURCE_DIR) + "/tests/fixtures/" + name);
    std::vector<std::string> lines;
    const std::string prefix = "{\"" + key + "\"";
    std::string line;
    while (std::getline(in, line)) {
        const std::size_t first = line.find_first_not_of(" \t\r");
        if (first != std::string::npos && line.compare(first, prefix.size(), prefix) == 0) {
            lines.push_back(line);
        }
    }
    return lines;
}

// Every integer on the line, in order. Text inside quotes is skipped.
inline std::vector<std::int64_t> integers(const std::string& line) {
    std::vector<std::int64_t> out;
    bool inString = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (c == '"') {
            inString = !inString;
        } else if (!inString && (std::isdigit(static_cast<unsigned char>(c)) ||
                                 (c == '-' && i + 1 < line.size() &&
                                  std::isdigit(static_cast<unsigned char>(line[i + 1]))))) {
            std::size_t used = 0;
            out.push_back(std::stoll(line.substr(i), &used));
            i += used - 1;
        }
    }
    return out;
}

// The value of the string field `key` on a record line, such as "abc" for
// {"rpn": "abc", ...}. Empty when the field is absent. Values hold no escapes.
inline std::string stringField(const std::string& line, const std::string& key) {
    const std::string needle = "\"" + key + "\"";
    const std::size_t at = line.find(needle);
    if (at == std::string::npos) {
        return "";
    }
    const std::size_t open = line.find('"', line.find(':', at + needle.size()));
    if (open == std::string::npos) {
        return "";
    }
    const std::size_t close = line.find('"', open + 1);
    return close == std::string::npos ? "" : line.substr(open + 1, close - open - 1);
}

}  // namespace fixture
