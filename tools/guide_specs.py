# SPDX-License-Identifier: Apache-2.0
"""The specs in the chapters of docs/guide/, and what is wrong with how they are marked.

    python3 tools/guide_specs.py

A spec is a json block, on the line after one of these:

    <!-- live: name -->            an example, which must perform
    <!-- live: name refused -->    an example that must be refused
    <!-- exercise: name -->        where an exercise starts; it must perform
    <!-- answer: name -->          the model answer to it, which must perform

As a program it prints them all as JSON. run_conformance.py checks each by `faults`, and
web/site/chapters.mjs must find the same ones, which a test compares.
"""

import json
import re
import sys
from pathlib import Path

GUIDE = Path(__file__).resolve().parent.parent / "docs" / "guide"
MARKER = re.compile(r"<!-- (live|exercise|answer): ([a-z0-9-]+)( refused)? -->$")
LIKE_A_MARKER = re.compile(r"<!--\s*(live|exercise|answer)\b")


def chapter_specs(chapter, text):
    """([{chapter, name, kind, text}], [what is wrong])"""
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
            found.append({"chapter": chapter, "name": marker.group(2), "kind": kind, "text": body})
        i = end + 1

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
    """The same, over every chapter."""
    found, wrong = [], []
    for path in sorted(GUIDE.glob("*.md")):
        some, bad = chapter_specs(path.stem, path.read_text(encoding="utf-8"))
        found += some
        wrong += bad
    return found, wrong


def faults(perform):
    """What is wrong with the chapters, `perform` being the Python evaluator's."""
    found, wrong = specs()
    for spec in found:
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
