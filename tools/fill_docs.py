# SPDX-License-Identifier: Apache-2.0
"""Fill the code blocks of a document from the code and the programs they show.

    python3 tools/fill_docs.py <document>

A marker is a line on its own, and the fenced block after it is written by this script:

    <!-- runs: groovespec check toms-build.json -->     the command and what it prints
    <!-- from: examples/midi-engine/engine.cpp region:live -->     that part of the file
    <!-- file: examples/specs/toms-build.json -->     the whole file

Commands run beside the files in examples/specs/. The programs are those the doc-discipline
token builds (.jk/validations.yml). `generated-freshness` runs this for each document it is
set for in jk-standards.yaml, and fails when the committed text is not what comes out.
"""

import re
import shlex
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BUILT = ROOT / "build-docs"
PROGRAMS = {
    "groovespec": BUILT / "_deps/groovespec-build/tools/groovespec/groovespec",
    "midi-engine": BUILT / "midi-engine",
    "drums": BUILT / "drums",
}
LANGUAGES = {".mjs": "js", ".cpp": "cpp", ".h": "cpp", ".json": "json", ".py": "python", ".txt": "cmake"}
MARKER = re.compile(r"<!-- (runs|from|file): (.+?) -->$")
REGION = re.compile(r"\s*(?://|#) (end)?region:([\w-]+)\s*$")


class Fault(Exception):
    pass


def ran(command):
    """The command as typed, and all it prints."""
    program, *arguments = shlex.split(command)
    if program not in PROGRAMS:
        raise Fault("%s is not a program this script knows" % program)
    if not PROGRAMS[program].is_file():
        raise Fault("%s is not built; the doc-discipline token builds it" % program)
    with tempfile.TemporaryDirectory() as scratch:
        beside = Path(scratch) / "specs"
        shutil.copytree(ROOT / "examples/specs", beside)
        result = subprocess.run([PROGRAMS[program]] + arguments, cwd=beside, timeout=60, text=True,
                                encoding="utf-8", stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    return "console", "$ %s\n%s" % (command, result.stdout)


def region(where):
    name, _, wanted = where.partition(" region:")
    lines, inside, found = [], False, False
    for line in (ROOT / name).read_text(encoding="utf-8").splitlines():
        marker = REGION.match(line)
        if marker:
            if marker.group(2) == wanted:
                inside = not marker.group(1)
                found = True
        elif inside:
            lines.append(line)
    if not found or inside or not lines:
        raise Fault("%s has no whole region %s" % (name, wanted))
    indent = min(len(line) - len(line.lstrip()) for line in lines if line.strip())
    return LANGUAGES[Path(name).suffix], "\n".join(line[indent:] for line in lines) + "\n"


def block(kind, what):
    if kind == "runs":
        return ran(what)
    if kind == "from":
        return region(what)
    return LANGUAGES[Path(what).suffix], (ROOT / what).read_text(encoding="utf-8")


def filled(text):
    lines = text.splitlines()
    out, i = [], 0
    while i < len(lines):
        out.append(lines[i])
        marker = MARKER.match(lines[i])
        i += 1
        if not marker:
            continue
        if i >= len(lines) or not lines[i].startswith("```"):
            raise Fault("no code block after %s" % marker.group(0))
        end = i + 1
        while end < len(lines) and lines[end] != "```":
            end += 1
        if end == len(lines):
            raise Fault("the code block after %s does not end" % marker.group(0))
        language, body = block(marker.group(1), marker.group(2))
        out += ["```" + language, *body.splitlines(), "```"]
        i = end + 1
    return "\n".join(out) + "\n"


def main():
    if len(sys.argv) != 2:
        sys.stderr.write(__doc__)
        return 2
    path = Path(sys.argv[1])
    try:
        text = filled(path.read_text(encoding="utf-8"))
    except (Fault, OSError) as error:
        sys.stderr.write("fill_docs: %s: %s\n" % (path, error))
        return 1
    path.write_text(text, encoding="utf-8", newline="\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
