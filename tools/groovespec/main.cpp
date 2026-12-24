// SPDX-License-Identifier: Apache-2.0
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#endif

#include "command.h"

int main(int argc, char** argv) {
#ifdef _WIN32
  // The bytes of a spec as they are, and the same output on every platform.
  _setmode(_fileno(stdin), _O_BINARY);
  _setmode(_fileno(stdout), _O_BINARY);
#endif
  return groovespec::command::run(std::vector<std::string>(argv + (argc > 0 ? 1 : 0), argv + argc),
                                  std::cin, std::cout, std::cerr);
}
