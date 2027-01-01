# SPDX-License-Identifier: Apache-2.0
"""tools/score_trial.py finds each mistake planted in an answer, and none in a right one."""

import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "python")]

import score_trial  # noqa: E402

# A key made for this test: a pentatonic scale on D with F# and A favoured, for a lane on C and one on E.
KEY = {"lanes": {"bell": {"origin": "C4", "range": [0, 23]}, "horn": {"origin": "E3", "range": [-5, 18]}},
       "passages": {"only": {"D": 1, "E": 1, "F#": 3, "A": 3, "B": 1}}}
SCALE = {"residue": [12, [2, 4, 6, 9, 11]]}
PATTERNS = {"five": SCALE, "two": {"residue": [12, [6, 9]]}}
WANTED = {2: 1, 4: 1, 6: 3, 9: 3, 11: 1}


def by_step(lane, factor=1):
    """The right weights of a lane, each step written out."""
    low, high = KEY["lanes"][lane]["range"]
    first = {"bell": 0, "horn": 4}[lane]
    return {str(k): factor * WANTED[(k + first) % 12] for k in range(low, high + 1) if (k + first) % 12 in WANTED}


def by_member(lane):
    steps = sorted(map(int, by_step(lane)))
    zero = sum(k < 0 for k in steps)
    return {str(i - zero): by_step(lane)[str(k)] for i, k in enumerate(steps)}


def long_form():
    return {"patterns": PATTERNS, "passages": {"only": {
        "bell": {"from": {"ref": "five"}, "pitch": by_member("bell")},
        "horn": {"from": {"rotate": [{"ref": "five"}, -4]}, "pitch": by_member("horn")}}}}


def short_form():
    law = {"from": {"ref": "five"}, "origin": "C4", "pitch": {"where": [{"weight": 3, "in": {"ref": "two"}}], "else": 1}}
    return {"patterns": PATTERNS, "passages": {"only": {"bell": law, "horn": json.loads(json.dumps(law))}}}


def verdicts(answer, form):
    text = answer if isinstance(answer, str) else json.dumps(answer)
    return score_trial.score(KEY, text, form)


class Right(unittest.TestCase):
    def right(self, answer, form):
        self.assertEqual(verdicts(answer, form), {("only", "bell"): "right", ("only", "horn"): "right"})

    def test_both_forms(self):
        self.right(long_form(), "long")
        self.right(short_form(), "short")

    def test_the_long_form_is_allowed_beside_the_short(self):
        self.right(long_form(), "short")

    def test_weights_by_step_and_in_proportion(self):
        answer = long_form()
        answer["passages"]["only"] = {lane: {"pitch": by_step(lane, 7)} for lane in KEY["lanes"]}
        self.right(answer, "long")

    def test_a_sieve_with_an_origin_of_its_own(self):
        answer = short_form()
        answer["patterns"]["third"] = {"residue": [12, [0, 3]]}
        for law in answer["passages"]["only"].values():
            law["pitch"]["where"] = [{"weight": 3, "in": {"ref": "third"}, "origin": "Gb4"}]
        self.right(answer, "short")

    def test_an_item_that_favours_nothing(self):
        answer = short_form()
        for law in answer["passages"]["only"].values():
            law["pitch"]["where"].insert(0, {"weight": 9, "in": {"residue": [12, [0]]}})
        self.right(answer, "short")

    def test_words_round_the_answer(self):
        self.right("Here it is {as asked}.\n```json\n%s\n```\nDone." % json.dumps(long_form()), "long")


