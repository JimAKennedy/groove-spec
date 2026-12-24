// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <groovespec/capabilities.h>
#include <groovespec/document.h>

namespace groovespec::command {

// The least an engine must declare to play `document`, which must be one that performs.
// The library's own `check` decides: an engine that declares this passes, and one that
// declares any less does not. A limit is at least 1, since none can be lower.
Capabilities needsOf(const Document& document);

}  // namespace groovespec::command
