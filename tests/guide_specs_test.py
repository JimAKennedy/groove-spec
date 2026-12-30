# SPDX-License-Identifier: Apache-2.0
"""tools/guide_specs.py finds what is wrong with a chapter that builds on a spec of another."""

import json
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "python")]

import guide_specs  # noqa: E402
from groovespec import perform, sounds  # noqa: E402

VOICES = "**Path: One drum, several sounds.** " + guide_specs.PATHS["One drum, several sounds"][0]
DRUMS = "**Path: Drums.** " + guide_specs.PATHS["Drums"][0]


def spec(version=1, hits=8, extra=None, **root):
    lanes = {"hat": {"pulse": "1/16", **(extra or {})}, "kick": {"pulse": "1/16"}}
    statements = [{"play": {"lane": "hat", "pattern": {"euclid": [hits, 16]}}},
                  {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]
    return {"schemaVersion": version, "ensemble": {"lanes": lanes}, "statements": statements + root.pop("more", []), **root}


def chapter(path, marker, document):
    return "# A title\n\n%s\n\n<!-- live: %s -->\n```json\n%s\n```\n" % (path, marker, json.dumps(document))


def faults(first, marker="one"):
    """What is wrong when a chapter of the path on voices starts with `first`, after a drum chapter with one spec."""
    chapters = {"01-a": chapter(DRUMS, "hats", spec()), "02-b": chapter(VOICES, marker, first)}
    return guide_specs.faults(perform, sounds, chapters)[1]


VOICED = spec(4, extra={"voices": ["closed", "open"]}, more=[{"voice": {"lane": "hat", "cycle": ["closed", "open"]}}])


class BuildsOn(unittest.TestCase):
    def test_one_that_only_adds(self):
        self.assertEqual(faults(VOICED, "one builds on 01-a/hats"), [])
        drawn = spec(5, seed=7, more=[{"law": {"lane": "hat", "keep": "1/2"}}])
        self.assertIn("is in version 5", "".join(faults(drawn, "one builds on 01-a/hats")))
        self.assertEqual(guide_specs.unlike(drawn, spec(), perform, sounds), None)

    def test_the_first_spec_says_what_it_builds_on(self):
        self.assertEqual(faults(VOICED), ["02-b: its first spec does not say which spec of another chapter it builds on"])

    def test_the_other_must_be_there(self):
        self.assertEqual(faults(VOICED, "one builds on 01-a/hat"), ["02-b: one builds on 01-a/hat, and there is no such spec"])
        self.assertEqual(faults(VOICED, "one builds on 02-b/one"), ["02-b: one builds on 02-b/one, which is in the same chapter"])

    def test_other_onsets_are_found(self):
        wrong = faults(spec(4, hits=9), "one builds on 01-a/hats")
        self.assertEqual(wrong, ["02-b: without what it adds, one has other hits of hat than 01-a/hats"])
        self.assertEqual(guide_specs.unlike(spec(hits=8), spec(hits=8), perform, sounds), None)

    def test_another_lane_is_found(self):
        more = spec(4)
        more["ensemble"]["lanes"]["snare"] = {"pulse": "1/16"}
        more["statements"].append({"play": {"lane": "snare", "pattern": {"euclid": [2, 16]}}})
        self.assertEqual(faults(more, "one builds on 01-a/hats"), ["02-b: without what it adds, one has other hits of snare than 01-a/hats"])

    def test_passages_are_followed(self):
        def arranged(*bars, laws=()):
            return {"schemaVersion": 5, "seed": 1, "meter": "4/4", "ensemble": {"lanes": {"hat": {"pulse": "1/16"}}},
                    "passages": {name: {"statements": [{"play": {"lane": "hat", "pattern": {"euclid": [hits, 16]}}}, *laws]}
                                 for name, hits in (("a", 4), ("b", 8))},
                    "arrangement": [{"passage": name, "bars": long} for name, long in bars]}
        law = {"law": {"lane": "hat", "keep": "1/2", "again": "repeat"}}
        same = [("a", 2), ("b", 2)]
        self.assertIsNone(guide_specs.unlike(arranged(*same, laws=[law]), arranged(*same), perform, sounds))
        self.assertEqual(guide_specs.unlike(arranged(("a", 2), ("b", 1)), arranged(*same), perform, sounds), "hat")


class DrumsAlone(unittest.TestCase):
    def wrong(self, first, marker="hats"):
        return "".join(guide_specs.faults(perform, sounds, {"01-a": chapter(DRUMS, marker, first)})[1])

    def test_a_length_and_times_are_for_drums(self):
        entries = [{"passage": "a", "length": "3/2", "times": 2}]
        play = {"play": {"lane": "hat", "pattern": {"euclid": [4, 16]}}}
        self.assertEqual(self.wrong({"schemaVersion": 8, "ensemble": {"lanes": {"hat": {"pulse": "1/16"}}},
                                     "passages": {"a": {"statements": [play]}}, "arrangement": entries}), "")

    def test_nothing_of_a_later_path_is(self):
        self.assertEqual(self.wrong(spec(8)), "")
        turns = {"play": {"lane": "low", "pattern": {"euclid": [4, 16]}, "then": [{"at": 1, "pattern": {"euclid": [5, 16]}}]}}
        low = {"ensemble": {"lanes": {"low": {"pulse": "1/16"}}}, "meter": "4/4"}
        for name, one in {
            "voices": VOICED, "seed": spec(8, seed=7),
            "law": spec(8, more=[{"law": {"lane": "hat", "keep": "1/2"}}]),
            "then": {"schemaVersion": 8, **low, "statements": [turns]},
            "length": spec(8, extra={"lengths": ["1/8"]}, more=[{"length": {"lane": "hat", "cycle": ["1/8"]}}]),
            "moduli": spec(8, patterns={"p": {"moduli": [{"residue": [8, [0]]}, {"8": 7}]}}),
        }.items():
            self.assertIn("01-a: hats has %s, which" % name, self.wrong(one), name)
        self.assertIn("01-a: hats has law, which", self.wrong(spec(4, more=[{"law": {}}]), "hats refused"))
        within = {"schemaVersion": 8, "seed": 1, **low, "arrangement": [{"passage": "a", "bars": 1}],
                  "passages": {"a": {"statements": [turns]}}}
        self.assertIn("01-a: hats has then, which", self.wrong(within))


class RepeatAndRedraw(unittest.TestCase):
    def test_the_two_playings_of_chapter_17(self):
        texts = {spec["name"]: spec["text"] for spec in guide_specs.specs()[0] if spec["chapter"] == "17-repeat-or-redraw"}

        def playings(name):
            result = perform(texts[name].encode("utf-8"))
            lanes = result["passages"]["groove"]["lanes"]
            return [[(lane, pulse) for lane in lanes for pulse in range(16) if sounds(lanes[lane], pulse, before)]
                    for before in range(len(result["arrangement"]))]

        first, second = playings("same-twice")
        again, anew = playings("new-each-time")
        self.assertEqual(first, second)
        self.assertEqual(first, again)
        self.assertNotEqual(again, anew)


if __name__ == "__main__":
    unittest.main()
