# SPDX-License-Identifier: Apache-2.0
"""Compare the library in JavaScript with the Python evaluator, over every conformance case
and every spec in examples/: the result, and the hits of blocks of uneven length around the
places where one could go wrong.

    python3 tools/compare_web.py node <node> <groovespec.mjs>
    python3 tools/compare_web.py chrome <groovespec.mjs>

The two share no code. The wasm token runs both, through ctest. Chrome is the one installed, or
the one that the environment variable CHROME names; with none, this fails.

Exit status: 0 when every case agrees, 1 when one does not, 2 for wrong use.
"""

import sys

from compare_command import compare, every_case
from run_conformance import capabilities_bytes, document_bytes

import base64  # noqa: E402
import json  # noqa: E402
import math  # noqa: E402
import os  # noqa: E402
import queue  # noqa: E402
import shutil  # noqa: E402
import subprocess  # noqa: E402
import tempfile  # noqa: E402
import threading  # noqa: E402
from fractions import Fraction  # noqa: E402
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer  # noqa: E402
from pathlib import Path  # noqa: E402

from groovespec import hit_at, perform  # noqa: E402  (run_conformance puts it on the path)

TESTS = Path(__file__).resolve().parent.parent / "web" / "test"


def _base64(data):
    return None if data is None else base64.b64encode(data).decode("ascii")


class Song:
    """What a result plays, and when, worked out from design §4.3 alone."""

    def __init__(self, result):
        self.loops = "lanes" in result
        if self.loops:
            self.entries = [(Fraction(0), None, result["lanes"], 0, {})]
        else:
            self.entries = [(Fraction(e["start"]), Fraction(e["length"]),
                             result["passages"][e["passage"]]["lanes"], e.get("playing", 0), e.get("laws", {}))
                            for e in result["arrangement"]]
        self.parts = [(start, length, name, lane, Fraction(lane["pulse"]), playing, laws.get(name))
                      for start, length, lanes, playing, laws in self.entries for name, lane in lanes.items()]

    def groups(self):
        """Lists of times, around the start, each change of entry or of a lane and the end; and how many
        were left out because they reach a pulse that JavaScript cannot count."""
        if self.loops:
            anchors = [Fraction(0), Fraction(1000)]
        else:
            last = self.entries[-1]
            anchors = [start for start, *_ in self.entries[:20]] + [last[0] + last[1]]
        turns = {start + Fraction(change["at"]) for start, length, _, lane, *_ in self.parts
                 for change in lane.get("then", []) if length is None or Fraction(change["at"]) < length}
        anchors += sorted(turns - set(anchors))[:20]
        shortest = min((part[4] for part in self.parts), default=Fraction(1))
        width = min(Fraction(2), 500 * shortest)
        groups, left_out = [], 0
        for anchor in anchors:
            edges = [anchor - width, anchor - width / 7, anchor, anchor + width / 3, anchor + width]
            if any((edges[-1] - start) / pulse > 2**52 for start, _, _, _, pulse, *_ in self.parts):
                left_out += 1
            else:
                groups.append(sorted({float(edge) for edge in edges if edge >= 0}))
        return groups, left_out

    def hits(self, order, since, until):
        """[[lane, at, level, pulse, voice, step, length, dynamic]] by time, and then by the lanes' order in the spec, with
        None for what the lane does not give."""
        found = []
        for start, length, name, lane, pulse, playing, law in self.parts:
            # A pulse more on either side, since the time compared is the rounded one.
            first = max(0, math.floor((Fraction(since) - start) / pulse) - 1)
            end = math.ceil((Fraction(until) - start) / pulse) + 1
            if length is not None:
                end = min(end, math.ceil(length / pulse))
            for p in range(first, end):
                at = float(start + p * pulse)
                hit = hit_at(lane, p, playing, law) if since <= at < until else None
                if hit is not None:
                    length = float(Fraction(hit["length"])) if "length" in hit else None
                    step = float(hit["pitch"]) if "pitch" in hit else None  # as JavaScript counts
                    found.append([name, at, hit["level"], p, hit.get("voice"), step, length, hit.get("dynamic")])
        return sorted(found, key=lambda hit: (hit[1], order[hit[0]]))


def question(case):
    """(what JavaScript is asked, what Python says of the spec, and of each block)"""
    text, declaration = document_bytes(case), capabilities_bytes(case)
    asked = {"text": _base64(text), "declaration": _base64(declaration), "blocks": []}
    want = perform(text, declaration)
    if "refused" in want:
        return asked, want, [], 0
    song = Song(want)
    asked["blocks"], left_out = song.groups()
    order = {name: i for i, name in enumerate(json.loads(text)["ensemble"]["lanes"])}
    hits = [[song.hits(order, since, until) for since, until in zip(edges, edges[1:])]
            for edges in asked["blocks"]]
    return asked, want, hits, left_out


