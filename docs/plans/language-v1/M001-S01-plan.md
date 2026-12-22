---
class: gated
---

# M001/S01 — plan: patterns become hits

**Slice:** `M001/S01` in `docs/plans/language-v1/ledger.md`
**Design:** `M001-S01-design.md`, approved 2026-12-21
**Decisions:** `M001-decisions.md`

## Task status

- [x] Task 1 — Build, the pattern value, a consumer, and CI on three platforms
- [x] Task 2 — Onsets, reduction and equality
- [x] Task 3 — The four leaf operators, limits, and the Euclidean table
- [x] Task 4 — Union, intersection, complement and rotation, and the sieve fixture
- [x] Task 5 — Named patterns, and the formula surviving evaluation
- [x] Task 6 — The laws, over generated patterns
- [x] Task 7 — Accents

## Definition of Done

- [ ] Every version 1 pattern operator in the language design evaluates to a
      period and a list of onsets
- [ ] `euclid` equals Bjorklund's algorithm, rotation included, for every pair up
      to 64 steps
- [ ] Sieves equal `music21` on at least 500 generated expressions that use union,
      intersection and complement
- [ ] Every algebraic law in the language design is a named test over generated
      patterns
- [ ] Given a hit pattern and an accent pattern, the result says which hits are
      accented, and an accent on a rest adds nothing
- [ ] Invalid arguments, unknown names, circular names and over-long periods each
      return a distinct error, with no exception and no crash
- [ ] The library builds and passes on Linux, macOS and Windows in CI

## Validation

