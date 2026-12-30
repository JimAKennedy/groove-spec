# SPDX-License-Identifier: Apache-2.0
"""The specs in the chapters of docs/guide/ and in docs/reference/refusals.md, and what is wrong with how they are marked.

    python3 tools/guide_specs.py

A spec is a json block, on the line after one of these:

    <!-- live: name -->            an example, which must perform
    <!-- live: name refused -->    an example that must be refused
    <!-- exercise: name -->        where an exercise starts; it must perform
    <!-- answer: name -->          the model answer to it, which must perform

Any of them may end in `tempo 112`, with which its box opens in place of 120. An example may end, after that, in
`piece phasing`, and is then the text of examples/pieces/phasing.json to the letter, or of the file of that name in
examples/specs/ when there is no such piece.

Last of all an example may say `builds on 01-a-first-rhythm/kick-and-hat`. Without the voices, steps, chances and so on that a
later path adds, its lanes must then have the hits of that spec. On a path of additions the first spec of each chapter says it.

A chapter is on one of PATHS, and the line after its title says which:

    **Path: Drums.** Everything here is for drums. You need nothing else to write them.

As a program it prints them all as JSON. run_conformance.py checks each by `faults`, and
web/site/chapters.mjs must find the same ones, which a test compares.
"""

import json
import re
import sys
from fractions import Fraction
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GUIDE = ROOT / "docs" / "guide"
REFUSALS = ROOT / "docs" / "reference" / "refusals.md"
# Those that the library refuses for its own `Limits`. The Python evaluator has none and plays them, slowly, so it is not
# asked. make_reference.py and the tests of the page see the library refuse them.
LIMITED = {("refusals", "never-comes-round"), ("refusals", "too-much-to-work-out")}
MARKER = re.compile(r"<!-- (live|exercise|answer): ([a-z0-9-]+)( refused)?(?: tempo (\d+))?(?: piece ([a-z0-9-]+))?(?: builds on ([a-z0-9-]+)/([a-z0-9-]+))? -->$")
TEMPOS = range(30, 301)  # those that a box can have
LIKE_A_MARKER = re.compile(r"<!--\s*(live|exercise|answer)\b")

# What a path says of itself, the newest version of the language that its specs may be in, and whether each of its chapters
# starts from a spec of another, to which it only adds.
PATHS = {
    "Drums": ("Everything here is for drums. You need nothing else to write them.", 8, False),
    "Your own engine": ("This is for programmers. You need to know what a spec is, and one of C++, JavaScript and Python.", 8, False),
    "One drum, several sounds": ("You know the drum path. This adds a choice of sound.", 4, True),
    "Chance and sieves": ("This goes beyond a fixed drum rhythm. For drums alone, go back to [chapter 1](01-a-first-rhythm.md).", 8, True),
}
# What a later path adds to a spec: to a lane, as a statement, and at the root. None of it is in a drum chapter, whatever its
# version, nor is a play that changes or a sieve with other moduli.
ADDS = (("voices", "pitch", "lengths", "dynamics"), ("voice", "pitch", "length", "dynamic", "law"), ("seed", "grid"))
COMPARED = 64  # whole notes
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
    files = [ROOT / "examples" / folder / (marker.group(5) + ".json") for folder in ("pieces", "specs")]
    piece = next((each for each in files if each.is_file()), files[0])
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
            if marker.group(6):
                found[-1]["base"] = (marker.group(6), marker.group(7))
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

    for spec in found if path == "Drums" else []:
        wrong += ["%s: %s has %s, which belongs to a later path" % (chapter, spec["name"], key) for key in additions(spec["text"])]

    if path and PATHS[path][2] and found and "base" not in found[0]:
        wrong.append("%s: its first spec does not say which spec of another chapter it builds on" % chapter)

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


def specs(chapters=None):
    """The same, over every chapter and then the page of refusals, which is on no path. `chapters` stand in for them, by name."""
    if chapters is None:
        chapters = {path.stem: path.read_text(encoding="utf-8") for path in [*sorted(GUIDE.glob("*.md")), REFUSALS]}
    found, wrong = [], []
    for name, text in chapters.items():
        some, bad = chapter_specs(name, text, name != REFUSALS.stem)
        found += some
        wrong += bad
    return found, wrong


