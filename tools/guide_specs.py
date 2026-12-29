# SPDX-License-Identifier: Apache-2.0
"""The specs in the chapters of docs/guide/ and in docs/reference/refusals.md, and what is wrong with how they are marked.

    python3 tools/guide_specs.py

A spec is a json block, on the line after one of these:

    <!-- live: name -->            an example, which must perform
    <!-- live: name refused -->    an example that must be refused
    <!-- exercise: name -->        where an exercise starts; it must perform
    <!-- answer: name -->          the model answer to it, which must perform

Any of them may end in `tempo 112`, with which its box opens in place of 120. An example may end, after that, in
`piece phasing`, and is then the text of examples/pieces/phasing.json to the letter.

A chapter is on one of PATHS, and the line after its title says which:

    **Path: Drums.** Everything here is for drums. You need nothing else to write them.

As a program it prints them all as JSON. run_conformance.py checks each by `faults`, and
web/site/chapters.mjs must find the same ones, which a test compares.
"""

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GUIDE = ROOT / "docs" / "guide"
REFUSALS = ROOT / "docs" / "reference" / "refusals.md"
# Those that the library refuses for its own `Limits`. The Python evaluator has none and plays them, slowly, so it is not
# asked. make_reference.py and the tests of the page see the library refuse them.
LIMITED = {("refusals", "never-comes-round"), ("refusals", "too-much-to-work-out")}
MARKER = re.compile(r"<!-- (live|exercise|answer): ([a-z0-9-]+)( refused)?(?: tempo (\d+))?(?: piece ([a-z0-9-]+))? -->$")
TEMPOS = range(30, 301)  # those that a box can have
LIKE_A_MARKER = re.compile(r"<!--\s*(live|exercise|answer)\b")

# What a path says of itself, and the newest version of the language that its specs may be in.
PATHS = {
    "Drums": ("Everything here is for drums. You need nothing else to write them.", 3),
    "Your own engine": ("This is for programmers. You need to know what a spec is, and one of C++, JavaScript and Python.", 7),
}
PATH = re.compile(r"\*\*Path: ([^.*]+)\.\*\* (.*)")
VERSION = re.compile(r'"schemaVersion"\s*:\s*(\d+)')


def path_of(chapter, text):
    """(the chapter's path or None, [what is wrong])"""
    lines = [line for line in text.splitlines() if line]
    title = next((i for i, line in enumerate(lines) if line.startswith("# ")), None)
    after = lines[title + 1] if title is not None and title + 1 < len(lines) else ""
    said = PATH.fullmatch(after)
    if said is None:
        return None, ["%s: the line after its title does not say which path it is on" % chapter]
    if said.group(1) not in PATHS:
        return None, ["%s: there is no path %s" % (chapter, said.group(1))]
    if said.group(2) != PATHS[said.group(1)][0]:
        return None, ["%s: the path %s says: %s" % (chapter, said.group(1), PATHS[said.group(1)][0])]
    return said.group(1), []


def piece_faults(chapter, marker, kind, body):
    piece = ROOT / "examples" / "pieces" / (marker.group(5) + ".json")
    if kind != "live":
        return ["%s: only an example can be a piece: %s" % (chapter, marker.group(0))]
    if not piece.is_file():
        return ["%s: there is no piece %s" % (chapter, marker.group(5))]
    if piece.read_text(encoding="utf-8") != body:
        return ["%s: %s is not the text of %s" % (chapter, marker.group(2), piece.relative_to(ROOT))]
    return []


def chapter_specs(chapter, text, on_a_path=True):
    """([{chapter, name, kind, text, tempo}], [what is wrong])"""
    lines = text.splitlines()
    found, wrong = [], []
    i = 0
    while i < len(lines):
        marker = MARKER.match(lines[i])
        fence = lines[i] if lines[i].startswith("```") else None
        if fence is None and marker is None:
            if LIKE_A_MARKER.search(lines[i]):
                wrong.append("%s: this is not a marker: %s" % (chapter, lines[i]))
            i += 1
            continue
        if marker is not None:
            i += 1
            if i == len(lines) or lines[i] != "```json":
                wrong.append("%s: no json block after %s" % (chapter, marker.group(0)))
                continue
        end = i + 1
        while end < len(lines) and lines[end] != "```":
            end += 1
        body = "\n".join(lines[i + 1 : end]) + "\n"
        if marker is None:
            if fence == "```json" and '"schemaVersion"' in body:
                wrong.append("%s: a whole spec has no marker: %s" % (chapter, lines[i + 1]))
        else:
            kind = "refused" if marker.group(3) else marker.group(1)
            found.append({"chapter": chapter, "name": marker.group(2), "kind": kind, "text": body,
                          "tempo": int(marker.group(4)) if marker.group(4) else None})
            if marker.group(4) and int(marker.group(4)) not in TEMPOS:
                wrong.append("%s: no box has the tempo of %s" % (chapter, marker.group(0)))
            if marker.group(5):
                wrong += piece_faults(chapter, marker, kind, body)
        i = end + 1

    path, no_path = path_of(chapter, text) if on_a_path else (None, [])
    wrong += no_path
    for spec in found if path else []:
        for version in VERSION.findall(spec["text"]):
            if int(version) > PATHS[path][1]:
                wrong.append("%s: %s %s is in version %s, and the path %s stops at %d" % (
                    chapter, spec["kind"], spec["name"], version, path, PATHS[path][1]))

    names = [(spec["kind"] == "answer", spec["name"]) for spec in found]
    for answer, name in sorted(set(names)):
        if names.count((answer, name)) > 1:
            wrong.append("%s: the name %s is used twice" % (chapter, name))
    exercises = {spec["name"] for spec in found if spec["kind"] == "exercise"}
    answers = {spec["name"] for spec in found if spec["kind"] == "answer"}
    for name in sorted(exercises - answers):
        wrong.append("%s: the exercise %s has no answer" % (chapter, name))
    for name in sorted(answers - exercises):
        wrong.append("%s: the answer %s has no exercise" % (chapter, name))
    return found, wrong


def specs():
    """The same, over every chapter and then the page of refusals, which is on no path."""
    found, wrong = [], []
    for path in [*sorted(GUIDE.glob("*.md")), REFUSALS]:
        some, bad = chapter_specs(path.stem, path.read_text(encoding="utf-8"), path != REFUSALS)
        found += some
        wrong += bad
    return found, wrong


def faults(perform):
    """What is wrong with the chapters, `perform` being the Python evaluator's."""
    found, wrong = specs()
    for spec in found:
        if (spec["chapter"], spec["name"]) in LIMITED:
            continue
        result = perform(spec["text"].encode("utf-8"))
        if ("refused" in result) != (spec["kind"] == "refused"):
            wrong.append("%s: %s %s is %s" % (
                spec["chapter"], spec["kind"], spec["name"],
                "refused: %s" % json.dumps(result["refused"]) if "refused" in result else "not refused"))
    return found, wrong


if __name__ == "__main__":
    every, bad = specs()
    for line in bad:
        sys.stderr.write("guide_specs: %s\n" % line)
    print(json.dumps(every))
    sys.exit(1 if bad else 0)
