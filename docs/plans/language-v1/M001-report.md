---
class: gated
---

# M001 — report: A rhythm has a written form with one meaning

Written at the review gate of `/jk:auto`, from the ledger, git and the decisions file, on branch `milestone/M001-pattern-language` at `1b438f7`. The next step is a person reading it and choosing whether to run `/jk:ship`.

## M001 — A rhythm has a written form with one meaning

A person can write a rhythm as a short document that states its
structure, and anyone can compute exactly which pulses it hits and which of those
are accented, without reading Poly.

Ledger: `docs/plans/language-v1/ledger.md`

### Slices

| Slice | Title | Rows | Status |
|---|---|---|---|
| M001/S01 | Patterns become hits | GS01, GS02, GS03, GS04, GS05, GS06, GS07, GS08 | done |
| M001/S02 | A document is read or refused | GS09, GS10, GS11, GS12, GS13 | done |
| M001/S03 | Anyone can check an implementation | GS14, GS15, GS16; accepted here: GS17, GS18, GS19, GS20, GS21, GS22, GS23, GS24, GS25, GS26, GS27 | done |

### Definition of done

**M001/S01**

- [x] Every version 1 pattern operator in the language design evaluates to a
      period and a list of onsets
- [x] `euclid` equals Bjorklund's algorithm, rotation included, for every pair up
      to 64 steps
- [x] Sieves equal `music21` on at least 500 generated expressions that use union,
      intersection and complement
- [x] Every algebraic law in the language design is a named test over generated
      patterns
- [x] Given a hit pattern and an accent pattern, the result says which hits are
      accented, and an accent on a rest adds nothing
- [x] Invalid arguments, unknown names, circular names and over-long periods each
      return a distinct error, with no exception and no crash
- [x] The library builds and passes on Linux, macOS and Windows in CI

**M001/S02**

- [x] A JSON schema exists, and every version 1 example in the language design
      validates against it
- [x] Reading a valid document yields its lanes, pulses, named patterns and `play`
      statements, accents included
- [x] A malformed document is refused with the location of the fault and the reason
- [x] Every construct the design reserves is reported as unsupported by name, and
      never as malformed or by silence
- [x] A document checked against an engine's declared capabilities yields every
      missing capability, each naming its statement

**M001/S03**

- [x] Conformance cases are JSON files that need no C++ to use, each pairing a
      document with its expected hits and accents or its expected refusal
- [x] The C++ library passes every case
- [x] A second evaluator that contains no C++ and shares no code with the first
      passes every case
- [x] *Psappha*'s opening is a case, and the published source its formula was
      checked against is named in the case
- [x] The README takes a reader from an empty file to a working spec with accents

### Validation

Every token of `.jk/validations.yml`, run on `1b438f7` with a clean tree at the gate, and the last CI runs.

