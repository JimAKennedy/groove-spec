---
class: gated
---

# M001/S03 — plan: anyone can check an implementation

**Slice:** `M001/S03` in `docs/plans/language-v1/ledger.md`
**Design:** `M001-S03-design.md`, approved 2026-12-21
**Decisions:** `M001-decisions.md`, including those recorded under "planning M001/S03",
which settle what the design leaves open and bind this plan

## Task status

- [x] Task 1 — `perform`: a document becomes a performance or located refusals
- [x] Task 2 — The case format, its schema, the C++ runner, and the cases that perform
- [x] Task 3 — The cases that refuse: reading, JSON text, reserved constructs, evaluation, capabilities
- [ ] Task 4 — The second evaluator, in Python, and the `conformance` token
- [x] Task 5 — *Psappha*, checked against its published source
- [x] Task 6 — The README, from an empty file to a spec with accents
- [ ] Task 7 — The whole slice, pushed and watched

## Definition of Done

- [ ] Conformance cases are JSON files that need no C++ to use, each pairing a
      document with its expected hits and accents or its expected refusal
- [ ] The C++ library passes every case
- [ ] A second evaluator that contains no C++ and shares no code with the first
      passes every case
- [ ] *Psappha*'s opening is a case, and the published source its formula was
      checked against is named in the case
- [ ] The README takes a reader from an empty file to a working spec with accents

## Validation

