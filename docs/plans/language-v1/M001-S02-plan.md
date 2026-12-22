---
class: gated
---

# M001/S02 — plan: a document is read or refused

**Slice:** `M001/S02` in `docs/plans/language-v1/ledger.md`
**Design:** `M001-S02-design.md`, approved 2026-12-21
**Decisions:** `M001-decisions.md`, including those recorded under "planning M001/S02",
which settle what the design leaves open and bind this plan

## Task status

- [x] Task 1 — The JSON parser, the second library, and the rules of JSON text
- [x] Task 2 — Pattern expressions read from JSON
- [x] Task 3 — Documents: lanes, pulses, named patterns and `play`, or one malformed fault
- [x] Task 4 — Reserved constructs are unsupported, by name
- [x] Task 5 — Capabilities: the declaration, and the check against it
- [x] Task 6 — The schemas, the labelled examples, and the `schema` token
- [x] Task 7 — Mutated documents never crash the reader, and CI

## Definition of Done

- [x] A JSON schema exists, and every version 1 example in the language design
      validates against it
- [x] Reading a valid document yields its lanes, pulses, named patterns and `play`
      statements, accents included
- [x] A malformed document is refused with the location of the fault and the reason
- [x] Every construct the design reserves is reported as unsupported by name, and
      never as malformed or by silence
- [x] A document checked against an engine's declared capabilities yields every
      missing capability, each naming its statement

## Validation

