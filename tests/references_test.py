# SPDX-License-Identifier: Apache-2.0
"""The check of the references, and the report of dead links, on small trees made up here.

    python3 tests/references_test.py
"""

import contextlib
import datetime
import http.server
import io
import json
import os
import socket
import ssl
import sys
import tempfile
import threading
import time
import unittest
import urllib.error
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
import check_references as check  # noqa: E402
import report_links as report  # noqa: E402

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
                     "Seed 1977.", "Size 2048, Port 8080."):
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


class Answers(http.server.BaseHTTPRequestHandler):
    """/404 is answered with 404, and so on. /moved leads to /200, /slow never answers, and /once only the second time."""
    seen = {}

    def do_GET(self):
        Answers.seen[self.path] = Answers.seen.get(self.path, 0) + 1
        what = self.path.strip("/")
        if what == "slow":
            time.sleep(1.5)
            return
        code = {"moved": 301, "once": 200 if Answers.seen[self.path] > 1 else 503}.get(what) or int(what)
        self.send_response(code)
        if code == 301:
            self.send_header("Location", "/200")
        self.send_header("Content-Length", "0")
        self.end_headers()

    def log_message(self, *_):
        pass


GH = """#!{python}
import json, os, sys
here = os.path.dirname(os.path.abspath(__file__))
with open(os.path.join(here, "asked"), "a") as f:
    f.write(json.dumps([sys.argv[1:], "" if "list" in sys.argv else sys.stdin.read()]) + "\\n")
if "list" in sys.argv:
    print(open(os.path.join(here, "issues")).read())
"""


class Links(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Answers)
        cls.server.daemon_threads = True
        threading.Thread(target=cls.server.serve_forever, daemon=True).start()
        cls.site = f"http://127.0.0.1:{cls.server.server_port}"

    @classmethod
    def tearDownClass(cls):
        cls.server.shutdown()
        cls.server.server_close()

    def ask(self, *paths):
        Answers.seen.clear()
        got = report.ask_all([self.site + path for path in paths], pause=0, patience=0.5)
        return {url.removeprefix(self.site): answer.kind for url, answer in got.items()}

    def test_what_an_answer_means(self):
        self.assertEqual(self.ask("/200", "/moved", "/404", "/410", "/401", "/403", "/429", "/500", "/slow", "/once"), {
            "/200": "well", "/moved": "well", "/404": "gone", "/410": "gone", "/401": "refuses", "/403": "refuses", "/429": "refuses",
            "/500": "silent", "/slow": "silent", "/once": "well"})
        self.assertEqual(Answers.seen["/500"], 3)
        self.assertEqual(Answers.seen["/404"], 1)

    def test_a_host_that_is_no_more(self):
        with mock.patch("socket.getaddrinfo", side_effect=socket.gaierror(8, "not known")):
            self.assertEqual(report.ask_all(["https://gone.invalid/"], pause=0, patience=0.5)["https://gone.invalid/"].kind, "gone")

    def test_a_port_where_nobody_listens(self):
        with socket.socket() as s:
            s.bind(("127.0.0.1", 0))
            url = f"http://127.0.0.1:{s.getsockname()[1]}/"
        self.assertEqual(report.ask_all([url], pause=0, patience=0.5)[url].kind, "silent")

    def test_an_issuer_that_is_not_known_here(self):
        unknown, expired = ssl.SSLCertVerificationError(), ssl.SSLCertVerificationError()
        unknown.verify_code, expired.verify_code = 20, 10
        page = mock.MagicMock()
        page.__enter__.return_value.status = 200
        for fault, kind in ((unknown, "well"), (expired, "silent")):
            answers = [urllib.error.URLError(fault), page] if kind == "well" else urllib.error.URLError(fault)
            with self.subTest(kind), mock.patch("urllib.request.urlopen", side_effect=answers):
                self.assertEqual(report.ask_all(["https://a.example/"], pause=0, patience=1)["https://a.example/"].kind, kind)

    def test_the_links_of_a_tree(self):
        got = report.links({
            "docs/a.md": "[a](https://a.example/x_(y)#part), <https://a.example/x_(y)>, and https://b.example/z.\n\n```sh\ncurl https://no.example/\n```\n`https://no.example/`",
            "conformance/b.json": '{"source": "See https://b.example/z, p. 1."}',
            "schema/c.json": '{"$id": "https://no.example/"}',
            "web/site/d.mjs": "// https://no.example/",
        })
        self.assertEqual(got, {"https://a.example/x_(y)": ["docs/a.md"], "https://b.example/z": ["conformance/b.json", "docs/a.md"]})

    def run_with_issues(self, issues, *paths):
        """Runs the program with --issue on a tree with these links, and gives what it asked of gh and its exit code."""
        with tempfile.TemporaryDirectory() as there:
            gh = Path(there, "gh")
            gh.write_text(GH.replace("{python}", sys.executable))
            gh.chmod(0o755)
            Path(there, "issues").write_text(json.dumps(issues))
            tree = {"docs/a.md": " ".join(f"<{self.site}{path}>" for path in paths)}
            with mock.patch.dict(os.environ, PATH=there + os.pathsep + os.environ["PATH"]), \
                 mock.patch.object(report, "tracked", lambda: tree), contextlib.redirect_stdout(io.StringIO()), \
                 contextlib.redirect_stderr(io.StringIO()):
                code = report.main(["--issue", "--pause", "0", "--patience", "0.5"], today=TODAY)
            asked = Path(there, "asked")
            lines = [json.loads(line) for line in asked.read_text().splitlines()] if asked.exists() else []
        return [(args[1], args, text) for args, text in lines if args[1] != "list"], code

    def issue(self, body="", bot=True, title=None, number=7):
        return {"number": number, "title": title or report.TITLE, "body": body, "author": {"is_bot": bot, "login": "x"}}

    def test_an_issue_is_opened_when_a_link_dies(self):
        (made,), code = self.run_with_issues([], "/200", "/404", "/403")
        self.assertEqual((made[0], code), ("create", 0))
        self.assertIn(report.TITLE, made[1])
        self.assertIn(f"{self.site}/404", made[2])
        self.assertIn("2026-12-28", made[2])
        self.assertIn("docs/a.md", made[2])

    def test_the_open_issue_is_written_over_and_keeps_the_day(self):
        body = f"| <{self.site}/404> | 404 | docs/a.md | 2026-11-02 |"
        (made,), code = self.run_with_issues([self.issue(body)], "/404", "/410")
        self.assertEqual((made[0], made[1][2], code), ("edit", "7", 0))
        self.assertRegex(made[2], r"/404> .* 2026-11-02 \|")
        self.assertRegex(made[2], r"/410> .* 2026-12-28 \|")

    def test_the_issue_is_closed_when_all_are_well(self):
        (made,), code = self.run_with_issues([self.issue()], "/200", "/403")
        self.assertEqual((made[0], made[1][2], code), ("close", "7", 0))

    def test_nothing_is_asked_for_when_all_are_well(self):
        self.assertEqual(self.run_with_issues([], "/200", "/403"), ([], 0))

    def test_an_issue_of_somebody_else_is_left_alone(self):
        self.assertEqual(self.run_with_issues([self.issue(bot=False), self.issue(title="Links")], "/200"), ([], 0))

    def test_when_nothing_answers_it_is_the_network(self):
        self.assertEqual(self.run_with_issues([self.issue()], "/slow"), ([], 1))


if __name__ == "__main__":
    unittest.main()