class Wrong(unittest.TestCase):
    def horn(self, answer, form, verdict):
        self.assertEqual(verdicts(answer, form), {("only", "bell"): "right", ("only", "horn"): verdict})

    def test_one_weight(self):
        answer = long_form()
        answer["passages"]["only"]["horn"]["pitch"]["4"] += 1
        self.horn(answer, "long", "weights")

    def test_one_note_left_out(self):
        answer = long_form()
        del answer["passages"]["only"]["horn"]["pitch"]["4"]
        self.horn(answer, "long", "notes")

    def test_a_sieve_not_turned(self):
        answer = short_form()
        del answer["passages"]["only"]["horn"]["origin"]
        self.horn(answer, "short", "turned")

    def test_the_favoured_notes_not_turned(self):
        answer = short_form()
        answer["passages"]["only"]["horn"]["pitch"]["where"][0]["origin"] = "E3"
        self.horn(answer, "short", "weights")

    def test_a_member_that_is_not_there(self):
        answer = long_form()
        answer["passages"]["only"]["horn"]["pitch"]["40"] = 1
        self.horn(answer, "long", "refused")

    def test_the_short_form_where_it_was_not_given(self):
        answer = long_form()
        answer["passages"]["only"]["horn"] = short_form()["passages"]["only"]["horn"]
        self.horn(answer, "long", "refused")

    def test_forms_that_the_rules_do_not_have(self):
        for change in ({"origin": "H4"}, {"origin": None}, {"pitch": {"where": [], "else": 1}},
                       {"pitch": {"where": [{"weight": 2, "in": {"ref": "two"}}]}},
                       {"pitch": {"where": [{"weight": -1, "in": {"ref": "two"}}], "else": 1}},
                       {"pitch": {"where": [{"weight": True, "in": {"ref": "two"}}], "else": 1}},
                       {"pitch": {"where": [{"weight": 2, "in": {"ref": "none"}}], "else": 1}},
                       {"pitch": {"where": [{"weight": 2, "in": {"residue": [12, [12]]}}], "else": 1}},
                       {"pitch": {"where": [{"weight": 0, "in": {"ref": "two"}}], "else": 0}},
                       {"pitch": {"where": [{"weight": 2, "in": {"ref": "two"}, "of": 1}], "else": 1}}):
            answer = short_form()
            answer["passages"]["only"]["horn"].update(change)
            with self.subTest(change):
                self.horn(answer, "short", "refused")

    def test_an_origin_with_nothing_to_count(self):
        answer = short_form()
        answer["passages"]["only"]["horn"] = {"origin": "C4", "pitch": "any"}
        self.horn(answer, "short", "refused")

    def test_a_law_left_out(self):
        answer = long_form()
        del answer["passages"]["only"]["horn"]
        self.horn(answer, "long", "missing")

    def test_what_cannot_be_read(self):
        for text in ("", "I would rather not.", "{\"patterns\": {", "[1, 2]", "{\"patterns\": {}, \"passages\": []}"):
            with self.subTest(text):
                self.assertEqual(set(verdicts(text, "long").values()), {"unreadable"})


class Report(unittest.TestCase):
    def test_every_run_is_counted(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root / "key.json").write_text(json.dumps(KEY))
            bad = long_form()
            del bad["passages"]["only"]["horn"]["pitch"]["4"]
            for name, text in (("long/big/1.txt", json.dumps(long_form())), ("long/big/2.txt", json.dumps(bad)),
                               ("long/big/3.txt", ""), ("short/big/1.txt", json.dumps(short_form()))):
                (root / name).parent.mkdir(parents=True, exist_ok=True)
                (root / name).write_text(text)
            run = subprocess.run([sys.executable, str(ROOT / "tools" / "score_trial.py"), str(root / "key.json"), str(root)],
                                 capture_output=True, text=True, check=True)
        rows = [[cell.strip() for cell in line.strip("|").split("|")] for line in run.stdout.splitlines() if line.startswith("| long") or line.startswith("| short")]
        # form, model, runs, laws, right, whole runs right, weights, notes, turned, refused, missing, unreadable, each run
        self.assertEqual(rows, [["long", "big", "3", "6", "3", "1", "0", "1", "0", "0", "0", "2", "2, 1, 0"],
                                ["short", "big", "1", "2", "2", "1", "0", "0", "0", "0", "0", "0", "2"]])


if __name__ == "__main__":
    unittest.main()
