# SPDX-License-Identifier: Apache-2.0
"""Fail when a work on the page of references does not say how it was checked.

    python3 tools/check_references.py

Each entry of docs/references.md ends in a verdict: the day the work was opened, and
whether that was the whole work, a part of it or a record of it. One that was not
opened names the entry it is quoted from. This reads the page alone, and no link.
"""

import datetime
import re
import sys
from pathlib import Path

PAGE = Path(__file__).resolve().parent.parent / "docs/references.md"
VERDICT = re.compile(r"\*\*Checked on (\S+)\*\* against "
                     r"(?:the whole work\.|(?:part|a record) of the work: \w)")


def entries(text):
    """Each entry of the page: its id, and its text up to the next entry or heading."""
    return re.findall(r'^- <span id="(ref-[^"]+)"></span>(.*?)(?=^- |^#|\Z)', text, flags=re.M | re.S)


def faults(text, today):
    """What is wrong with each entry, as (id, reason)."""
    found = dict(entries(text))
    checked = {ref for ref, body in found.items() if "**Checked on" in body}
    if not found:
        yield "references", "the page has no entries"
    if len(found) < len(re.findall(r'id="ref-', text)):
        yield "references", "an entry does not start with '- <span id=\"ref-…\"></span>', or has the id of another"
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


def main():
    text = PAGE.read_text(encoding="utf-8")
    # A day ahead of UTC is today somewhere.
    today = datetime.datetime.now(datetime.timezone.utc).date() + datetime.timedelta(days=1)
    wrong = list(faults(text, today))
    for ref, reason in wrong:
        print(f"check_references: {ref} {reason}", file=sys.stderr)
    if not wrong:
        print(f"check_references: {len(entries(text))} works, each with its verdict")
    return bool(wrong)


if __name__ == "__main__":
    sys.exit(main())
