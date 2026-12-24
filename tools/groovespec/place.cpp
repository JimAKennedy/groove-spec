// SPDX-License-Identifier: Apache-2.0
#include "place.h"

#include <cstddef>
#include <variant>

#include "json.h"

namespace groovespec::command {
namespace {

const json::Value* member(const json::Value* object, std::string_view key) {
  if (!object) return nullptr;
  for (const json::Member& m : object->members)
    if (m.key == key) return &m.value;
  return nullptr;
}

const json::Value* item(const json::Value* array, std::size_t index) {
  return array && index < array->items.size() ? &array->items[index] : nullptr;
}

const json::Value* whatNeeds(const Refusal& r, const json::Value& root) {
  if (r.statement) {
    const json::Value* holder =
        r.passage.empty() ? &root : member(member(&root, "passages"), r.passage);
    return item(member(holder, "statements"), *r.statement);
  }
  if (r.unsupported == "lanes") return member(member(&root, "ensemble"), "lanes");
  if (r.unsupported == "passages") return member(&root, "passages");
  return member(&root, "arrangement");  // "arrangement" and "entries"
}

}  // namespace

void place(std::string_view text, std::vector<Refusal>& refusals) {
  bool needed = false;
  for (const Refusal& r : refusals) needed = needed || r.line == 0;
  if (!needed) return;
  const auto parsed = json::parse(text);
  const auto* root = std::get_if<json::Value>(&parsed);
  if (!root) return;
  for (Refusal& r : refusals) {
    if (r.line != 0) continue;
    const json::Value* at = whatNeeds(r, *root);
    if (!at) at = root;
    r.line = at->line;
    r.column = at->column;
  }
}

}  // namespace groovespec::command
