# SPDX-License-Identifier: Apache-2.0
"""The check of the references, and the report of dead links, on small trees made up here.

    python3 tests/references_test.py
"""

import datetime
import json
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
import check_references as check  # noqa: E402

TODAY = datetime.date(2026, 12, 28)
PAGE = """# References

- <span id="ref-lopez-2001"></span>López, Ana, and Bo Lind (2001). "Drums". *Journal*. <https://doi.org/10.1000/drums>\\
  *Cited for:* drums, in the [guide](guide.md#on-drums). **Checked on 2026-12-28** against the whole work.
- <span id="ref-marsh-1890"></span>Marsh, C. (1890). *Songs*. Leeds: Press. <https://archive.org/details/songs>\\
  *Cited for:* songs, in the [guide](guide.md). **Checked on 2026-12-28** against part of the work: chapter 2.

## Known only through another work

- <span id="ref-old"></span>Two old works: Quill, D. (1700), *One*; and Rook, E. (1710), *Two*.\\
  *As quoted in* [Marsh (1890)](#ref-marsh-1890).
"""
GUIDE = """# Guide

## On drums

[López and Lind (2001)](references.md#ref-lopez-2001) write of drums, and [Marsh (1890)](references.md#ref-marsh-1890) of songs, after
[Quill (1700)](references.md#ref-old).
"""


def tree(page=PAGE, guide=GUIDE, **more):
    files = {"docs/references.md": page, "docs/guide.md": guide}
    files.update({path.replace("__", "/").replace("_dot_", "."): text for path, text in more.items()})
    return files


def found(files):
    return [f"{place}: {reason}" for place, reason in check.faults(files, TODAY)]


class References(unittest.TestCase):
    def refuses(self, files, place, words):
        got = found(files)
        self.assertEqual(len(got), 1, got)
        self.assertIn(place, got[0])
        self.assertIn(words, got[0])

    def passes(self, files):
        self.assertEqual(found(files), [])

    def test_a_good_tree(self):
        self.passes(tree())

    def test_a_work_without_an_entry(self):
        for path, text in {
            "docs/other.md": "As Smith (2005) says.",
            "docs/link.md": "As [Smith and others, 2005](https://example.org) say.",
            "examples/a.json": json.dumps({"comment": "After Smith and Jones 2005, p. 3."}),
            "src/a.cpp": "int x;  // Smith (2005) has this.\n",
            "python/a.py": '"""As Smith, J. K. (2005) has it."""\n',
        }.items():
            with self.subTest(path):
                self.refuses({**tree(), path: text}, path, "2005")

    def test_an_entry_of_the_same_year_is_not_enough(self):
        self.refuses({**tree(), "src/a.h": "// Smith (2001) and López (2001).\n"}, "src/a.h", "Smith (2001)")

    def test_ways_to_name_a_work_that_has_an_entry(self):
        for text in ("Lopez 2001", "López and Lind (2001)", "Lind, B. (2001)", "Lopez & Lind 2001, p. 4", "Rook (1710)",
                     "C. Marsh, Songs, Leeds 1890, p. 2"):
            with self.subTest(text):
                self.passes({**tree(), "examples/a.json": json.dumps({"comment": text}, ensure_ascii=False)})

    def test_what_is_no_work(self):
        for text in ("In December 2026 it rained.", "Status: current (2026-12-28)", "In 2005 it rained.", "Made 1956–57.",
                     "Size 2048, Port 8080."):
            with self.subTest(text):
                self.passes({**tree(), "docs/other.md": text})

    def test_the_address_of_a_paper(self):
        for address in ("https://doi.org/10.1000/other", "doi:10.1000/other", "https://hdl.handle.net/1/2", "https://arxiv.org/abs/1"):
            with self.subTest(address):
                self.refuses({**tree(), "src/a.h": f"// See {address}.\n"}, "src/a.h", "address")
        for address in ("doi:10.1000/drums, p. 3", "https://doi.org/10.1000/drums.", "https://github.com/a/b"):
            with self.subTest(address):
                self.passes({**tree(), "src/a.h": f"// See {address}\n"})

    def test_a_page_links_to_the_entry_it_names(self):
        self.refuses({**tree(), "docs/other.md": "As Marsh (1890) says."}, "docs/other.md", "link")

    def test_a_link_to_no_entry(self):
        self.refuses({**tree(), "docs/other.md": "See [it](references.md#ref-nobody)."}, "docs/other.md", "ref-nobody")

    def test_a_case_whose_source_names_no_work(self):
        self.refuses({**tree(), "conformance/a.json": '{"source": "A book about drums."}'}, "conformance/a.json", "source")
        self.passes({**tree(), "conformance/a.json": '{"source": "Marsh (1890), p. 2."}'})

    def test_an_entry_without_a_verdict(self):
        self.refuses(tree(PAGE.replace("**Checked on 2026-12-28** against the whole work.", "")), "ref-lopez-2001", "verdict")
        self.refuses(tree(PAGE.replace("**Checked on 2026-12-28** against the whole", "**Checked on 2027-12-28** against the whole")),
                     "ref-lopez-2001", "still to come")

    def test_a_quoted_entry_names_one_that_was_checked(self):
        self.refuses(tree(PAGE.replace("[Marsh (1890)](#ref-marsh-1890).", "a book.")), "ref-old", "quoted from")

    def test_an_entry_that_nothing_cites(self):
        lonely = PAGE.replace("## Known", '- <span id="ref-lone-1999"></span>Lone, F. (1999). *Lone*. <https://example.org/lone>\\\n'
                              "  *Cited for:* nothing. **Checked on 2026-12-28** against the whole work.\n\n## Known")
        self.refuses(tree(lonely), "ref-lone-1999", "nothing cites")
        self.passes({**tree(lonely), "python/a.py": "# After Lone (1999).\n"})

    def test_an_entry_cited_for_a_page_that_does_not_cite_it(self):
        self.refuses({**tree(PAGE.replace("songs, in the [guide](guide.md)", "songs, in [another](other.md)")), "docs/other.md": "Hm."},
                     "ref-marsh-1890", "docs/other.md")
        self.refuses(tree(PAGE.replace("[guide](guide.md).", "[guide](gone.md).")), "ref-marsh-1890", "docs/gone.md")
        self.refuses(tree(PAGE.replace("#on-drums", "#on-drum")), "ref-lopez-2001", "#on-drum")

    def test_an_exception_has_its_reason_in_the_same_place(self):
        self.passes({**tree(), "docs/other.md": "<!-- reference-ok: a piece, and not a work we cite -->\nAkea (1986) is a piece."})
        self.passes({**tree(), "examples/a.json": '{"comment": "Akea (1986). [reference-ok: a piece]"}'})
        self.refuses({**tree(), "docs/other.md": "<!-- reference-ok: a piece -->\n\nAkea (1986) is a piece."}, "docs/other.md", "Akea (1986)")
        got = found({**tree(), "docs/other.md": "<!-- reference-ok: -->\nAkea (1986) is a piece."})
        self.assertIn("without a reason", " ".join(got))


if __name__ == "__main__":
    unittest.main()