def difference(want, hits, answer):
    if "thrown" in answer:
        return "threw %s" % answer["thrown"]
    if not answer["parsed"]:
        return "the object is not what its text says"
    for hit in (hit for groups in answer["hits"] for block in groups for hit in block):
        hit[5] = hit[5] if hit[5] is None else float(hit[5])  # JavaScript writes 2^63 as 9223372036854776000
    if answer["hits"] != hits:
        return "hits %s, expected %s" % (answer["hits"], hits)
    return compare(want, answer["json"].encode("utf-8"))


def in_node(node, module, asked):
    lines = "".join(json.dumps(each) + "\n" for each in asked)
    ran = subprocess.run([node, str(TESTS / "run_node.mjs"), module], input=lines, timeout=100,
                         capture_output=True, text=True, encoding="utf-8")
    if ran.returncode != 0 or ran.stderr:
        sys.stderr.write(ran.stderr)
        return []
    return [json.loads(line) for line in ran.stdout.splitlines()]


def chrome():
    """The Chrome that is installed, or None."""
    usual = "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"
    for name in (os.environ.get("CHROME"), "google-chrome", usual):
        found = name and shutil.which(name)
        if found:
            return found
    return None


def in_chrome(module, asked):
    program = chrome()
    if program is None:
        print("compare_web: there is no Chrome here; install it, or name one in CHROME")
        return []
    outcome = queue.Queue()  # (what the page posted to, its text)
    files = {"/": TESTS / "page.html", "/test/answer.mjs": TESTS / "answer.mjs"}
    for name in ("groovespec.mjs", "groovespec-wasm.mjs"):
        files["/module/" + name] = Path(module).parent / name

    class Handler(BaseHTTPRequestHandler):
        def _send(self, status, kind="text/plain", body=b""):
            self.send_response(status)
            self.send_header("Content-Type", kind)
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def do_GET(self):
            if self.path == "/questions":
                self._send(200, "application/json", json.dumps(asked).encode("utf-8"))
            elif self.path in files:
                file = files[self.path]
                kind = "text/html" if file.suffix == ".html" else "text/javascript"
                self._send(200, kind, file.read_bytes())
            else:
                self._send(204 if self.path == "/favicon.ico" else 404)

        def do_POST(self):
            text = self.rfile.read(int(self.headers["Content-Length"])).decode("utf-8")
            self._send(204)
            outcome.put((self.path, text))

        def log_message(self, *_):
            pass

    server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as profile:
        browser = subprocess.Popen(
            [program, "--headless=new", "--no-first-run", "--user-data-dir=" + profile,
             "http://127.0.0.1:%d/" % server.server_port],
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        try:
            path, text = outcome.get(timeout=90)
        except queue.Empty:
            path, text = "/failed", "nothing came back in 90 seconds; Chrome's exit: %s" % browser.poll()
        finally:
            browser.terminate()
            browser.wait(timeout=20)
            server.shutdown()
    if path != "/answers":
        print("compare_web: the page failed: %s" % text)
        return []
    return json.loads(text)


def main():
    if len(sys.argv) == 4 and sys.argv[1] == "node":
        answers_to = lambda asked: in_node(sys.argv[2], sys.argv[3], asked)  # noqa: E731
    elif len(sys.argv) == 3 and sys.argv[1] == "chrome":
        answers_to = lambda asked: in_chrome(sys.argv[2], asked)  # noqa: E731
    else:
        sys.stderr.write(__doc__)
        return 2
    cases = every_case()
    if cases is None:
        print("compare_web: the cases cannot be read; run tools/run_conformance.py")
        return 1
    asked, wanted, sounding, left_out = zip(*map(question, cases))
    answers = answers_to(asked)
    if len(answers) != len(cases):
        print("compare_web: %d answers to %d questions" % (len(answers), len(cases)))
        return 1
    wrong = 0
    for case, want, hits, answer in zip(cases, wanted, sounding, answers):
        found = difference(want, hits, answer)
        if found:
            wrong += 1
            print("FAIL %s: %s" % (case["case"], found[:400]))
    heard_in = {kind: sum(len(block) for want, groups in zip(wanted, sounding) if kind in want
                          for group in groups for block in group)
                for kind in ("lanes", "passages")}
    chosen = [sum(hit[i] is not None for groups in sounding for group in groups for block in group for hit in block)
              for i in range(4, 8)]
    print("compare_web: %d hits with a voice, %d with a step, %d with a length and %d with a dynamic" % tuple(chosen))
    print("compare_web: %d cases, %d differ; %d hits compared in loops and %d in arrangements; "
          "%d places too far on to ask about"
          % (len(cases), wrong, heard_in["lanes"], heard_in["passages"], sum(left_out)))
    if 0 in heard_in.values() or 0 in chosen:
        print("FAIL: there was nothing to compare")
        return 1
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main())