| Token | Command |
|---|---|
| `format` | `pre-commit run --all-files` |
| `doc-discipline` | `jk-standards all` |
| `unit` | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build --parallel && ctest --test-dir build --output-on-failure` |
| `asan` | `cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DGROOVESPEC_SANITIZER=asan && cmake --build build-asan --parallel && ctest --test-dir build-asan --output-on-failure` |
| `schema` | `python3 tools/check_schema.py` |

Python tokens run with `.venv` active, as in S01: `uv venv -p 3.12 .venv && uv pip
install -r tools/requirements.txt`, then `. .venv/bin/activate`.
`tools/requirements.txt` already pins `jsonschema==4.26.0`. The `schema` token
exists from Task 6; before then the slice's other four tokens are the gate.

Every commit carries one trailer paragraph:

```
Plan: docs/plans/language-v1/ledger.md
Slice: M001/S02
Rows: <the rows the task closes, omitted when it closes none>
```

`.github/docs-drift-map.yml` maps `schema/**`, `include/**` and `src/**` to the
language design. Tasks 1 to 6 each state the rules their code follows in
`docs/language-design.md`, in the same commit, so none carries
`Docs-Not-Affected`. Task 7 changes only tests, which are not mapped, and needs no
trailer either. A fix commit that changes `src/**` or `include/**` and no rule
carries `Docs-Not-Affected: <reason>`.

Every new C++ file starts with `// SPDX-License-Identifier: Apache-2.0`, every
Python file with `# SPDX-License-Identifier: Apache-2.0`, and each schema file
with `"$comment": "SPDX-License-Identifier: Apache-2.0"` as its first member. Test
documents carry no licence line: JSON has no comments, and a member would change
what the document is.

Never read or copy code from Poly, which is GPL. Do not correct the sign of
`rotate` in §5.1 of the language design; S03 does that, and §5.1 must still
validate as it stands.

**Where the code lives.** `groovespec` keeps exactly `src/pattern.cpp`,
`src/onsets.cpp` and `src/evaluate.cpp`. Every JSON source goes into
`groovespec_json`: `src/json.cpp` (Task 1), `src/expression.cpp` (Task 2),
`src/read.cpp` (Task 3) and `src/capabilities.cpp` (Task 5). `src/json.h` and
`src/expression.h` are internal: no public header includes them.

**Locations.** A problem's `pointer` is an RFC 6901 JSON Pointer, each key escaped
with `~0` for `~` and `~1` for `/`. Its `line` and `column` are those of the first
character of the value the pointer names: `{`, `[`, `"`, a digit, `-`, `t`, `f` or
`n`. Lines are counted from 1 and end at `\n`; `\r` is an ordinary character.
Columns are counted from 1 in Unicode code points, so `é` is one column. For text
that is not JSON, `pointer` is empty (`std::nullopt`), and the line and column are
those of the first character that cannot continue a JSON text, or one past the
last character when the text ends too soon.

---

## Task 1 — The JSON parser, the second library, and the rules of JSON text

**Consumes:** the S01 build. **Produces:** target `groovespec_json` (alias
`groovespec::groovespec_json`), the internal parser `groovespec::json::parse` in
`src/json.h`, the evidence file, and §4.2 of the language design with its first
rules, which Tasks 2 to 4 extend.

**Files:** create `src/json.h`, `src/json.cpp`, `tests/json_test.cpp`,
`docs/plans/language-v1/evidence/M001-S02.md`. Modify `CMakeLists.txt`,
`tests/CMakeLists.txt`, `docs/language-design.md`, `.github/docs-drift-map.yml`.

1. Write `tests/json_test.cpp`, including `json.h` as `#include "json.h"`, with
   these tests. Each expected `ParseError` checks `pointer`, `line` and `column`;
   none compares `reason`.
   - `Json.ParsesEveryType`: `{"a": null, "b": true, "c": false, "d": -12,
     "e": 1.5e3, "f": "x\u00e9\n", "g": [1, {}]}` gives an `Object` whose members
     are `a` to `g` in that order, with types `Null`, `Bool` (true), `Bool`
     (false), `Integer` (−12), `Number` (text `1.5e3`), `String` (bytes
     `x\xC3\xA9\n`) and `Array` (an `Integer` 1 and an empty `Object`).
   - `Json.IntegersAreExact`: `4` is `Integer` 4; `4.0` and `4e0` are `Number`;
     `-0` is `Integer` 0; `9223372036854775807` and `-9223372036854775808` are
     `Integer` and exact; `9223372036854775808` is refused with pointer `""` at
     1:1; `[1, 9223372036854775808]` is refused with pointer `/1` at 1:5;
     `[-9223372036854775809]` with pointer `/0` at 1:2.
   - `Json.DuplicateKeysAreRefused`: `{"a": 1, "a": 2}` is refused with pointer
     `/a` at 1:15, the second value; `{"a": 1, "\u0061": 2}` with pointer `/a`,
     since keys are compared after escapes are read; `{"x": {"k": 1, "k": 2}}`
     with `/x/k`; `{"a/b": 1, "a/b": 2}` with `/a~1b`; `{"m~": 1, "m~": 2}` with
     `/m~0`.
   - `Json.PositionsCountCodePoints`: in `["é", 2]` the `2` is at 1:7; in
     `{"a":\n  [1,\n   true]}` the `true` is at 3:4 and the array at 2:3.
   - `Json.SyntaxErrorsHaveNoPointer`, each refused with `pointer` empty: the
     empty text at 1:1; `{` at 1:2; `{"a": 1,}` at 1:9; `[1 2]` at 1:4;
     `{"a" 1}` at 1:6; `[01]` at 1:3; `[1.]` at 1:4; `nul` at 1:4; `"abc` at 1:5;
     `[1] x` at 1:5; `{"a":1}\n\n]` at 3:1; a string holding the raw byte 0x01 at
     1:2; a string holding the raw byte 0xFF at 1:2; `"\ud800"`, a lone surrogate,
     at 1:2; the text `\xEF\xBB\xBF{}`, which starts with a byte order mark, at
     1:1; `[NaN]` at 1:2.
   - `Json.DeepNestingIsRefused`: 64 `[` followed by 64 `]` parses; 100,000 `[`
     is refused, with no crash, with pointer `/0` repeated 64 times at 1:65, the
     sixty-fifth `[`; 100,000 repetitions of `{"a":` are refused with pointer
     `/a` repeated 64 times.
   - `Json.SurroundingWhitespaceIsAllowed`: ` \t\r\n{} \n` parses to an empty
     `Object` at 2:1.
2. Edit `CMakeLists.txt`. Replace the `file(GLOB ...)` of `src/*.cpp` with an
   explicit list: `add_library(groovespec STATIC src/pattern.cpp src/onsets.cpp
   src/evaluate.cpp)`. Add `add_library(groovespec_json STATIC src/json.cpp)`,
   alias `groovespec::groovespec_json`, `target_link_libraries(groovespec_json
   PUBLIC groovespec)`, public include `$<BUILD_INTERFACE:.../include>`, private
   include `src`, and the same warning options as `groovespec`. A comment says
   that `groovespec_json` holds the only JSON code in the project and that an
   engine building patterns in code links `groovespec` alone.
3. Edit `tests/CMakeLists.txt`: link `groovespec_tests` to `groovespec_json`
   instead of `groovespec`, and add `${PROJECT_SOURCE_DIR}/src` as a private
   include directory, with a comment that the tests reach the internal parser
   there.
4. Run `unit` and watch it fail: CMake stops at configure because
   `src/json.cpp` does not exist yet, or, if the file is created first, the
   compile stops because `json.h` does not. Either is the right reason.
5. Write `src/json.h` in `namespace groovespec::json`:
   ```cpp
   struct Member;
   struct Value {
       enum class Type { Null, Bool, Integer, Number, String, Array, Object };
       Type type = Type::Null;
       bool boolean = false;
       std::int64_t integer = 0;
       std::string text;              // String: decoded UTF-8. Number: as written.
       std::vector<Value> items;      // Array, in order
       std::vector<Member> members;   // Object, in the order written
       std::size_t line = 0, column = 0, offset = 0;  // offset: byte index
   };
   struct Member { std::string key; Value value; };
   struct ParseError {
       std::optional<std::string> pointer;  // empty: the text is not JSON
       std::size_t line = 0, column = 0;
       std::string reason;
   };
   constexpr std::size_t kMaxDepth = 64;
   std::variant<Value, ParseError> parse(std::string_view text);
   std::string pointerToken(std::string_view key);  // RFC 6901 escaping
   ```
   The opening comment says the parser is internal, strict RFC 8259, refuses
   what the tests above refuse, and recurses at most `kMaxDepth` deep, counting
   arrays and objects with the root as depth 1.
6. Write `src/json.cpp`: a recursive-descent parser that carries the line, the
   column, the byte offset and a stack of pointer tokens. Integers are
   accumulated by hand with an overflow check, never with `strtoll` or a
   floating-point conversion. A number with a fraction or exponent keeps its
   text. Strings are checked as UTF-8 (no overlong forms, no encoded surrogates,
   nothing above U+10FFFF), raw bytes below 0x20 are refused, and `\u` escapes
   combine surrogate pairs; a lone surrogate is refused at its backslash. A key
   is compared with the earlier keys of its object after its escapes are read.
   Opening a sixty-fifth level is refused before descending, at its bracket,
   with the pointer of that value. Anything outside strings that is not JSON
   whitespace or a JSON token is refused, including a leading byte order mark.
7. Run `unit` and `asan` and watch them pass.
8. Edit `docs/language-design.md` §4. In the bullets under the shape table, add
   one for `patterns`: it holds named pattern expressions, which statements and
   other named patterns refer to with `ref` (§3.1). It states the rule, worded: "Reading a document
   does not evaluate it. When a document is checked or performed, every named
   pattern is checked, used or not: the document is refused when any named
   pattern is invalid, whether or not a statement uses it. Problems in
   statements are reported first, then those in named patterns no statement
   reaches, in the order the names are written." Then add `### 4.2 Reading a document` after
   §4.1, opening with one sentence: a reader either returns the document or
   refuses it, with the location of each problem as a JSON Pointer. Its first
   paragraph, *JSON text*, states: the text is JSON as RFC 8259 defines it, with
   no byte order mark, and its root is an object; no key appears twice in one
   object, keys being compared after escapes are read; an integer is written
   without a fraction or exponent, so `4.0` and `4e0` are not integers, and
   every integer in the text, inside a reserved construct too, fits in 64 bits;
   arrays and objects nest at most 64 deep, counting the root, which no version 1
   document approaches; a lone surrogate escape is refused. It states where these
   faults are: a repeated key at its second value, an integer at its first
   character, a sixty-fifth level at its bracket, each with its pointer; any
   other fault in the text has no pointer, only the line and column where parsing
   failed, columns counting code points.
9. Create `docs/plans/language-v1/evidence/M001-S02.md` with the frontmatter
   `class: gated` and the heading `# M001/S02 — evidence`, as S01's evidence file
   has, and add it to `cannot_drift` in `.github/docs-drift-map.yml` with the
   reason S01's evidence entry gives.
10. Run `format` and `doc-discipline`, then commit.

**Check:** `unit` and `asan`. **Rows:** none.

## Task 2 — Pattern expressions read from JSON

**Consumes:** `json::parse` and `json::Value`. **Produces:** `Problem` and `Pulse` in
`include/groovespec/document.h`; in the internal `src/expression.h`,
`detail::Reading` and `detail::readExpression`, which Task 3's reader calls for
every expression, and the shared syntax `detail::isName`, `detail::parsePulse`
and `detail::kOperatorNames`, which Task 3 uses for lane and pattern names and
pulses and Task 5 for a declaration's `operators` and `pulses`. No other file
re-implements them.

**Files:** create `include/groovespec/document.h`, `src/expression.h`,
`src/expression.cpp`, `tests/expression_test.cpp`. Modify `CMakeLists.txt`,
`docs/language-design.md`.

1. Write `tests/expression_test.cpp`. Its helper parses a text with
   `json::parse`, calls `readExpression(value, "/p", 1, reading)`, and returns
   the pattern or the malformed problem. Tests:
   - `Expression.EachOperator`: `{"euclid": [5, 16]}` is
     `Pattern::euclid(5, 16)`; `{"residue": [8, [0, 1, 7]]}` is
     `residue(8, {0, 1, 7})`; `{"cells": [3, 3, 2]}` is `cells({3, 3, 2})`;
     `{"fixed": [4, 12], "steps": 16}` and `{"steps": 16, "fixed": [4, 12]}` are
     both `fixed({4, 12}, 16)`; `{"union": [{"euclid": [3, 8]}, {"ref": "a"}]}`
     is `unite({euclid(3, 8), ref("a")})`; `intersect` likewise;
     `{"complement": {"ref": "sieve"}}` is `complement(ref("sieve"))`;
     `{"rotate": [{"cells": [3, 3, 4, 2]}, -1]}` is
     `rotate(cells({3, 3, 4, 2}), -1)`; `{"ref": "k-1_b"}` is `ref("k-1_b")`.
   - `Expression.ReadingDoesNotEvaluate`: `{"euclid": [5, 4]}`,
     `{"residue": [8, [9]]}`, `{"cells": []}`, `{"union": []}` and
     `{"ref": "nowhere"}` each read as their pattern, with no problem.
   - `Expression.FourLevelsCountingTheLeaf`: three `complement`s around
     `{"euclid": [4, 16]}` read; four are refused at
     `/p/complement/complement/complement/complement`.
   - `Expression.RefIsALeaf`: three `complement`s around `{"ref": "x"}` read.
   - `Expression.FifthLevelInsideCombinators`:
     `{"union": [{"intersect": [{"complement": {"rotate": [{"euclid": [1, 4]}, 1]}}]}]}`
     is refused at `/p/union/0/intersect/0/complement/rotate/0`.
   - `Expression.ShapeFaultsPointAtTheValue`, each refused at the pointer given:
     `5` at `/p`; `{}` at `/p`; `{"euclid": [4, 16], "rotate": 1}` at `/p`;
     `{"spin": 1}` at `/p/spin`; `{"fixed": [0]}` at `/p`;
     `{"euclid": [1, 4], "steps": 4}` at `/p/steps`; `{"euclid": [4]}`,
     `{"euclid": [4, 16, 1]}` and `{"euclid": "4,16"}` at `/p/euclid`;
     `{"euclid": [4.0, 16]}` at `/p/euclid/0`; `{"residue": [8, 3]}` at
     `/p/residue/1`; `{"residue": [8]}` at `/p/residue`; `{"cells": 3}` at
     `/p/cells`; `{"cells": [2, "2"]}` at `/p/cells/1`;
     `{"fixed": 0, "steps": 4}` at `/p/fixed`; `{"fixed": [0], "steps": "4"}` at
     `/p/steps`; `{"union": {}}` at `/p/union`; `{"union": [5]}` at `/p/union/0`;
     `{"complement": []}` at `/p/complement`;
     `{"rotate": [{"euclid": [1, 4]}]}` at `/p/rotate`;
     `{"rotate": [1, {"euclid": [1, 4]}]}` at `/p/rotate/0`;
     `{"rotate": [{"euclid": [1, 4]}, 1.5]}` at `/p/rotate/1`; `{"ref": 5}` and
     `{"ref": "kick.low"}` at `/p/ref`.
   - `Expression.KeysBeforeValues`: `{"euclid": [4.0, 16], "spin": 1}` is refused
     at `/p/spin`, and `{"euclid": [4.0, 16], "rotate": 1}` at `/p`: an
     expression's keys are checked before its arguments.
   - `Expression.SharedSyntax`: `isName` accepts `kick`, `k-1_b` and `A`, and
     refuses the empty string, `1kick`, `kick.low`, `kick low`, `kick/a` and `é`; `parsePulse`
     reads `"1/16"` as `Pulse{1, 16}` and `"2/32"` as `Pulse{1, 16}`, and refuses
     `"1/0"`, `"0/16"`, `"01/16"`, `"+1/16"`, `"1/16 "`, `"16"` and
     `"9223372036854775808/1"`; `kOperatorNames` is exactly `euclid`, `residue`,
     `cells`, `fixed`, `union`, `intersect`, `complement`, `rotate`, `ref`, in
     that order.
   - `Expression.ProblemCarriesLineAndColumn`: `{"union": [{"euclid": [1, 4]},\n {"residue": [8, 3]}]}`
     is refused at `/p/union/1/residue/1`, line 2, column 18, kind `Malformed`.
2. Run `unit` and watch it fail to compile.
3. Write `include/groovespec/document.h` with the design's `Problem`, with one
   change: `pointer` is `std::optional<std::string>`, empty only for text that is
   not JSON (see `M001-decisions.md`); and the design's `Pulse`, with
   `operator==` and `operator!=` (see `M001-decisions.md`). Its opening comment says reading checks
   shape and does not evaluate, and that S01's `evaluate` decides whether
   arguments are legal. Task 3 adds the rest of the design's interface to this
   header.
4. Write `src/expression.h` in `namespace groovespec::detail`:
   ```cpp
   struct Reading {
       std::optional<Problem> malformed;   // the first, which stops reading
       std::vector<Problem> unsupported;   // collected; sorted by Task 4's reader
   };
   bool isName(std::string_view);                  // ^[A-Za-z][A-Za-z0-9_-]*$, ASCII
   std::optional<Pulse> parsePulse(std::string_view);  // "p/q", reduced; empty if not
   extern const std::array<const char*, 9> kOperatorNames;  // the §3.1 operators
   // The expression `value`, at `pointer`, nesting level `level` (1 for the top of
   // a definition, a `pattern` or an `accent`). Empty when it recorded a problem.
   std::optional<Pattern> readExpression(const json::Value& value, const std::string& pointer,
                                         int level, Reading& reading);
   ```
   Write `src/expression.cpp`, and add it to `groovespec_json`. In this order:
   a `level` above 4 is malformed at the expression; a value that is not an
   object is malformed at it; each key, in the order written, must be one of the
   nine §3.1 operators, or `steps` beside `fixed`, else it is malformed at its
   value; then the expression has exactly one operator, and `fixed` has `steps`,
   else it is malformed at the expression; then the arguments are read in the
   order written. The shapes: `euclid` an array of two integers; `residue` an
   array of an integer and an array of integers; `cells` and `fixed` arrays of
   integers; `steps` an integer; `union` and `intersect` arrays of expressions;
   `complement` an expression; `rotate` an array of an expression and an
   integer; `ref` a string for which `isName` holds: a letter followed by
   letters, digits, `_` and `-`, in ASCII. `parsePulse` accepts two numbers
   written as ASCII digits with no sign and no leading zero, separated by `/`,
   each within 64 bits, and returns them reduced by their gcd. The keys pass
   takes operator names from `kOperatorNames`. A wrong type is malformed at that value, and an array of
   the wrong length at the array. Operands are read at `level + 1`. Nothing is
   evaluated and no value is checked beyond its shape.
5. Run `unit` and `asan` and watch them pass.
6. Edit §4.2 of the language design. Add the paragraph *Expressions*: an
   expression is an object with exactly one operator key, except `fixed`, which
   has `steps` beside it; the shape each operator's arguments take, as in step
   4; a `ref` holds a name; an expression nests at most four levels, counting the
   leaf, a `ref` being a leaf, and an expression at the fifth level is the fault;
   reading checks shape only, and argument values and names are refused when the
   pattern is evaluated (§3.1). Add the paragraph *Which fault is reported*,
   with its first rule, for expressions: the level, then the keys in the order
   written, then the count of operators, then the arguments in the order
   written. Task 3 extends this paragraph to whole documents.
7. Run `format` and `doc-discipline`, and commit.

**Check:** `unit`. **Rows:** none.

## Task 3 — Documents: lanes, pulses, named patterns and `play`, or one malformed fault

**Consumes:** `json::parse`, `readExpression`, `Problem`. **Produces:**
`Pulse`, `Lane`, `Play`, `Document` and `read`; the test documents under
`tests/documents/valid/` and `tests/documents/malformed/`; the test helper
`tests/documents.h`; test suite `Malformed`.

**Files:** create `src/read.cpp`, `tests/documents.h`, `tests/read_test.cpp`,
`tests/malformed_test.cpp`, `tests/consumer/json_main.cpp`, and the documents
listed in steps 1 and 2. Modify `include/groovespec/document.h`,
`CMakeLists.txt`, `tests/CMakeLists.txt`, `tests/consumer/CMakeLists.txt`,
`docs/language-design.md`. Uses `isName` and `parsePulse` from
`src/expression.h`.

1. Write `tests/documents/valid/`:
   - `section-4.json`: the §4 example of the language design, verbatim.
   - `psappha.json`: the §5.1 example, verbatim, including `rotate` by `1`.
   - `silence.json`: `{"schemaVersion": 1, "ensemble": {"lanes": {}}, "statements": []}`.
   - `pulse-per-lane.json`:
     ```json
     {"schemaVersion": 1,
      "ensemble": {"lanes": {
        "kick": {"pulse": "1/16"},
        "clave": {"pulse": "1/12"},
        "hat": {"pulse": "2/32"}}},
      "statements": [
        {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
        {"play": {"lane": "clave", "pattern": {"cells": [3, 3, 2, 2, 2]}}},
        {"play": {"lane": "hat", "pattern": {"residue": [2, [1]]}}}]}
     ```
   - `every-operator.json`:
     ```json
     {"schemaVersion": 1,
      "ensemble": {"lanes": {
        "kick": {"pulse": "1/16", "stratum": "low"},
        "snare": {"pulse": "1/16", "stratum": "mid"},
        "hat": {"pulse": "1/16", "stratum": "high"},
        "clave": {"pulse": "1/12"},
        "bell": {"pulse": "1/8"}}},
      "patterns": {
        "zeta": {"union": [{"intersect": [{"residue": [4, [0]]}, {"residue": [3, [0, 2]]}]},
                           {"residue": [6, [5]]}]},
        "alpha": {"complement": {"ref": "zeta"}}},
      "statements": [
        {"play": {"lane": "kick", "pattern": {"euclid": [5, 16]}, "accent": {"residue": [16, [0]]}}},
        {"play": {"lane": "snare", "pattern": {"fixed": [4, 12], "steps": 16}}},
        {"play": {"lane": "hat", "pattern": {"ref": "alpha"}, "accent": {"cells": [3, 3, 2]}}},
        {"play": {"lane": "clave", "pattern": {"rotate": [{"cells": [3, 3, 4, 2]}, -1]}}},
        {"play": {"lane": "bell", "pattern": {"ref": "zeta"}}}]}
     ```
2. Write `tests/documents/malformed/`, one file per rule. Each is the base
   document below with the change given; lines are numbered from 1, and the
   base is these three lines, each ending in a newline:
   ```
   {"schemaVersion": 1,
    "ensemble": {"lanes": {"kick": {"pulse": "1/16"}}},
    "statements": [{"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]}
   ```
   | File | Change |
   |---|---|
   | `not-json.json` | line 3 ends `}}}],}` instead of `}}}]}` |
   | `duplicate-key.json` | line 2 is ` "ensemble": {"lanes": {"kick": {"pulse": "1/16"}, "kick": {"pulse": "1/8"}}},` |
   | `integer-as-float.json` | `[4, 16]` on line 3 is `[4.0, 16]` |
   | `schema-version-string.json` | line 1 is `{"schemaVersion": "1",` |
   | `lanes-missing.json` | line 2 is ` "ensemble": {},` |
   | `name-with-dot.json` | `kick` is `kick.low` on lines 2 and 3 |
   | `pulse-zero-denominator.json` | `"1/16"` is `"1/0"` |
   | `stratum-unknown.json` | line 2 is ` "ensemble": {"lanes": {"kick": {"pulse": "1/16", "stratum": "loud"}}},` |
   | `patterns-not-object.json` | a line ` "patterns": [],` inserted after line 2, so the statements are line 4 |
   | `two-operators.json` | `{"euclid": [4, 16]}` is `{"euclid": [4, 16], "rotate": 1}` |
   | `argument-shape.json` | `{"euclid": [4, 16]}` is `{"residue": [8, 3]}` |
   | `nesting-five.json` | line 3 is ` "statements": [{"play": {"lane": "kick", "pattern":` and line 4 is `   {"complement": {"complement": {"complement": {"complement": {"euclid": [4, 16]}}}}}}}]}` |
   | `statement-empty.json` | line 3 is ` "statements": [{}]}` |
   | `undeclared-lane.json` | `"lane": "kick"` is `"lane": "cowbell"` |
   | `two-plays.json` | line 3 ends `}}},` and line 4 is sixteen spaces then `{"play": {"lane": "kick", "pattern": {"euclid": [3, 8]}}}]}` |
   | `key-not-allowed.json` | line 2 is ` "ensemble": {"lanes": {"kick": {"pulse": "1/16", "colour": "red"}}},` |
3. Write `tests/documents.h`: `documentText(relative)` returns the bytes of
   `GROOVESPEC_SOURCE_DIR "/tests/documents/" + relative`, read in binary mode,
   and `documentsIn(directory)` returns the `.json` files directly in that
   directory, relative to `tests/documents/`, sorted, using `std::filesystem`.
4. Write `tests/read_test.cpp`:
   - `Read.SectionFourExample`: `valid/section-4.json` reads to lanes `kick`
     (`Pulse{1, 16}`, stratum `low`) and `snare` (`Pulse{1, 16}`, `mid`), in that
     order; patterns `{"backbeat": fixed({4, 12}, 16)}` with `patternOrder`
     `{"backbeat"}`; plays `{0, "kick", euclid(4, 16), residue(16, {0})}` and
     `{1, "snare", ref("backbeat"), no accent}`.
   - `Pulse.PerLane`: `valid/pulse-per-lane.json` reads to lanes `kick`, `clave`,
     `hat` in that order, with pulses `Pulse{1, 16}`, `Pulse{1, 12}` and
     `Pulse{1, 16}`, the last reduced from `"2/32"`; `kick` and `clave` differ.
   - `Read.EveryOperator`: `valid/every-operator.json` reads to plays whose
     patterns and accents equal the factory-built formulas of step 1 in statement
     order, patterns `zeta` and `alpha` equal to theirs, and `patternOrder`
     `{"zeta", "alpha"}`, the order written, not the table's sorted order.
   - `Read.SilenceIsADocument`: `valid/silence.json` reads to no lanes, no
     patterns and no plays.
   - `Read.FirstFaultInReadingOrder`, one malformed problem each, at the pointer
     given:
     `{"statements": [{"play": {"lane": "cowbell", "pattern": {"euclid": [1, 4]}}}], "schemaVersion": 1, "ensemble": {"lanes": {"kick": {"pulse": "1/0"}}}}`
     at `/ensemble/lanes/kick/pulse`, since `ensemble` is read before
     `statements` wherever each is written;
     a lane `{"stratum": "loud", "colour": "red", "pulse": "1/16"}` at
     `/ensemble/lanes/kick/colour`, since keys come before values;
     a lane `{"colour": "red"}` at `/ensemble/lanes/kick/colour`, since keys not
     allowed come before keys missing; and
     `{"ensemble": {"lanes": {}}, "statements": [], "colour": 1}` at `""`, since
     `schemaVersion` is checked before anything else.
   - `Read.DoesNotEvaluate`: the base document of step 2 with
     `"patterns": {"bad": {"euclid": [5, 4]}}`, which no statement uses, reads to
     a `Document` whose `patterns` holds `bad` as `euclid(5, 4)`; reading checks
     shape only, and Task 5's `check` refuses it.
   - `Corpus.ValidDocumentsRead`: every file in `valid/` reads to a `Document`.
   - `Corpus.MalformedDocumentsAreRefused`: every file in `malformed/` is refused
     with exactly one problem, of kind `Malformed`.
5. Write `tests/malformed_test.cpp`, suite `Malformed`, one test per rule of the
   design's Malformed table. Each reads its file and expects exactly one problem
   of kind `Malformed` with the pointer, line and column below, and a non-empty
   reason. The inline variants that follow each expect one `Malformed` problem at
   the pointer given, built from the base document of step 2.
   | Test | File | Pointer | Line:column |
   |---|---|---|---|
   | `Malformed.TextIsJsonWithObjectRoot` | `not-json.json` | none | 3:77 |
   | `Malformed.KeyAppearsOnce` | `duplicate-key.json` | `/ensemble/lanes/kick` | 2:60 |
   | `Malformed.IntegersAreExact` | `integer-as-float.json` | `/statements/0/play/pattern/euclid/0` | 3:66 |
   | `Malformed.SchemaVersion` | `schema-version-string.json` | `/schemaVersion` | 1:19 |
   | `Malformed.EnsembleLanes` | `lanes-missing.json` | `/ensemble` | 2:14 |
   | `Malformed.Names` | `name-with-dot.json` | `/ensemble/lanes/kick.low` | 2:37 |
   | `Malformed.Pulse` | `pulse-zero-denominator.json` | `/ensemble/lanes/kick/pulse` | 2:43 |
   | `Malformed.Stratum` | `stratum-unknown.json` | `/ensemble/lanes/kick/stratum` | 2:62 |
   | `Malformed.PatternsBlock` | `patterns-not-object.json` | `/patterns` | 3:14 |
   | `Malformed.ExpressionHasOneOperator` | `two-operators.json` | `/statements/0/play/pattern` | 3:54 |
   | `Malformed.ArgumentShapes` | `argument-shape.json` | `/statements/0/play/pattern/residue/1` | 3:70 |
   | `Malformed.NestingBeyondFourLevels` | `nesting-five.json` | `/statements/0/play/pattern/complement/complement/complement/complement` | 4:64 |
   | `Malformed.Statements` | `statement-empty.json` | `/statements/0` | 3:17 |
   | `Malformed.PlayNamesDeclaredLane` | `undeclared-lane.json` | `/statements/0/play/lane` | 3:35 |
   | `Malformed.TwoPlaysForOneLane` | `two-plays.json` | `/statements/1` | 4:17 |
   | `Malformed.KeyNotAllowed` | `key-not-allowed.json` | `/ensemble/lanes/kick/colour` | 2:61 |

   Inline variants:
   - `TextIsJsonWithObjectRoot`: `[]` at `""`, 1:1; the empty text with no
     pointer at 1:1; `{"schemaVersion": 1} x` with no pointer at 1:22.
   - `KeyAppearsOnce`: `"schemaVersion"` written twice, at `/schemaVersion`; a
     second lane written `"k\u0069ck"`, at `/ensemble/lanes/kick`.
   - `IntegersAreExact`: `[4e0, 16]`, at `/statements/0/play/pattern/euclid/0`;
     `"schemaVersion": 9223372036854775808`, at `/schemaVersion`.
   - `SchemaVersion`: no `schemaVersion`, at `""`; `0`, `-1` and `1.5`, at
     `/schemaVersion`.
   - `EnsembleLanes`: no `ensemble`, at `""`; `"ensemble": []`, at `/ensemble`;
     `"lanes": []`, at `/ensemble/lanes`.
   - `Names`: lanes `1kick`, the empty name, `kick low` and `kick/a`, at
     `/ensemble/lanes/` followed by the name escaped, so the last is
     `/ensemble/lanes/kick~1a`; a pattern named `1st`, at `/patterns/1st`.
   - `Pulse`: `"0/16"`, `"1/16 "`, `"+1/16"`, `"-1/16"`, `"01/16"`, `"1.5/16"`,
     `"16"`, `16` and `"9223372036854775808/1"`, each at
     `/ensemble/lanes/kick/pulse`; a lane `{}`, at `/ensemble/lanes/kick`.
   - `Stratum`: `"LOW"` and `1`, at `/ensemble/lanes/kick/stratum`.
   - `PatternsBlock`: `"patterns": {"x": 5}`, at `/patterns/x`.
   - `ExpressionHasOneOperator`: `{}` and `5`, at `/statements/0/play/pattern`;
     `{"spin": 1}`, at `/statements/0/play/pattern/spin`.
   - `ArgumentShapes`: `{"rotate": [{"euclid": [1, 4]}, 1.5]}`, at
     `/statements/0/play/pattern/rotate/1`; `{"ref": "kick.low"}`, at
     `/statements/0/play/pattern/ref`.
   - `NestingBeyondFourLevels`: an `accent` of five levels, at
     `/statements/0/play/accent/complement/complement/complement/complement`;
     a pattern `"x"` of five levels, at
     `/patterns/x/complement/complement/complement/complement`; four levels read.
   - `Statements`: no `statements`, at `""`; `"statements": {}`, at
     `/statements`; `[5]`, at `/statements/0`; `[{"dance": {}}]`, at
     `/statements/0/dance`; `[{"play": 5}]`, at `/statements/0/play`.
   - `PlayNamesDeclaredLane`: a `play` with no `pattern`, and one with no
     `lane`, at `/statements/0/play`; `"lane": 5`, at `/statements/0/play/lane`.
   - `KeyNotAllowed`: `"colour": 1` at the root, at `/colour`; in `ensemble`, at
     `/ensemble/colour`; in the `play`, at `/statements/0/play/colour`.
6. Add `tests/consumer/json_main.cpp`, whose `main` reads the text
   `{"schemaVersion": 1, "ensemble": {"lanes": {}}, "statements": []}` with
   `groovespec::read` and returns 0 when the result is a `Document` and 1
   otherwise. Add to `tests/consumer/CMakeLists.txt` an executable
   `consumer_json` from it, linked to `groovespec::groovespec_json`; `consumer`
   keeps linking `groovespec` alone. Add to `tests/CMakeLists.txt` a second
   `add_test`, `Consumer.JsonLinksFromSubdirectory`, the same command as
   `Consumer.LinksFromSubdirectory` but building into
   `${CMAKE_BINARY_DIR}/consumer_json` with `--test-command consumer_json`, so
   its return value is checked.
7. Run `unit` and watch it fail to compile.
8. Add to `include/groovespec/document.h` the design's `Lane`, `Play`,
   `Document` and `read` (`Pulse` is there from Task 2), with one change
   recorded in `M001-decisions.md`: `Document` gains
   `std::vector<std::string> patternOrder; // the names in patterns, in the
   order written`. The header documents the reading order of step 10 and says
   that reading stops at the first malformed fault.
9. Write `src/read.cpp` and add it to `groovespec_json`. `read` parses with
   `json::parse`, turning a `ParseError` into one `Malformed` problem, then
   walks the document. Lane and pattern names are checked with `isName`, and a
   pulse is read with `parsePulse`, both from `src/expression.h`. `stratum` is
   `low`, `mid` or `high`.
10. The walk, in this order, stopping at the first malformed fault:
    the root is an object; `schemaVersion` is present, an integer, and at least 1;
    the root's keys, in the order written, are each one of `schemaVersion`,
    `ensemble`, `patterns` or `statements`, then `ensemble` and `statements` are
    present, in that order; then `ensemble`, then `patterns`, then `statements`,
    whatever order they are written in. Within every object below the root: its
    keys in the order written, each allowed there, then the keys it requires,
    then its values in the order written. `ensemble` requires `lanes`; a lane
    requires `pulse` and allows `stratum`; `lanes` and `patterns` take names as
    keys; each named pattern is read by `readExpression` at level 1, in the order
    written; `statements` is an array, and each element an object with exactly
    one key, which must be `play`; a `play` requires `lane` and `pattern` and
    allows `accent`, each expression read at level 1. When a `play`'s `lane` is
    read, it must name a declared lane, else the fault is at the `lane` value,
    and a lane that already has a `play` makes this statement the fault, at
    `/statements/<i>`. A lane is played when a `play` statement names it,
    recorded when the `lane` value is read, whatever its `pattern` or `accent`
    yields; so a `play` whose pattern is a reserved construct still plays its
    lane.
11. Run `unit` and `asan` and watch them pass.
12. Edit §4.2 of the language design. Add the paragraph *Malformed*, listing the
    design's Malformed rules with the settlements above: the name rule and why
    names exclude `.` (descriptor paths in §3.3 use it as their separator); the
    pulse syntax, and that `"2/32"` reads as 1/16; `stratum` is `low`, `mid` or
    `high`; `statements` and `ensemble.lanes` may be empty, since silence is a
    rhythm; a lane has at most one `play`. Add the design's *Where a fault is*
    list, with a repeated key at its second value. Extend *Which fault is
    reported* with the order of step 10.
13. Run `format` and `doc-discipline`, and commit with `Rows: GS10, GS12`.

**Check:** `unit` and `asan`. **Rows:** GS10 (suite `Malformed`), GS12
(`Pulse.PerLane`).

## Task 4 — Reserved constructs are unsupported, by name

**Consumes:** `read`. **Produces:** unsupported problems for every reserved
construct, a newer `schemaVersion` and a lane with no `play`; the documents in
`tests/documents/unsupported/`; test suite `Reserved`.

**Files:** create `tests/reserved_test.cpp`,
`tests/documents/unsupported/reserved-everywhere.json`,
`tests/documents/unsupported/newer-version.json`. Modify `src/read.cpp`,
`src/expression.cpp`, `tests/read_test.cpp`, `tests/malformed_test.cpp`,
`docs/language-design.md`.

1. Edit the reserved rows of the table in §4 of the language design: add a row
   `| pattern expressions: `archetype` | reserved |`, since §3.1 reserves
   `archetype` and the test below reads only this table.
2. Write `tests/documents/unsupported/reserved-everywhere.json`:
   ```json
   {"schemaVersion": 1,
    "style": {"space": "house-techno"},
    "ensemble": {"template": "four-piece",
      "lanes": {"kick": {"pulse": "1/16", "articulation": {"open": true}},
                "hat": {"pulse": "1/16"}}},
    "statements": [
      {"play": {"lane": "kick", "pattern": {"archetype": "four-on-floor"}}},
      {"role": {"lane": "kick", "is": "anchor"}},
      {"process": {"type": "transition", "from": "verse", "to": "chorus"}}],
    "hints": {"batchSeed": 41}}
   ```
   and `tests/documents/unsupported/newer-version.json`:
   `{"schemaVersion": 2, "ensemble": {"lanes": {}}, "statements": [], "tempo": 120}`.
3. Write `tests/reserved_test.cpp`:
   - `Reserved.EachIsUnsupportedByName`: reads `docs/language-design.md` from
     `GROOVESPEC_SOURCE_DIR`, takes the table under the heading that starts
     `## 4.`, trims `\r` and surrounding whitespace from each line and each
     cell, and keeps the rows whose last cell is `reserved`. It splits each
     row's first cell at `;`, trims each part, and reads it by how it starts:
     `` `statements`: `` names statement keys, each backticked name after the
     colon; `process type` names process types, each backticked name after it;
     `pattern expressions:` names expression keys, each backticked name after
     the colon; any other part names places, each backticked name in it, where
     `ensemble.X` is key X of `ensemble`, `lanes.*.X` is key X of a lane, and a
     bare name is a root key. So the table's four reserved rows read as: statement
     keys `role`, `relation`, `process`, `section`, `require`, `prefer`, `lock`;
     statement key `law` and process type `transition`; places
     `ensemble.template`, `lanes.*.articulation`, `style` and `hints`; expression
     key `archetype`. The test asserts that `transition` is read as a process
     type, not a place. It asserts that it found at least these fourteen:
     `role`, `relation`, `process`, `section`, `require`, `prefer`, `lock`, `law`,
     `transition`, `ensemble.template`, `lanes.*.articulation`, `style`, `hints`
     and `archetype`. For each name it builds the base document of Task 3, step
     2, with the construct added in its place: a statement key as a second
     statement `{"<key>": [1.5, {"x": null}]}`; a process type as a second
     statement `{"process": {"type": "<type>"}}`; `ensemble.X`, `lanes.*.X` or a
     root key with the value `[1.5, {"x": null}]`; an expression key as the
     `play`'s pattern `{"<key>": [1.5, {"x": null}]}`. Each reads to exactly one
     problem, of kind `Unsupported`, whose `construct` is the name as the table
     writes it. A name added to the table is tested without editing the test.
   - `Reserved.NewerSchemaVersionStopsReading`: `unsupported/newer-version.json`
     is refused with exactly one problem, `Unsupported`, construct
     `schemaVersion 2`, pointer `/schemaVersion`; `tempo` is not reported.
   - `Reserved.UnconstrainedLane`: the base document with a second lane `hat`
     (`{"pulse": "1/16"}`) and no `play` for it is refused with exactly one
     problem, `Unsupported`, construct `unconstrained lane`, pointer
     `/ensemble/lanes/hat`.
   - `Reserved.AllInDocumentOrder`: `unsupported/reserved-everywhere.json` is
     refused with exactly these eight problems, all `Unsupported`, in this order,
     as construct at pointer: `style` at `/style`; `ensemble.template` at
     `/ensemble/template`; `lanes.*.articulation` at
     `/ensemble/lanes/kick/articulation`; `unconstrained lane` at
     `/ensemble/lanes/hat`; `archetype` at `/statements/0/play/pattern/archetype`;
     `role` at `/statements/1/role`; `transition` at `/statements/2/process`;
     `hints` at `/hints`.
   - `Reserved.MalformedWins`: the base document with a statement
     `{"role": {}}` and the pulse `"1/0"` is refused with exactly one problem,
     `Malformed`, at `/ensemble/lanes/kick/pulse`.
   - `Reserved.ContentIsNotRead`: a statement
     `{"require": {"descriptor": "lane.kick.pattern", "is": {"archetype": "four-on-floor"}}}`
     gives one problem, `require`, and no `archetype`; a statement
     `{"process": 5}` gives `process`.
   - `Reserved.LargestVersion`: `"schemaVersion": 9223372036854775807` gives
     one problem, construct `schemaVersion 9223372036854775807`.
4. Add to `Malformed.Statements` in `tests/malformed_test.cpp` the variant
   `[{"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}, "role": {}}]`,
   refused at `/statements/0`: both keys are allowed, and a statement has one.
   Add to `Expression.ShapeFaultsPointAtTheValue` in
   `tests/expression_test.cpp` the variant `{"archetype": "x", "euclid": [1, 4]}`,
   refused at `/p`: `archetype` counts as an operator, so this has two. Add `Corpus.UnsupportedDocumentsAreUnsupported` to
   `tests/read_test.cpp`: every file in `unsupported/` is refused, every problem
   `Unsupported`.
5. Run `unit` and watch the new tests fail, except `Reserved.MalformedWins`,
   which already passes: it guards the rule that a malformed fault is reported
   alone.
6. Implement, in `src/read.cpp` and `src/expression.cpp`:
   - After `schemaVersion` is found to be an integer, a value above 1 ends
     reading with one problem, `Unsupported`, construct `schemaVersion ` followed
     by the number, pointer `/schemaVersion`.
   - In the keys pass of each object, a reserved key is allowed and becomes an
     `Unsupported` problem whose construct is its name in the §4 table and whose
     pointer and position are its value's; its value is not read. Root: `style`,
     `hints`. `ensemble`: `template`, as `ensemble.template`. A lane:
     `articulation`, as `lanes.*.articulation`. A statement: `role`, `relation`,
     `process`, `section`, `require`, `prefer`, `lock`, `law`; a `process` whose
     value is an object with `"type": "transition"` is reported as `transition`.
     An expression: `archetype`, which counts as its operator, so it stands
     alone. A statement's one-key rule and an expression's one-operator rule are
     checked after the keys pass, as before.
   - After the statements, each declared lane that no `play` names, in the
     order written, is `Unsupported`, construct `unconstrained lane`, at the
     lane's value. A lane whose `play` holds an unsupported construct is played,
     as Task 3 step 10 records, so it is not reported: in
     `Reserved.AllInDocumentOrder` `kick`, whose pattern is an `archetype`, is
     not, and in `Reserved.EachIsUnsupportedByName` the `archetype` case gives
     its one problem.
   - With no malformed fault, a document with any unsupported problem is
     refused with all of them, sorted by their position in the text.
7. Run `unit` and `asan` and watch them pass.
8. Edit §4.2 of the language design. Add the paragraph *Unsupported*: a reserved
   construct is reported by its name in the §4 table, located at its value, and
   its content is not read, since a later version defines it; `process` with type
   `transition` is reported as `transition`; a `schemaVersion` above 1 stops
   reading with the one problem `schemaVersion N`, because a reader cannot know
   what else a newer version changed; a lane with no `play` is unsupported as
   `unconstrained lane` (§1: it accepts any performance, and choosing one needs a
   search version 1 does not have), while a lane that a `play` names is played
   even when that `play` holds an unsupported construct; a document with no malformed fault is
   refused with every unsupported construct, in the order they appear in the
   text; any malformed fault is reported alone.
9. Run `format` and `doc-discipline`, and commit with `Rows: GS11`.

**Check:** `unit`. **Rows:** GS11 (`Reserved.EachIsUnsupportedByName`).

## Task 5 — Capabilities: the declaration, and the check against it

**Consumes:** `Document`, `evaluate`, `evaluateLane`, `reduce`, `json::parse`.
**Produces:** `Capabilities`, `Missing`, `check` and `readCapabilities` in
`include/groovespec/capabilities.h`; the declarations in
`tests/documents/capabilities/`.

**Files:** create `include/groovespec/capabilities.h`, `src/capabilities.cpp`,
`tests/capabilities_test.cpp`, `tests/documents/capabilities/sixty-four.json`,
`tests/documents/capabilities/design-example.json`. Modify `CMakeLists.txt`,
`docs/language-design.md`. Uses `parsePulse` and `kOperatorNames` from
`src/expression.h`.

1. Write `tests/documents/capabilities/sixty-four.json`:
   `{"capabilitiesVersion": 1, "operators": ["euclid", "residue", "cells", "fixed", "union", "intersect", "complement", "rotate", "ref"], "accent": true, "maxLanes": 8, "maxPeriod": 64}`,
   and `design-example.json`, the declaration the S02 design shows:
   `{"capabilitiesVersion": 1, "operators": ["euclid", "fixed", "rotate"], "accent": true, "maxLanes": 8, "maxPeriod": 64, "pulses": ["1/16", "1/8"]}`.
2. Write `tests/capabilities_test.cpp`. Its helper reads a document with `read`
   and a declaration with `readCapabilities`, failing the test if either is
   refused. `Missing` values are compared whole.
   - `Capabilities.RefusesSeventySevenPulses`: declaration `sixty-four.json`;
     document with one lane `b2` (`"1/16"`) and
     `{"play": {"lane": "b2", "pattern": {"intersect": [{"residue": [11, [0]]}, {"residue": [7, [0]]}]}}}`.
     `check` returns exactly `{statement 0, lane "b2", unsupported "period",
     needs 77, limit 64}`.
   - `Capabilities.ReportsEveryMissingInOrder`: declaration
     `{"capabilitiesVersion": 1, "operators": ["euclid"], "accent": false, "maxLanes": 1, "maxPeriod": 16, "pulses": ["1/16"]}`;
     document
     ```json
     {"schemaVersion": 1,
      "ensemble": {"lanes": {"a": {"pulse": "1/16"}, "b": {"pulse": "1/12"}}},
      "patterns": {"x": {"rotate": [{"cells": [3, 3, 2]}, 2]}},
      "statements": [
        {"play": {"lane": "b", "pattern": {"rotate": [{"euclid": [3, 8]}, 1]},
                  "accent": {"residue": [3, [0]]}}},
        {"play": {"lane": "a", "pattern": {"union": [{"ref": "x"}, {"euclid": [1, 4]}]}}}]}
     ```
     `check` returns exactly, in order: lanes (no statement, lane `""`, needs 2,
     limit 1); statement 0, lane `b`: operator `rotate`, operator `residue`,
     `accent`, `pulse` with name `1/12`, `period` needs 24 limit 16; statement 1,
     lane `a`: operator `union`, operator `ref`, operator `rotate`, operator
     `cells`.
   - `Capabilities.FollowsReferencesIntoEachStatement`: patterns
     `{"x": {"cells": [3, 3, 2]}}`, lanes `p` and `q`, plays `p` with
     `{"ref": "x"}` and `q` with `{"complement": {"ref": "x"}}`; declaration
     operators `["ref", "complement"]`. `check` returns operator `cells` for
     statement 0, lane `p`, then for statement 1, lane `q`.
   - `Capabilities.OperatorOncePerStatement`: one play of
     `{"union": [{"euclid": [3, 8]}, {"euclid": [5, 8]}]}`, operators
     `["union"]`: exactly one Missing, operator `euclid`.
   - `Capabilities.PeriodIsTheShortestThatRepeats`: declaration
     `sixty-four.json`; lanes `a` and `b`; `a` plays
     `{"fixed": [0, 40], "steps": 80}`, which repeats every 40, and `b` the same
     with accent `{"residue": [3, [0]]}`. `check` returns exactly
     `{statement 1, lane "b", "period", needs 120, limit 64}`: 120 is the lcm of
     40 and 3, not of the written 80 and 3.
   - `Capabilities.PulseIsComparedReduced`: operators all nine, pulses
     `["2/32"]`, a lane of pulse `"1/16"`: no Missing.
   - `Capabilities.EverythingSupportedIsEmpty`: `valid/psappha.json` against
     `sixty-four.json` returns an empty list.
   - `Capabilities.EvaluationErrorsComeFirst`: a play of `{"euclid": [5, 4]}`
     against operators `[]` returns `Error::Kind::InvalidArgument`, not a list.
   - `Capabilities.UnusedNamedPatternsAreChecked`: the base document of Task 3
     with patterns `{"bad": {"euclid": [5, 4]}}`, which no statement uses, against
     `sixty-four.json` returns `InvalidArgument`.
   - `Capabilities.StatementsBeforeUnusedNames`: a play of `{"ref": "nowhere"}`
     with the unused pattern `bad` above returns `UnknownName`, name `nowhere`.
   - `Capabilities.UnusedNamesInWrittenOrder`: valid plays, and patterns
     `{"zeta": {"euclid": [5, 4]}, "alpha": {"ref": "missing"}}`, neither used,
     return `InvalidArgument`, from `zeta`, written first; a table in sorted
     order would give `UnknownName` from `alpha`.
   - `Capabilities.ReadsDeclaration`: `design-example.json` reads to operators
     `{"euclid", "fixed", "rotate"}`, accent true, `maxLanes` 8, `maxPeriod` 64,
     pulses `{Pulse{1, 16}, Pulse{1, 8}}`; `{"capabilitiesVersion": 1,
     "operators": []}` reads to no operators, accent true, and no limits or
     pulses.
   - `Capabilities.DeclarationRefusals`: each of these is
     `Error::Kind::InvalidArgument`: text that is not JSON; `[]`; no
     `capabilitiesVersion`; `"capabilitiesVersion": 2`; `"capabilitiesVersion":
     "1"`; no `operators`; `"operators": "euclid"`; `["spin"]`;
     `["euclid", "euclid"]`; `"accent": "yes"`; `"maxLanes": 0`;
     `"maxLanes": -1`; `"maxPeriod": 0`; `"maxPeriod": 1.5`; `"pulses": ["1/0"]`;
     `"pulses": "1/16"`; `"colour": "red"`.
3. Run `unit` and watch it fail to compile.
4. Write `include/groovespec/capabilities.h` with the design's `Capabilities`,
   `Missing`, `check` and `readCapabilities`, and `operator==`/`!=` on
   `Missing` comparing every field. The header documents the order of step 5.
5. Write `src/capabilities.cpp` and add it to `groovespec_json`. `check`:
   - Evaluates every `play` in statement order with `evaluateLane(pattern,
     accent, patterns, limits)`, then every name in `patternOrder` with
     `evaluate(Pattern::ref(name), patterns, limits)`, and returns the first
     `Error` unchanged. A name a statement reaches was already checked there, so
     the first error from this second pass is from a name no statement reaches.
   - Then lists what is missing: first `lanes`, when the document declares more
     lanes than `maxLanes` (needs the count, limit `maxLanes`); then, for each
     `play` in statement order: each operator the statement uses that
     `operators` lacks, once, in the order first met reading depth-first and
     left to right through the pattern and then the accent, a `ref` counting as
     the operator `ref` and then read as its target; `accent`, when the play has
     one and `accent` is false; `pulse`, with `name` the lane's reduced pulse
     written `p/q`, when `pulses` is given and does not contain it; `period`,
     when the lcm of the reduced periods of the pattern and of the accent
     exceeds `maxPeriod`. The walk over a statement's operators keeps a set of
     the names it has entered, so a name used twice is walked once.
   - `readCapabilities` parses with `json::parse` and refuses, as
     `InvalidArgument` with the pointer in the message: a root that is not an
     object; a key other than the six of the design's form; a missing
     `capabilitiesVersion` or `operators`; `capabilitiesVersion` other than the
     integer 1; `operators` that is not an array of distinct names from
     `kOperatorNames`; `accent` that is not a boolean; `maxLanes` or `maxPeriod`
     that is not a positive integer; `pulses` that is not an array of strings
     that `parsePulse` reads, which stores each reduced, so `"2/32"` is
     `Pulse{1, 16}`.
6. Run `unit` and `asan` and watch them pass.
7. Edit §4.1 of the language design. Add the declaration's JSON form, the
   `design-example.json` text as a fenced `json` block, and state: `operators`
   lists the §3.1 names an engine performs, `ref` included; `accent` defaults to
   true; `maxLanes`, `maxPeriod` and `pulses`, when absent, mean no limit; the
   check reports every missing capability, lanes first and then per statement in
   statement order, in the order of step 5; the period checked is the shortest
   one that repeats, the lcm of the reduced periods of the pattern and accent;
   references are followed, so an operator in a named pattern counts against
   each statement that uses it; a document that fails to evaluate, including
   through a named pattern no statement uses, is refused for that, before any
   capability is checked. Reword the sentence that each reason names "the
   statement and the capability that is missing": each names the capability
   that is missing and, for a statement's capability, the statement; a lane
   count beyond `maxLanes` belongs to the document, not to a statement, so it
   names none. Add `"lane": "b2"` to the refusal example, after
   `"statement": 0`.
8. Run `format` and `doc-discipline`, and commit with `Rows: GS13`.

**Check:** `unit`. **Rows:** GS13 (`Capabilities.RefusesSeventySevenPulses`).

## Task 6 — The schemas, the labelled examples, and the `schema` token

**Consumes:** the rules of §4.2 and §4.1; every document under
`tests/documents/`. **Produces:** `schema/groove-spec.schema.json`,
`schema/capabilities.schema.json`, `tools/check_schema.py`, the `schema` token's
script and CI job.

**Files:** create `schema/groove-spec.schema.json`,
`schema/capabilities.schema.json`, `tools/check_schema.py`. Modify
`docs/language-design.md`, `.github/workflows/ci.yml`.

1. Write `tools/check_schema.py`. It loads both schemas and checks each with
   `Draft202012Validator.check_schema`. Then:
   - In `docs/language-design.md`, every fenced block opening with ` ```json `
     must have, as the nearest non-blank line before it, a label
     `<!-- example: K -->` with K one of `document`, `statement`, `pattern`,
     `capabilities`, `refusal` or `later`; a block without one fails, naming its
     line number. A block holds one or more JSON values, read in turn with
     `json.JSONDecoder().raw_decode`, skipping the whitespace before each value
     and after the last, since `raw_decode` does not. `document` values are validated against
     `groove-spec.schema.json`; `statement` against its `$defs/statement`;
     `pattern` against its `$defs/pattern4`; `capabilities` against
     `capabilities.schema.json`; `refusal` against its `$defs/refusal`; `later`
     values are only parsed. A definition is validated by a schema
     `{"$schema": ..., "$defs": <that file's $defs>, "$ref": "#/$defs/<name>"}`.
   - Every file in `tests/documents/valid/` and `tests/documents/unsupported/`
     validates against `groove-spec.schema.json`, and every file in
     `tests/documents/capabilities/` against `capabilities.schema.json`.
   - Every file in `tests/documents/malformed/` fails: either `json.loads`
     refuses it or the schema does. The exceptions are a dictionary
     `BEYOND_SCHEMA` of file name to reason: `duplicate-key.json` (Python keeps
     the last key), `integer-as-float.json` (JSON Schema counts `4.0` as an
     integer), `undeclared-lane.json` (a reference between parts of the
     document), `two-plays.json` (a rule across statements). Each of those must
     pass the schema, so the list cannot go stale.
   - It prints every failure and exits 1 if there is any, and otherwise prints
     the number of examples and documents checked.
2. Run `python3 tools/check_schema.py` and watch it fail: the schemas do not
   exist.
3. Write `schema/groove-spec.schema.json`, JSON Schema 2020-12, from §4 and §4.2:
   - `$defs/int64`: an integer from −9223372036854775808 to
     9223372036854775807. `$defs/name`: a string matching
     `^[A-Za-z][A-Za-z0-9_-]*$`. `$defs/pulse`: a string matching
     `^[1-9][0-9]*/[1-9][0-9]*$`. `$defs/reserved`: `true`, with a `$comment`
     that a reserved construct takes any content, since a reader reports it as
     unsupported and principle 11 forbids calling it malformed.
   - `$defs/pattern1`, the leaves: `anyOf` one object schema per operator, each
     with that key `required` and `additionalProperties: false`: `euclid` (array
     of two `int64`), `residue` (array of an `int64` and an array of `int64`),
     `cells` (array of `int64`), `fixed` with `steps` (array of `int64`, and
     `int64`), `ref` (`name`), `archetype` (`reserved`). `pattern2` to
     `pattern4`: `anyOf` the leaves and `union` and `intersect` (arrays of the
     level below), `complement` (the level below) and `rotate` (array of the
     level below and an `int64`). Nothing recurses, so the depth limit is the
     schema's own.
   - `$defs/lane`: `pulse` required, `stratum` `low`, `mid` or `high`,
     `articulation` reserved, no other key. `$defs/play`: `lane` (`name`),
     `pattern` and `accent` (`pattern4`), `lane` and `pattern` required, no other
     key. `$defs/statement`: an object with exactly one property, `play` or one
     of the eight reserved statement keys.
   - The root: `schemaVersion` is required and an `int64` of at least 1. `if`
     `schemaVersion` is 1, `then` the version 1 shape: `ensemble` (`lanes`, an
     object with `propertyNames` `name` and values `lane`, required; `template`
     reserved; no other key), `patterns` (`propertyNames` `name`, values
     `pattern4`), `statements` (array of `statement`), `style` and `hints`
     reserved, `ensemble` and `statements` required, no other key. `else`,
     anything: a newer version is unsupported, not malformed.
4. Write `schema/capabilities.schema.json`: the root is the declaration, as
   `readCapabilities` reads it, with `capabilitiesVersion` the constant 1,
   `operators` an array of unique §3.1 names, `accent` a boolean, `maxLanes` and
   `maxPeriod` positive integers, `pulses` an array of pulses, the first two
   required, no other key. `$defs/refusal` is a `Missing` as JSON: `statement`
   (an integer of at least 0), `lane` (string), `unsupported` (`operator`,
   `accent`, `lanes`, `period` or `pulse`, required), `name` (string), `needs`
   and `limit` (integers), no other key.
5. Label every JSON block in `docs/language-design.md`: the blocks in §3.2,
   §3.3, §3.4 and both in §3.5 `statement`; §4's example `document`; §4.1's
   declaration `capabilities` and its refusal `refusal`; §5.1 `document`; §5.2
   `later`. Change the opening paragraph's claim that `groove-spec.schema.json`
   is generated from the kernel: it is written by hand from the kernel in
   `schema/groove-spec.schema.json`, since nothing exists yet to generate it
   from. Add to §4.2 a paragraph *Schema*: the schema checks every rule of this
   section except these, which a reader checks: duplicate keys; integers written
   as `4.0`; a `play` naming an undeclared lane; two `play`s for one lane; a
   pulse whose parts exceed 64 bits; nesting beyond 64 levels and integers beyond
   64 bits inside reserved content, which the schema accepts whole; and the byte
   order mark and lone surrogate rules of *JSON text*; it
   accepts reserved constructs with any content, and any document whose
   `schemaVersion` is above 1.
6. Run `python3 tools/check_schema.py` and watch it pass. Check it has teeth:
   temporarily give `pattern4` a fifth level and watch it fail on
   `nesting-five.json`; remove the label before §5.1's block and watch it fail
   naming that line; revert both.
7. Add CI job `schema` on `ubuntu-latest`, with the comment "Every example in
   the language design and every test document against the schemas.": checkout
   and `setup-python` pinned to the commits the file already uses, Python
   `3.12`, `pip install -r tools/requirements.txt`, then
   `python3 tools/check_schema.py`. Add `schema` to `ci-complete`'s `needs`.
8. Run `actionlint`, then every token, and commit with `Rows: GS09`.

**Check:** `schema`. **Rows:** GS09, on the local token; CI job `schema`'s first
green run is recorded in the slice-closing commit.

## Task 7 — Mutated documents never crash the reader, and CI

**Consumes:** `read`, `check`, `readCapabilities` and every document under
`tests/documents/`. **Produces:** test suite `Mutation`, in place of the
libFuzzer run the design names (see `M001-decisions.md`).

**Files:** create `tests/mutation_test.cpp`. Modify `tests/documents.h`.

1. Add to `tests/documents.h` `documentsUnder(directory)`, which returns the
   `.json` files under that directory at any depth, relative to
   `tests/documents/`, written with `/` (`generic_string()`), sorted. Write
   `tests/mutation_test.cpp`. The corpus is `documentsUnder("")`, every `.json`
   file under `tests/documents/`. The generator is
   `std::mt19937_64` seeded with 20261222, with values taken by `%` on its raw
   output, as in S01's `Laws`. Each mutant applies one to four edits, chosen
   uniformly: flip one bit of a random byte; delete a random byte; truncate at a
   random offset; insert one of `{`, `}`, `[`, `]`, `"`, `,`, `:`, `\`, `0`, `-`,
   `.`, `e`, the byte 0xFF or the two bytes of `é` at a random offset; copy a
   random slice of up to 64 bytes to a random offset.
   - `Mutation.CorpusIsReadAsWritten`, run before any mutation, pins real
     values so the suite can fail without a crash: the corpus holds at least 25
     files; unmutated `valid/psappha.json` reads to a `Document` with three
     lanes and three plays, the third for lane `b3`; unmutated
     `malformed/two-plays.json` is one `Malformed` problem at `/statements/1`;
     unmutated `capabilities/sixty-four.json` reads with `maxPeriod` 64.
   - `Mutation.ReadNeverCrashes`: 500 mutants of each corpus document. Each is
     read, and the test asserts that the result holds a `Document`
     (`std::holds_alternative<Document>`) or holds a problem list; a list is
     non-empty and either exactly one `Malformed` problem or only `Unsupported`
     ones, each with a line of at least 1 and a non-empty reason. Each
     `Document` is checked with `check` against `sixty-four.json`'s declaration
     with `Limits{4096}`, and the test asserts that the result holds an `Error`
     with a non-empty message or a list whose every entry has a non-empty
     `unsupported`.
   - `Mutation.ReadCapabilitiesNeverCrashes`: 500 mutants of each file in
     `tests/documents/capabilities/`, each read with `readCapabilities`. The
     test asserts that an `Error` has kind `InvalidArgument` and a non-empty
     message, and that a `Capabilities` has `maxLanes` and `maxPeriod` positive
     when present.
   - `Mutation.HostileTexts`: `read` returns one `Malformed` problem, without
     crashing, for: 100,000 `[`; 100,000 repetitions of `{"a":`; a string of
     1,000,000 `x`; an integer of 10,000 digits; `1e999999`; `-`; `"\u`;
     `"\ud800"`; and the base document of Task 3 with its `euclid` nested in
     1,000 `complement`s.
