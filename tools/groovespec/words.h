// SPDX-License-Identifier: Apache-2.0
//
// The rules of a spec in words, for a page: each gives HTML, with every name escaped.
#pragma once

#include <groovespec/document.h>

#include <string>
#include <vector>

namespace groovespec::command {

// Text as HTML that shows it, in an element or in a quoted attribute.
std::string escaped(const std::string& text);

// A pattern, as "5 in 16, spread evenly". One inside another stands in brackets.
std::string wordsOf(const Pattern& pattern);

// "4/4", "3/4", "6/8", or what it counts and each of its levels.
std::string wordsOf(const Meter& meter);

}  // namespace groovespec::command