| Token | Command |
|---|---|
| `format` | `pre-commit run --all-files` |
| `doc-discipline` | `jk-standards all` |
| `unit` | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build --parallel && ctest --test-dir build --output-on-failure` |
| `asan` | `cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DGROOVESPEC_SANITIZER=asan && cmake --build build-asan --parallel && ctest --test-dir build-asan --output-on-failure` |
| `schema` | `python3 tools/check_schema.py` |
| `conformance` | `python3 tools/run_conformance.py` |

Python tokens run with `.venv` active, as in S01 and S02: `uv venv -p 3.12 .venv
&& uv pip install -r tools/requirements.txt`, then `. .venv/bin/activate`. The
system `python3` here is 3.9, which neither `music21` nor the second evaluator
supports. The `conformance` token exists from Task 4; before then the slice's
other five tokens are the gate.

Every commit carries one trailer paragraph:

```
Plan: docs/plans/language-v1/ledger.md
Slice: M001/S03
Rows: <the rows the task closes, omitted when it closes none>
```

`.github/docs-drift-map.yml` maps `schema/**`, `include/**` and `src/**` to the
language design. Task 1 (which adds `perform`), Task 2 (which adds
`schema/case.schema.json`) and Task 5 (which corrects §5.1) each change the
language design in the same commit. A commit that changes `src/**` or
`include/**` and no rule, such as a fix to the C++ that a case exposes where the
design already says what is right, carries `Docs-Not-Affected: <reason>`. No
other commit carries it.

Every new C++ file starts with `// SPDX-License-Identifier: Apache-2.0`, every
Python file with `# SPDX-License-Identifier: Apache-2.0`, and each schema file
with `"$comment": "SPDX-License-Identifier: Apache-2.0"` as its first member.
Case files carry no licence line: JSON has no comments, and a member would be
read as part of the case.

Never read or copy code from Poly, which is GPL.

**GCC.** CI builds the tests with GCC and `-Werror`. Every `if`, `else`, `for`
and `while` body in a test file is braced, however short: S02's CI broke on a
dangling-else warning that Clang does not give.

**Agreement is the point.** Every expected value in a case is written by hand
from the language design and this plan, never pasted from either evaluator's
output. When an evaluator disagrees with a case, find the rule in
`docs/language-design.md` that decides it. If the design decides it, fix the
evaluator that is wrong. If the design does not decide it, stop: write the rule
into the design, add a decision line to `M001-decisions.md`, and fix the code, all
in the same commit as the case. Never let the two evaluators settle a question
between themselves.

---

## The case format

This section is the contract Task 2 writes into `conformance/README.md` and
`schema/case.schema.json`, and every later task relies on. See
`M001-decisions.md` for where it departs from the S03 design.

A case is one file, `conformance/<name>.json`, holding one JSON object:

- **`case`**, required: the file's name without `.json`. Names use lowercase
  ASCII letters, digits and `-`.
- **`description`**, required: one sentence, for a person.
- Exactly one of **`document`** (a JSON object: the document), **`documentText`**
  (a string: the text of the document, encoded as UTF-8) and **`documentHex`**
  (a string of lowercase hexadecimal byte pairs, with no spaces: the document's
  bytes, for text that is not UTF-8).
- **`capabilities`**, optional: a declaration in §4.1's JSON form. When present,
  it is checked.
- **`expect`**, required: an object with exactly one of **`lanes`** and
  **`refused`**.
- **`source`**, optional: a string naming where an expected result was checked
  from.

No other key is allowed, at any level the format defines.

**Who checks what.** The shape of a case (its keys, the one-of rules, the types
of its values) is checked by `schema/case.schema.json` under the `schema` token, which also builds and checks the README's cases.
The runners trust it and do not check it again. They check only what the schema
cannot see, and refuse a case file that fails: that it is strict JSON (below);
that `case` equals the file name; that a `document` holds no number with a
fraction or exponent; and that a `document` case does not expect a `malformed`
refusal with no pointer.

**A case file is itself strict JSON**, as §4.2's *JSON text* defines it: no
duplicate keys, no lone surrogates, every integer within 64 bits. A runner
refuses a case file that breaks this. So a document that breaks a JSON text rule
is written as `documentText` or `documentHex`.

**`document` is given to the reader as text** that holds the same values with
every object's members in the order written. Whitespace and the positions of
values are not part of the case. A `document` holds no number with a fraction or
an exponent; a runner refuses a case file whose `document` does. A case that
expects a `malformed` refusal with no pointer uses `documentText` or
`documentHex`; a runner refuses a case file that does not.

**`lanes`** maps every declared lane to an object with exactly `period` (the
lane's period as written, §3.5), `onsets` (the hits in `[0, period)`, ascending)
and `accented` (the accented hits, ascending: a subset of `onsets`). The C++
runner builds these from a lane's `Hits`: `period` is `hits.onsets.period`,
`onsets` is `hits.onsets.pulses`, which is already ascending, and `accented` is
each `hits.onsets.pulses[i]` for which `hits.accented[i]` is true, in that order.

**`refused`** is the list of refusals, in order, each an object with `kind` and
exactly the fields its kind carries in the case:

| Kind | Fields in a case |
|---|---|
| `malformed` | `pointer`; or, for text that is not JSON, `line` and `column` and no `pointer` |
| `unsupported` | `pointer`, `construct` |
| `invalid-argument` | `pointer` |
| `unknown-name` | `pointer`, `name` |
| `circular-name` | `pointer`, `name` |
| `missing-capability` | `statement`, `lane`, `unsupported`, `name`, `needs`, `limit`; for `lanes`, no `statement` and no `lane` |

`period-too-long` is not one of the language's kinds: it is the refusal an
evaluator reports for its own period limit (§4.3), and no case expects it. No case
needs more than 4,096 pulses at any step of evaluation; an implementation's own
period limit is tested in its own tests.

**Comparing.** A runner compares in this order and reports the first difference
only, as `<file>: <path>: expected <value>, got <value>`, `<value>` written as
compact JSON:

1. Whether the result is `lanes` or `refused`: path `/expect`. The values are
   `"lanes"` or `"refused"`, and for a result of `refused` its first refusal.
2. For `lanes`: the lane names, sorted, path `/expect/lanes`; then each lane in
   name order, `period`, `onsets`, `accented`, path
   `/expect/lanes/<lane>/<field>`.
3. For `refused`: for each index `i` below both lengths, `kind`, then the case's
   fields in the table's order, path `/expect/refused/<i>/<field>`. Every field
   the case gives must be equal. A field the case leaves out must be absent in
   the result; its path is that field's and the expected value is written
   `absent`. For `pointer`, absent means no pointer at all, so a refusal at the
   root, whose pointer is `""`, is written with `"pointer": ""` (in the C++
   `Refusal`, `pointer` and `statement` are `std::optional` and must be empty). Of
   `construct`, `name`, `statement` and `lane`, a field the case leaves out must
   be absent from the result or empty where the result's field is a string (in the
   C++ `Refusal`, `construct`, `name` and `lane` must be `""`). Any other field the case leaves out (`line`, `column`,
   `needs`, `limit`, `unsupported`, `reason`) is not compared. Then the count,
   path `/expect/refused`, values the two counts.

`reason` is never compared, nor `line` and `column` where the case gives a
`pointer`.

**The README's cases.** Every complete document `README.md` shows is a case.
The README is read as lines split at `\n`, each with one trailing `\r` removed. A
case `<name>` is two markers, each a line that is exactly
`<!-- case: <name> document -->` or `<!-- case: <name> expect -->`, starting in
column 0, where `<name>` is `readme` or `readme-` followed by digits. After each
marker come blank lines only, then a line that is exactly ` ```json `, then the
block's content, which ends before the next line that is exactly ` ``` `. The
`document` marker's block is the `document`, the `expect` marker's the `expect`.
A runner builds `{"case": "<name>", "description": "The README's document
<name>", "document": …, "expect": …}` for each name and runs it like any other,
reported as `README.md#<name>`. The run fails when a name has no `document`
marker or no `expect` marker or either twice, when a marker is not followed by a
`json` block, or when there is no case named `readme`. `readme` is the README's
final document; `readme-1`, `readme-2` and so on are the steps before it.
`.gitattributes` keeps `*.md`, `*.json` and `*.py` at LF line endings on every
checkout, and a runner removes a trailing `\r` all the same.

### Case notation in this plan

Tasks 2, 3, 5 and 6 list cases in this shorthand. Every case is written out in full
JSON, with keys in the order the shorthand gives.

- **D(*lanes*; *patterns*; *statements*)** is the `document`
  `{"schemaVersion": 1, "ensemble": {"lanes": {…}}, "patterns": {…}, "statements": […]}`,
  with `"patterns"` left out when *patterns* is `—`.
- In *lanes*, a bare name `x` is `"x": {"pulse": "1/16"}`.
- **play(x, E)** is `{"play": {"lane": "x", "pattern": E}}`, and
  **play(x, E, A)** is `{"play": {"lane": "x", "pattern": E, "accent": A}}`.
- *nothing* as *statements* means `"statements": []`.
- **Dk** is D(kick; —; play(kick, `{"euclid": [4, 16]}`)).
- An expected lane **x: P / [o…] / [a…]** is
  `"x": {"period": P, "onsets": [o…], "accented": [a…]}`.
- An expected refusal **kind `pointer` …** lists its fields in the table's
  order; **text L:C** is `{"kind": "malformed", "line": L, "column": C}`.

---

## Task 1 — `perform`: a document becomes a performance or located refusals

**Consumes:** S02's `read`, `check`, `readCapabilities`, `Document::patternOrder`
and the internal `json::pointerToken`; S01's `evaluate` and `evaluateLane`.
**Produces:** `include/groovespec/perform.h` with `Performance`, `Refusal` and
`perform`, which Task 2's runner calls; §4.3 of the language design, which states
the refusal kinds and where each is located; the evidence file.

**Files:** create `include/groovespec/perform.h`, `src/perform.cpp`,
`tests/perform_test.cpp`, `docs/plans/language-v1/evidence/M001-S03.md`. Modify
`CMakeLists.txt`, `docs/language-design.md`, `.github/docs-drift-map.yml`.

1. Write `tests/perform_test.cpp` (`#include <groovespec/perform.h>`), suite
   `Perform`. Each refusal check compares every field named, and none compares
   `reason`. Documents are written as raw strings in the test.
   - `Perform.ReturnsEveryLane`: the §4 example document of the language design,
     verbatim, performs to lanes `kick` (period 16, pulses 0, 4, 8, 12, accented
     `{true, false, false, false}`) and `snare` (period 16, pulses 4, 12,
     accented `{false, false}`), and no other lane.
   - `Perform.ReadRefusalsKeepTheirLocation`: `{"schemaVersion": "1"}` gives one
     refusal, kind `malformed`, pointer `/schemaVersion`, line 1, column 19; `{`
     gives one, kind `malformed`, no pointer, line 1, column 2; Dk with
     `"style": {}` inserted after `"schemaVersion": 1` gives one, kind
     `unsupported`, pointer `/style`, construct `style`.
   - `Perform.HitsBeforeAccent`: play(a, `{"ref": "nope"}`, `{"euclid": [5, 4]}`)
     in a document with lane `a` gives one refusal, kind `unknown-name`, pointer
     `/statements/0/play/pattern`, name `nope`.
   - `Perform.AccentIsLocated`: play(a, `{"euclid": [4, 16]}`,
     `{"euclid": [5, 4]}`) gives kind `invalid-argument`, pointer
     `/statements/0/play/accent`.
   - `Perform.StatementsInOrder`: lanes `a`, `b`; statements play(a,
     `{"euclid": [4, 16]}`, `{"euclid": [5, 4]}`), play(b, `{"ref": "nope"}`)
     gives one refusal, `invalid-argument` at `/statements/0/play/accent`.
   - `Perform.UsedNameLocatedAtStatement`: patterns `{"bad": {"euclid": [5, 4]}}`,
     play(a, `{"ref": "bad"}`) gives `invalid-argument` at
     `/statements/0/play/pattern`.
   - `Perform.UnusedNamesInWrittenOrder`: patterns
     `{"zeta": {"ref": "nope"}, "alpha": {"euclid": [5, 4]}}`, play(a,
     `{"euclid": [4, 16]}`) gives `unknown-name` at `/patterns/zeta`, name `nope`.
   - `Perform.UnusedLocatedWhereEvaluationStarts`: patterns
     `{"a": {"complement": {"ref": "b"}}, "b": {"euclid": [5, 4]}}`, play(x,
     `{"euclid": [4, 16]}`) with lane `x` gives `invalid-argument` at
     `/patterns/a`.
   - `Perform.LanePeriodTooLong`: with `Limits{100}`, play(a,
     `{"euclid": [1, 11]}`, `{"euclid": [1, 13]}`) gives kind `period-too-long`,
     pointer `/statements/0/play`, needs 143, limit 100.
   - `Perform.UnusedPeriodTooLong`: with `Limits{100}`, patterns
     `{"long": {"euclid": [1, 101]}}` and play(a, `{"euclid": [4, 16]}`) gives
     `period-too-long` at `/patterns/long`, needs 101, limit 100.
   - `Perform.EvaluationBeforeCapabilities`: play(a, `{"euclid": [5, 4]}`) with
     the declaration `{"capabilitiesVersion": 1, "operators": []}` gives exactly
     one refusal, `invalid-argument` at `/statements/0/play/pattern`.
   - `Perform.MissingCapabilities`: lanes `a`, `b`; statements play(a,
     `{"euclid": [4, 16]}`, `{"residue": [16, [0]]}`), play(b,
     `{"euclid": [4, 16]}`); declaration `{"capabilitiesVersion": 1,
     "operators": ["euclid"], "accent": false, "maxLanes": 1}`. Three refusals,
     each kind `missing-capability` with no pointer: statement absent, lane
     empty, `lanes`, name empty, needs 2, limit 1; statement 0, lane `a`,
     `operator`, name `residue`, 0, 0; statement 0, lane `a`, `accent`, name
     empty, 0, 0.
   - `Perform.CapabilitiesSatisfied`: the §4 example with the declaration
     `{"capabilitiesVersion": 1, "operators": ["euclid", "residue", "fixed", "ref"]}`
     returns a `Performance` with lanes `kick` and `snare`.
   Every `if` body is braced.
2. Run `unit` and watch it fail to compile: `groovespec/perform.h` does not exist.
3. Write `include/groovespec/perform.h`:
   ```cpp
   struct Performance {
       std::map<std::string, Hits> lanes;  // every declared lane
   };
   struct Refusal {
       // "malformed", "unsupported", "invalid-argument", "unknown-name",
       // "circular-name", "period-too-long" or "missing-capability" (§4.3).
       std::string kind;
       // RFC 6901. Absent for text that is not JSON and for missing-capability.
       std::optional<std::string> pointer;
       std::size_t line = 0, column = 0;  // malformed and unsupported; 0 otherwise
       std::string construct;             // unsupported: the reserved name
       std::string name;                  // unknown-name, circular-name; missing-capability
       std::optional<std::size_t> statement;  // missing-capability; absent for lanes
       std::string lane;                      // missing-capability; empty for lanes
       std::string unsupported;               // missing-capability
       std::int64_t needs = 0, limit = 0;     // period-too-long, missing-capability
       std::string reason;                    // for a person; never compared
   };
   std::variant<Performance, std::vector<Refusal>> perform(
       std::string_view json, const std::optional<Capabilities>& capabilities = {},
       Limits limits = {});
   ```
   It includes `groovespec/capabilities.h`. The opening comment gives the order
   in step 4 and says that perform allocates and must not run on an audio thread.
   `Refusal` has fields beyond the design's struct: `statement` and `lane`, which
   §4.1's refusal carries; `line` and `column`, which a case compares for text
   that is not JSON; `reason`. See `M001-decisions.md`.
4. Write `src/perform.cpp`, and add it to `groovespec_json`'s list in
   `CMakeLists.txt`. In this order:
   1. `read(json)`. Each `Problem` becomes a `Refusal`: kind `malformed` or
      `unsupported`, with its pointer, line, column, construct and reason, in
      the order `read` returned them.
   2. For each `Play` in `Document::plays`, with `base` =
      `"/statements/" + std::to_string(play.statement) + "/play"`:
      `evaluate(play.pattern, doc.patterns, limits)`, an `Error` located at
      `base + "/pattern"`; then, when there is an accent,
      `evaluate(*play.accent, doc.patterns, limits)`, located at
      `base + "/accent"`; then `evaluateLane(play.pattern, play.accent,
      doc.patterns, limits)`, whose only remaining `Error` is the lane's period,
      located at `base`. This is how the S01 decision that `evaluateLane` keeps
      returning a bare `Error` is met: the hit and accent patterns are evaluated
      separately so that their refusals can be located, and `evaluateLane` is
      called only once both are known to be valid.
   3. For each name in `Document::patternOrder`, in that order,
      `evaluate(doc.patterns.at(name), doc.patterns, limits)`, an `Error` located
      at `"/patterns/" + json::pointerToken(name)`. A name a statement reaches has
      already evaluated without error in step 2, so the first `Error` here is
      always met evaluating a name no statement reaches, which is the rule of §4;
      evaluating every name avoids computing which names are reached.
   4. The first `Error` met ends `perform` with that one refusal. Its kind is
      `invalid-argument`, `unknown-name`, `circular-name` or `period-too-long`
      for `InvalidArgument`, `UnknownName`, `CircularName` and `PeriodTooLong`;
      `name`, `needs`, `limit` and `reason` (the message) are copied.
   5. When `capabilities` is given, `check(doc, *capabilities, limits)`. Each
      `Missing` becomes a `missing-capability` refusal with no pointer and its
      six fields. `perform` follows `check`'s own order on purpose (plays, pattern
      then accent, then the names in `patternOrder`), so `check` evaluates what
      steps 2 and 3 already evaluated under the same limits, and its `Error`
      alternative cannot be returned here. The branch that handles it still
      exists, because `check`'s type returns one and `perform` must neither throw
      nor drop it: it returns the `Error` as in step 4 with no pointer, and a
      comment above it says why no test reaches it.
   6. Otherwise a `Performance` holding each play's `Hits` under its lane.
5. Run `unit` and `asan` and watch them pass.
6. Check the tests have teeth: temporarily evaluate the accent before the
   pattern in step 4.2 and watch `Perform.HitsBeforeAccent` fail; temporarily
   iterate `doc.patterns` (sorted by name) instead of `patternOrder` and watch
   `Perform.UnusedNamesInWrittenOrder` fail, reporting `/patterns/alpha`. Revert
   both.
7. Edit `docs/language-design.md`. In §4's `patterns` bullet, replace "where in
   the document it is located is defined with the conformance cases" with "it is
   located as §4.3 says". Add `### 4.3 Performing a document` after §4.2:
   - Performing a document reads it (§4.2), then evaluates it (§4), then, when an
     engine's declaration is given, checks it (§4.1). Each stage runs only when
     the one before refused nothing, so a document that fails to read is never
     evaluated, and one that fails to evaluate is never checked.
   - A refusal has a kind. Six kinds are part of the language, not of one
     evaluator, in a table giving what each means and its fields: `malformed`
     (pointer; line and column), `unsupported` (pointer, construct; line and
     column), `invalid-argument` (pointer), `unknown-name` and `circular-name`
     (pointer, name), `missing-capability` (§4.1's six fields, and no pointer,
     since §4.1's refusal names its statement by index). Below the table, a
     sentence: an evaluator that refuses a period beyond its own limit (§3.1)
     reports `period-too-long` with the pointer, `needs` and `limit`; that
     refusal is the evaluator's own, not a rule of the language, and no
     conformance case expects it.
   - In §4.1, replace the bullet that begins "The check reports every missing
     capability" with the order stated exactly: the check reports every missing
     capability, not the first. `lanes` comes first. Then, for each `play` in
     statement order, that play's refusals together: each operator it uses that
     is not listed, once, in the order first met reading depth-first and left to
     right through the pattern and then the accent, a `ref` counting as the
     operator `ref` and then read as its target; then that play's `accent`, then
     its `pulse`, then its `period`. Then the next `play`. So two plays that each
     lack an operator and `accent` are reported as the first play's operator and
     accent, then the second's, never all operators first. This is the order
     `check` already follows and the S02 decision records; §4.1's old wording
     could be read either way.
   - **Where an evaluation refusal is.** Evaluation reports one refusal, the
     first met in §4's order, located where its evaluation started: a
     statement's pattern at `/statements/<i>/play/pattern`, its accent at
     `/statements/<i>/play/accent`, and a named pattern no statement reaches at
     `/patterns/<name>`, even when the fault lies in a pattern it refers to. A
     lane whose combined period exceeds the evaluator's limit is located at
     `/statements/<i>/play`. Within that expression, which fault is reported is
     §3.1's rule. Why: the expression where evaluation started is the one a
     person or a tool reading the refusal edits or replaces; S01's evaluation
     reports what failed and not where, and locating a fault inside a chain of
     names would require every implementation to track a path through them,
     which no case needs to tell two right implementations apart.
8. Create `docs/plans/language-v1/evidence/M001-S03.md` with the frontmatter
   `class: gated` and the heading `# M001/S03 — evidence`, as S02's evidence file
   has, and add it to `cannot_drift` in `.github/docs-drift-map.yml` with the
   reason S02's evidence entry gives.
9. Run `format` and `doc-discipline`, and commit.

**Check:** `unit` and `asan`. **Rows:** none.

## Task 2 — The case format, its schema, the C++ runner, and the cases that perform

**Consumes:** `perform` (Task 1); `json::parse` and `json::Value` from
`src/json.h`; `readCapabilities`. **Produces:** `conformance/README.md`, the
case format for implementers; `schema/case.schema.json`; test
`Conformance.AllCases`; the cases below, each expecting `lanes`; the `schema`
token extended to cases.

**Files:** create `conformance/README.md`, `schema/case.schema.json`,
`tests/conformance_test.cpp`, and the case files in step 1. Modify
`tools/check_schema.py`, `docs/language-design.md`.

1. Write these cases, in the notation above. Every lane is at pulse `1/16`.
   Each expected value comes from §3.1's table and the arguments' rules; the
   onsets are given here so that the executor checks them by hand rather than
   generating them.

   | File | Document | Expect `lanes` |
   |---|---|---|
   | `op-euclid` | D(a, b, c; —; play(a, `{"euclid": [5, 8]}`), play(b, `{"euclid": [5, 12]}`), play(c, `{"euclid": [0, 5]}`)) | a: 8 / [0, 2, 3, 5, 6] / []; b: 12 / [0, 3, 5, 8, 10] / []; c: 5 / [] / [] |
   | `op-residue` | D(a; —; play(a, `{"residue": [8, [3, 1]]}`)) | a: 8 / [1, 3] / [] |
   | `op-cells` | D(a; —; play(a, `{"cells": [3, 3, 2]}`)) | a: 8 / [0, 3, 6] / [] |
   | `op-fixed` | D(a, b; —; play(a, `{"fixed": [0, 3, 6, 10, 12], "steps": 16}`), play(b, `{"steps": 4, "fixed": []}`)) | a: 16 / [0, 3, 6, 10, 12] / []; b: 4 / [] / [] |
   | `op-union` | D(a; —; play(a, `{"union": [{"euclid": [3, 8]}, {"residue": [3, [0]]}]}`)) | a: 24 / [0, 3, 6, 8, 9, 11, 12, 14, 15, 16, 18, 19, 21, 22] / [] |
   | `op-intersect` | D(a; —; play(a, `{"intersect": [{"euclid": [5, 8]}, {"residue": [4, [0, 2]]}]}`)) | a: 8 / [0, 2, 6] / [] |
   | `op-complement` | D(a; —; play(a, `{"complement": {"euclid": [5, 8]}}`)) | a: 8 / [1, 4, 7] / [] |
   | `op-rotate` | D(a, b, c; —; play(a, `{"rotate": [{"euclid": [3, 8]}, 2]}`), play(b, `{"rotate": [{"euclid": [3, 8]}, -1]}`), play(c, `{"rotate": [{"euclid": [3, 8]}, 19]}`)) | a: 8 / [0, 2, 5] / []; b: 8 / [2, 5, 7] / []; c: 8 / [1, 3, 6] / [] |
   | `op-ref` | D(a, b; `"tresillo": {"euclid": [3, 8]}`, `"again": {"ref": "tresillo"}`; play(a, `{"ref": "tresillo"}`), play(b, `{"ref": "again"}`)) | a: 8 / [0, 3, 6] / []; b: 8 / [0, 3, 6] / [] |
   | `law-rotate-sum` | D(a, b; —; play(a, `{"rotate": [{"rotate": [{"euclid": [3, 8]}, 2]}, 3]}`), play(b, `{"rotate": [{"euclid": [3, 8]}, 5]}`)) | a: 8 / [0, 3, 5] / []; b: 8 / [0, 3, 5] / [] |
   | `law-rotate-by-period` | D(a, b; —; play(a, `{"rotate": [{"euclid": [5, 8]}, 8]}`), play(b, `{"euclid": [5, 8]}`)) | a: 8 / [0, 2, 3, 5, 6] / []; b: the same |
   | `law-double-complement` | D(a, b; —; play(a, `{"complement": {"complement": {"cells": [3, 3, 2]}}}`), play(b, `{"cells": [3, 3, 2]}`)) | a: 8 / [0, 3, 6] / []; b: the same |
   | `law-de-morgan` | D(a, b; `"p": {"euclid": [3, 8]}`, `"q": {"residue": [3, [0]]}`; play(a, `{"complement": {"union": [{"ref": "p"}, {"ref": "q"}]}}`), play(b, `{"intersect": [{"complement": {"ref": "p"}}, {"complement": {"ref": "q"}}]}`)) | a: 24 / [1, 2, 4, 5, 7, 10, 13, 17, 20, 23] / []; b: the same |
   | `law-rotation-passes-through` | D(a, b, c, d, e, f; `"p": {"euclid": [3, 8]}`, `"q": {"residue": [3, [0]]}`; play(a, `{"rotate": [{"union": [{"ref": "p"}, {"ref": "q"}]}, 1]}`), play(b, `{"union": [{"rotate": [{"ref": "p"}, 1]}, {"rotate": [{"ref": "q"}, 1]}]}`), play(c, `{"rotate": [{"intersect": [{"ref": "p"}, {"ref": "q"}]}, 1]}`), play(d, `{"intersect": [{"rotate": [{"ref": "p"}, 1]}, {"rotate": [{"ref": "q"}, 1]}]}`), play(e, `{"rotate": [{"complement": {"ref": "p"}}, 1]}`), play(f, `{"complement": {"rotate": [{"ref": "p"}, 1]}}`)) | a and b: 24 / [1, 4, 7, 9, 10, 12, 13, 15, 16, 17, 19, 20, 22, 23] / []; c and d: 24 / [1, 4, 7] / []; e and f: 8 / [0, 2, 3, 5, 6] / [] |
   | `law-coprime-residues` | D(a, b; —; play(a, `{"intersect": [{"residue": [8, [3]]}, {"residue": [5, [1]]}]}`), play(b, `{"residue": [40, [11]]}`)) | a: 40 / [11] / []; b: the same |
   | `equality-written-period` | D(a, b; —; play(a, `{"euclid": [2, 4]}`), play(b, `{"residue": [2, [0]]}`)) | a: 4 / [0, 2] / []; b: 2 / [0] / [] |
   | `accent-marks-hits` | D(hat; —; play(hat, `{"euclid": [8, 16]}`, `{"residue": [8, [4]]}`)) | hat: 16 / [0, 2, 4, 6, 8, 10, 12, 14] / [4, 12] |
   | `accent-on-rest` | D(a; —; play(a, `{"euclid": [4, 16]}`, `{"residue": [16, [2, 4]]}`)) | a: 16 / [0, 4, 8, 12] / [4] |
   | `accent-period-differs` | D(a, b; —; play(a, `{"euclid": [2, 4]}`, `{"residue": [3, [0]]}`), play(b, `{"residue": [2, [0]]}`, `{"residue": [3, [0]]}`)) | a: 12 / [0, 2, 4, 6, 8, 10] / [0, 6]; b: 6 / [0, 2, 4] / [0] |
   | `silence` | `{"schemaVersion": 1, "ensemble": {"lanes": {}}, "statements": []}` | `{}` |
   | `section-4-example` | the §4 example of the language design, verbatim | kick: 16 / [0, 4, 8, 12] / [0]; snare: 16 / [4, 12] / [] |
   | `capabilities-satisfied` | D(a; —; play(a, `{"euclid": [3, 8]}`, `{"residue": [8, [0]]}`)), with `capabilities` `{"capabilitiesVersion": 1, "operators": ["euclid", "residue"], "maxLanes": 1, "maxPeriod": 8, "pulses": ["2/32"]}` | a: 8 / [0, 3, 6] / [0] |
   | `capability-period-reduced` | D(a; —; play(a, `{"fixed": [0, 40], "steps": 80}`)), with `capabilities` `{"capabilitiesVersion": 1, "operators": ["fixed"], "maxPeriod": 64}` | a: 80 / [0, 40] / [] |

   Each file's `case` is its name and its `description` says, in one sentence,
   what it shows: for `accent-on-rest`, "An accent on a rest adds nothing".
2. Write `conformance/README.md` from *The case format* above, for an
   implementer who has the language design and not this repository's code: what
   a case is, the keys, the refusal kinds and their fields (pointing to §4.3
   for their meaning), the comparison order and the failure line, the README's
   case, and how to run the C++ runner here (`ctest --test-dir build -R
   Conformance --output-on-failure`); Task 4 adds the Python runner's line when it
   exists. It says what is true of the cases' size: no case needs more than 4,096
   pulses at any step of evaluation, and an implementation's own period limit is
   tested in its own tests, not by a case.
3. Write `schema/case.schema.json`, JSON Schema 2020-12: the root object with
   `case` (a string matching `^[a-z0-9][a-z0-9-]*$`), `description` (a non-empty
   string), `document` (an object), `documentText` (a string), `documentHex` (a
   string matching `^(?:[0-9a-f]{2})+$`), `capabilities` (an object), `expect`,
   `source` (a non-empty string); `case`, `description` and `expect` required;
   exactly one of the three document keys (`oneOf` of three `required`); no other
   key. `expect` has exactly one of `lanes` (an object whose values each have
   exactly `period`, an integer of at least 1, and `onsets` and `accented`,
   arrays of integers of at least 0) and `refused` (an array of
   `$defs/refusal`). `$defs/refusal` is a `oneOf`, one object schema per kind of
   the table, each with `kind` its constant, exactly its fields required and no
   other: `pointer` and `construct`, `name`, `lane`, `unsupported` strings;
   `line`, `column` integers of at least 1; `statement`, `needs`, `limit`
   integers of at least 0; `unsupported` one of `operator`, `accent`, `lanes`,
   `period`, `pulse`. For `missing-capability`, `statement` and `lane` are
   required unless `unsupported` is `lanes`, when both are forbidden.
4. Extend `tools/check_schema.py`. Load `case` beside the two schemas and check
   it with `check_schema`. For every `conformance/*.json`, sorted: read it with
   `json.loads`; validate it against `case.schema.json`; when it has
   `capabilities`, validate them against `capabilities.schema.json`; when it has
   `document`: if its first expected refusal is `malformed`, the groove-spec
   schema must refuse the document unless the file is listed in
   `CASES_BEYOND_SCHEMA`, which must then accept it; otherwise the schema must
   accept it. `CASES_BEYOND_SCHEMA` is a dict of file name to reason, as
   `BEYOND_SCHEMA` is, empty in this task; a name in it with no such file in
   `conformance/` is a failure, so the list cannot go stale. Task 3, step 3,
   adds its two entries when their files exist.
   `documentText` and `documentHex` are not validated: they are about text the
   schema cannot see. The summary line counts the cases.
5. Run `python3 tools/check_schema.py` and watch it pass; then check its teeth:
   add `"colour": "red"` to `op-cells.json`'s root and watch it fail naming that
   file; give `op-union.json`'s document a lane with no `pulse` and watch it fail
   ("the schema must accept"); add `"nowhere.json": "test"` to
   `CASES_BEYOND_SCHEMA` and watch it fail as stale; revert all three.
6. Write `tests/conformance_test.cpp`, test `Conformance.AllCases`. In an
   anonymous namespace:
   - `caseFiles()`: the `.json` files directly in
     `GROOVESPEC_SOURCE_DIR "/conformance"`, sorted.
   - `toText(const json::Value&)`: compact JSON, `", "` and `": "` as
     separators, members in the order written; a string escapes `"`, `\` and
     every byte below 0x20 as `\u00XX` and writes every other byte as it is;
     `Integer` in decimal. A `Number` is a case-file error: "`document` holds a
     number that is not an integer".
   - `fromHex(std::string_view)`: the bytes, or a case-file error for an odd
     length or a character outside `0-9a-f`.
   - `runCase(file, const json::Value& c)`: returns the first difference as one
     string, or empty. It builds the text from whichever document key is
     present, reads `capabilities` with `readCapabilities(toText(...))` (a
     refusal is a case-file error), calls `perform`, and compares as *The case
     format* says, in that order and with those paths: a `Performance` is turned
     into `period`, `onsets` and `accented` as *The case format* says for
     `Hits`, and each `Refusal` is compared field by field, the fields the case
     leaves out checked as absent (`pointer`, `statement`: `std::nullopt`;
     `construct`, `name`, `lane`: `""`) and the rest ignored. It refuses a case
     whose `case` differs from the file name, and a `document` case that expects
     `malformed` with no pointer. It does not check the case's shape: the
     `schema` token does (*Who checks what*).
   - `Conformance.AllCases` parses each file with `json::parse` (a `ParseError`
     is a case-file error reported with its line and column), runs it, and calls
     `ADD_FAILURE()` once per failing case with the string. It counts the cases
     it ran, passing or failing, and asserts with `EXPECT_EQ` that the count
     equals `caseFiles().size()` plus the number of README cases (none until
     Task 6 adds them), and with `EXPECT_GT` that it is above zero. Every `if`
     and `for` body is braced.
7. Run `unit` and watch `Conformance.AllCases` pass. Check its teeth, each
   change reverted after: change `accent-on-rest.json`'s `accented` to `[0]` and
   watch it fail with `accent-on-rest.json: /expect/lanes/a/accented: expected
   [0], got [4]`; change `op-rotate.json`'s lane `b` period to 16 and watch it
   fail at `/expect/lanes/b/period`; rename `op-cells.json`'s `case` to `cells`
   and watch it fail; move every case out of `conformance/` and watch it fail
   on the count; make the loop skip the last file and watch the count check
   fail.
8. Edit `docs/language-design.md`: in §4.2's *Schema* paragraph, add that
   `schema/case.schema.json` describes a conformance case and
   `tools/check_schema.py` validates every case, and each case's document and
   declaration against their schemas; at the end of §4.3 add that conformance
   cases in `conformance/`, whose format `conformance/README.md` defines, hold
   documents with their expected performances or refusals, and that an
   implementation conforms when it passes every one.
9. Run `unit`, `asan`, `schema`, `format` and `doc-discipline`, and commit.

**Check:** `unit` and `schema`. **Rows:** none.

## Task 3 — The cases that refuse: reading, JSON text, reserved constructs, evaluation, capabilities

**Consumes:** the case format, `Conformance.AllCases` and the extended
`tools/check_schema.py` (Task 2). **Produces:** the refusal cases below, at least
one per refusal kind and per reserved name.

**Files:** create the case files in steps 1 and 2. Modify
`tools/check_schema.py`. If a case exposes a C++ defect, also the source file at
fault, as *Agreement is the point* says.

1. Write these cases. Each `expect` is `refused`, the list given.

   **Reading — `document` cases.** Dk unless the document is given whole.

   | File | Document | Expect |
   |---|---|---|
   | `malformed-schema-version-string` | Dk with `"schemaVersion": "1"` | malformed `/schemaVersion` |
   | `malformed-schema-version-missing` | `{"colour": "red", "ensemble": {"lanes": {"kick": {"pulse": "1/16"}}}, "statements": []}` | malformed, pointer `""` (the root) |
   | `malformed-lanes-missing` | `{"schemaVersion": 1, "ensemble": {}, "statements": []}` | malformed `/ensemble` |
   | `malformed-name-with-dot` | D(`"kick.low": {"pulse": "1/16"}`; —; nothing) | malformed `/ensemble/lanes/kick.low` |
   | `malformed-name-trailing-newline` | D(`"kick\n": {"pulse": "1/16"}`; —; nothing), the key written with the escape `\n` | malformed `/ensemble/lanes/kick\n`, the pointer written with the escape `\n` |
   | `malformed-pulse-zero-denominator` | D(`"kick": {"pulse": "1/0"}`; —; nothing) | malformed `/ensemble/lanes/kick/pulse` |
   | `malformed-pulse-trailing-newline` | D(`"kick": {"pulse": "1/16\n"}`; —; nothing) | malformed `/ensemble/lanes/kick/pulse` |
   | `malformed-pulse-leading-zero` | D(`"kick": {"pulse": "01/16"}`; —; nothing) | malformed `/ensemble/lanes/kick/pulse` |
   | `malformed-stratum-unknown` | D(`"kick": {"pulse": "1/16", "stratum": "loud"}`; —; nothing) | malformed `/ensemble/lanes/kick/stratum` |
   | `malformed-key-not-allowed` | D(`"kick": {"stratum": "loud", "colour": "red", "pulse": "1/16"}`; —; nothing) | malformed `/ensemble/lanes/kick/colour` |
   | `malformed-key-before-missing` | D(`"kick": {"colour": "red"}`; —; nothing) | malformed `/ensemble/lanes/kick/colour` |
   | `malformed-patterns-not-object` | `{"schemaVersion": 1, "ensemble": {"lanes": {}}, "patterns": [], "statements": []}` | malformed `/patterns` |
   | `malformed-two-operators` | D(kick; —; play(kick, `{"euclid": [4, 16], "rotate": 1}`)) | malformed `/statements/0/play/pattern` |
   | `malformed-steps-without-fixed` | D(kick; —; play(kick, `{"euclid": [4, 16], "steps": 16}`)) | malformed `/statements/0/play/pattern/steps` |
   | `malformed-fixed-without-steps` | D(kick; —; play(kick, `{"fixed": [0]}`)) | malformed `/statements/0/play/pattern` |
   | `malformed-argument-shape` | D(kick; —; play(kick, `{"residue": [8, 3]}`)) | malformed `/statements/0/play/pattern/residue/1` |
   | `malformed-array-length-first` | D(kick; —; play(kick, `{"euclid": ["a"]}`)) | malformed `/statements/0/play/pattern/euclid` |
   | `malformed-ref-not-a-name` | D(kick; —; play(kick, `{"ref": "a.b"}`)) | malformed `/statements/0/play/pattern/ref` |
   | `malformed-nesting-five` | D(kick; —; play(kick, four `complement`s around `{"euclid": [4, 16]}`)) | malformed `/statements/0/play/pattern/complement/complement/complement/complement` |
   | `malformed-statement-empty` | D(kick; —; `{}`) | malformed `/statements/0` |
   | `malformed-statement-two-keys` | D(kick; —; `{"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}, "role": {}}`) | malformed `/statements/0` |
   | `malformed-undeclared-lane` | D(kick; —; play(cowbell, `{"euclid": [4, 16]}`)) | malformed `/statements/0/play/lane` |
   | `malformed-play-without-pattern` | D(kick; —; `{"play": {"lane": "kick"}}`) | malformed `/statements/0/play` |
   | `malformed-two-plays` | D(kick; —; play(kick, `{"euclid": [4, 16]}`), play(kick, `{"euclid": [3, 8]}`)) | malformed `/statements/1` |
   | `malformed-ensemble-before-statements` | `{"schemaVersion": 1, "statements": [{}], "ensemble": {}}` | malformed `/ensemble` |
   | `malformed-pattern-before-lane` | D(kick; —; `{"play": {"pattern": {"euclid": ["a"]}, "lane": "cowbell"}}`) | malformed `/statements/0/play/pattern/euclid` |
   | `malformed-wins-over-unsupported` | `{"schemaVersion": 1, "style": {}, "ensemble": {"lanes": {"kick": {"pulse": "1/0"}}}, "statements": [{"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]}` | malformed `/ensemble/lanes/kick/pulse` |

   **Reading — where a lenient library would accept.** Python's `int()` accepts
   `+1`, ` 1`, `1_0` and non-ASCII digits; `str.isdigit`, `str.isalpha` and
   `\d` accept non-ASCII characters; and `bool` is a subclass of `int`. Each
   case below is a place §4.2 refuses and such a library would not. Each is a
   `document` case; a lane name or pulse written with a non-ASCII character is
   written in the file as that character, in UTF-8, not as a `\u` escape.

   | File | Document | Expect |
   |---|---|---|
   | `malformed-pulse-plus-sign` | D(`"kick": {"pulse": "+1/16"}`; —; nothing) | malformed `/ensemble/lanes/kick/pulse` |
   | `malformed-pulse-space` | D(`"kick": {"pulse": "1/ 16"}`; —; nothing) | malformed `/ensemble/lanes/kick/pulse` |
   | `malformed-pulse-underscore` | D(`"kick": {"pulse": "1/1_6"}`; —; nothing) | malformed `/ensemble/lanes/kick/pulse` |
   | `malformed-pulse-unicode-digit` | D(`"kick": {"pulse": "１/16"}`; —; nothing), its first character U+FF11 FULLWIDTH DIGIT ONE | malformed `/ensemble/lanes/kick/pulse` |
   | `malformed-pulse-beyond-64-bits` | D(`"kick": {"pulse": "9223372036854775808/1"}`; —; nothing) | malformed `/ensemble/lanes/kick/pulse` |
   | `malformed-name-leading-digit` | D(`"1kick": {"pulse": "1/16"}`; —; nothing) | malformed `/ensemble/lanes/1kick` |
   | `malformed-name-leading-underscore` | D(`"_kick": {"pulse": "1/16"}`; —; nothing) | malformed `/ensemble/lanes/_kick` |
   | `malformed-name-non-ascii-letter` | D(`"kické": {"pulse": "1/16"}`; —; nothing), `é` being U+00E9 | malformed `/ensemble/lanes/kické` |
   | `malformed-name-non-ascii-digit` | D(`"kick١": {"pulse": "1/16"}`; —; nothing), `١` being U+0661 ARABIC-INDIC DIGIT ONE | malformed `/ensemble/lanes/kick١` |
   | `malformed-ref-non-ascii` | D(kick; —; play(kick, `{"ref": "é"}`)) | malformed `/statements/0/play/pattern/ref` |
   | `malformed-schema-version-zero` | Dk with `"schemaVersion": 0` | malformed `/schemaVersion` |
   | `malformed-schema-version-boolean` | Dk with `"schemaVersion": true` | malformed `/schemaVersion` |
   | `malformed-argument-boolean` | D(kick; —; play(kick, `{"euclid": [true, 16]}`)) | malformed `/statements/0/play/pattern/euclid/0` |
   | `malformed-argument-null` | D(kick; —; play(kick, `{"fixed": [0], "steps": null}`)) | malformed `/statements/0/play/pattern/steps` |
   | `malformed-rotate-boolean` | D(kick; —; play(kick, `{"rotate": [{"euclid": [1, 4]}, false]}`)) | malformed `/statements/0/play/pattern/rotate/1` |

   A pulse part beyond 64 bits is malformed by §4.2 ("each at least 1 and within
   64 bits") although the schema's pattern accepts it, so
   `malformed-pulse-beyond-64-bits` joins `CASES_BEYOND_SCHEMA` in step 3.

   **Reading — text cases.** The text given is the exact text of
   `documentText`, which the file holds as a JSON string, escaping `"` and `\`
   as JSON requires; or, where hex is given, the `documentHex` bytes.

   | File | Text | Expect |
   |---|---|---|
   | `json-root-not-object` | `[]` | malformed, pointer `""` (the root) |
   | `json-duplicate-key` | `{"schemaVersion": 1, "ensemble": {"lanes": {"kick": {"pulse": "1/16"}, "kick": {"pulse": "1/16"}}}, "statements": []}` | malformed `/ensemble/lanes/kick` |
   | `json-integer-as-float` | Dk's text with `[4.0, 16]` | malformed `/statements/0/play/pattern/euclid/0` |
   | `json-integer-exponent` | Dk's text with `[4e0, 16]` | malformed `/statements/0/play/pattern/euclid/0` |
   | `json-integer-beyond-64-bits` | `{"schemaVersion": 1, "ensemble": {"lanes": {"kick": {"pulse": "1/16"}}}, "statements": [{"play": {"lane": "kick", "pattern": {"fixed": [0], "steps": 9223372036854775808}}}]}` | malformed `/statements/0/play/pattern/steps` |
   | `json-integer-beyond-64-bits-in-reserved` | Dk's text with `, "hints": [9223372036854775808]` before the final `}` | malformed `/hints/0` |
   | `json-nesting-sixty-four` | `{"schemaVersion": 1, "ensemble": {"lanes": {}}, "statements": [], "hints": ` then 63 `[`, 63 `]`, then `}` | unsupported `/hints` `hints` |
   | `json-nesting-sixty-five` | `{"schemaVersion": 1, "ensemble": {"lanes": {}}, "statements": [], "hints": ` then 64 `[`, 64 `]`, then `}` | malformed `/hints` followed by 63 repetitions of `/0` |
   | `json-schema-version-float` | Dk's text with `"schemaVersion": 1.0` | malformed `/schemaVersion` |
   | `text-ends-too-soon` | `{"schemaVersion": 1,` | text 1:21 |
   | `text-integer-plus-sign` | `{"schemaVersion": +1}` | text 1:19 |
   | `text-integer-leading-zero` | `{"schemaVersion": 01}` | text 1:20 |
   | `text-columns-count-code-points` | `{"é": 1 x}` | text 1:9 |
   | `text-carriage-return-is-a-character` | the six characters `{`, carriage return, line feed, space, `x`, `}`; in the file, `"{\r\n x}"` | text 2:2 |
   | `text-lone-surrogate` | `{"schemaVersion": 1, "hints": "\ud800"}`, where `\ud800` is six characters, a backslash first, so the file writes `\\ud800` | text 1:32 |
   | `text-raw-control-character` | hex `220122` | text 1:2 |
   | `text-byte-order-mark` | hex `efbbbf7b7d` | text 1:1 |
   | `text-utf8-bad-lead-byte` | hex `5b2280225d` | text 1:3 |
   | `text-utf8-fault-at-continuation` | hex `5b22e228225d` | text 1:4 |
   | `text-utf8-range-limited` | hex `5b22e08080225d` | text 1:4 |
   | `text-utf8-cut-short` | hex `5b22e282` | text 1:5 |
   | `text-syntax-before-utf8` | hex `5b3120322c2022ff225d` (`[1 2, "`, 0xFF, `"]`) | text 1:4 |

   `json-nesting-sixty-four` is unsupported, not malformed, because the root is
   level 1 and the 63rd `[` is level 64; `json-nesting-sixty-five`'s 64th `[` is
   level 65, at pointer `/hints` and then `/0` once for each level from 3 to 65.
   `text-utf8-fault-at-continuation`, `text-utf8-range-limited` and
   `text-utf8-cut-short` locate the fault after the lead byte, and
   `text-syntax-before-utf8` reports the syntax fault at `2` before the bad
   byte at column 8, as §4.2 says.

   **Reserved constructs.** Each document is Dk with the change given, and
   each expects one refusal.

   | File | Change to Dk | Expect |
   |---|---|---|
   | `reserved-role` | second statement `{"role": {"lane": "kick", "is": "anchor"}}` | unsupported `/statements/1/role` `role` |
   | `reserved-relation` | second statement `{"relation": {"type": "answer", "from": "kick", "to": "kick"}}` | unsupported `/statements/1/relation` `relation` |
   | `reserved-process` | second statement `{"process": {"type": "construction", "lane": "kick", "span": [0, 8]}}` | unsupported `/statements/1/process` `process` |
   | `reserved-transition` | second statement `{"process": {"type": "transition", "from": "verse", "to": "chorus"}}` | unsupported `/statements/1/process` `transition` |
   | `reserved-section` | second statement `{"section": {"name": "build", "span": [0, 16]}}` | unsupported `/statements/1/section` `section` |
   | `reserved-require` | second statement `{"require": {"descriptor": "supercycle.bars", "in": [12, 36]}}` | unsupported `/statements/1/require` `require` |
   | `reserved-prefer` | second statement `{"prefer": {"descriptor": "composite.density"}}` | unsupported `/statements/1/prefer` `prefer` |
   | `reserved-lock` | second statement `{"lock": {"lane": "kick"}}` | unsupported `/statements/1/lock` `lock` |
   | `reserved-law` | second statement `{"law": {"lane": "kick"}}` | unsupported `/statements/1/law` `law` |
   | `reserved-template` | `ensemble` is `{"template": "four-piece", "lanes": {"kick": {"pulse": "1/16"}}}` | unsupported `/ensemble/template` `ensemble.template` |
   | `reserved-articulation` | lane `kick` is `{"pulse": "1/16", "articulation": {"open": true}}` | unsupported `/ensemble/lanes/kick/articulation` `lanes.*.articulation` |
   | `reserved-style` | `"style": {"space": "house-techno"}` after `schemaVersion` | unsupported `/style` `style` |
   | `reserved-hints` | `"hints": {"batchSeed": 41}` after `statements` | unsupported `/hints` `hints` |
   | `reserved-archetype` | the pattern is `{"archetype": "four-on-floor"}` | unsupported `/statements/0/play/pattern/archetype` `archetype` |
   | `unconstrained-lane` | lanes `kick` and `hat`, `hat` second | unsupported `/ensemble/lanes/hat` `unconstrained lane` |
   | `newer-version` | the whole document is `{"schemaVersion": 2, "anything": [1, 2]}` | unsupported `/schemaVersion` `schemaVersion 2` |
   | `reserved-in-text-order` | the whole document is the content of `tests/documents/unsupported/reserved-everywhere.json`, its values and key order unchanged, copied into the case's `document` in full; the case does not refer to that file | eight: unsupported `/style` `style`; `/ensemble/template` `ensemble.template`; `/ensemble/lanes/kick/articulation` `lanes.*.articulation`; `/ensemble/lanes/hat` `unconstrained lane`; `/statements/0/play/pattern/archetype` `archetype`; `/statements/1/role` `role`; `/statements/2/process` `transition`; `/hints` `hints` |

   **Evaluation.** Lane `a` unless lanes are given; each expects one refusal.

   | File | Document | Expect |
   |---|---|---|
   | `eval-euclid-k-above-n` | D(a; —; play(a, `{"euclid": [5, 4]}`)) | invalid-argument `/statements/0/play/pattern` |
   | `eval-euclid-negative-k` | D(a; —; play(a, `{"euclid": [-1, 4]}`)) | invalid-argument `/statements/0/play/pattern` |
   | `eval-period-zero` | D(a; —; play(a, `{"euclid": [0, 0]}`)) | invalid-argument `/statements/0/play/pattern` |
   | `eval-residue-out-of-range` | D(a; —; play(a, `{"residue": [8, [9]]}`)) | invalid-argument `/statements/0/play/pattern` |
   | `eval-residue-repeated` | D(a; —; play(a, `{"residue": [8, [1, 1, 3]]}`)) | invalid-argument `/statements/0/play/pattern` |
   | `eval-residue-empty` | D(a; —; play(a, `{"residue": [8, []]}`)) | invalid-argument `/statements/0/play/pattern` |
   | `eval-cells-empty` | D(a; —; play(a, `{"cells": []}`)) | invalid-argument `/statements/0/play/pattern` |
   | `eval-cells-zero` | D(a; —; play(a, `{"cells": [2, 0]}`)) | invalid-argument `/statements/0/play/pattern` |
   | `eval-fixed-repeated` | D(a; —; play(a, `{"fixed": [1, 1], "steps": 4}`)) | invalid-argument `/statements/0/play/pattern` |
   | `eval-fixed-beyond-steps` | D(a; —; play(a, `{"fixed": [4], "steps": 4}`)) | invalid-argument `/statements/0/play/pattern` |
   | `eval-fixed-negative` | D(a; —; play(a, `{"fixed": [-1], "steps": 4}`)) | invalid-argument `/statements/0/play/pattern` |
   | `eval-union-empty` | D(a; —; play(a, `{"union": []}`)) | invalid-argument `/statements/0/play/pattern` |
   | `eval-intersect-empty` | D(a; —; play(a, `{"intersect": []}`)) | invalid-argument `/statements/0/play/pattern` |
   | `eval-accent-invalid` | D(a; —; play(a, `{"euclid": [4, 16]}`, `{"euclid": [5, 4]}`)) | invalid-argument `/statements/0/play/accent` |
   | `eval-hits-before-accent` | D(a; —; play(a, `{"ref": "nope"}`, `{"euclid": [5, 4]}`)) | unknown-name `/statements/0/play/pattern` `nope` |
   | `eval-statement-order` | D(a, b; —; play(a, `{"euclid": [4, 16]}`, `{"euclid": [5, 4]}`), play(b, `{"ref": "nope"}`)) | invalid-argument `/statements/0/play/accent` |
   | `eval-unknown-name` | D(a; —; play(a, `{"ref": "nope"}`)) | unknown-name `/statements/0/play/pattern` `nope` |
   | `eval-circular-name` | D(a; `"x": {"ref": "y"}`, `"y": {"complement": {"ref": "x"}}`; play(a, `{"ref": "x"}`)) | circular-name `/statements/0/play/pattern` `x` |
   | `eval-circular-first-met-twice` | D(a; `"x": {"ref": "y"}`, `"y": {"ref": "z"}`, `"z": {"ref": "y"}`; play(a, `{"ref": "x"}`)) | circular-name `/statements/0/play/pattern` `y` |
   | `eval-first-problem-met` | D(a; —; play(a, `{"union": [{"euclid": [5, 4]}, {"ref": "nope"}]}`)) | invalid-argument `/statements/0/play/pattern` |
   | `eval-first-problem-met-ref` | D(a; —; play(a, `{"union": [{"ref": "nope"}, {"euclid": [5, 4]}]}`)) | unknown-name `/statements/0/play/pattern` `nope` |
   | `eval-ref-read-where-met` | D(a; `"later": {"ref": "missing"}`; play(a, `{"union": [{"ref": "later"}, {"euclid": [9, 8]}]}`)) | unknown-name `/statements/0/play/pattern` `missing` |
   | `eval-used-name-located-at-statement` | D(a; `"bad": {"euclid": [5, 4]}`; play(a, `{"ref": "bad"}`)) | invalid-argument `/statements/0/play/pattern` |
   | `eval-unused-named-pattern` | D(a; `"bad": {"euclid": [5, 4]}`; play(a, `{"euclid": [4, 16]}`)) | invalid-argument `/patterns/bad` |
   | `eval-statement-before-unused` | D(a; `"bad": {"euclid": [5, 4]}`; play(a, `{"ref": "nope"}`)) | unknown-name `/statements/0/play/pattern` `nope` |
   | `eval-unused-in-written-order` | D(a; `"zeta": {"ref": "nope"}`, `"alpha": {"euclid": [5, 4]}`; play(a, `{"euclid": [4, 16]}`)) | unknown-name `/patterns/zeta` `nope` |
   | `eval-unused-located-where-evaluation-starts` | D(a; `"p": {"complement": {"ref": "q"}}`, `"q": {"euclid": [5, 4]}`; play(a, `{"euclid": [4, 16]}`)) | invalid-argument `/patterns/p` |

   **Capabilities.** Each case has the `capabilities` given.

   | File | Document | Capabilities | Expect |
   |---|---|---|---|
   | `missing-capability-every-kind` | D(a, `"b": {"pulse": "2/16"}`; `"r": {"cells": [2, 2]}`; play(a, `{"intersect": [{"residue": [11, [0]]}, {"residue": [7, [0]]}]}`, `{"residue": [7, [0]]}`), play(b, `{"rotate": [{"ref": "r"}, 1]}`)) | `{"capabilitiesVersion": 1, "operators": ["euclid", "residue"], "accent": false, "maxLanes": 1, "maxPeriod": 64, "pulses": ["1/16"]}` | eight, each `missing-capability`: `lanes`, name `""`, needs 2, limit 1 (no statement, no lane); statement 0, lane `a`, `operator` `intersect`, 0, 0; 0, `a`, `accent`, `""`, 0, 0; 0, `a`, `period`, `""`, 77, 64; 1, `b`, `operator` `rotate`, 0, 0; 1, `b`, `operator` `ref`, 0, 0; 1, `b`, `operator` `cells`, 0, 0; 1, `b`, `pulse` `1/8`, 0, 0 |
   | `capability-operator-once-per-statement` | D(a; `"r": {"residue": [4, [0]]}`; play(a, `{"union": [{"ref": "r"}, {"ref": "r"}]}`)) | `{"capabilitiesVersion": 1, "operators": ["union", "residue"]}` | one: statement 0, lane `a`, `operator` `ref`, 0, 0 |
   | `capabilities-evaluation-first` | D(a; —; play(a, `{"euclid": [5, 4]}`)) | `{"capabilitiesVersion": 1, "operators": []}` | one: invalid-argument `/statements/0/play/pattern` |
   | `missing-capability-grouped-per-play` | D(a, b; —; play(a, `{"cells": [2, 2]}`, `{"residue": [4, [0]]}`), play(b, `{"rotate": [{"euclid": [1, 4]}, 1]}`, `{"residue": [4, [0]]}`)) | `{"capabilitiesVersion": 1, "operators": ["euclid", "residue"], "accent": false}` | four, each `missing-capability`: 0, `a`, `operator` `cells`, 0, 0; 0, `a`, `accent`, `""`, 0, 0; 1, `b`, `operator` `rotate`, 0, 0; 1, `b`, `accent`, `""`, 0, 0 |

   In `missing-capability-every-kind`, statement 0's period is the lcm of the
   reduced periods 77 and 7, which is 77; statement 1's pattern reduces to
   period 2, within the limit; lane `b`'s pulse `2/16` reduces to `1/8`. In
   `capability-operator-once-per-statement` the one refusal is
   `{"kind": "missing-capability", "statement": 0, "lane": "a", "unsupported": "operator", "name": "ref", "needs": 0, "limit": 0}`.
   `missing-capability-grouped-per-play` pins §4.1's order as Task 1 states it:
   each play's operators, then its `accent`, before the next play; reporting
   every operator first would give `cells`, `rotate`, `accent`, `accent`.
2. Give each case a one-sentence `description`. The text cases' descriptions
   name the §4.2 rule they test.
3. Add two entries to `CASES_BEYOND_SCHEMA` in `tools/check_schema.py`:
   `malformed-undeclared-lane.json`, "a reference between parts of the
   document"; `malformed-two-plays.json`, "a rule across statements"; and
   `malformed-pulse-beyond-64-bits.json`, "a pulse whose parts exceed 64 bits".
   Run `schema` and watch it pass. If the schema
   refuses a document that a case expects to read, or accepts one a case expects
   to be malformed and the case is not in `CASES_BEYOND_SCHEMA`, stop: the schema
   and §4.2 disagree, and that is settled in the design, not in the list.
4. Run `unit`. Every failure of `Conformance.AllCases` is settled as *Agreement
   is the point* says, and each settlement that changes the design is a decision
   line in `M001-decisions.md`.
5. Check the cases have teeth, each reverted after: swap the second and third
   refusals of `reserved-in-text-order.json` and watch `Conformance.AllCases`
   fail at `/expect/refused/1/pointer`; change `text-utf8-fault-at-continuation.json`'s
   column to 3 and watch it fail at `/expect/refused/0/column`; change
   `eval-unused-in-written-order.json`'s pointer to `/patterns/alpha` and watch
   it fail; make `perform` give a text fault the pointer `""` instead of none and
   watch `text-ends-too-soon` fail with
   `text-ends-too-soon.json: /expect/refused/0/pointer: expected absent, got ""`;
   make `perform` copy the message into `name` for every evaluation refusal and
   watch `eval-euclid-k-above-n` fail at `/expect/refused/0/name`.
6. Run `unit`, `asan`, `schema`, `format` and `doc-discipline`, and commit.

**Check:** `unit` and `schema`. **Rows:** none.

## Task 4 — The second evaluator, in Python, and the `conformance` token

**Consumes:** `docs/language-design.md`, the plan's *The case format* section,
`schema/*.json` and `conformance/` (its README and cases), and nothing else in
this repository. **Produces:** the package
`python/groovespec/`; `tools/run_conformance.py`, the `conformance` token; CI job
`conformance`.

**Who writes it.** The controller dispatches this task to a fresh agent that has
not seen this repository's C++ in its session, with this task's text and the
plan's *The case format* section. That agent may read only:
`docs/language-design.md`; *The case format*; `schema/*.json`; and
`conformance/`, its README and its cases. It may not read the C++ files under
`src/`, `include/` or `tests/`; any S01 or S02 design or plan, or the rest of
this plan (Task 1 describes `perform.cpp`); `M001-decisions.md`; the evidence
files; `.superpowers/`; the diffs of Tasks 1 to 3; nor Poly. It may not run `git
log -p`, `git show`, `git diff` or a search over the tree. It chooses its own
structure; nothing here prescribes modules. It is not a port, and the review of
this task checks that it is not. When the design is silent on something a case
needs, the agent stops and reports to the controller; the rule goes into the
design, never into the evaluator alone.

**Files:** create the package `python/groovespec/`, whose `__init__.py` exports
`perform` and whose other modules the agent chooses, and `tools/run_conformance.py`.
Modify `conformance/README.md` (the Python runner's line, step 6),
`.github/workflows/ci.yml`, `docs/plans/language-v1/ledger.md` (row GS14 only,
step 10).

1. Write `tools/run_conformance.py`, standard library only, first, so that it
   can fail. It:
   - exits 2 with a message when Python is older than 3.10;
   - puts `python/` (beside `tools/`) first on `sys.path` and imports
     `groovespec.perform`;
   - reads every `conformance/*.json`, sorted, with `json.loads` and hooks that
     refuse what *The case format* refuses in a case file: `object_pairs_hook`
     refusing a repeated key, `parse_constant` refusing `NaN` and `Infinity`;
     then refuses an integer outside 64 bits, a string that does not encode as
     UTF-8 (a lone surrogate), a `document` holding a float, a `case` that
     differs from the file name, and a `document` case that expects `malformed`
     with no pointer. It does not check the case's shape (keys, the one-of
     rules, types): the `schema` token does, as *Who checks what* says. This is
     the harness reading its own input; the evaluator never uses `json`;
   - builds the bytes: `document` as `json.dumps(value, ensure_ascii=False,
     separators=(", ", ": ")).encode("utf-8")`; `documentText` as
     `.encode("utf-8")`; `documentHex` with `bytes.fromhex` after checking it
     with `re.fullmatch(r"(?:[0-9a-f]{2})+", …)`; `capabilities`, when present,
     as `document` is;
   - calls `perform(text, capabilities)` and compares its result with `expect`
     as *The case format* says, printing `FAIL <file>: <path>: expected <x>, got
     <y>` for the first difference of each failing case;
   - builds the README's cases from `README.md` as *The README's cases* says and
     runs them, each reported as `README.md#<name>`. Until Task 6 writes the
     markers, `README.md` has none: until then a README with no marker at all is
     reported as `SKIP README.md: no case markers` and does not fail the run;
     Task 6, step 3, removes that allowance;
   - checks coverage, failing when one is missing: each refusal kind of the
     table except `period-too-long` is expected by some case; each of the nine
     §3.1 operators appears as a key in the `document` of some case that expects
     `lanes`; each of the fourteen reserved construct names (`role`, `relation`,
     `process`, `section`, `require`, `prefer`, `lock`, `law`, `transition`,
     `ensemble.template`, `lanes.*.articulation`, `style`, `hints`, `archetype`),
     `unconstrained lane` and a `schemaVersion N` is the `construct` of some
     expected refusal;
   - prints `run_conformance: N cases passed`, N counting the files and the
     README's cases, and exits 0, or prints the count of failures and exits 1.
2. Run `python3 tools/run_conformance.py` and watch it fail: `groovespec` cannot
   be imported.
3. Write the package from the design. `perform(text: bytes, capabilities: bytes
   | None = None) -> dict` returns `{"lanes": {…}}` or `{"refused": […]}` in the
   `expect` shape, each refusal holding `kind` and the fields its kind carries
   in §4.3 (a reading refusal may also hold `line`, `column` and `reason`). It
   needs its own JSON text reader that gives every value its pointer, line and
   column, a reader for §4.2, an evaluator for §3.1, and §4.1's declaration and
   check, run in §4.3's order; how they are divided is the agent's choice. It
   declares no period limit of its own,
   so it never reports `period-too-long`; cases stay within 4,096 pulses. Three
   traps the S02 review found, each of which a Task 3 case catches:
   - **`re` and `$`.** Python's `$` matches before a final newline, so
     `re.match(r"^[A-Za-z][A-Za-z0-9_-]*$", "kick\n")` succeeds. Use
     `re.fullmatch`, or no regular expression. Cases
     `malformed-name-trailing-newline` and `malformed-pulse-trailing-newline`.
   - **Python's UTF-8 decoder** reports a fault at the lead byte of a bad
     sequence; §4.2 puts it at the first byte that cannot continue the
     sequence, or one past the end when cut short. Check UTF-8 by hand, as the
     text is scanned. Cases `text-utf8-fault-at-continuation`,
     `text-utf8-range-limited`, `text-utf8-cut-short`.
   - **Decoding before parsing** reports a bad byte before an earlier syntax
     fault. Parse the bytes, checking each sequence as it is met. Case
     `text-syntax-before-utf8`.
   Python's `json` module gives no positions and accepts repeated keys, `NaN`,
   lone surrogates and integers of any size, so the evaluator does not use it.
   It uses the standard library only.
4. Run `python3 tools/run_conformance.py` and work until every case passes. The
   two evaluators never settle a question between themselves. When
   the design decides it and the evaluator is wrong, fix the evaluator. When the
   design decides it and the case is wrong, stop and report the case and the
   design's sentence to the controller: the C++ passed that case, so it is wrong
   too, and the controller has another agent correct the case and the C++ in one
   commit, since this agent does not read the C++. When the design does not
   decide it, stop and report it; the controller states the rule in the design.
   Every disagreement found writing the evaluator becomes a case, and each is
   listed in the commit message.
5. Check it has teeth, each reverted after, none depending on how the evaluator
   is built: copy `op-euclid.json` to `conformance/zz-teeth.json`, set its
   `case` to `zz-teeth` and lane `a`'s onsets to `[0, 1, 3, 4, 6]`, the
   rounding-down rotation §3.1 warns of, and watch the run fail with
   `zz-teeth.json: /expect/lanes/a/onsets`, then delete the copy; change any one
   line of the evaluator's `euclid` so that it computes a different rhythm and
   watch `op-euclid` fail by name; move `op-cells.json` and `law-double-complement.json`, the only cases
   expecting `lanes` whose documents use `cells`, out of `conformance/` and watch
   coverage fail naming `cells`; move `eval-circular-name.json` and
   `eval-circular-first-met-twice.json` out and watch it fail naming
   `circular-name`.
6. Add to `conformance/README.md` the line for the Python runner:
   `python3 tools/run_conformance.py`, with Python 3.10 or later and nothing
   installed.
7. Add CI job `conformance` on `ubuntu-latest`, with the comment "The
   conformance cases, run by an implementation that contains no C++.": checkout
   and `setup-python` pinned to the commits the file already uses, Python
   `3.12`, `pip install -r tools/requirements.txt`, then
   `python3 tools/run_conformance.py`. Add `conformance` to `ci-complete`'s
   `needs`. Run `actionlint` on the workflow.
8. Run `unit` and `asan`, and watch `Conformance.AllCases` pass: both
   implementations pass every case.
9. Run every token.
10. Set row GS14's status to `done` in the ledger, and commit with
   `Rows: GS14`.

**Check:** `conformance` and `unit`. **Rows:** GS14, on the local `conformance`
token and `Conformance.AllCases`; CI job `conformance`'s first green run is
recorded in the slice-closing commit.

## Task 5 — *Psappha*, checked against its published source

**Consumes:** both runners. **Produces:** case `psappha`; §5.1 corrected.

**Files:** create `conformance/psappha.json`. Modify `docs/language-design.md`,
`tests/documents/valid/psappha.json`, `docs/plans/language-v1/ledger.md` (row GS15).

1. Write `conformance/psappha.json`. Its `document` is §5.1's document with b3's
   rotation `-1`: `{"rotate": [{"ref": "gap"}, -1]}`. Its `description` is "The
   opening of Xenakis's Psappha: a 40-pulse sieve, its complement, and that
   complement one pulse earlier". Its `source` is: "Besada, J. L.,
   Barthel-Calvet, A.-S., & Pagán Cánovas, C. (2021). Gearing Time Toward Musical
   Creativity: Conceptual Integration and Material Anchoring in Xenakis'
   Psappha. Frontiers in Psychology, 11, 611316. doi:10.3389/fpsyg.2020.611316.
   The sieve's onsets are the paper's list, after Flint (1993), p. 232, with 22
   restored; the third layer precedes the first by one pulse, as the paper
   says." Its `expect`:
   - b2 (the sieve): 40 / [0, 1, 3, 4, 6, 8, 10, 11, 12, 13, 14, 16, 17, 19, 20,
     22, 23, 25, 27, 28, 29, 31, 33, 35, 36, 37, 38] / [] — 27 onsets;
   - b1 (the complement): 40 / [2, 5, 7, 9, 15, 18, 21, 24, 26, 30, 32, 34, 39] /
     [] — 13 onsets;
   - b3 (b1 one pulse earlier): 40 / [1, 4, 6, 8, 14, 17, 20, 23, 25, 29, 31, 33,
     38] / [] — 13 onsets.

   Before writing the case, open the publication's page (the article at
   doi:10.3389/fpsyg.2020.611316, or its PMC text, PMC7849451) and check two
   things there. First, the list above against the paper's list, number by
   number; the list was expanded by hand from §5.1's six terms, and
   `M001-decisions.md` records the paper's list as the same 27 numbers. Second,
   every citation field of the `source` string: the authors and their initials,
   the year, the title, the journal, the volume, the article number, the DOI, and
   that the paper attributes the list to Flint (1993), p. 232, and restores 22.
   If any onset or any field differs, stop and report it: the case's onsets are
   the paper's, never an evaluator's, and a wrong field is corrected in the
   case, the design and `M001-decisions.md` together, by the controller.
2. Run `unit` and `conformance` and watch both pass. Check the case has teeth:
   change the document's rotation to `1` and watch both runners fail at
   `/expect/lanes/b3/onsets` (b3 would be [0, 3, 6, 8, 10, 16, 19, 22, 25, 27,
   31, 33, 35]); revert.
3. Edit §5.1 of the language design: the opening sentence says "that complement
   one pulse earlier"; the example's b3 rotation is `-1`; the bold sentence that
   the formula has not been checked is replaced by: the formula was checked
   against Besada, Barthel-Calvet and Pagán Cánovas (2021), which gives Flint's
   transcription of Xenakis's sieve (Flint 1993, p. 232) and lists its 27 onsets;
   the six terms expand to exactly that list, with the 22 the paper restores; the
   paper's account of the third layer, which "replicates the beat pattern of the
   upper one, but preceding it by one pulse", fixes the rotation at −1; the
   document and the paper's onsets are case `conformance/psappha.json`. Keep the
   sentence that the `pulse` value is a choice made here.
4. Change `tests/documents/valid/psappha.json`'s b3 rotation to `-1`, so that it
   remains §5.1's example verbatim. Run `unit`, `asan` and `schema`.
5. Set row GS15's status to `done` in the ledger. Run every token, and commit with
   `Rows: GS15`.

**Check:** `conformance` and `unit`. **Rows:** GS15, case `psappha` with its
`source`.

## Task 6 — The README, from an empty file to a spec with accents

**Consumes:** *The README's cases* (Task 2's format), both runners.
**Produces:** `README.md` rewritten; cases `readme-1`, `readme-2`, `readme-3` and
`readme`, extracted and run by both runners; `.gitattributes`.

**Files:** create `.gitattributes`. Modify `README.md`, `tools/run_conformance.py`,
`tests/conformance_test.cpp`, `docs/plans/language-v1/ledger.md` (row GS16).

1. Create `.gitattributes` with three lines, `*.md text eol=lf`,
   `*.json text eol=lf` and `*.py text eol=lf`, so that the README's marker
   lines and every case reach Windows CI with LF endings. No file in the tree
   holds a carriage return today, so nothing is renormalised.
2. Rewrite `README.md`. Keep its opening sentence, the links to the vision and
   the language design, the Poly paragraph, *Contributing code from elsewhere*
   and *License*. Replace "Nothing is implemented yet" with what exists: the
   C++17 library (`groovespec`, `groovespec_json`), the schema, the conformance
   cases and the second evaluator, each in a sentence with its path. Add
   `## Writing a spec`, for a person writing by hand, as four `###` subsections,
   not a numbered list, so that every marker and fence starts in column 0. Every
   complete document the README shows is a case, with its two markers and two
   blocks as *The README's cases* defines them, and every one performs; the
   README shows no other complete document. Fragments, such as a lone `accent`
   key, appear only inline in prose.
   - `### An empty spec`: silence. Case `readme-1`: document
     `{"schemaVersion": 1, "ensemble": {"lanes": {}}, "statements": []}`, expect
     `{"lanes": {}}`.
   - `### A lane and its pattern`: what a lane and a pulse are (`"1/16"`, a
     sixteenth note); that every lane needs a `play`, and that a lane with none is
     refused as unconstrained, said in prose; `euclid [4, 16]` spreads four
     onsets over sixteen pulses. Case `readme-2`: document
     D(kick; —; play(kick, `{"euclid": [4, 16]}`)), expect kick: 16 /
     [0, 4, 8, 12] / [].
   - `### An accent`: an accent marks hits and never adds one. Case `readme-3`:
     document D(kick; —; play(kick, `{"euclid": [4, 16]}`,
     `{"residue": [16, [0]]}`)), expect kick: 16 / [0, 4, 8, 12] / [0].
   - `### A named pattern and a complement`: the final document, case `readme`.
     After `<!-- case: readme document -->`:
     ```json
     {"schemaVersion": 1,
      "ensemble": {"lanes": {
        "kick": {"pulse": "1/16"},
        "snare": {"pulse": "1/16"},
        "hat": {"pulse": "1/16"}}},
      "patterns": {
        "four": {"euclid": [4, 16]},
        "backbeat": {"fixed": [4, 12], "steps": 16}},
      "statements": [
        {"play": {"lane": "kick", "pattern": {"ref": "four"}, "accent": {"residue": [16, [0]]}}},
        {"play": {"lane": "snare", "pattern": {"ref": "backbeat"}}},
        {"play": {"lane": "hat", "pattern": {"complement": {"union": [{"ref": "four"}, {"ref": "backbeat"}]}},
                  "accent": {"residue": [4, [2]]}}}]}
     ```
     The hat plays wherever neither the kick nor the snare does, accented on
     the off-beats. After `<!-- case: readme expect -->`:
     ```json
     {"lanes": {
       "kick": {"period": 16, "onsets": [0, 4, 8, 12], "accented": [0]},
       "snare": {"period": 16, "onsets": [4, 12], "accented": []},
       "hat": {"period": 16, "onsets": [1, 2, 3, 5, 6, 7, 9, 10, 11, 13, 14, 15],
               "accented": [2, 6, 10, 14]}}}
     ```
     In `README.md` both blocks, their fences and their markers start in
     column 0.
   It ends with how to check a spec: the two runners, and
   `conformance/README.md` for an implementer.
3. In `tools/run_conformance.py`, remove the `SKIP` allowance of Task 4, step 1:
   a README with no markers now fails the run, as every other fault *The
   README's cases* lists already does.
4. In `tests/conformance_test.cpp`, add the README's cases to
   `Conformance.AllCases`: read `GROOVESPEC_SOURCE_DIR "/README.md"` in binary
   mode, split it at `\n`, remove one trailing `\r` from each line, and extract
   every case exactly as *The README's cases* says, parsing each block with
   `json::parse`; run each under the name `README.md#<name>`. Each fault that
   section lists is an `ADD_FAILURE` naming it. The count assertion of Task 2,
   step 6, now adds the number of README cases. Every `if`, `for` and `while`
   body is braced.
5. Run `unit` and `conformance` and watch both pass with the four README cases.
   Check both have teeth, each reverted after: change the README's hat
   `accented` to `[2, 6, 10]` and watch both fail with
   `README.md#readme: /expect/lanes/hat/accented`; delete the
   `<!-- case: readme expect -->` line and watch both fail naming the missing
   marker; indent the `readme-2` document marker by one space and watch both
   fail, `readme-2` having no `document` marker; save `README.md` with CRLF
   line endings in the working tree and watch both still pass, then restore it.
6. Set row GS16's status to `done` in the ledger. Run every token, and commit with
   `Rows: GS16`.

**Check:** `conformance` and `unit`. **Rows:** GS16, case `readme`.

## Task 7 — The whole slice, pushed and watched

**Consumes:** everything above. **Produces:** a green CI run on the branch.

**Files:** none, unless CI finds a fault.

1. Run every token on a clean tree: `format`, `doc-discipline`, `unit`, `asan`,
   `schema` and `conformance`. Confirm `ctest --test-dir build -R Conformance
   --output-on-failure` reports `Conformance.AllCases` passed (it asserts its
   own count, Task 2, step 6), and that the N `run_conformance` reports equals
   `ls conformance/*.json | wc -l` plus 4, the README's cases `readme-1`,
   `readme-2`, `readme-3` and `readme`.
2. Push the branch and watch the run with `gh run watch --exit-status`. If a job
   fails, fix it with a new commit, push, and watch again. Amend nothing that
   has been pushed. When CI is green, report the run's number and each job's
   result, and stop. The controller closes the slice after a whole-branch
   review, and its slice-closing commit records that run in the evidence file;
   no task ticks the Definition of Done or sets the slice `done`.

**Check:** every token, and CI. **Rows:** none.

---

## Self-review

| DoD item | Task |
|---|---|
| Conformance cases are JSON files that need no C++ to use, each pairing a document with its expected hits and accents or its expected refusal | 2 (the format, its schema, the cases that perform) and 3 (the cases that refuse); 4 shows they need no C++, since `run_conformance.py` runs them with Python alone |
| The C++ library passes every case | 2 (`Conformance.AllCases`), 3, 5 and 6 add cases it must pass; 7 confirms on CI |
| A second evaluator that contains no C++ and shares no code with the first passes every case | 4 (written from the design by an agent that has not read the C++; reviewed for that) |
| *Psappha*'s opening is a case, and the published source is named in the case | 5 (`conformance/psappha.json`, `source`) |
| The README takes a reader from an empty file to a working spec with accents | 6 (*Writing a spec*: every document it shows is a case, `readme-1` to `readme-3`, and the last, `readme`, performs with accents) |

| Row | Task | Verification produced by |
|---|---|---|
| GS14 | 4 | step 1 (`tools/run_conformance.py`, the `conformance` token) and Task 2 step 6 (`Conformance.AllCases`), both passing every case at Task 4 steps 4 and 8 |
| GS15 | 5 | step 1 (case `psappha`, whose `source` names the publication) |
| GS16 | 6 | step 2 (the README and its four cases), steps 3 and 4 (both runners extract them; Task 4 step 1 wrote the Python extraction) and step 5 (`conformance` and `Conformance.AllCases` pass with case `readme`) |

**Placeholder scan.** No "TBD", "TODO", "appropriate", "as needed" or "similar
to Task N". Every case is given with its document and its expected result; every
test is named in the step that writes it. Three forward references, each
resolved by a named step: Task 2's empty `CASES_BEYOND_SCHEMA` gains its three
entries in Task 3, step 3; Task 2's `conformance/README.md` gains the Python
runner's line in Task 4, step 6, when the runner exists; Task 4's `SKIP`
allowance for a README with no markers is removed in Task 6, step 3. Re-run
after the pre-flight repairs: every step number cited across tasks was checked
against the task it names.

**Name consistency.** `perform`, `Performance`, `Refusal`, `Refusal::kind`,
`Refusal::pointer`, `Hits`, `Limits`, `Document::patternOrder`,
`json::pointerToken`, `Conformance.AllCases`, the `Perform.*` tests,
`schema/case.schema.json`, `CASES_BEYOND_SCHEMA`, `tools/run_conformance.py`,
`python/groovespec/`, `perform(text, capabilities)`, case `psappha`, cases
`readme-1`, `readme-2`, `readme-3` and `readme`, the report name
`README.md#<name>`, *Who checks what*, *The README's cases*, `.gitattributes`,
and the seven kind names `malformed`, `unsupported`,
`invalid-argument`, `unknown-name`, `circular-name`, `period-too-long` and
`missing-capability`, are spelled the same in every task. Case files are named
the same in the task that writes them and in every teeth check and list that
names them.
