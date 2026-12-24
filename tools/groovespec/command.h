// SPDX-License-Identifier: Apache-2.0
//
// The `groovespec` command without its process: what main() calls, and what the tests do.
#pragma once

#include <iosfwd>
#include <string>
#include <vector>

namespace groovespec::command {

enum ExitCode { kValid = 0, kRefused = 1, kWrongUse = 2 };

// Runs the command with the arguments after its name, and returns its exit code. `in` is
// read when the spec is "-".
int run(const std::vector<std::string>& arguments, std::istream& in, std::ostream& out,
        std::ostream& err);

}  // namespace groovespec::command
