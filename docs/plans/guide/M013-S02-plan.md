---
class: gated
---

# M013/S02 — plan: the passages, and a page worth printing

**Slice:** `M013/S02` in `docs/plans/guide/ledger.md`
**Design:** `M013-design.md`, approved 2026-12-27

## Task status

- [x] Task 1 — Every rule in words
- [x] Task 2 — The hits, drawn
- [ ] Task 3 — On a screen and on paper, the owner looks, and the slice closed

## Definition of Done

- [ ] The design settles, and the owner approves before code: how a rule is put on the page, and which hits are drawn where a law, a break or a change makes one playing of a passage differ from another
- [ ] Every statement of every passage can be read on the page with all that it says, and a test fails if the language gains a key that the page leaves out
- [ ] The hits drawn agree with `heard`, at every pulse drawn, for every case that performs
- [ ] The page of a long piece stays of a size a browser opens at once, and says so wherever it leaves hits out
- [ ] It prints on paper without cutting a lane from its hits, and nothing on it is told by colour alone
- [ ] The owner has looked at the pages of `gathering.json` and of one of the Greek pieces, and approved them

## Validation

| Token | Command |
|---|---|
| `format` | `pre-commit run --all-files` |
| `doc-discipline` | `GITHUB_BASE_REF=main, then cmake -S examples/midi-engine -B build-docs -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TOOLS=ON && cmake --build build-docs --parallel && jk-standards all && python3 tools/check_documented.py` |
| `unit` | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build --parallel && ctest --test-dir build --output-on-failure` |
| `asan` | `cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DGROOVESPEC_SANITIZER=asan && cmake --build build-asan --parallel && ctest --test-dir build-asan --output-on-failure` |
| `gcc` | `cmake -S . -B build-gcc -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER="${GCC_CXX:-g++-16}" && cmake --build build-gcc --parallel && ctest --test-dir build-gcc --output-on-failure` |
| `wasm` | `emcmake cmake -S . -B build-wasm -DCMAKE_BUILD_TYPE=Release && cmake --build build-wasm --parallel && ctest --test-dir build-wasm --output-on-failure --no-tests=error` |
| `conformance` | `python3 tools/run_conformance.py && cmake -S . -B build-command -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TESTS=OFF && cmake --build build-command --parallel && python3 tools/compare_command.py build-command/tools/groovespec/groovespec` |
| `guide` | `python3 tools/check_guide.py` |

Every task runs every token of `.jk/validations.yml` before its commit, those of no slice here included, since CI does.

## Task 1 — Every rule in words

**Closes:** GG56.
**Files:** `tools/groovespec/words.h`, `tools/groovespec/words.cpp`, `tools/groovespec/page.cpp`, `tests/command_page_test.cpp`.
**Consumes:** `Pattern`, `Play`, `Process`, `Choice` and `Law` of `document.h`, and the page of S01.
**Produces:** `words.h`: `std::string wordsOf(const Pattern&)` and one function for each kind of statement, each giving escaped HTML; on the page, the block of each passage with each lane's rules, and Named patterns.

1. Tests, seen failing: a table of every operator and every form of statement with its exact words, `then`, `where`, `like`, `in`, `loop`, `again`, `to`, `span` and `lost` among them.
2. A test that walks the schema: for every key allowed in a lane, a statement, a pattern, a passage or a cell, the table has a spec that uses it, and taking the key's value to another changes the page. A key that is only refused as reserved is left out. Seen failing for a key taken out of the table.
3. `words.cpp` and the two sections. Every number a statement has stands on the page, over every case that performs.
4. Every token, evidence, commit.

## Task 2 — The hits, drawn

**Closes:** GG55.
**Files:** `tools/groovespec/page.cpp`, `tests/command_page_test.cpp`.
**Consumes:** `sectionOf`, `hitAt` and `lawOf`.
**Produces:** a drawing for each lane and each row of eight units: an SVG whose coordinates are whole numbers, with one path of the hits that sound and one of those left out.

1. Tests, seen failing: the paths are read back, and over every case that performs each solid mark is a pulse where `heard` gives a hit, each hollow one a pulse where the lane's pattern has a hit and `heard` gives none, and none is missing.
2. Tests of which playings are drawn: equal entries share a drawing, a shorter one that is the start of a longer shares it, others have their own, and every entry's number is on the page once under its passage. Rows that are the same are drawn once, with their number.
3. A test of the limit: a spec that would need more than 65,536 pulses gives a page of a bounded size that names the bars left out.
4. The drawing: heights, voices, steps and lengths as the design has them. The key that explains the marks.
5. Every token, evidence, commit.

## Task 3 — On a screen and on paper, the owner looks, and the slice closed

**Closes:** GG57.
**Files:** `web/site/test/spec-page.mjs`, `tools/groovespec/page.cpp`, `docs/command.md`, `README.md`, plans.

1. The browser tests of S01 over the whole page, and in print: no lane, table row or density table that fits on a page is cut in two. Seen failing first where the mock-up cut the density table.
2. A reader who has not seen the repository says from one page alone what the piece does. Mend what misleads them.
3. **Planned pause.** The owner looks at the pages of `gathering.json` and of one Greek piece. What they ask for is done, or halts the run where it would widen the slice.
4. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| The design settles, and the owner approves before code: how a rule is put on the page, and which hits are drawn where a law, a break or a change makes one playing of a passage differ from another | The design, approved 2026-12-27, and `M013-decisions.md` |
| Every statement of every passage can be read on the page with all that it says, and a test fails if the language gains a key that the page leaves out | Task 1, steps 2 and 3 |
| The hits drawn agree with `heard`, at every pulse drawn, for every case that performs | Task 2, step 1 |
| The page of a long piece stays of a size a browser opens at once, and says so wherever it leaves hits out | Task 2, step 3 |
| It prints on paper without cutting a lane from its hits, and nothing on it is told by colour alone | Task 3, step 1 |
| The owner has looked at the pages of `gathering.json` and of one of the Greek pieces, and approved them | Task 3, step 3 |