def additions(text):
    """The keys in a spec that a later path teaches, each once. A text that is not an object of the usual shape may be there to be refused."""
    lane_adds, statement_adds, root_adds = ADDS
    found = []

    def look(value, where):
        if isinstance(value, list):
            for each in value:
                look(each, where)
        elif isinstance(value, dict):
            for key, each in value.items():
                if key in {"lane": lane_adds, "statement": statement_adds, "root": root_adds, "play": ("then",)}.get(where, ()) or key == "moduli":
                    found.append(key)
                look(each, {("root", "statements"): "statement", ("passage", "statements"): "statement", ("root", "passages"): "passages",
                            ("root", "ensemble"): "ensemble", ("ensemble", "lanes"): "lanes", ("statement", "play"): "play"}.get(
                                (where, key), {"passages": "passage", "lanes": "lane"}.get(where, "within")))

    try:
        look(json.loads(text), "root")
    except ValueError:
        return []
    return list(dict.fromkeys(found))


def without_additions(document):
    lane_adds, statement_adds, root_adds = ADDS
    document = {key: value for key, value in document.items() if key not in root_adds}
    lanes = {name: {key: value for key, value in lane.items() if key not in lane_adds}
             for name, lane in document["ensemble"]["lanes"].items()}
    document["ensemble"] = {**document["ensemble"], "lanes": lanes}

    def kept(statements):
        return [each for each in statements if not any(key in each for key in statement_adds)]

    if "statements" in document:
        document["statements"] = kept(document["statements"])
    if "passages" in document:
        document["passages"] = {name: {**each, "statements": kept(each["statements"])}
                                for name, each in document["passages"].items()}
    return document


def hits_of(document, perform, sounds):
    """{lane: the times at which it sounds} over the first COMPARED whole notes, without what a later path adds."""
    result = perform(json.dumps(without_additions(document)).encode("utf-8"))
    if "refused" in result:
        raise ValueError("without what it adds, it is refused: %s" % json.dumps(result["refused"]))
    hits = {}
    entries = result.get("arrangement", [{"passage": None, "start": "0/1", "length": COMPARED}])
    for entry in entries:
        start = Fraction(entry["start"])
        end = min(start + Fraction(entry["length"]), COMPARED)
        lanes = (result if entry["passage"] is None else result["passages"][entry["passage"]])["lanes"]
        for name, lane in lanes.items():
            pulse, step = 0, Fraction(lane["pulse"])
            while start + pulse * step < end:
                if sounds(lane, pulse):
                    hits.setdefault(name, set()).add(start + pulse * step)
                pulse += 1
    return hits


def unlike(document, other, perform, sounds):
    """The first lane that has other hits in one than in the other, both without what a later path adds, or None."""
    mine, its = (hits_of(each, perform, sounds) for each in (document, other))
    return next((lane for lane in sorted({*mine, *its}) if mine.get(lane) != its.get(lane)), None)


def base_faults(spec, texts, perform, sounds):
    chapter, base = spec["chapter"], "/".join(spec["base"])
    if spec["base"][0] == chapter:
        return ["%s: %s builds on %s, which is in the same chapter" % (chapter, spec["name"], base)]
    if spec["base"] not in texts:
        return ["%s: %s builds on %s, and there is no such spec" % (chapter, spec["name"], base)]
    try:
        lane = unlike(json.loads(spec["text"]), json.loads(texts[spec["base"]]), perform, sounds)
    except ValueError as error:
        return ["%s: %s builds on %s: %s" % (chapter, spec["name"], base, error)]
    return [] if lane is None else ["%s: without what it adds, %s has other hits of %s than %s" % (chapter, spec["name"], lane, base)]


def faults(perform, sounds, chapters=None):
    """What is wrong with the chapters, `perform` and `sounds` being the Python evaluator's."""
    found, wrong = specs(chapters)
    texts = {(spec["chapter"], spec["name"]): spec["text"] for spec in found if spec["kind"] == "live"}
    for spec in found:
        if "base" in spec:
            wrong += base_faults(spec, texts, perform, sounds)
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
