# SPDX-License-Identifier: Apache-2.0
"""Write one page of docs/reference/ from what it describes.

    python3 tools/make_reference.py docs/reference/cpp-interface.md

The pages of the two interfaces are the comments of include/groovespec/ and of web/groovespec.mjs, in their order. So a
name without a comment is a fault, and a comment that reads badly is mended where it is written. `generated-freshness`
runs this for each page, and fails when the committed text is not what comes out.
"""

import re
import sys
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HEADERS = ROOT / "include" / "groovespec"
DESIGN = ROOT / "docs" / "language-design.md"
# The headers in the order that someone who writes an engine meets them.
ORDER = ["perform.h", "capabilities.h", "document.h", "pattern.h", "evaluate.h", "onsets.h", "pulse.h"]


class Fault(Exception):
    pass


@dataclass
class Item:
    name: str
    code: str | None
    says: list  # its paragraphs, as they are in the comment


def paragraphs(lines):
    """The paragraphs of a comment, each in one line."""
    return [" ".join(part.split()) for part in "\n".join(line.strip() for line in lines).split("\n\n") if part.strip()]


def sections():
    """The address of each section of the design, by its number, as GitHub makes it from the heading."""
    found = {}
    for title in re.findall(r"^#{2,4} (\d.*)$", DESIGN.read_text(encoding="utf-8"), flags=re.M):
        number = re.match(r"\d+(?:\.\d+)*", title).group(0)
        found[number] = re.sub(r"[^\w\- ]", "", title.lower()).replace(" ", "-")
    return found


SECTIONS = sections()


def prose(text):
    """A paragraph of a comment as Markdown."""
    def link(mention):
        number = mention.group(1)
        if number not in SECTIONS:
            raise Fault("the design has no §%s" % number)
        return "[§%s](../language-design.md#%s)" % (number, SECTIONS[number])

    parts = re.split(r"(`[^`]*`)", text)
    for i in range(0, len(parts), 2):
        escaped = re.sub(r"([*_<\[\]])", lambda each: "\\" + each.group(1) if each.group(1) != "]" else "]", parts[i])
        parts[i] = re.sub(r"§(\d+(?:\.\d+)*)", link, escaped)
    return "".join(parts)


def declared(code):
    """The name that a declaration gives, or None for one that says nothing new."""
    if re.match(r"(?:struct|class) \w+;$", code):
        return None
    kind = re.match(r"(?:struct|class|enum class) (\w+)|(?:template <[^>]*>\s*)?using (\w+) =", code)
    if kind:
        return kind.group(1) or kind.group(2)
    return re.search(r"(operator[=!<>]+|\w+)\(", code).group(1)


def shown(code):
    """A declaration without what is private and without the body of a function."""
    code = re.sub(r"\n+private:.*\n\};$", "\n};", code, flags=re.S)
    if re.match(r"inline ", code):
        code = re.sub(r"\s*\{.*\}$", ";", code[len("inline "):], flags=re.S)
    return code


def header(text, name):
    """([paragraphs about the file], [Item])"""
    top, _, body = text.partition("#pragma once")
    lines = [line[2:] for line in top.splitlines() if line.startswith("//") and "SPDX" not in line]
    body = body.partition("namespace groovespec {\n")[2].partition("}  // namespace groovespec")[0]
    found, comment, code, depth = [], [], [], 0
    for line in body.splitlines():
        if not code and line.startswith("//"):
            comment.append(line[2:])
            continue
        if not code and not line.strip():
            comment = []  # a comment stands on what it is about
            continue
        code.append(line)
        bare = re.sub(r"//.*", "", line).rstrip()
        depth += bare.count("{") + bare.count("(") - bare.count("}") - bare.count(")")
        if depth or not bare.endswith((";", "}")):
            continue
        whole = "\n".join(code)
        what = declared(whole)
        if what is not None:
            if comment:
                found.append(Item(what, shown(whole), paragraphs(comment)))
            elif what.startswith("operator") and found:
                found[-1].code += "\n" + shown(whole)
            else:
                raise Fault("%s: %s has no comment" % (name, what))
        comment, code = [], []
    return paragraphs(lines), found