| Token | Command |
|---|---|
| `format` | `pre-commit run --all-files` |
| `doc-discipline` | `jk-standards all` |
| `unit` | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build --parallel && ctest --test-dir build --output-on-failure` |
| `asan` | `cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DGROOVESPEC_SANITIZER=asan && cmake --build build-asan --parallel && ctest --test-dir build-asan --output-on-failure` |
| `fixtures` | `python3 tools/make_fixtures.py --check` |

Python tokens run with `.venv` active: `uv venv -p 3.12 .venv && uv pip install
-r tools/requirements.txt`, then `. .venv/bin/activate`. The `fixtures` token
exists from Task 3; before then the slice's other four tokens are the gate.

Every commit carries:

```
Plan: docs/plans/language-v1/ledger.md
Slice: M001/S01
Rows: <the rows the task closes, or omitted when it closes none>
```

`.github/docs-drift-map.yml` maps `include/**` and `src/**` to the language
design. A task that changes neither the language nor its stated rules adds
`Docs-Not-Affected: <reason>`; Tasks 3, 4 and 7 change §3.1 or §3.5 instead.

Every new source file starts with `// SPDX-License-Identifier: Apache-2.0`, and
every Python file with `# SPDX-License-Identifier: Apache-2.0`.

---

## Task 1 — Build, the pattern value, a consumer, and CI on three platforms

**Consumes:** nothing. **Produces:** the `groovespec` target, `Pattern`, the test
executable `groovespec_tests`, and CI jobs `build-and-test` and `asan`, which every
later task's tests run in.

**Files:** create `CMakeLists.txt`, `include/groovespec/pattern.h`,
`src/pattern.cpp`, `tests/CMakeLists.txt`, `tests/pattern_test.cpp`,
`tests/consumer/CMakeLists.txt`, `tests/consumer/main.cpp`. Modify
`.github/workflows/ci.yml`.

1. Write `tests/pattern_test.cpp` with tests `Pattern.FactoriesKeepArguments`
   (each factory's accessors return what it was given: `euclid(5, 16)` has
   `op() == Op::Euclid` and `ints() == {5, 16}`; `residue(8, {0, 1, 7})` has
   `ints() == {8}` and `list() == {0, 1, 7}`; `fixed({0, 3}, 16)` has
   `ints() == {16}` and `list() == {0, 3}`; `cells({2, 2, 3})` has
   `list() == {2, 2, 3}`; `rotate(p, -3)` has `ints() == {-3}` and one operand;
   `ref("x")` has `name() == "x"`) and `Pattern.EqualityIsStructural`
   (`euclid(2, 4) != residue(2, {0})`, since they are written differently;
   two separately built `unite({euclid(3, 8), ref("a")})` are equal).
2. Write `CMakeLists.txt`: `cmake_minimum_required(VERSION 3.16)`,
   `project(groovespec LANGUAGES CXX)`, C++17 required with extensions off,
   static library `groovespec` from `src/*.cpp` with public include `include/`,
   alias `groovespec::groovespec`. Warnings on its own targets only:
   `-Wall -Wextra -Wpedantic -Werror`, or `/W4 /WX` under MSVC.
   `option(GROOVESPEC_BUILD_TESTS ...)` defaulting to ON only when the project is
   the top level (`CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR`).
   `set(GROOVESPEC_SANITIZER "" CACHE STRING ...)`: `asan` adds
   `-fsanitize=address,undefined -fno-omit-frame-pointer
   -fno-sanitize-recover=undefined` to compile and link options of every target,
   and any other non-empty value is a configure error.
3. Write `tests/CMakeLists.txt`: GoogleTest by `FetchContent_Declare(googletest
   GIT_REPOSITORY https://github.com/google/googletest.git GIT_TAG
   063de7e9578f82b369302001269680b4b1553359)` (v1.18.0), `gtest_force_shared_crt`
   ON, executable `groovespec_tests` from `tests/*_test.cpp`, linked to
   `groovespec` and `GTest::gtest_main`, registered with `gtest_discover_tests`.
   Add the test `Consumer.LinksFromSubdirectory` with `add_test`, running
   `${CMAKE_CTEST_COMMAND} --build-and-test ${PROJECT_SOURCE_DIR}/tests/consumer
   ${CMAKE_BINARY_DIR}/consumer --build-generator ${CMAKE_GENERATOR}
   --build-config $<CONFIG> --build-options
   -DGROOVESPEC_SOURCE=${PROJECT_SOURCE_DIR} --test-command consumer`.
4. Write `tests/consumer/`: a project that `add_subdirectory(${GROOVESPEC_SOURCE}
   groovespec)`, builds `consumer` from `main.cpp` linked to
   `groovespec::groovespec`, and whose `main` builds `Pattern::euclid(3, 8)`,
   returning 0 when `op() == Pattern::Op::Euclid`.
5. Run the `unit` token and watch it fail to compile: `pattern.h` does not exist.
6. Write `include/groovespec/pattern.h` and `src/pattern.cpp`. `Pattern` holds a
   `std::shared_ptr<const Node>`, so it is immutable and cheap to copy.
   `enum class Op { Euclid, Residue, Cells, Fixed, Union, Intersect, Complement,
   Rotate, Ref }`. Factories `euclid`, `residue`, `cells`, `fixed`, `unite` (since
   `union` is a keyword), `intersect`, `complement`, `rotate`, `ref`, which do not
   validate. Accessors `op()`, `ints()`, `list()`, `operands()`, `name()`, each
   documented per operator in the header, and `operator==`/`!=` comparing
   structure, and `using PatternTable = std::map<std::string, Pattern>;`. The
   header's opening comment says the formula is the pattern
   (principle 9) and that evaluation must not run on an audio thread.
7. Run `unit` and `asan` and watch them pass, `Consumer.LinksFromSubdirectory`
   included.
8. Edit `.github/workflows/ci.yml`. Add `'milestone/**'` to `push.branches`, so a
   milestone's CI runs before a PR exists, and make `cancel-in-progress` true for
   every ref except `refs/heads/main`. Add job `build-and-test`, a matrix over
   `ubuntu-latest`, `macos-latest` and `windows-latest` (`fail-fast: false`) that
   checks out, configures `-DCMAKE_BUILD_TYPE=Debug`, builds with `--config Debug
   --parallel`, and runs `ctest -C Debug --output-on-failure`. Add job `asan` on
   `ubuntu-latest` running the `asan` token's command. Add both to `ci-complete`'s
   `needs`. Pin every action by commit, reusing the commits already in the file.
9. Run `actionlint`, then `format` and `doc-discipline`.
10. Commit, ticking this task's box, with `Docs-Not-Affected: a build and a
    value type; no rule of the language changes` and no `Rows:` trailer.
11. Push the branch, and watch the run with `gh run watch --exit-status`. If a
    platform fails, fix it with a new commit, push, and watch again. Amend
    nothing that has been pushed.
12. When `build-and-test` passes on all three platforms, close GS01 in a second
    commit: set the row `done`, and append to the evidence file the CI run's
    number and the result of each platform's job. Carry `Rows: GS01`. A commit
    cannot record the CI result of its own push, which is why this is separate.

**Check:** `unit`, `asan`, and CI `build-and-test` on three platforms. **Rows:**
GS01, in step 12.

## Task 2 — Onsets, reduction and equality

**Consumes:** the build from Task 1. **Produces:** `Onsets`, `reduce` and
`sameRhythm`, which Tasks 3 to 7 compare results with.

**Files:** create `include/groovespec/onsets.h`, `src/onsets.cpp`,
`tests/onsets_test.cpp`.

1. Write tests `Onsets.ReducesToShortestPeriod` (`{4, {0, 2}}` reduces to
   `{2, {0}}`; `{12, {0, 3, 6, 9}}` to `{3, {0}}`; `{8, {0, 3}}` stays as it is),
   `Onsets.SilenceReducesToPeriodOne` (`{16, {}}` reduces to `{1, {}}`),
   `Onsets.FullReducesToPeriodOne` (`{5, {0, 1, 2, 3, 4}}` to `{1, {0}}`) and
   `Onsets.SameRhythmComparesReducedForms` (`{4, {0, 2}}` and `{6, {0, 2, 4}}` are
   the same rhythm; `{4, {0, 2}}` and `{4, {1, 3}}` are not).
2. Run `unit` and watch it fail to compile.
3. Write `onsets.h`: `struct Onsets { std::int64_t period; std::vector<std::int64_t>
   pulses; }`, documented as sorted, each in `[0, period)`, `period` at least 1;
   `Onsets reduce(const Onsets&)`; `bool sameRhythm(const Onsets&, const Onsets&)`;
   `operator==` comparing period and pulses exactly.
4. Write `onsets.cpp`. `reduce` tries each divisor *d* of the period in increasing
   order and returns the first under which the set is unchanged by a shift of *d*,
   using a `std::vector<bool>` of the period's length. `sameRhythm` compares the
   reduced forms with `==`.
5. Run `unit` and `asan` and watch them pass.
6. Run `format` and `doc-discipline`, then commit with `Docs-Not-Affected:
   implements equality as §3.1 already defines it`.

**Check:** `unit`. **Rows:** none; GS04 closes in Task 6.

## Task 3 — The four leaf operators, limits, and the Euclidean table

**Consumes:** `Pattern` and `Onsets`. **Produces:** `evaluate`, `Limits`, `Error`
and `Result`, with the leaves working; `tools/make_fixtures.py` and
`tests/fixtures/euclid.json`; the `fixtures` token and its CI job.

**Files:** create `include/groovespec/evaluate.h`, `src/evaluate.cpp`,
`tests/evaluate_test.cpp`, `tests/euclid_test.cpp`, `tests/fixture_lines.h`,
`tools/make_fixtures.py`, `tools/requirements.txt`, `tests/fixtures/euclid.json`.
Modify `docs/language-design.md`, `.github/workflows/ci.yml`, `.gitignore`.

1. Write `tools/requirements.txt` with `music21==10.5.2` and `jsonschema==4.26.0`.
   Add `.venv/` to `.gitignore`.
2. Write `tools/make_fixtures.py`. Its `euclid(k, n)` is the procedure in
   `M001-decisions.md`: for `k == 0` return no onsets; otherwise start with `k`
   lists `[1]` and `n - k` lists `[0]`, and while more than one remainder list is
   left, pair the leading lists with the remainders and keep the unpaired ones as
   the new remainder. It writes `tests/fixtures/euclid.json`: an object with
   `"generator"` and `"patterns"`, one pattern per line, `{"k": 5, "n": 8,
   "onsets": [0, 2, 3, 5, 6]}`, for all 2,080 pairs with 1 ≤ *k* ≤ *n* ≤ 64.
   `--check` regenerates into memory and exits 1, naming the file, when the
   committed copy differs. It asserts the counts §3.1 states, 490 pairs equal to
   rounding *i·n/k* down and 869 to rounding up, and exits 1 if they do not hold.
3. Run `python3 tools/make_fixtures.py` to write the fixture, then
   `python3 tools/make_fixtures.py --check` and watch it pass.
4. Write `tests/fixture_lines.h`: a test helper that reads a fixture file and
   returns its record lines, those whose first non-blank characters are `{"`
   followed by a given key (`{"k"` for this fixture), and a function returning
   the integers on one such line in order. Task 4 adds a function returning the
   value of a named string field on a line.
5. Write `tests/euclid_test.cpp` with `Euclid.MatchesTableTo64`, which evaluates
   `euclid(k, n)` for every line of the fixture and expects exactly its onsets
   with period *n*, and `Euclid.ZeroIsSilent` (`euclid(0, 16)` is `{16, {}}`).
6. Write `tests/evaluate_test.cpp` with one test per leaf operator,
   `Evaluate.Euclid` (`euclid(5, 8)` is `{8, {0, 2, 3, 5, 6}}`), `Evaluate.Residue`
   (`residue(8, {3, 0})` is `{8, {0, 3}}`), `Evaluate.Cells` (`cells({2, 2, 3})` is
   `{7, {0, 2, 4}}`) and `Evaluate.Fixed` (`fixed({0, 3, 6, 10, 12}, 16)`, and
   `fixed({}, 16)` is `{16, {}}`); one test per refusal in the S01 design's table,
   `Invalid.ResidueRemainderOutOfRange`, `Invalid.EuclidMoreHitsThanSteps`,
   `Invalid.EmptyResidue`, `Invalid.EmptyCells`, `Invalid.FixedRepeatedOnset`,
   `Invalid.FixedOnsetPastSteps`, `Invalid.NonPositivePeriod` (each of `euclid`'s
   *n*, `residue`'s *m*, `fixed`'s `steps` and a cell size, at 0 and −1) and
   `Invalid.NegativeEuclidHits`, each expecting `Error::Kind::InvalidArgument`;
   and `Equality.IgnoresWrittenPeriod` (`euclid(2, 4)` and `residue(2, {0})`
   evaluate to the same rhythm). Add `Limit.LeafPeriodNamesLimit`: `euclid(1, 9)`
   with `Limits{8}` is `PeriodTooLong` with `needs == 9` and `limit == 8`.
7. Run `unit` and watch it fail to compile.
8. Write `evaluate.h` to the S01 design's interface: `Limits`, `Error` with its
   four kinds, `Result`, and `evaluate` (`evaluateLane` follows in Task 7). Write
   `evaluate.cpp` in two passes. The first checks arguments and computes the
   period of the whole expression without allocating, refusing per the design's
   table and refusing a period past `maxPeriod`. The second builds the onsets.
   Only the leaves are handled here. The sum of `cells` is computed so that it
   cannot overflow: stop and refuse as soon as it passes the limit. Any other
   operator returns `InvalidArgument` with the message "no evaluation for this
   operator", which Tasks 4 and 5 remove.
9. Run `unit` and `asan` and watch them pass.
10. Edit `docs/language-design.md` §3.1. Under the operator table, add the
    definition of `euclid` from `M001-decisions.md`, with (5, 8) as its example,
    and a paragraph *Arguments* stating the S01 design's rules for the leaves:
    remainders run from 0 to *m* − 1; `euclid [0, n]` is silent and *k* > *n* is
    refused; an empty `residue` or `cells` list is refused; an onset in `fixed` is
    unique and less than `steps`; an empty `fixed` list is silent; every period
    and cell size is positive.
11. Add CI job `fixtures` on `ubuntu-latest`: Python 3.12, `pip install -r
    tools/requirements.txt`, `python3 tools/make_fixtures.py --check`. Add it to
    `ci-complete`'s `needs`.
12. Run `actionlint`, `format`, `doc-discipline`, `unit`, `asan` and `fixtures`,
    and commit.

**Check:** `fixtures` and `unit`. **Rows:** GS03.

## Task 4 — Union, intersection, complement and rotation, and the sieve fixture

**Consumes:** `evaluate` for the leaves, `make_fixtures.py`. **Produces:** every
operator but `ref` evaluating; `tests/fixtures/sieves.json`.

**Files:** modify `src/evaluate.cpp`, `tests/evaluate_test.cpp`,
`tests/fixture_lines.h`, `tools/make_fixtures.py`, `docs/language-design.md`.
Create `tests/sieve_test.cpp`,
`tests/fixtures/sieves.json`.

1. Add to `tests/evaluate_test.cpp`: `Evaluate.Union` (`unite({residue(4, {0}),
   residue(6, {0})})` is `{12, {0, 4, 6, 8}}`), `Evaluate.Intersect` (the same
   parts give `{12, {0}}`), `Evaluate.Complement` (`complement(euclid(3, 8))` is
   `{8, {1, 2, 4, 5, 7}}`), `Evaluate.Rotate` (`rotate(fixed({0, 1}, 8), 3)` is
   `{8, {3, 4}}`, by −1 is `{8, {0, 7}}`, and by 19 equals by 3),
   `Invalid.EmptyUnion` and `Invalid.EmptyIntersect` (`InvalidArgument`), and
   `Limit.NamesPeriodAndLimit` (`intersect({residue(11, {0}), residue(7, {0})})`
   with `Limits{64}` is `PeriodTooLong`, `needs == 77`, `limit == 64`, and the
   message names both numbers), and `Limit.RefusesBeforeOverflow` (a union of
   residues with moduli 2³², 2³² − 1 and 2³² − 3, which are pairwise coprime, with
   `Limits{INT64_MAX}` is `PeriodTooLong` with `needs == 0`, meaning more than 64
   bits hold, and finishes without allocating any of them).
2. Extend `make_fixtures.py` to write `tests/fixtures/sieves.json`: 500
   expressions from `random.Random(20261221)`, each the complement, with
   probability one half, of a union of one to four terms, each term the
   intersection of one to three residue classes with moduli from 2 to 12 and one
   to three remainders. An expression whose period exceeds 1,200 is drawn again,
   because `music21` evaluates in Python and this token regenerates the fixture in
   CI. Every expression contains a union and an intersection, and at least 150
   contain a complement. Each record is one line:
   `{"rpn": "...", "period": P, "onsets": [...]}`, where `rpn` writes the
   expression in postfix as `R m c r1 … rc`, `I c`, `U c` and `C`. The period is
   the lcm the language defines. The onsets come from `music21.sieve.Sieve`, given
   the expression written fully parenthesised in its `M@R`, `|`, `&` and `-( )`
   syntax and the pulses `range(max(100, 3 * P))`, keeping the segment's values
   below *P*. `--check` covers both files.
3. Run the script, then `--check`, and watch it pass.
4. Add to `tests/fixture_lines.h` a function returning the value of a named
   string field on a record line. Write `tests/sieve_test.cpp` with
   `Sieves.MatchMusic21`, which reads the record lines with key `rpn`, builds each
   expression from its `rpn` string, and expects exactly its period and onsets,
   taking the integers that follow the `rpn` field.
5. Run `unit` and watch the new tests fail with "no evaluation for this operator".
6. Implement the four operators in `evaluate.cpp`. `unite` and `intersect` take
   the lcm of their parts' periods in the first pass, refusing it against
   `maxPeriod` before computing the product, by computing `a / gcd(a, b)` and
   checking it against `maxPeriod / b`. When the product would not fit in 64 bits,
   `needs` is 0 and the message says so. Each part is unrolled over the combined period, so no
   intermediate exceeds the limit. `complement` keeps the period. `rotate` takes
   the rotation modulo the period, so a negative one works.
7. Run `unit`, `asan` and `fixtures` and watch them pass.
8. Edit §3.1's *Arguments* paragraph: an empty `union` or `intersect` is refused,
   since an empty intersection would have to mean every pulse; `rotate` takes any
   integer.
9. Run `format` and `doc-discipline`, and commit.

**Check:** `unit` and `fixtures`. **Rows:** GS02, GS08.

## Task 5 — Named patterns, and the formula surviving evaluation

**Consumes:** every other operator. **Produces:** `ref` resolving through a
`PatternTable`.

**Files:** modify `src/evaluate.cpp`, `tests/evaluate_test.cpp`,
`tests/pattern_test.cpp`.

1. Add tests `Ref.Resolves` (`ref("gap")` with a table where `gap` is
   `complement(ref("sieve"))` and `sieve` is `residue(3, {0})` evaluates to
   `{3, {1, 2}}`), `Ref.Unknown` (`ref("nope")` is `UnknownName` with
   `name == "nope"`), `Ref.Cycle` (`a` refers to `b` and `b` to `a`: `CircularName`
   with `name == "a"`, the first name met twice; and `a` referring to itself) and
   `Pattern.SurvivesEvaluation` (after evaluating a union of a `ref` and a
   `rotate`, the pattern still equals a freshly built copy of the same formula,
   and its operands are still a `ref` and a `rotate`).
2. Run `unit` and watch them fail.
3. Implement `ref` in `evaluate.cpp`, carrying the chain of names being resolved
   so a cycle is refused at the first name met twice.
4. Run `unit` and `asan` and watch them pass.
5. Run `format` and `doc-discipline`, then commit with `Docs-Not-Affected: §3.1
   already defines references and refuses cycles`.

**Check:** `unit`. **Rows:** GS06, GS07.

## Task 6 — The laws, over generated patterns

**Consumes:** every operator and `sameRhythm`. **Produces:** test suite `Laws`.

**Files:** create `tests/laws_test.cpp`.

1. Write a generator of random patterns from `std::mt19937_64` with seed
   20261221, taking values with `%` on its raw output rather than the standard
   distributions, whose results differ between standard libraries. It builds
   expressions of depth up to three from all eight non-`ref` operators, with every
   leaf's period at most 12, so no combined period exceeds the default limit.
2. Write one test per law in §3.1, each over 200 generated patterns or pairs,
   comparing with `sameRhythm`, and printing the failing formula:
   `Laws.RotateComposes`, `Laws.RotateByPeriodIsNoChange`,
   `Laws.DoubleComplement`, `Laws.DeMorgan`, `Laws.RotationPassesThroughUnion`,
   `Laws.RotationPassesThroughIntersection`,
   `Laws.RotationPassesThroughComplement`, and `Laws.CoprimeClassesMeetOnce`
   (for every coprime pair of moduli from 2 to 12 and every pair of remainders,
   the intersection has one onset per combined period, and §3.1's
   `residue[8,[3]] ∩ residue[5,[1]] = residue[40,[11]]`).
3. Run `unit` and `asan` and watch them pass. Since the code exists, check each
   test has teeth: temporarily make `rotate` always shift by 1, watch
   `Laws.RotateComposes` fail, and revert. (Ignoring the argument would not do:
   rotating by nothing satisfies the law.)
4. Run `format` and `doc-discipline`, and commit. Tests are not mapped in the
   drift map, so no trailer is needed.

**Check:** `unit`. **Rows:** GS04.

## Task 7 — Accents

**Consumes:** `evaluate`. **Produces:** `Hits` and `evaluateLane`.

**Files:** modify `include/groovespec/evaluate.h`, `src/evaluate.cpp`,
`docs/language-design.md`. Create `tests/accent_test.cpp`.

1. Write tests `Accent.OnRestAddsNothing` (hits `fixed({0, 4, 8, 12}, 16)`,
   accent `residue(2, {0, 1})`, which covers every pulse, gives exactly four hits,
   all accented; accent `residue(16, {2})`, on a rest, gives four hits, none
   accented), `Accent.PeriodMayDiffer` (hits `euclid(4, 8)` and accent
   `residue(3, {0})` give period 24, onsets every second pulse, accented at 0, 6,
   12 and 18), `Accent.AbsentMeansNone`, and `Accent.ErrorsPassThrough` (an
   invalid accent pattern is that pattern's error, and a combined period past the
   limit is `PeriodTooLong`).
2. Run `unit` and watch it fail to compile.
3. Add `struct Hits { Onsets onsets; std::vector<bool> accented; };` and
   `evaluateLane` to `evaluate.h`. The period is the lcm of the hit and accent
   periods as written, refused against the limit as in Task 4, with the hits
   unrolled over it. Without an accent it is the hit pattern's own.
4. Run `unit` and `asan` and watch them pass.
5. Edit §3.5: when the accent's period differs, the lane's period is the lcm of
   the two, which is how long it takes for the accents to line up with the hits
   again.
6. Run every token, and commit with `Rows: GS05`, ticking this task's box.
7. Push, and watch CI. If it fails, fix with a new commit and watch again.
8. When CI passes on all three platforms, close the slice in a second commit:
   append the run's number and per-job results to the evidence file, tick the
   Definition of Done, and set the slice `done`. Run `jk-standards ledger`, which
   checks the evidence, the boxes and the rows, before committing.

**Check:** every token, and CI. **Rows:** GS05.

---

## Self-review

| DoD item | Task |
|---|---|
| Every operator evaluates | 3 (leaves), 4 (combinators), 5 (`ref`) |
| `euclid` equals the table | 3 |
| Sieves equal `music21` on 500 | 4 |
| Every law is a named test | 6 |
| Accents | 7 |
| Four distinct errors, no crash | 3 and 4 (`InvalidArgument`, `PeriodTooLong`), 5 (`UnknownName`, `CircularName`), `asan` throughout |
| Three platforms in CI | 1, re-checked in 7 |

| Row | Task | Verification produced by |
|---|---|---|
| GS01 | 1 | step 3 (`Consumer.LinksFromSubdirectory`), step 10 (CI) |
| GS02 | 4 | `Evaluate.*` from Tasks 3 and 4; `sieves.json` in step 2 |
| GS03 | 3 | step 5 (`Euclid.MatchesTableTo64`) |
| GS04 | 6 | step 2 (`Laws`); `Equality.IgnoresWrittenPeriod` from Task 3 |
| GS05 | 7 | step 1 |
| GS06 | 5 | step 1 |
| GS07 | 5 | step 1 (`Pattern.SurvivesEvaluation`) |
| GS08 | 4 | step 1 (`Limit.NamesPeriodAndLimit`) |