| Token | Command | Result | On |
|---|---|---|---|
| format | `pre-commit run --all-files` | pass, every hook | `1b438f7` |
| doc-discipline | `jk-standards all` | pass, 1 ledger conforms | `1b438f7` |
| unit | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build --parallel && ctest --test-dir build --output-on-failure` | pass, 160 of 160 tests, including Conformance.AllCases over 167 cases | `1b438f7` |
| asan | `cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DGROOVESPEC_SANITIZER=asan && cmake --build build-asan --parallel && ctest --test-dir build-asan --output-on-failure` | pass, 160 of 160 tests under address and undefined-behaviour sanitizers | `1b438f7` |
| fixtures | `python3 tools/make_fixtures.py --check` | pass, euclid.json and sieves.json up to date | `1b438f7` |
| schema | `python3 tools/check_schema.py` | pass, 18 examples, 27 documents and 167 cases | `1b438f7` |
| conformance | `python3 tools/run_conformance.py` | pass, 167 cases (163 files and the README's 4) | `1b438f7` |

CI on `milestone/M001-pattern-language`: run 33 (the S03 final fix wave) and run 34 (the S03 closing commit) were green on every job: `build-and-test` on Ubuntu, macOS and Windows, `asan`, `fixtures`, `schema`, `conformance`, `code-quality`, `doc-discipline`, `secrets-scan` and `ci-complete`. The evidence files record each slice's runs: `evidence/M001-S01.md`, `evidence/M001-S02.md`, `evidence/M001-S03.md`.

### Traceability

`git log --grep="Slice: " 51d2b79..HEAD` finds 56 of the branch's 56 commits. 51d2b79 is the merge base with `main`.

- `50af229` Add Onsets, reduction to the shortest period, and rhythm equality — Slice: M001/S01
- `ba2d389` Evaluate the four leaf operators, with limits and the Euclidean table — Slice: M001/S01; Rows: GS03
- `6f0fcea` Make euclid O(n log n) so a large period cannot stall evaluation — Slice: M001/S01
- `b5d1703` Repair S01 Task 4: cap generated sieve periods at 1,200 — Slice: M001/S01
- `1f86725` Evaluate union, intersect, complement and rotate, proved against music21 — Slice: M001/S01; Rows: GS02, GS08
- `69f8926` Fix rotate normalisation overflow on periods above half of int64 — Slice: M001/S01
- `6ab2012` Resolve named patterns through ref, refusing unknown names and cycles — Slice: M001/S01; Rows: GS06, GS07
- `2df90ef` Resolve names without recursion and evaluate each once — Slice: M001/S01
- `f17397a` Resolve each expression's names once and fold unions one operand at a time — Slice: M001/S01
- `4a59bd8` Hold every algebraic law over patterns generated from a fixed seed — Slice: M001/S01; Rows: GS04
- `f0dfc57` Correct S01 Task 6's teeth check, which could not fail as written — Slice: M001/S01
- `ae8c3f8` Draw the rotate operand and amount in separate statements — Slice: M001/S01
- `d0870c2` Add evaluateLane: hits with optional accents that never add a hit — Slice: M001/S01; Rows: GS05
- `2517362` Refuse a repeated residue remainder and state the rules the code follows — Slice: M001/S01
- `4b4f05b` Close M001/S01: patterns become hits — Slice: M001/S01; Rows: GS05
- `dabd004` Plan M001/S02: a document is read or refused — Slice: M001/S02
- `da9e8b0` Repair the S02 plan from its pre-flight scan — Slice: M001/S02
- `fa7fc22` Add the strict JSON parser and the groovespec_json library — Slice: M001/S02
- `a55cfc1` Report syntax faults before value rules in the JSON parser — Slice: M001/S02
- `7f1bf45` Read pattern expressions from JSON — Slice: M001/S02
- `65ad303` Pin the level and length order of expression faults — Slice: M001/S02
- `cc074fc` Read whole documents, or refuse them with one malformed fault — Slice: M001/S02; Rows: GS10, GS12
- `cba59f0` Guard the reading result and pin the order of a play's values — Slice: M001/S02
- `ab8e297` Report every reserved construct as unsupported, by name — Slice: M001/S02; Rows: GS11
- `0997cba` State in 4.2 what the reader does with reserved keys — Slice: M001/S02
- `d6671f2` Declare engine capabilities and report every one a document lacks — Slice: M001/S02; Rows: GS13
- `7efeaab` Write the JSON schemas and check every example and test document against them — Slice: M001/S02; Rows: GS09
- `15578f5` Fuzz the reader with seeded mutants and hostile texts — Slice: M001/S02
- `887baf9` Brace the test branches that GCC reads as a dangling else — Slice: M001/S02
- `3102f38` State the reader's rules in the design so a second implementation can agree — Slice: M001/S02
- `a402a8a` Close M001/S02: a document is read or refused — Slice: M001/S02
- `5fd04d7` Plan M001/S03: anyone can check an implementation — Slice: M001/S03
- `e9251fe` Repair the S03 plan from its pre-flight scan — Slice: M001/S03
- `7cffbbd` Add perform: a document becomes a performance or located refusals — Slice: M001/S03
- `8426805` Pin the capability order, cycles and refusal grouping in the Perform tests — Slice: M001/S03
- `4a301d3` Add the conformance case format, its schema, the C++ runner and the first 23 cases — Slice: M001/S03
- `978a9fc` Make the conformance runner walk every file and survive a bad case file — Slice: M001/S03
- `23269df` Report every conformance entry that is not a plain case file — Slice: M001/S03
- `875498a` Add the conformance cases that refuse, and state two rules they pin down — Slice: M001/S03
- `b2b0b2d` Define a cycle as a name met again while it is still being read — Slice: M001/S03
- `ddc73e3` Add a second evaluator in Python and the conformance token — Slice: M001/S03; Rows: GS14
- `294b1a4` State the fault rules and ref-chain rule the second evaluator found missing — Slice: M001/S03
- `1c6f91f` Make the Python evaluator bound no ref chain and no integer's length — Slice: M001/S03
- `b01e4e5` Fault a backslash after a high surrogate that begins no escape at the next character — Slice: M001/S03
- `e2a915a` Add the Psappha conformance case, checked against its published source — Slice: M001/S03; Rows: GS15
- `e450a63` Name the paper's layers in the Psappha source and section 5.1 — Slice: M001/S03
- `1985959` Quote the paper's words in the Psappha source and state the lane mapping — Slice: M001/S03
- `850b23c` Write the README as a guide to a spec by hand, with every document a case — Slice: M001/S03; Rows: GS16
- `f8df703` Check the README's cases against the case schema and explain its patterns — Slice: M001/S03
- `5f11a2f` Share one extraction of the README's cases between the two Python tools — Slice: M001/S03
- `600bb44` Pin the text rules no case covered, and fix what the final review found — Slice: M001/S03
- `1b438f7` Close M001/S03: anyone can check an implementation — Slice: M001/S03

**Commits whose `Slice:` is not a git trailer.** These four name `Slice: M001/S01` in their message, so `--grep` finds them, but in a paragraph above `Co-Authored-By`, which git does not read as a trailer. They are the first four commits of the milestone; every later commit carries all its trailers in one final paragraph.

- `3d81984` Plan M001: designs for S02 and S03, decisions, and the S01 plan — found by --grep
- `8ed1736` Repair the S01 plan before execution: CI-proven rows, fixture helper — found by --grep
- `8cf70b2` Add the build, the Pattern value, a consumer test and CI on three platforms — found by --grep
- `25f8558` Close GS01: build-and-test passes on three platforms — found by --grep

**Untraced commits** (no `Slice:` anywhere in the message): none.

### Look at these twice

These are what a reviewer should not take on trust: decisions made without asking, places the record is uneven, and gaps left open on purpose.

**Rules of the language decided during execution.** S03's second evaluator was written from the design alone, and wherever the design left a question open, the question was decided and written into `docs/language-design.md` with a case to pin it. These are now part of the language, and none was put to the user:

- §3.1 says when a name is met in a cycle: a cycle is a name met again while it is still being read. A name read twice off that path is no cycle, and an unused named pattern's own name is not on the path until a `ref` to it is read.
- §3.1 bounds no chain of `ref`s, and a named pattern has one value however often it is referred to.
- §4.2 states that "64 bits" means signed: from −2^63 to 2^63−1.
- §4.2 judges a surrogate's pairing only once the escape after it is complete:
  - `\ud800\uZZZZ` and `\ud800\x` are syntax faults at the bad character;
  - a high surrogate that ends the text is "ends too soon";
  - a high surrogate before a complete simple escape is unpaired.
- §4.2: outside a string, a byte of 0x80 or above is a syntax fault at that byte.
- §4.3 says three things:
  - a refusal located by a pointer may carry a line and column, which are informative only;
  - an evaluator's own limit, such as `period-too-long`, is outside conformance;
  - a document whose `schemaVersion` is above 1 holds the one problem `schemaVersion N`.

Each has a decision line under the S03 headings of the decisions file below.

**Decisions taken in planning that a reviewer may read differently:**

- **One evaluation refusal.** Evaluation reports one refusal, the first met, not every one. Reading, by contrast, reports every unsupported construct.
- **Lane count in S02's Definition of Done.** The DoD says each missing capability names the statement that needs it. A missing lane count names none, because the whole document needs it. The wording was kept and the exception is recorded in §4.1.
- **An invalid named pattern no statement uses.** It refuses the document. This was the user's answer at the S02 boundary.
- **§5.1's *Psappha*.** It rotates the third layer by −1, not the +1 it first had. The paper says the lower layer, B3, precedes the upper, B1, by one pulse.

**Bugs the second evaluator and the final review found in the C++.** Each was fixed with a test seen failing first:

- a high surrogate that ends the text;
- a high surrogate followed by `\` and a character that begins no escape;
- the public `check()` naming the wrong pattern of an unused cycle.

**A bug in the S03 harness that a review missed.** From Task 4 to Task 6, the Python runner read `conformance/README.md` instead of the top-level README. A "no case markers" allowance hid this, so the README's cases were never run by Python until Task 6 found and fixed it.

**CI was red on this branch for three runs.** In S02 I pushed Tasks 4 to 6 without watching CI, and runs 19, 20 and 21 failed on GCC's `-Werror=dangling-else` in a test. Run 22 was green after the fix. CI was watched after every later push, and `evidence/M001-S02.md` records the failure. One more red run followed: CI run 35, on the commit that added this report, failed `doc-discipline`. The report was not yet declared in `.github/docs-drift-map.yml`, and I committed it although `jk-standards all` had exited 1 locally. The next commit declares it.

**Trailers.** The first four commits put `Plan:` and `Slice:` in a paragraph above `Co-Authored-By`, so git's trailer parser does not see them; see Traceability. `jk-standards` reads them line by line and accepts them.

**`jk-standards doc-drift` accepts a single `Docs-Not-Affected` trailer anywhere in a pull request's range as covering the whole range.** This branch has several such commits. Each one is true of its own commit, but the check would not catch a later commit that changed a rule without changing the design.

**Gaps left open on purpose** (see Deferred minors):

- The Python evaluator declares no period limit. Its reader's memory grows with the square of nesting depth past the 64th level: 100,000 nested arrays took 11 GB.
- The C++ evaluation is quadratic in the length of a `ref` chain: 2,000 names take 0.4 s in a Release build.
- Both answer correctly; neither is a conformance property in version 1.
- An invalid engine declaration has no refusal kind.
- *Psappha*'s article number, 611316, was confirmed as the DOI's suffix and in Frontiers' citation block, not as a labelled field.

**The README's worked example teaches less than it could.** Its backbeat, pulses 4 and 12, lies inside the kick's four-on-the-floor, so the union adds no onset and the hat would be the same without the snare. The plan fixed the document. The prose says nothing untrue about it.

**The milestone's own status is still `in-progress`.** `/jk:ship` sets it to `done` in its doc-sync commit, as its definition says.

### Rulings made during execution

Each line is copied from the execution ledger of the slice it belongs to (`.superpowers/sdd/<plan>/progress.md`, which git ignores). A ruling is a decision taken on the user's behalf without stopping: what was decided, why, and what it costs if wrong.

**M001/S01** (4)

- Task 7: Ruling: implementer does steps 1–7 (incl. push + CI); controller does step 8 (close slice) after the final whole-branch review — so a final-review fix cannot land after the slice is claimed done — cost if wrong: one extra bookkeeping commit.
- Ruling: dup residue remainders refused (consistency with fixed, S01 design reasoning) — cost if wrong: one rule flip + generator change.
- Ruling: unreached-name refusal for documents deferred to S02 boundary as a user question — cost if wrong: none (asked).
- Ruling: evaluateLane location handed to S03 plan (perform evaluates hits/accent separately) — cost if wrong: an S01 API change in S03.

**M001/S02** (13)

- Ruling: F2/F3/F4/F5/F6/F8/F12/F14/F15/F17 plan text repaired before execution — plan defects found before any task ran — cost if wrong: none (text only).
- Ruling: F7 lane-count Missing names no statement; §4.1 amended in T5; DoD stays verbatim, flagged at gate — cost if wrong: a DoD wording dispute at the gate.
- Ruling: F9 §4 rule worded true of read (read does not evaluate; check/perform refuse); test Read.DoesNotEvaluate — cost if wrong: one sentence.
- Ruling: F11 a lane whose play holds an unsupported construct counts as played — cost if wrong: one extra problem per such lane.
- Ruling: F13 fixtures stays a gate; F16 constraints govern commit contents — cost if wrong: none.
- Ruling: syntax first — text that is not JSON is reported as such with no pointer, whatever else is wrong; value rules (duplicate key, 64-bit integer, depth 64) checked only on JSON text, each with a pointer; syntax pass non-recursive — makes the stated "no pointer for non-JSON" rule exceptionless — cost if wrong: one parser restructure.
- Ruling: minors folded into round 1 because S03 compares positions: invalid UTF-8 at the offending byte (one past end when cut short); §4.2 states the position rules fully.
- Ruling: #2 (Task 4 seam: collect unsupported on Reader across expressions; continue after unsupported; reserved-name hook in keys(); play lane recorded whatever order lane/pattern are written) routed to Task 4's dispatch — it is Task 4's scope — cost if wrong: Task 4 restructures read.cpp a little more.
- Ruling: Important 2 rejected — the `format` token is `pre-commit run --all-files` (.jk/validations.yml), which passed; no C++ formatter is part of any token and the evidence claims none — cost if wrong: one evidence line.
- Ruling: evaluation refusal = the first met (plays in statement order, pattern then accent; then unused names in written order); check returns S01 Error unchanged; locating is S03 perform — cost if wrong: an API addition in S03.
- Ruling: DoD wording kept, lane-count exception recorded and flagged at gate — cost if wrong: one DoD edit by the user.
- Ruling: CI honesty (runs 19–21 red) recorded in the slice-closing commit's evidence — cost if wrong: none.
- Ruling: Python `$` (T6 minor) promoted to must-fix — a Python reader makes the same mistake — cost if wrong: two fixtures.

Pre-flight rulings for M001/S02, made before its first task, which repaired the plan:

> Repair the plan text for each ruling marked REPAIR; leave the others as they are.
> No task has run, so these are plan corrections before execution.
>
> - F1 REPAIR: T1 step 4: the failing run fails at configure or compile because the
>   source does not exist yet; either is the right reason. Say so.
> - F2 REPAIR: T4 step 3: the §4 table parse must not split "process type `transition`"
>   into a root key. Make the test parse each row's cell explicitly so `transition` is
>   tested as a statement `{"process": {"type": "transition", ...}}` reported as
>   `transition`. Check every other row of the table the same way.
> - F3 REPAIR: T7: add a recursive form to `documentsIn` (or a second helper) and put
>   `tests/documents.h` in T7's Files.
> - F4 REPAIR: one internal header, `src/expression.h` (produced by T2), exports the
>   name predicate, the pulse parse/reduce, and the list of §3.1 operator names; T3 and
>   T5 consume them. No duplicated logic.
> - F5 REPAIR: Mutation tests assert explicitly that the result holds one of its
>   alternatives, and for `check`, that a result exists; plus at least one assertion
>   over an unmutated corpus document that pins a real value, so the suite can fail.
> - F6 REPAIR: the consumer of `groovespec_json` is run as a test (`add_test`), so its
>   return value is checked.
> - F7 REPAIR: T5 amends §4.1: a missing lane count belongs to the document, not a
>   statement, so it names none. (The DoD wording stays verbatim; the gate report flags it.)
> - F8 REPAIR: correct T6's "Schema" paragraph list of what the schema cannot check
>   (64-bit pulse parts, the 64-deep limit, 64-bit integers inside reserved content).
> - F9 REPAIR: the §4 rule T1 adds must be true of `read`: reading does not evaluate;
>   a document is refused when it is checked or performed and any named pattern is
>   invalid, used or not (statements first, then unused names in written order). T3
>   adds test `Read.DoesNotEvaluate`: a document with an unused `"bad": {"euclid": [5, 4]}`
>   reads to a Document. T5's `check` test already pins refusal.
> - F10 REPAIR: add the `Pulse operator==` decision line to M001-decisions.md under
>   "planning M001/S02" (or drop the claim in T3 step 8 if it is not a decision).
> - F11 REPAIR: a lane whose `play` holds an unsupported construct counts as played: no
>   `unconstrained lane` for it. State it in T4 and the §4 text T4 adds; make
>   `Reserved.AllInDocumentOrder` and `EachIsUnsupportedByName` agree.
> - F12 REPAIR: fix the T2 comment (T4 sorts).
> - F13 keep: `fixtures` stays a gate in constraints.md; S01's fixtures must stay green.
> - F14 REPAIR: T4: `Reserved.MalformedWins` is a guard that passes before T4's code;
>   say so instead of "watch the new tests fail" for it.
> - F15 REPAIR: the §4 table parse trims `\r`.
> - F16 keep: constraints.md governs what each commit carries.
> - F17 REPAIR: `check_schema.py` skips whitespace between JSON values in one block.
>
> Then re-run the plan's Self-review section against the repaired text and update it.

**M001/S03** (14)

- Ruling: F1 Missing order grouped per play (operators, accent, pulse, period), stated in §4.1 — matches check and the S02 decision — cost if wrong: one case and one sentence.
- Ruling: F2 Python executor reads only the design, case format, schemas and cases — cost if wrong: a slower Task 4.
- Ruling: F7 every README document is a case; the final one is `readme` — cost if wrong: extra cases.
- Ruling: §3.1 "met" ambiguity (an unused named pattern's own name is not met until a ref to it is read — code reports q for p→q→p evaluated from p's expression) routed to Task 3, which writes the circular cases; must land before Task 4 — cost if wrong: Python evaluator stops and reports.
- Ruling: a root pointer is written "" and left-out pointer means no pointer (S02 decision: absent ≠ root); conformance README says so — cost if wrong: one sentence.
- Ruling: Task 4's agent may not read .superpowers/ (the brief's isolation list), so its brief, The case format (plan lines 89-216, incl. The README's cases) and Validation (33-88) are copied to the session scratchpad s03-task4/; its report goes there too and is copied into the workspace after — cost if wrong: none (same text).
- Ruling: Task 4 implementer on opus — a whole second evaluator from prose (JSON reader with positions, UTF-8, reader, evaluator, capabilities) is design-scale work; independence is the DoD — cost if wrong: tokens.
- Ruling: §4.2 silent points 1-3 are design gaps (fault location could differ between evaluators unnoticed): (1) a surrogate's pairing is judged only once the escape after it is complete — `\ud800\uZZZZ` is a syntax fault at the first non-hex digit; (2) a high surrogate at the end of the text: the text ends too soon, one past the last character; (3) outside a string a byte ≥ 0x80 cannot continue JSON text — syntax fault at that byte, its sequence not decoded — each follows "the first character that cannot continue a JSON text" — cost if wrong: one sentence and a case each. Written into the design with cases by a separate agent allowed to read the C++ (brief step 4), then the Python agent conforms.
- Ruling: the language bounds no ref chain, and a named pattern has one value however often it is referred to; a document is refused only for §4.3's reasons, so an evaluator must not fail on a long chain or a doubling chain — stated in §3.1 with cases (2000-ref chain; 64-level doubling chain) — cost if wrong: a sentence and two cases.
- Ruling: pointer is compared strictly (omitted = no pointer; root = ""), as S02 decided and the C++ runner does; the case-format wording "absent or empty" is tightened for pointer in the plan's case format and conformance/README — cost if wrong: one sentence.
- Ruling: `\ud800\x` (any `\` not starting a valid escape, after a high surrogate) is a syntax fault at that character — pairing is judged only once the following escape is complete, the ruling already written; Python already does this; C++ changes, §4.2's sentence names it, a case pins it — cost if wrong: one sentence and a case.
- Ruling: the README's mandated example keeps its document (the backbeat lies inside four-on-the-floor, so the union adds no onset); the prose must not claim the snare changes the hat — cost if wrong: a weaker teaching example, fixable later without touching the language.
- Ruling: fix wave = I1 (seven cases, values from the review, re-derived by the fixer), M8 (§4.3 schemaVersion>1 phrase), M3 (public check() cycle name must follow §3.1 as amended), M6 (case schema refused minItems 1; guard refusals.front()), M4 (Python runner enforces 64-level nesting on case files, as the C++ runner does), M10 (one sentence: an evaluator's own limit is outside conformance and may be reported wherever the evaluator meets it), M5 (one sentence: a pointer-located refusal's line and column are informative; the pointer locates it, and cases compare the pointer), M7 (README shows how to check one's own spec file) — cost if wrong: small, all reversible.
- Ruling: deferred after final review — M1 (Python reader memory quadratic in nesting depth past level 64), M2 (C++ evaluation quadratic in ref-chain length: 2,000 names 0.4 s Release), plus the triaged deferred minors — both evaluators answer correctly; performance is not a v1 conformance property — cost if wrong: a slow or memory-hungry evaluator on adversarial input.

Pre-flight rulings for M001/S03, made before its first task, which repaired the plan:

> No task has run. Apply every REPAIR to the plan (and decisions where named), then re-run the Self-review.
>
> - F1 REPAIR (H): §4.1 must state the order of a `Missing` list: `lanes` first; then for each play in statement order, its missing operators (first met, depth-first, pattern before accent, `ref` then its target, each once), then `accent`, `pulse`, `period` for that play — grouped per play, as `check` does and the S02 decision records. Add the step that writes it (Task 1 or 3, whichever first needs it) and keep case `missing-capability-every-kind` as is.
> - F2 REPAIR: the second evaluator's executor may read only `docs/language-design.md`, the plan's "The case format" section, `schema/*.json`, and `conformance/` cases. It may not read `src/`, `include/`, `tests/` C++ files, any S01/S02 design or plan, `M001-decisions.md`, `git log -p`/`git show`, or Task 1–3 diffs. Remove the prescribed module split that mirrors the C++ files; let it choose its own structure. If the design is silent on something a case needs, it stops and reports, and the fix goes into the design.
> - F3 REPAIR: say exactly how the C++ runner compares a refusal: every field the case gives must be equal; for the optional fields (pointer, construct, statement, lane, name when absent) a field the case leaves out must be absent or empty in the C++ Refusal; make that check able to fail (state the type change if `Refusal` needs optional fields).
> - F4 REPAIR: case shape (extra keys, two document keys) is the `schema` token's job via `schema/case.schema.json`; neither runner duplicates it. Say so, and drop it from the Python harness.
> - F5 REPAIR: specify the README markers exactly (the comment line, then a ```json fence, content to the closing fence; `\r` stripped) and add `.gitattributes` with `* text=auto eol=lf` (or at least `*.md`, `*.json`, `*.py` eol=lf) in the task that adds the README extraction.
> - F6 REPAIR: correct the step number.
> - F7 REPAIR: every complete JSON document the README shows is a case (`readme-1` … `readme-N`, the last being `readme`), extracted and run by both runners; rewrite any README step whose document is refused (a lane with no `play` is `unconstrained lane`) so every shown document performs — or mark a deliberately refused one as a refusal case with its expected refusal. The DoD's "working spec" means the final one performs.
> - F8 keep: `perform` follows `check`'s order on purpose; remove an untestable error branch or say why it exists.
> - F9 REPAIR: `Conformance.AllCases` asserts the number of cases it ran equals the number of `.json` files under `conformance/` plus the README cases, and is greater than zero.
> - F10 REPAIR: drop or reword the README's ≥ 4,096-pulse claim to what is true (no case needs more than 4,096 pulses).
> - F11 REPAIR: Task 3 adds refusal cases: `true` where an integer is required; a non-ASCII digit in a pulse (e.g. `"１/16"`); a non-ASCII letter in a name; `schemaVersion` 0; a pulse part beyond 64 bits; an integer with leading `+`; and any other place Python's `int()`/`str.isdigit()`/`str.isalpha()` is lenient. Compute each expected location from §4.2.
> - F12 REPAIR: make the Python teeth checks independent of implementation detail: e.g. edit an expected value in a copied case and watch the runner fail; and break the evaluator's euclid (any one line) and watch a named case fail.
> - F13 keep: constraints govern commit contents; fixtures stays a gate.
> - F14 REPAIR: add the `Refusal::pointer` optional type to the decisions line.
> - F15 REPAIR: §4.3 says `period-too-long` is an evaluator's own refusal, not a rule of the language, and no case uses it; the case schema's kind list and §4.3 agree.
> - F16 REPAIR: state the `Hits` → `{period, onsets, accented}` conversion (onsets sorted ascending, accented as the subset of onsets). Push: keep — pushing the milestone branch is part of this run.
> - F17 REPAIR: move the `run_conformance.py` part of `conformance/README.md` to Task 4.
> - F18 REPAIR: Task 5 also checks the citation fields (authors, year, journal, volume, article number, DOI; PMC7849451) against the publication page, and stops if any differ.
> - F19 keep.
> - F20 REPAIR: say `reserved-in-text-order` is copied into `conformance/` in full.

### Deferred minors

Review findings judged too small to fix in their task, copied from the same ledgers. The S03 final review triaged its slice's list; the rest are for a later milestone or for nobody.

**M001/S01** (30)

- Parked (Minor, for final review): moved-from Pattern has null node (pattern.cpp moves); PatternTable needs emplace (no default ctor); FactoriesKeepArguments weak on combinator operands; sanitizer flags directory-scoped (consumer unsanitized); evidence omits format/doc-discipline lines; push+pull_request double CI on milestone PRs; no timeout-minutes / gtest cache.
- Parked (Minor): reduce is O(period) memory/time — bounded by Limits.maxPeriod once evaluate exists (confirm at final review); preconditions unasserted; tests lack direct ==/!= and non-zero-residue reduction cases.
- Task 3: minor (deferred): Limit.CellsSumCannotOverflow never reaches overflow/saturation branch (needs Limits{INT64_MAX} case)
- Task 3: minor (deferred): cells PeriodTooLong `needs` is running sum at first crossing, not full period (header says "the period it needs")
- Task 3: minor (deferred): fixed sorts input copy before steps>maxPeriod check (input-sized, not period-sized)
- Task 3: minor (deferred): evaluate.cpp uses std::make_move_iterator without <iterator>
- Task 3: minor (deferred): Invalid.OperatorsNotYetEvaluated must be removed/changed in Task 4 (uses complement) — carry into Task 4 dispatch
- Task 3: minor (deferred): §3.1 euclid definition leaves implicit that paired sequences become the new leading list; duplicate residue remainders legality unstated (C++ dedupes)
- Task 3: minor (deferred): Euclid.LargePairsAreFast has no explicit time bound
- Task 4: minor (deferred): Limit.RefusesBeforeOverflow refuses at 2nd part; no case where running lcm fits then a later step overflows
- Task 4: minor (deferred): unrolled/build recompute checkedPeriod per level (O(depth^2)); std::get without Error handling relies on pass 1
- Task 4: minor (deferred): include order <iterator> after <limits>
- Task 4: minor (deferred): fromRpn in test not hardened against malformed counts
- Task 4: minor (deferred): make_fixtures imports music21 at top; --check always regenerates all 500 (~23 s)
- Task 4: minor (deferred): degenerate U 1 / I 1 satisfy "contains union and intersection" formally — count multi-operand coverage
- Task 4: minor (deferred): §3.1 changed paragraph first line not wrapped
- Task 4: minor (deferred): RotateHugePeriodCannotOverflow INT64_MIN case asserts only success, not onsets
- Task 5: minor (deferred): CircularName message "refers to itself" wrong for mutual cycles
- Task 5: minor (deferred): Ref branch of checkedPeriod returns fake invalid() as sentinel (fragile)
- Task 5: minor (deferred): unreachable break in periodOf loop
- Task 6: minor (deferred): GeneratorIsDeterministic failure prints Pattern via gtest default printer
- Task 6: minor (deferred): law tests have no comment stating the law
- Task 6: minor (deferred): no law pins rotation direction (Evaluate.Rotate does)
- Task 6: minor (deferred): CoprimeClassesMeetOnce checks count, not position of the pulse
- Task 6: minor (deferred): no variety check on generated patterns; EXPECT in 200-iteration loops can flood output
- Task 7: minor (deferred): evaluateLane error precedence (hits first) undocumented/untested
- Task 7: minor (deferred): evaluateLane push_back without reserve (~2x transient)
- Task 7: minor (deferred): no evaluateLane test with non-empty PatternTable / ref accent
- Final fix wave: minor (deferred): cells overflow message reads "period 0 is longer…" (use tooLongBeyond64's wording)
- Final fix wave: minor (deferred): design still says "Poly's generator matches Bjorklund" nearby — consistent, not false

**M001/S02** (18)

- Task 1: minor (deferred): §4.2 should name RFC 3629 well-formedness, say a byte that cannot start a sequence is reported at itself, and give the ["\xE2\x82 → 1:5 example (S03 compares positions)
- Task 1: minor (deferred): syntax messages differ in wording between passes (not compared)
- Task 2: minor (deferred): Reading::unsupported unused until Task 4
- Task 3: minor (deferred): Pattern::ref("x") placeholder in Play construction (use optional, build at end)
- Task 3: minor (deferred): §4.2 doesn't name non-object statement/lane locations (covered by wrong-type rule)
- Task 3: minor (deferred): Corpus tests assert loose >= counts
- Task 4: minor (deferred): project has no C++ formatter (.clang-format); some lines exceed 100 columns — gate question, not a token
- Task 4: minor (deferred): reserved_test ignores a reserved row with no backticked names (assert each row contributes)
- Task 4: minor (deferred): Reserved struct name shared between read.cpp and test (harmless)
- Task 4: minor (deferred): new §4.2 sentences unwrapped (long lines)
- Task 5: minor (deferred): check() silently skips pulse for a hand-built play on an undeclared lane (comment it)
- Task 5: minor (deferred): period needs=0 on lcm overflow undocumented in §4.1 and untested
- Task 5: minor (deferred): tests missing — ref used twice in one statement (entered set); unused pattern's operators not reported; maxPeriod vs long unused pattern
- Task 5: minor (deferred): fold re-evaluates patterns a third time
- Task 6: minor (deferred): Python re `$` lets "a\n" names/pulses pass the schema token (schema right under ECMA; token blind) — use \Z-equivalent or a fixture
- Task 6: minor (deferred): check_schema.py passes a labelled empty json block; ```JSON fence skipped
- Task 6: minor (deferred): schema accepts 1e2 / 100.0 as integers (documented class; §4.2 wording should name exponent forms)
- Task 7: minor (deferred): expectOneMalformed doesn't check line/reason on hostile texts; sixtyFour() std::get can throw; no assertion mutants reach both branches; teeth check not in evidence file

**M001/S03** (11)

- Task 1: minor (deferred): patterns evaluated up to three times in perform
- Task 1: minor (deferred): §4.3 "every reserved construct" should except schemaVersion > 1 (which stops reading)
- Task 2: minor (deferred): compareRefusals reports only the first differing field
- Task 2: minor (deferred): case-name uniqueness check cannot fire (filesystem + case==filename); unreadable subdirectory aborts walk with one exception
- Task 3: minor (deferred): low-surrogate-alone and high+non-low \u surrogate cases; UTF-8 ED/F0/F4 range and C0/C1 overlong cases; reading-order cases (names before values; schemaVersion>1 + stray key; ensemble/statements order); brief said "two" CASES_BEYOND_SCHEMA but listed three (three correct)
- Task 4: minor (deferred): an invalid engine declaration has no refusal kind in §4.3 (Python raises ValueError); case declarations are schema-valid, so outside conformance scope in v1
- Task 4: minor (deferred): no period limit in the Python evaluator (as briefed); a huge period exhausts memory
- Task 4: minor (deferred): capabilities declaration accepts duplicate operators/pulses (design silent, harmless)
- Task 5: minor (deferred): article number 611316 confirmed only as the DOI suffix and Frontiers' citation block, not as a labelled eLocation
- Task 6: minor (deferred): one malformed README block can print two or three failure lines in the C++ runner (noisy, still fails)
- Task 6: minor (deferred): an unclosed fence is reported as "not followed by a json block" (plus a missing-marker line), not as an unclosed fence

## Decisions

The contents of `docs/plans/language-v1/M001-decisions.md`, verbatim below its front matter and title.

Append-only. Every question asked while planning and executing M001, its answer,
and every choice made on the user's behalf.

### 2026-12-21 — planning M001/S01, M001/S02, M001/S03

- **Q:** Approve the three slice designs: S01 as already written, and S02 and S03
  as written for this run? — **A:** Approve all three.
- **Q:** Which JSON parser should S02 use? — **A:** Its own strict parser, with no
  dependency.
- **Q:** What does a lane with no `play` statement mean in version 1? — **A:**
  Unsupported, reported as `unconstrained lane`.
- **Q:** What is the second evaluator written in? — **A:** Python, standard library
  only.
- **Decision:** the third layer of *Psappha* is `rotate [gap, -1]`, and §5.1 of the
  language design is corrected in S03. — **Why:** Besada, Barthel-Calvet and Pagán
  Cánovas (2021) say B3 precedes B1 by one pulse, and its account of pulses 0 to 2
  agrees only with a rotation of −1.
- **Decision:** the formula in §5.1 is treated as checked against that paper. —
  **Why:** its six terms expand to exactly the paper's explicit list of 27 onsets.
  The PMC text loses the brackets, and the list settles the fourth term's grouping.
- **Decision:** S01 is planned now, and S02 and S03 at their slice boundaries. —
  **Why:** each plan names exact files and functions, and those depend on what the
  earlier slice actually landed. The designs and the answers above are what the
  later plans consume, so nothing is left to ask there.
- **Decision:** GoogleTest v1.18.0, fetched with FetchContent and pinned to its
  commit. — **Why:** it is BSD-3-Clause, it is what Poly uses, and pinning by commit
  keeps a moved tag from changing the build.
- **Decision:** the Python tools pin their packages in `tools/requirements.txt`:
  `music21==10.5.2` and `jsonschema==4.26.0`. They run in a `.venv` locally and on
  Python 3.12 in CI. — **Why:** the S01 design's trial used music21 10.5.2, and
  the system `python3` here is 3.9, which that release does not support.
- **Decision:** `stratum` takes `low`, `mid` or `high`. — **Why:** those are the only
  values the language design uses. A closed set can be widened later without
  breaking a document, and an open one cannot be narrowed.
- **Decision:** CI gains `build-and-test` on Linux, macOS and Windows, `asan` on
  Linux, and one job each for the `fixtures`, `schema` and `conformance` tokens,
  all listed in `ci-complete`'s `needs`. — **Why:** branch protection requires only
  `ci-complete`, so a job left out of its `needs` would not block a merge.
- **Decision:** `euclid` is defined as the sequence-pairing procedure Toussaint
  (2005) describes for Bjorklund's algorithm: start with *k* sequences `[1]` and
  *n* − *k* sequences `[0]`, and pair the remainder onto the leading sequences
  until at most one remainder sequence is left. `euclid [0, n]` is silence and
  is not run through the procedure, which would never end. §3.1 gains this
  definition in S01. — **Why:** it reproduces the counts §3.1 states, 490 pairs
  matching rounding down and 869 rounding up, and `x.xx.xx.` for (5, 8). The
  widely copied SNS timing code gives a different rotation on 1,366 of the 2,080
  pairs, so "Bjorklund's algorithm" alone does not fix one rhythm.

### 2026-12-21 — executing M001/S01

- **Decision:** the generated sieves in `tests/fixtures/sieves.json` have periods
  of at most 1,200; a draw above that is drawn again. The plan's Task 4 is
  repaired to say so. — **Why:** with moduli up to 12 and up to four terms,
  periods reach 27,720, and `music21` took over fifteen minutes on a handful of
  them. The `fixtures` token regenerates the file in CI on every run. Up to 1,200
  still covers combinations such as 8 × 5, 7 × 11 and 9 × 10 × 11, and periods
  beyond that are covered by the C++ limit tests rather than by `music21`.
- **Decision:** named patterns are resolved without recursion and each is evaluated
  once. Recursion follows only the nesting of one expression, which a document
  bounds at four levels and code builds by hand. — **Why:** the review of S01
  Task 5 found that shared references took exponential time and a long chain of
  names overflowed the stack, both on tables that pass every check. A document
  bounds nesting within a definition but not the number of definitions. This
  changes no interface and no rule of the language.
- **Judgment:** the teeth check in S01 Task 6 broke `rotate` by making it always
  shift by 1, not by making it ignore its argument as the plan said; the plan is
  corrected. — **Why:** rotating by nothing satisfies `rotate(rotate(P,a),b) =
  rotate(P,a+b)`, so the planned check could not fail. The check is manual and
  leaves no change in the code.
- **Decision:** a repeated remainder in `residue` is refused, as a repeated onset in
  `fixed` is. — **Why:** the S01 design refuses a repeated `fixed` onset by "the
  same reasoning as remainders": one class written twice is more likely a mistake.
  The final review of S01 found the code accepted and merged them, and the
  language design said nothing.
- **Decision:** the language design states the rules S01's code already follows:
  `circular-name` names the first name met twice, reading depth-first and left to
  right from the pattern evaluated; when an expression has several problems, the
  one reported is the first met in that reading, with a reference read as its
  target at the point it is met; a lane's period is the lcm of the periods as
  written. — **Why:** a conformance case compares these, and a second
  implementation written from the design must be able to agree.
- **Deferred to the S02 boundary — Q:** is a document refused when a named pattern
  that no statement uses is invalid (for example `"bad": {"euclid": [5, 4]}`)? The
  S01 library checks only patterns reached from the one evaluated, which is right
  for a library; whether a document's reader checks every named pattern is a rule
  of the language. Asked before S02 is planned.
- **Decision:** `evaluateLane` keeps returning a bare `Error`, checking hits
  before accent. S03's `perform` locates an evaluation refusal by evaluating the
  hit and accent patterns separately, and the S03 plan must say so. — **Why:**
  the location is a document concept S01 does not have; adding it here would
  shape the library around S03 before S03 is planned.

### 2026-12-22 — planning M001/S02

- **Q:** is a document refused when a named pattern that no statement uses is
  invalid (for example `"bad": {"euclid": [5, 4]}`)? — **A:** refuse it. Every
  named pattern in a document is checked, used or not; problems in statements come
  first, then those in named patterns no statement reaches, in document order.
- **Decision:** the rule goes into the language design with the S02 plan, and the
  check runs wherever a document is evaluated (S03's `perform`), since S02's
  reader does not evaluate. — **Why:** the S02 design keeps reading separate from
  evaluation; the rule is the language's, so the design states it before any code
  depends on it.
- **Decision:** the parser is fuzzed by test suite `Mutation`, a deterministic
  in-house mutation test, not libFuzzer: 500 mutants of each document under
  `tests/documents/` from `std::mt19937_64` seeded 20261222 (bit flips, deletions,
  truncation, inserted structural bytes, copied slices), plus hostile texts, each
  read under the `unit` and `asan` tokens, asserting only that reading returns a
  document or problems. — **Why:** libFuzzer is not available with AppleClang or
  MSVC, and a fixed seed makes every run, on every platform, the same run.
- **Decision:** the parser nests arrays and objects at most 64 deep, counting the
  root, and refuses the sixty-fifth level at its bracket with its pointer, before
  descending; §4.2 states the limit as a rule. — **Why:** a document of 100,000 `[`
  must not overflow the stack, no version 1 document nests past about fourteen,
  and a limit a reader may choose would make conformance cases disagree.
- **Decision:** `check` evaluates every `play`, then every named pattern in the
  order written, and returns the first evaluation error before listing anything
  missing. — **Why:** it then agrees with the rule that every named pattern is
  checked, used or not, with statements first; a name a statement reaches has
  already been checked there.
- **Decision:** an unused named pattern whose period exceeds the evaluator's
  `Limits` is refused as `PeriodTooLong`, like a used one; an engine's
  `maxPeriod` applies only to played lanes. — **Why:** `evaluate` refuses it, and
  the evaluator's limit is a different thing from the capability an engine lacks.
- **Decision:** `Problem::pointer` is `std::optional<std::string>`, empty only for
  text that is not JSON. — **Why:** the design's `std::string` with `""` for the
  root cannot tell the root from no pointer at all, and S03's cases compare a
  pointer that is "absent for text that is not JSON".
- **Decision:** `Document` gains `patternOrder`, the names in `patterns` in the
  order written. — **Why:** `PatternTable` is a sorted map, and the rule above
  reports unused names in the order written.
- **Decision:** reading order, so "the first malformed fault" is one fault: the
  text as JSON; the root is an object; `schemaVersion`; the root's keys; then
  `ensemble`, `patterns` and `statements` whatever order they are written in.
  Within every other object: its keys in the order written, then the keys it
  lacks, then its values in the order written. Within an expression: its level,
  its keys, its count of operators, then its arguments. — **Why:** the design
  says reading stops at the first fault but not which is first, and a conformance
  case compares it. `schemaVersion` comes first because a newer one stops reading,
  and `ensemble` before `statements` because a `play` names a lane.
- **Decision:** unsupported constructs are reported sorted by their position in
  the text, each at its value; `unconstrained lane` at the lane's value.
  — **Why:** "document order" must survive a walk that reads `ensemble` before
  `statements` whatever order they are written in.
- **Decision:** the JSON text rules: strict RFC 8259 with no byte order mark;
  keys compared after escapes; a lone surrogate refused; every integer in the
  text, inside reserved constructs too, within 64 bits; a repeated key located at
  its second value; columns counted in code points, lines ending at `\n`.
  — **Why:** the parser cannot keep an integer it cannot represent, even where
  the reader does not look, and each choice is a location a conformance case
  compares.
- **Decision:** a pulse is written as two numbers in ASCII digits with no sign and
  no leading zero, `^[1-9][0-9]*/[1-9][0-9]*$`, each within 64 bits; names are
  ASCII. — **Why:** the schema and the reader must accept the same strings, and
  `01/16` or a Unicode letter would be a second spelling of something already
  writable.
- **Decision:** a `ref`'s value must be a name, as a lane or pattern name is.
  — **Why:** a reference that cannot name any pattern is a shape fault, and the
  schema can check it as the reader does.
- **Decision:** an expression or statement holding a reserved key beside another
  key is malformed by the one-key rule, which is checked after every key is
  found allowed; `archetype` counts as an operator. — **Why:** one order for
  every object, and the reserved key is still recognised before the count.
- **Decision:** `check` lists `lanes` first, then for each `play` in statement
  order: missing operators in the order first met, depth-first, pattern before
  accent, a `ref` counting as the operator `ref` and then read as its target;
  then `accent`, `pulse` and `period`. A missing pulse carries the lane's reduced
  pulse, `p/q`, in `name`. `Missing` gains `operator==`. — **Why:** the design
  fixes statement order but not order within a statement, which S03 compares;
  `ref` is a §3.1 name, so an engine declares it like any other.
- **Decision:** `readCapabilities` requires `capabilitiesVersion`, the integer 1,
  and `operators`, an array of distinct §3.1 names; `accent` defaults to true;
  `maxLanes` and `maxPeriod` are positive; any other key, or a newer version, is
  `InvalidArgument`. — **Why:** a declaration is the engine's own file, and
  `Result` has no unsupported kind; refusing what it cannot read beats ignoring it.
- **Decision:** `schema/capabilities.schema.json` describes the declaration and,
  as `$defs/refusal`, one missing capability; examples are labelled
  `capabilities` and `refusal`. — **Why:** §4.1's refusal block fits none of the
  design's labels (`document`, `statement`, `pattern`, `later`), and a block with
  no label fails the token.
- **Decision:** the schema accepts any content when `schemaVersion` is above 1.
  — **Why:** a newer document is unsupported, not malformed; a strict version 1
  schema would call its new keys malformed.
- **Decision:** test documents that the reader refuses as unsupported live in
  `tests/documents/unsupported/`, validated by the schema like `valid/`. Every
  file in `malformed/` must fail the schema, except four the schema cannot see,
  listed with reasons, which must pass it. — **Why:** `valid/` reads to a
  document; the exception list goes stale loudly rather than quietly.
- **Decision:** §4's table gains `archetype` as a reserved part of pattern
  expressions. — **Why:** §3.1 reserves it, and `Reserved.EachIsUnsupportedByName`
  reads only §4's table.
- **Decision:** GS09 closes in S02 Task 6 on the local `schema` token; the CI
  job's first green run is recorded in the slice-closing commit. — **Why:** the
  row's verification is the token, which runs the same script locally and in CI.
- **Decision:** `groovespec` lists its three sources by name, and every JSON
  source goes into `groovespec_json`. — **Why:** S01's glob of `src/*.cpp` would
  pull the JSON code into the library an engine links when it builds patterns in
  code.
- **Decision:** `Pulse` gains `operator==` and `operator!=`, comparing the reduced
  numerator and denominator, and is declared in S02 Task 2 beside `Problem`, with
  the internal `isName`, `parsePulse` and `kOperatorNames` that the reader and
  `readCapabilities` share. — **Why:** `Pulse.PerLane` and `check`'s pulse test
  compare pulses, and one parser for names, pulses and operator names keeps the
  document reader and the declaration reader from drifting apart.
- **Judgment (executing S02 Task 1):** text that is not JSON is reported as such,
  with no pointer, before any other fault; the rules on JSON values (a repeated
  key, an integer beyond 64 bits, nesting beyond 64) are checked only once the
  text is JSON. — **Why:** a text with no JSON structure has nothing for a pointer
  to name, and a conformance case must know which of two faults is reported.
- **Decision (S02 final review):** when a document is checked or performed and
  evaluation fails, one problem is reported: the first met, evaluating each
  statement's play (pattern, then accent) in statement order, then each named
  pattern no statement reaches, in the order written. `check` returns that S01
  `Error` unchanged; locating it in the document is S03's `perform`. — **Why:**
  it is S01's rule that the first problem met is the one reported, and the
  location is a document concept the S01 library does not have.
- **Decision (S02 final review):** S02's Definition of Done keeps its wording,
  "each naming its statement"; a lane count past `maxLanes` names no statement,
  because it belongs to the document, not to one statement, and §4.1 says so.
  — **Why:** a Definition of Done is the acceptance a human reviews; it is
  flagged at the review gate rather than rewritten during execution.

### 2026-12-22 — planning M001/S03

- **Decision:** an evaluation refusal is located where its evaluation started:
  `/statements/<i>/play/pattern`, `/statements/<i>/play/accent`, or, for a named
  pattern no statement reaches, `/patterns/<name>`, even when the fault lies in a
  pattern it refers to; a lane whose combined period exceeds the evaluator's limit
  is located at `/statements/<i>/play`. §4.3 states it. — **Why:** that expression
  is the one a reader of the refusal edits; S01's evaluation reports what failed
  and not where, and a path through a chain of names would be one more thing two
  correct implementations could disagree on without either being wrong.
- **Decision:** `perform` evaluates each play's pattern and accent separately with
  `evaluate`, then calls `evaluateLane` only for the lane's period, then evaluates
  every name in `patternOrder`. — **Why:** it meets the S01 decision that
  `evaluateLane` keeps returning a bare `Error`; and a name a statement reaches has
  already evaluated, so the first error among the names is always one no statement
  reaches, which is §4's rule without computing reachability.
- **Decision:** `perform` reads, then evaluates, then checks capabilities. — **Why:**
  the S03 design's prose names capabilities before evaluation, but §4.1 and `check`
  refuse a document that fails to evaluate before any capability is checked; the
  design's rule governs, not the order of its sentence.
- **Decision:** `Refusal` gains `statement`, `lane`, `line`, `column` and `reason`
  beyond the design's struct. — **Why:** the design's own case table compares
  `statement` and `lane` for `missing-capability`, which its struct cannot carry,
  and a case compares `line` and `column` for text that is not JSON (next
  decision).
- **Decision:** a `malformed` refusal with no pointer compares `line` and `column`.
  — **Why:** §4.2 makes those positions rules of the language, and without them no
  case could tell a reader that reports a UTF-8 fault at its lead byte, or decodes
  before parsing, from one that follows §4.2.
- **Decision:** a case may give its document as `documentHex`, lowercase hex byte
  pairs, besides `document` and `documentText`. — **Why:** a JSON string cannot
  hold a byte that is not UTF-8, and §4.2's UTF-8 rules are rules of the language
  that a second implementation must be held to.
- **Decision:** the evaluator's own period refusal is the kind `period-too-long`,
  with `needs` and `limit`; no case expects it, and the Python evaluator declares
  no period limit, so it never reports it. — **Why:** the design has a kind for
  every other refusal and none for this one, and a limit is not a rule of the
  language; the C++ tests it in suite `Perform`.
- **Decision:** a `missing-capability` refusal has no pointer. — **Why:** §4.1's
  refusal names its statement by index, and a pointer no case compares would be
  behaviour no case holds an implementation to.
- **Decision:** a case file is strict JSON as §4.2 defines it, its `case` equals
  its file name, and it allows no key the format does not define; a `document` is
  given to the reader as JSON text with members in the order written, holds no
  number with a fraction or exponent, and never expects a malformed refusal with no
  pointer. `schema/case.schema.json` describes a case, and `tools/check_schema.py`
  validates every case, its document and its declaration. — **Why:** each runner
  turns `document` back into text, so only what survives that unchanged may be
  compared; key order decides which fault is first.
- **Decision:** both runners report the first difference only, as
  `<file>: <path>: expected <x>, got <y>`, comparing the result's form, then lane
  names, then each lane's period, onsets and accented; or each refusal's kind and
  fields in table order, then the count. — **Why:** the design asks for "the first
  field that differs", which needs one order both runners share.
- **Decision:** the README's case is two fenced `json` blocks after the markers
  `<!-- case: readme document -->` and `<!-- case: readme expect -->`, and both
  runners extract it, the C++ inside `Conformance.AllCases`. — **Why:** the Definition
  of Done says the C++ passes every case, and `readme` is a case.
- **Decision:** `tools/run_conformance.py` reads case files with Python's `json`
  module and hooks that refuse repeated keys and `NaN`; the evaluator in
  `python/groovespec/` has its own reader and never imports `json`. — **Why:** the
  harness reads trusted input it checks; the evaluator is what is under test.
- **Decision:** `run_conformance.py` fails when some refusal kind other than
  `period-too-long`, some §3.1 operator in a case expecting `lanes`, or some
  reserved construct, `unconstrained lane` or `schemaVersion N`, is in no case.
  — **Why:** the design asks for at least one case per operator, refusal kind and
  reserved name, and a check keeps that from eroding silently.
- **Decision:** the Python evaluator is written by an agent dispatched fresh, told
  not to open `src/`, `include/`, `tests/` or the other tools, and the task's
  review checks it is not a port. — **Why:** sharing no code means sharing no
  reading of the code either; an agent that has the C++ in context would carry its
  choices across.
- **Decision:** `tests/documents/valid/psappha.json` takes the rotation `-1` in the
  same commit as §5.1. — **Why:** it is §5.1's example verbatim, and S02 kept it so.
- **Decision:** `vision.md` keeps "one pulse later" and its note that the formula
  is unchecked. — **Why:** it is in `cannot_drift` as dated input to assessment;
  §5.1 and case `psappha` are the record of what was checked.
- **Decision:** the CI job `conformance` runs on Python 3.12 after
  `pip install -r tools/requirements.txt`, though the evaluator needs only the
  standard library; `run_conformance.py` refuses Python older than 3.10. — **Why:**
  the S03 planning brief settles the install; 3.10 is the design's floor.
- **Judgment:** the 27 onsets of the sieve are not written in this file, though
  the S03 planning brief said they were. The plan gives them as expanded by hand
  from §5.1's six terms (27 onsets, 22 among them) and has Task 5 check them
  against the paper's list before the case is written. — **Why:** the design
  records the paper's list as agreeing with the formula on 2026-12-21; the case's
  onsets must be the paper's, not an evaluator's, so the executor checks them at
  the source.
- **Record:** the *Psappha* sieve's 27 onsets in a 40-pulse cycle, as the paper
  lists them (Besada, Barthel-Calvet & Pagán Cánovas 2021, after Flint 1993,
  p. 232), checked on 2026-12-21 against §5.1's formula: 0, 1, 3, 4, 6, 8, 10,
  11, 12, 13, 14, 16, 17, 19, 20, 22, 23, 25, 27, 28, 29, 31, 33, 35, 36, 37, 38.
  — **Why:** the S03 plan's case expands the formula by hand and must be
  compared with the publication's list, not with an evaluator.
- **Decision (S03 pre-flight, amends the line above on the same subject):** `Refusal` departs from the design's struct: `pointer` is
  `std::optional<std::string>`, absent for text that is not JSON and for
  `missing-capability`; it gains `statement` (`std::optional<std::size_t>`),
  `lane`, `line`, `column` and `reason`; and its `kind` includes the evaluator's
  own `period-too-long`. — **Why:** the design's own case table compares
  `statement` and `lane` for `missing-capability`, which its struct cannot carry;
  a case compares an absent pointer, which `""` cannot express, as S02's
  `Problem::pointer` already decided; and a case compares `line` and `column` for
  text that is not JSON (next decision).
- **Decision (S03 pre-flight, amends the line above on the same subject):** the evaluator's own period refusal is the kind `period-too-long`,
  with `needs` and `limit`. It is not one of the language's six kinds, §4.3 says
  so below its table, and the case schema does not admit it; no case expects it, and the Python evaluator declares
  no period limit, so it never reports it. — **Why:** the design has a kind for
  every other refusal and none for this one, and a limit is not a rule of the
  language; the C++ tests it in suite `Perform`.
- **Decision (S03 pre-flight, amends the line above on the same subject):** every complete document the README shows is a case (`readme-1`,
  `readme-2`, `readme-3` and the final `readme`), each two fenced `json` blocks
  after the markers `<!-- case: <name> document -->` and
  `<!-- case: <name> expect -->`, every marker and fence in column 0, a trailing
  `\r` removed from each line; both runners extract them, the C++ inside
  `Conformance.AllCases`. `.gitattributes` keeps `*.md`, `*.json` and `*.py` at
  LF. — **Why:** the Definition of Done says the C++ passes every case; a README
  document that is not a case drifts unseen, and the S03 plan's first draft had
  one, a lane with no `play`, that a reader refuses; Windows CI checks out with
  CRLF unless told otherwise.
- **Decision (S03 pre-flight, amends the line above on the same subject):** the Python evaluator is written by an agent dispatched fresh that
  may read only `docs/language-design.md`, the S03 plan's *The case format*,
  `schema/*.json` and `conformance/`; not the C++ under `src/`, `include/` or
  `tests/`, nor any S01 or S02 design or plan, the rest of the S03 plan, this
  file, the evidence files, nor the history (`git log -p`, `git show`, `git
  diff`) or a search over the tree. It chooses its own structure, and the task's
  review checks it is not a port. — **Why:** sharing no code means sharing no
  reading of the code either; an agent that has the C++ in context would carry its
  choices across.
- **Decision (S03 pre-flight):** §4.1 states the order of the missing list
  exactly: `lanes` first; then, for each `play` in statement order, that play's
  missing operators (first met, depth-first, pattern before accent, a `ref` and
  then its target, each once), then its `accent`, `pulse` and `period`, before
  the next play. S03 Task 1 writes it, and case
  `missing-capability-grouped-per-play` pins it. — **Why:** §4.1's wording could
  be read as every play's operators first; `check` and the S02 decision group per
  play, and a second implementation must not have to guess.
- **Decision (S03 pre-flight):** a runner compares every field a case gives; of
  `pointer`, `construct`, `name`, `statement` and `lane`, a field the case leaves
  out must be absent or `""` in the result; any other field left out is not
  compared. `Conformance.AllCases` asserts it ran as many cases as there are files
  in `conformance/` plus the README's cases, and more than none. — **Why:** "absent"
  is otherwise undefined for a C++ field that is a plain string, and the check
  must be able to fail; a runner that skips a file must not pass.
- **Decision (S03 pre-flight):** the shape of a case is checked only by the
  `schema` token, against `schema/case.schema.json`; the runners check only what
  the schema cannot see: strict JSON, `case` equal to the file name, no float in a
  `document`, no pointerless `malformed` expected of a `document`. — **Why:** one
  validator for shape, rather than three that can disagree.
- **Decision (S03 pre-flight):** the conformance README says no case needs more
  than 4,096 pulses at any step, and drops the claim that an implementation must
  evaluate at least that much to conform. — **Why:** no case holds an
  implementation to it.
- **Decision (S03 pre-flight):** S03 Task 3 adds cases where Python's standard
  library is lenient and §4.2 is not: a pulse with `+`, a space, `_`, a non-ASCII
  digit or a part beyond 64 bits; a name starting with a digit or `_`, or holding
  a non-ASCII letter or digit; a non-ASCII `ref`; `schemaVersion` 0, `true` or
  `1.0`; `true`, `null` or `false` where an integer is required; an integer
  written `+1` or `01`. — **Why:** those are where a second evaluator is most
  likely to disagree with the first without either noticing.
- **Decision (S03 Task 3):** §3.1 states when a name is met in a cycle: a name is
  met each time a `ref` to it is read, and an unused named pattern's own name is
  not met at the start, so the unused cycle `p → q → p` reports `q` and the same
  cycle read from a statement's `ref` to `p` reports `p`. — **Why:** the circular-name
  rule was ambiguous for an unused pattern, and a second evaluator written from the
  design alone would have to guess.
- **Decision (S03 Task 3):** §4.2 states that "64 bits" means a signed integer, from
  -9223372036854775808 to 9223372036854775807, and a pulse part at most
  9223372036854775807. — **Why:** `9223372036854775808` fits an unsigned 64-bit
  integer, so "fits in 64 bits" alone did not decide the cases that refuse it.
- **Decision (S03 Task 3):** the conformance comparison treats a string field the
  case gives, even as `""`, as one the result must equal; only a field the case
  leaves out may be empty in the result. — **Why:** `missing-capability` cases give
  `"name": ""` and the C++ runner treated an empty result as absent, so it could not
  match them.
- **Decision (S03 Task 3 fix round 1, amends the line above):** §3.1 defines a cycle as a
  name met again while it is still being read, that is, a `ref` to a name on the path of
  refs from the pattern evaluated; a name read twice off the path is no cycle, so
  `union [ref a, ref a, ref c]` with `c` referring to `c` reports `c`. §4.3 uses the same
  words. — **Why:** "a name is met each time a `ref` to it is read" read literally
  would report `a`, which is on no cycle.

### 2026-12-22 — S03 Task 4, design gaps found by the second evaluator

- **Decision:** §4.2 judges a surrogate's pairing only once the escape after it is
  complete, so `"\ud800\uZZZZ"` is a syntax fault at the first `Z`, not an unpaired
  surrogate. — **Why:** the design did not say whether a bad hex digit or an unpaired
  surrogate came first, and the two evaluators read it differently.
- **Decision:** §4.2 reports a high surrogate that ends the text, as in `["\ud800`, as
  a text that ends too soon, one past the last character. — **Why:** nothing follows
  the surrogate to pair it, so the text, not the surrogate, is what is wrong.
- **Decision:** §4.2 reports a byte of 0x80 or more outside a string as a syntax
  fault at that byte, its sequence not decoded, so `[1,` `E2 28` `]` is faulted at the
  `E2`. — **Why:** such a byte cannot continue a JSON text, and decoding it first
  would let the bytes after it move the fault.
- **Decision:** no new rule for integers beyond 64 bits: §4.2 already makes them
  malformed at their first character, with their pointer, and cases now pin it at
  5,000 digits, inside a reserved construct and in a pulse's denominator. — **Why:**
  an evaluator that parsed integers into a fixed-width type or a quadratic-time
  routine would pass the 20-digit cases and fail these.
- **Decision:** §3.1 states that the language bounds no chain of refs and that a
  named pattern has one value however often it is referred to, so a document is
  refused only for §4.3's reasons; two cases pin a 2,000-name chain and a 64-level
  doubling chain. — **Why:** a recursive evaluator without memoisation overflows the
  stack on the first and takes 2^64 steps on the second, and the design left both
  unspecified.
- **Decision:** the case format's comparison says a field the case leaves out must
  be absent in the result, and for `pointer` absent means no pointer at all, so a
  root refusal's `""` must be written; `construct`, `name`, `statement` and `lane`
  keep "absent or empty". — **Why:** the wording "absent or empty" let a runner
  accept a missing `pointer` for a root refusal, which weakened the cases.
- **Decision (fix round 2):** §4.2 says a `\` after a high surrogate that begins no
  escape is a syntax fault at the character after it (`["\ud800\x"]` at the `x`),
  while a complete simple escape such as `\n` leaves the surrogate unpaired, faulted at
  its backslash. — **Why:** the rule that pairing is judged once the next escape is
  complete did not say what an invalid escape does, and the two evaluators differed.
- **Decision (S03 Task 5 fix round 1, amends the line above on the same subject):**
  §5.1 and the `source` of case `psappha` name the paper's layers, not "the third
  layer" and "the first": the paper's lower layer (its B3) "replicates the beat
  pattern of the upper one, but preceding it by one pulse", the upper one being its
  B1. — **Why:** the paper never says "third" or "first"; `b1` and `b3` are this
  document's lane names for the paper's B1 and B3.

### 2026-12-22 — S03 final review

- **Decision:** §4.3 says a refusal located by a pointer may also carry a line and
  a column, that they are informative, and that cases compare the pointer; line and
  column locate only a refusal that has no pointer. — **Why:** the two evaluators
  already differed in whether a pointer-located refusal carries a line, and the
  case format never compares one, so the design says so rather than leave it open.
- **Decision:** §4.3 says an evaluator's own limit, such as `period-too-long`, is
  outside conformance: it may be reported wherever the evaluator meets it, even
  before a language refusal later in the expression, and no case depends on it. —
  **Why:** an evaluator that checks a limit while it reads can meet it before a
  refusal the language puts first, and the design did not say that this is allowed.