2. Run `unit` and `asan` and watch them pass. Under `asan`, ctest must report
   each `Mutation` test under 10 seconds; if one is slower, stop and report it as
   a plan defect rather than lowering the counts.
3. Check the test has teeth: temporarily make `json::parse` skip its depth check,
   watch `Mutation.HostileTexts` crash or fail under `asan`, and revert.
4. Run every token and commit.
5. Push the branch and watch the run with `gh run watch --exit-status`. If a job
   fails, fix it with a new commit, push, and watch again. Amend nothing that has
   been pushed. When CI is green, report the run's number and each job's result,
   and stop. The controller closes the slice after a whole-branch review, and
   its slice-closing commit records that run in the evidence file; no task ticks
   the Definition of Done or sets the slice `done`.

**Check:** every token, and CI. **Rows:** none.

---

## Self-review

| DoD item | Task |
|---|---|
| A JSON schema exists, and every version 1 example validates | 6 (step 1 checks every labelled block; §5.2 is `later`) |
| Reading a valid document yields lanes, pulses, named patterns and `play`s, accents included | 3 (`Read.SectionFourExample`, `Read.EveryOperator`, `Pulse.PerLane`, `Read.DoesNotEvaluate`) |
| A malformed document is refused with the location and the reason | 1 (text), 2 (expressions), 3 (suite `Malformed`) |
| Every reserved construct is unsupported by name, never malformed or silent | 4 (`Reserved.EachIsUnsupportedByName`, `Reserved.AllInDocumentOrder`) |
| A checked document yields every missing capability, each naming its statement | 5 (`Capabilities.ReportsEveryMissingInOrder`). The lane count names no statement, as the design defines; step 7 states in §4.1 that it belongs to the document. The DoD's wording is kept verbatim, and the mismatch is for the gate to flag |

