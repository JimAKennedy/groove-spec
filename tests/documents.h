// SPDX-License-Identifier: Apache-2.0
//
// Test documents are read from the source tree, wherever ctest runs from.
#pragma once

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#ifndef GROOVESPEC_SOURCE_DIR
#error "GROOVESPEC_SOURCE_DIR must name the source tree"
#endif

namespace groovespec::testing {

// The bytes of tests/documents/<relative>, read in binary mode.
inline std::string documentText(const std::string& relative) {
  std::ifstream in(std::string(GROOVESPEC_SOURCE_DIR) + "/tests/documents/" + relative,
                   std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

// The .json files directly in tests/documents/<directory>, relative to
// tests/documents/, sorted.
inline std::vector<std::string> documentsIn(const std::string& directory) {
  std::vector<std::string> names;
  const std::filesystem::path dir =
      std::filesystem::path(GROOVESPEC_SOURCE_DIR) / "tests" / "documents" / directory;
  for (const auto& entry : std::filesystem::directory_iterator(dir)) {
    if (entry.is_regular_file() && entry.path().extension() == ".json")
      names.push_back(directory + "/" + entry.path().filename().string());
  }
  std::sort(names.begin(), names.end());
  return names;
}

// The .json files under tests/documents/<directory> at any depth ("" is every
// document), relative to tests/documents/, written with "/", sorted.
inline std::vector<std::string> documentsUnder(const std::string& directory) {
  std::vector<std::string> names;
  const std::filesystem::path root =
      std::filesystem::path(GROOVESPEC_SOURCE_DIR) / "tests" / "documents";
  for (const auto& entry : std::filesystem::recursive_directory_iterator(root / directory)) {
    if (entry.is_regular_file() && entry.path().extension() == ".json")
      names.push_back(std::filesystem::relative(entry.path(), root).generic_string());
  }
  std::sort(names.begin(), names.end());
  return names;
}

}  // namespace groovespec::testing
