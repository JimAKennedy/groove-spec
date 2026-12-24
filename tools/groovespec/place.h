// SPDX-License-Identifier: Apache-2.0
//
// A place in the text for every refusal. A missing capability comes without one, since it
// is about the engine as much as the spec (design §4.3). It is placed at the statement
// that needs it, or at what the whole document has too much of.
#pragma once

#include <groovespec/perform.h>

#include <string_view>
#include <vector>

namespace groovespec::command {

// Sets `line` and `column` of each missing capability in `refusals`, which are those of
// `text`. The others have them already.
void place(std::string_view text, std::vector<Refusal>& refusals);

}  // namespace groovespec::command