| Row | Task | Verification produced by |
|---|---|---|
| GS09 | 6 | step 1 (`tools/check_schema.py`), run as the `schema` token in step 6 and as CI job `schema` from step 7 |
| GS10 | 3 | step 5 (suite `Malformed`, one case per rule, including `Malformed.TwoPlaysForOneLane` and `Malformed.NestingBeyondFourLevels`) |
| GS11 | 4 | step 3 (`Reserved.EachIsUnsupportedByName`, reading the §4 table extended in step 1) |
| GS12 | 3 | step 4 (`Pulse.PerLane`) |
| GS13 | 5 | step 2 (`Capabilities.RefusesSeventySevenPulses`, against `sixty-four.json`) |

**Placeholder scan.** Re-run after the pre-flight repairs: no "TBD", "TODO",
"appropriate", "as needed" or "similar to Task N". The shared syntax
(`isName`, `parsePulse`, `kOperatorNames`) is defined once, in Task 2, and Tasks
3 and 5 consume it. Every test named is written in a step of the task that names it; every
file named is created in a task before one consumes it.

**Name consistency.** `groovespec_json`, `json::parse`, `json::Value`,
`json::ParseError`, `json::kMaxDepth`, `json::pointerToken`, `detail::Reading`,
`detail::readExpression`, `detail::isName`, `detail::parsePulse`,
`detail::kOperatorNames`, `Problem`, `Pulse`, `Lane`, `Play`, `Document`,
`Document::patternOrder`, `read`, `Capabilities`, `Missing`, `check`,
`readCapabilities`, `tests/documents.h`, `documentText`, `documentsIn`,
`documentsUnder`, `Consumer.JsonLinksFromSubdirectory` and
`Mutation.CorpusIsReadAsWritten` are
spelled the same in every task. Test documents are named the same in the task
that writes them, in the tests that read them and in `BEYOND_SCHEMA`.
