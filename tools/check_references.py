# SPDX-License-Identifier: Apache-2.0
"""Fail when a work is cited and the page of references does not have it, or not in full.

    python3 tools/check_references.py

Works are named here as a surname and a year, "Gibson (2022)", or by the address of
a paper. Every file that git tracks is read for those, whatever it is written in, but the
dated records of the plans and what other projects wrote. Each entry of docs/references.md
ends in a verdict: the day the work was opened, and whether that was the whole work, a part
of it or a record of it. One that was not opened names the entry it is quoted from.

What only looks like a work is let through by "reference-ok: <why>" in the same paragraph,
or in the same string of a JSON file. No link is fetched: tools/report_links.py does that.
docs/citing.md tells a person how to cite.
"""

import datetime
import json
import posixpath
import re
import subprocess
import sys
import unicodedata
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PAGE = "docs/references.md"
KINDS = (".md", ".json", ".py", ".cpp", ".h", ".mjs", ".js", ".css", ".html", ".yml", ".yaml", ".txt")
# Written by others, or made by a program, or with made-up works in it.
NOT_READ = (".claude/", "skills-lock.json", "web/site/package-lock.json", "tests/fixtures/", "tests/references_test.py", "CHANGELOG.md")

VERDICT = re.compile(r"\*\*Checked on (\S+)\*\* against "
                     r"(?:the whole work\.|(?:part|a record) of the work: \w)")
NAME = r"[A-Z][^\W\d_]+(?:['’-][^\W\d_]+)*"
INITIALS = r"(?:, (?:[A-Z]\.[ -]?)+(?:,? (?:II|III|Jr\.?|Sr\.?))?)?"
NAMED = re.compile(rf"\b({NAME}){INITIALS}(?:(?:,? (?:and|&) |, )(?:others|{NAME}){INITIALS}| et al\.?)*,? (\()?"
                   r"(1[5-9]\d\d|20\d\d)(?![\d–-])(?(2)\)?)")
NO_NAMES = set("""January February March April May June July August September October November December
In On Of At By To For From Since Until Before After During About Around The And Or Is As With Copyright Version Status Seed""".split())
PAPERS = re.compile(r"(?:https?://(?:[\w-]+\.)*(?:doi\.org|handle\.net|arxiv\.org|archive\.org|zenodo\.org|jstor\.org|academia\.edu|ismir\.net)"
                    r"/|doi:)[^\s<>\"'`)\]]+", re.I)
EXCUSE = re.compile(r"reference-" r"ok:(.*?)(?:-->|\]|$)", re.M)


def plain(text):
    """The text with its accents taken off."""
    return "".join(c for c in unicodedata.normalize("NFKD", text) if not unicodedata.combining(c))


def address(text):
    """One way to write an address, so that a DOI is the same with and without its site."""
    text = text.rstrip(".,;:")
    doi = re.search(r"10\.\d{4,}/\S+", text)
    return doi[0].lower() if doi else re.sub(r"^https?://(www\.)?", "", text).rstrip("/")


def entries(text):
    """Each entry of the page: its id, and its text up to the next entry or heading."""
    return re.findall(r'^- <span id="(ref-[^"]+)"></span>(.*?)(?=^- |^#|\Z)', text, flags=re.M | re.S)


def works(body):
    """The works an entry is about, as (names, year). Most entries have one."""
    head, start = body.split("\\\n")[0], 0
    for year in re.finditer(r"\((\d{4})\)", head):
        before = head[start:year.start()]
        yield set(re.findall(NAME, plain(before.rpartition(";")[2]))), year[1]
        start = year.end()


def blocks(path, text):
    """The paragraphs of a file, or the strings of a JSON file: how far an exception reaches."""
    if path.endswith(".json"):
        for string in re.findall(r'"(?:[^"\\]|\\.)*"', text):
            try:
                yield json.loads(string)
            except ValueError:
                pass  # some cases hold broken text on purpose
    else:
        yield from re.split(r"\n\s*\n", text)


def slugs(text):
    """The anchors that GitHub gives the headings of a page."""
    return {re.sub(r"[^\w\- ]", "", h.strip().lower()).replace(" ", "-") for h in re.findall(r"^#+ (.*)$", text, flags=re.M)}


def verdict_faults(found, today):
    """What is wrong with the verdict of each entry."""
    checked = {ref for ref, body in found.items() if "**Checked on" in body}
    for ref, body in found.items():
        verdicts = VERDICT.findall(body)
        _, quoted, sources = body.partition("*As quoted in*")
        if "not yet checked" in body.lower():
            yield ref, "is not yet checked"
        elif quoted and ref in checked:
            yield ref, "is both checked and quoted from another work"
        elif quoted:
            named = re.findall(r"\(#(ref-[^)]+)\)", sources)
            if not named:
                yield ref, "does not link to the entry it is quoted from"
            for source in named:
                if source not in checked:
                    yield ref, f"is quoted from {source}, which was not checked"
        elif len(verdicts) != 1 or body.count("**Checked on") != 1:
            yield ref, ("needs one verdict: '**Checked on <date>** against the whole work.', or "
                        "'part of the work:' or 'a record of the work:' and which")
        else:
            try:
                if datetime.date.fromisoformat(verdicts[0]) > today:
                    yield ref, f"was checked on {verdicts[0]}, which is still to come"
            except ValueError:
                yield ref, f"was checked on {verdicts[0]}, which is no date"
            if not re.search(r"<https?://[^>]+>", body):
                yield ref, "has no link"