def module(text):
    """[Item] of what a module exports and of the public members of its classes. A class has no code."""
    found, inside, comment = [], False, None
    lines = iter(text.splitlines())
    for line in lines:
        start = re.match(r"\s*/\*\*(.*)$", line)
        if start:
            said = [start.group(1)]
            while "*/" not in said[-1]:
                said.append(re.sub(r"^\s*\*(?!/)", "", next(lines)))
            said[-1] = said[-1].replace("*/", "")
            comment = paragraphs(said)
            continue
        kind = re.match(r"class (\w+) \{$", line)
        name = code = None
        if kind:
            inside, name = True, kind.group(1)
        elif line == "}":
            inside = False
        elif inside and re.match(r"  (\w+)(?: = .*)?;", line):
            name = code = re.match(r"  (\w+)", line).group(1)
        else:
            call = re.match(r"  (?:async )?(\w+)(\([^)]*\)) \{$" if inside else r"export (?:async )?function (\w+)(\([^)]*\)) \{$", line)
            if call and call.group(1) not in ("constructor", "if", "for", "while", "switch"):
                name, code = call.group(1), call.group(1) + call.group(2)
        if name:
            if comment is None:
                raise Fault("groovespec.mjs: %s has no comment" % name)
            found.append(Item(name, code, comment))
        comment = None
    return found


def fenced(language, code):
    return "```%s\n%s\n```" % (language, code.rstrip("\n"))


def functions_of(code):
    """The functions that a class has, in their order and once each."""
    if not code.startswith("class"):
        return []
    own = re.match(r"class (\w+)", code).group(1)
    names = re.findall(r"^    [\w:<>,&*\[\]. ]*?[ &*>](\w+)\(", re.sub(r"//.*", "", code), flags=re.M)
    return [name for name in dict.fromkeys(names) if name not in (own, "operator")]


def cpp_page():
    out = ["# The C++ interface", "",
           "Every public type and function, in the words of the headers in [`include/groovespec/`](../../include/groovespec). "
           "[Your own engine](../guide/12-your-own-engine.md) shows how they are used together, and most engines need `perform.h` and `capabilities.h` alone.", ""]
    there = sorted(path.name for path in HEADERS.glob("*.h"))
    if sorted(ORDER) != there:
        raise Fault("the headers are %s, and the page has an order for %s" % (there, sorted(ORDER)))
    for name in ORDER:
        about, items = header((HEADERS / name).read_text(encoding="utf-8"), name)
        out += ["## `%s`" % name, ""]
        for each in about:
            out += [prose(each), ""]
        for item in items:
            out += ["### `%s`" % item.name, ""]
            for each in item.says:
                out += [prose(each), ""]
            functions = functions_of(item.code)
            if functions:
                out += ["Its functions are %s." % ", ".join("`%s`" % each for each in functions), ""]
            out += [fenced("cpp", item.code), ""]
    return out


def javascript_page():
    out = ["# The JavaScript interface", "",
           "Everything that `groovespec.mjs` gives, in the words of [the module](../../web/groovespec.mjs). [From JavaScript and Python](../guide/13-from-javascript-and-python.md) "
           "shows how to get it and use it, and [Using the library from JavaScript](../javascript.md) has the members of a hit.", ""]
    for item in module((ROOT / "web/groovespec.mjs").read_text(encoding="utf-8")):
        out += ["%s `%s`" % ("##" if item.code is None or item.name == "load" else "###", item.code or item.name), ""]
        for each in item.says:
            out += [prose(each), ""]
    return out


PAGES = {
    "docs/reference/cpp-interface.md": cpp_page,
    "docs/reference/javascript-interface.md": javascript_page,
}


def main():
    if len(sys.argv) != 2 or sys.argv[1] not in PAGES:
        sys.stderr.write(__doc__)
        return 2
    try:
        lines = PAGES[sys.argv[1]]()
    except Fault as fault:
        sys.stderr.write("make_reference: %s: %s\n" % (sys.argv[1], fault))
        return 1
    front = ["---", "class: generated", "---", "", "<!-- Made by tools/make_reference.py. Change what it is made from, and run that. -->", ""]
    path = ROOT / sys.argv[1]
    path.parent.mkdir(exist_ok=True)
    path.write_text("\n".join(front + lines).rstrip("\n") + "\n", encoding="utf-8", newline="\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
