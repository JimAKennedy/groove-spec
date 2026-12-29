# SPDX-License-Identifier: Apache-2.0
"""Fail when a public function, type or option is on no page.

    python3 tools/check_documented.py

The names come from the headers in include/groovespec/ and from web/groovespec.mjs, whose pages make_reference.py makes, from
__all__ of the Python evaluator, and from what the two programs print for --help. Each must stand in backquotes
in the text of its page. A code block does not count: it shows a name and does not
explain it. The programs are those the doc-discipline token builds.
"""

import re
import subprocess
import sys

from fill_docs import PROGRAMS, ROOT

LIBRARY = "docs/library.md"
COMMAND = "docs/command.md"
CPP = "docs/reference/cpp-interface.md"
JAVASCRIPT = "docs/reference/javascript-interface.md"
# What the regular expressions below take for a function and is not one.
NOT_FUNCTIONS = {"if", "for", "while", "return", "switch", "sizeof", "defined"}


def header_names(text):
    """The types, and the functions declared outside a class or public in one."""
    text = re.sub(r"//.*", "", text)
    text = re.sub(r"(?m)^private:.*?^\};", "};", text, flags=re.S)
    names = set(re.findall(r"^(?:struct|class) (\w+)(?=[^;]*\{)", text, flags=re.M))
    names |= set(re.findall(r"^using (\w+) =", text, flags=re.M))
    # A declaration starts a line, and its name is followed by its parameters.
    names |= set(re.findall(r"^(?: {2,4}(?=static |explicit |const |std::|Result<|Op ))?"
                            r"(?!inline bool operator)[A-Za-z][\w:<>,&* ]*?[ &*>](\w+)\(", text, flags=re.M))
    return {name for name in names if name not in NOT_FUNCTIONS and name != "operator"}


def module_names(text):
    """What the module exports, and the public members of its classes."""
    names = re.findall(r"^export (?:async )?function (\w+)", text, flags=re.M)
    names += re.findall(r"^  (?:async |get )?(\w+)\([^)]*\) \{$", text, flags=re.M)
    names += re.findall(r"^  (\w+)(?: = .*)?;$", text, flags=re.M)
    return set(names) - NOT_FUNCTIONS - {"constructor"}


def mentioned(page):
    text = re.sub(r"(?ms)^```.*?^```$", "", (ROOT / page).read_text(encoding="utf-8"))
    return set(re.findall(r"[\w-]+", " ".join(re.findall(r"`([^`]+)`", text))))


def expected():
    """[(name, where it is from, the page it must be on)]"""
    for header in sorted((ROOT / "include/groovespec").glob("*.h")):
        for name in sorted(header_names(header.read_text(encoding="utf-8"))):
            yield name, header.name, CPP
    python = (ROOT / "python/groovespec/__init__.py").read_text(encoding="utf-8")
    for name in re.findall(r'"(\w+)"', python[python.index("__all__") :]):
        yield name, "the Python evaluator", LIBRARY
    module = (ROOT / "web/groovespec.mjs").read_text(encoding="utf-8")
    for name in sorted(module_names(module)):
        yield name, "groovespec.mjs", JAVASCRIPT
    for program, path in PROGRAMS.items():
        if program == "drums":
            continue  # it takes files and no options
        text = subprocess.run([path, "--help"], capture_output=True, text=True, check=True).stdout
        for option in sorted(set(re.findall(r"--[a-z][a-z-]*", text))):
            yield option, program, COMMAND
        for command in re.findall(r"^(?:usage:)? +groovespec (\w+)", text, flags=re.M):
            yield command, program, COMMAND


def main():
    pages = {page: mentioned(page) for page in (LIBRARY, COMMAND, CPP, JAVASCRIPT)}
    names = list(expected())
    missing = [each for each in names if each[0] not in pages[each[2]]]
    for name, where, page in missing:
        print("error: %s, of %s, is not in the text of %s" % (name, where, page))
    print("check_documented: %d names, %d not documented" % (len(names), len(missing)))
    return 1 if missing or not names else 0


if __name__ == "__main__":
    sys.exit(main())