def faults(files, today):
    """What is wrong in a tree, given as path: text, as (place, reason)."""
    page = files[PAGE]
    listed = entries(page)
    found = dict(listed)
    if not found:
        yield PAGE, "has no entries"
    if len(found) < len(re.findall(r'id="ref-', page)):
        yield PAGE, "has an entry that does not start with '- <span id=\"ref-…\"></span>', or that has the id of another"
    yield from verdict_faults(found, today)

    known = [(names, year, ref) for ref, body in listed for names, year in works(body)]
    papers = {address(a): ref for ref, body in listed for a in re.findall(r"https?://[^\s>)]+", body)}
    cites = {ref: set() for ref in found}  # which files cite each entry
    for path, text in files.items():
        if path == PAGE:
            continue
        linked = set(re.findall(r"#(ref-[\w-]+)", text)) if path.endswith(".md") else set()
        for ref in sorted(linked - found.keys()):
            yield path, f"links to {ref}, which has no entry"
        for ref in linked & found.keys():
            cites[ref].add(path)
        unlinked = {}
        for block in blocks(path, text):
            excuses = EXCUSE.findall(block)
            if excuses:
                if not all(re.search(r"\w", why) for why in excuses):
                    yield path, "has a reference-ok without a reason"
                continue
            bare = plain(block)
            for m in NAMED.finditer(re.sub(r"\s+", " ", bare)):
                name, bracket, year = m[1], m[2], m[3]
                if name in NO_NAMES or int(year) > today.year:
                    continue
                refs = [ref for names, when, ref in known if when == year and name in names]
                if not refs and not bracket:  # "Monro, The Modes of Ancient Greek Music, Oxford 1894": a town stands before the year
                    refs = [ref for names, when, ref in known if when == year and names & set(re.findall(NAME, bare))]
                if not refs:
                    yield path, f"names '{m[0]}', and {PAGE} has no such work"
                for ref in refs:
                    if path.endswith(".md"):
                        unlinked.setdefault(ref, m[0])
                    else:
                        cites[ref].add(path)
            for m in PAPERS.finditer(block):
                ref = papers.get(address(m[0]))
                if ref is None:
                    yield path, f"has the address of a paper, {m[0]}, that no entry has"
                else:
                    cites[ref].add(path)
        # Two works of one author and year are told apart by the link.
        for name in {n for n in unlinked.values() if not any(r in linked for r, other in unlinked.items() if other == n)}:
            yield path, f"names '{name}' and does not link to its entry"
        if path.startswith("conformance/") and re.search(r'^\s*[{]?\s*"source":', text, flags=re.M):
            if not any(path in where for where in cites.values()):
                yield path, "has a source that names no work with an entry"

    for ref, body in listed:
        if not cites[ref]:
            yield ref, "is an entry that nothing cites"
        for target in re.findall(r"\]\(([^)#:]+\.md)?(#[\w-]+)?\)", body.partition("*Cited for:*")[2]):
            path = posixpath.normpath(posixpath.join("docs", target[0])) if target[0] else PAGE
            if path == PAGE:
                continue
            if path not in files:
                yield ref, f"is cited for something in {path}, which is not there"
            elif cites[ref] and path not in cites[ref]:
                yield ref, f"is cited for something in {path}, which does not cite it"
            elif target[1] and target[1][1:] not in slugs(files[path]):
                yield ref, f"is cited for something in {path}{target[1]}, and there is no such heading"


def tracked():
    """The files that can name a work, as path: text."""
    names = subprocess.run(["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard"], cwd=ROOT, check=True, capture_output=True, text=True).stdout
    return {
        name: (ROOT / name).read_text(encoding="utf-8", errors="replace")
        for name in names.split("\0")
        if name.endswith(KINDS) and not name.startswith(NOT_READ) and (ROOT / name).is_file()
        # A plan, a report or a list of evidence is a record of its day. A vision is not.
        and (not name.startswith("docs/plans/") or name.endswith("/vision.md"))
    }


def main():
    files = tracked()
    # A day ahead of UTC is today somewhere.
    today = datetime.datetime.now(datetime.timezone.utc).date() + datetime.timedelta(days=1)
    wrong = list(faults(files, today))
    for place, reason in wrong:
        print(f"check_references: {place} {reason}", file=sys.stderr)
    if not wrong:
        print(f"check_references: {len(entries(files[PAGE]))} works, each cited and with its verdict, in {len(files)} files")
    return bool(wrong)


if __name__ == "__main__":
    sys.exit(main())
