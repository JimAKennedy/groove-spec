// SPDX-License-Identifier: Apache-2.0
//
// A spec laid out as one web page, to read, print or send. It runs nothing and asks for nothing.
#pragma once

#include <groovespec/document.h>
#include <groovespec/perform.h>

#include <string>

namespace groovespec::command {

// The page of `document`, which performs as `performance`. `name` stands for a title where the document has none.
std::string page(const Document& document, const Performance& performance, const std::string& name);

}  // namespace groovespec::command
