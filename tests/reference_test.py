# SPDX-License-Identifier: Apache-2.0
"""What tools/make_reference.py takes from a header and a module, and what it refuses to leave out."""

import copy
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
sys.dont_write_bytecode = True

import make_reference as make  # noqa: E402
import reference_examples as examples  # noqa: E402

HEADER = """// SPDX-License-Identifier: Apache-2.0
//
// What the file is for.
//
// More of it.
#pragma once

#include <vector>

namespace groovespec {

struct Later;

// A thing,
// said in two lines.
struct Thing {
  int a = 0;  // the first
  // On its own line.
  std::vector<int> b = {};
};
inline bool operator==(const Thing& a, const Thing& b) {
  return a.a == b.a;
}

// What it does.
int doIt(const Thing& thing,
         int times = 1);

// A class.
class Closed {
public:
  int open() const;

private:
  int shut_;
};

}  // namespace groovespec
"""


class Headers(unittest.TestCase):
    def test_a_header_gives_what_it_declares_with_its_comments(self):
        about, found = make.header(HEADER, "thing.h")
        self.assertEqual(about, ["What the file is for.", "More of it."])
        self.assertEqual([each.name for each in found], ["Thing", "doIt", "Closed"])
        self.assertEqual(found[0].says, ["A thing, said in two lines."])
        self.assertIn("  int a = 0;  // the first\n  // On its own line.\n", found[0].code)
        self.assertTrue(found[0].code.endswith("};\nbool operator==(const Thing& a, const Thing& b);"))
        self.assertEqual(found[1].code, "int doIt(const Thing& thing,\n         int times = 1);")
        self.assertEqual(found[2].code, "class Closed {\npublic:\n  int open() const;\n};")

    def test_a_name_without_a_comment_is_a_fault(self):
        with self.assertRaisesRegex(make.Fault, "thing.h: doIt has no comment"):
            make.header(HEADER.replace("// What it does.\n", ""), "thing.h")

    def test_a_section_becomes_a_link_or_a_fault(self):
        said = make.prose("It is so (design §3.10).")
        self.assertRegex(said, r"^It is so \(design \[§3\.10\]\(\.\./language-design\.md#310-[a-z0-9-]+\)\)\.$")
        with self.assertRaisesRegex(make.Fault, "§9.9"):
            make.prose("As §9.9 says.")

    def test_what_markdown_would_take_is_escaped(self):
        self.assertEqual(make.prose("a * b_c <T> in [0, n) but `a * b_c <T>`"),
                         r"a \* b\_c \<T> in \[0, n) but `a * b_c <T>`")


class Modules(unittest.TestCase):
    MODULE = """/** The way in. */
export function load() {
  return 1;
}
/** A piece. */
class Piece {
  #at;
  /** Its text. */
  json;
  constructor(at) {
    this.#at = at;
  }
  /**
   * The hits from `from`,
   * in order.
   */
  hitsBetween(from, to) {
    return [];
  }
}
"""

    def test_a_module_gives_what_it_exports_and_its_public_members(self):
        found = make.module(self.MODULE)
        self.assertEqual([(each.name, each.code, each.says) for each in found], [
            ("load", "load()", ["The way in."]),
            ("Piece", None, ["A piece."]),
            ("json", "json", ["Its text."]),
            ("hitsBetween", "hitsBetween(from, to)", ["The hits from `from`, in order."])])

    def test_a_member_without_a_comment_is_a_fault(self):
        with self.assertRaisesRegex(make.Fault, "json has no comment"):
            make.module(self.MODULE.replace("  /** Its text. */\n", ""))


class Examples(unittest.TestCase):
    """These run the command, which the doc-discipline token has built."""

    def setUp(self):
        self.refused, self.members = copy.deepcopy(examples.REFUSED), copy.deepcopy(examples.MEMBERS)

    def test_the_kinds_are_those_that_the_library_gives(self):
        self.assertIn("too-much-work", make.kinds())
        self.assertIn("malformed", make.kinds())

    def test_a_kind_without_an_example_is_a_fault(self):
        left = [each for each in self.refused if each.kind != "circular-name"]
        with self.assertRaisesRegex(make.Fault, "circular-name"):
            make.refusals_page(left)

    def test_an_example_of_another_kind_is_a_fault(self):
        self.refused[0].spec = self.refused[-2].spec
        with self.assertRaisesRegex(make.Fault, "not-json.*too-much-work"):
            make.refusals_page(self.refused)

    def member(self, name):
        return next(each for each in self.members if each.name == name)

    def test_a_member_without_an_example_is_a_fault(self):
        with self.assertRaisesRegex(make.Fault, r"pitch\.notes"):
            make.declaration_page([each for each in self.members if each.name != "pitch.notes"])

    def test_a_wrong_version_is_a_fault_both_ways(self):
        self.member("laws").since = 6
        with self.assertRaisesRegex(make.Fault, "laws.*version 5"):
            make.declaration_page(self.members)
        self.member("laws").since = 4
        with self.assertRaisesRegex(make.Fault, "laws.*version 4"):
            make.declaration_page(self.members)

    def test_a_spec_that_does_not_need_the_member_is_a_fault(self):
        self.member("maxLanes").spec = self.member("maxPeriod").spec
        with self.assertRaisesRegex(make.Fault, "maxLanes"):
            make.declaration_page(self.members)


if __name__ == "__main__":
    unittest.main()
