---
class: gated
---

# M008/S02 — plan: a lane names its sounds

**Slice:** `M008/S02` in `docs/plans/voices-and-chance/ledger.md`
**Design:** `M008-design.md`, approved 2026-12-25

## Task status

- [x] Task 1 — A lane names its sounds, and each hit takes one, in both evaluators
- [x] Task 2 — The command and the README show voices, and the slice closed

## Definition of Done

- [x] The design settles, and the owner approves before code: how `cycle` counts hits, what a silent hit does to it, how voices act with processes, and what an unchosen voice is
- [x] A lane can name voices, and each hit takes one by position or in turn
- [x] A lane that uses neither has no new field in its result
- [x] An engine that holds fewer voices than a chosen lane names is told how many it needs
- [x] Voices are shown by `groovespec show`, and `needs` asks for them
- [x] The two evaluators agree on every new case and on random specs with voices, and the README shows a hat that opens

## Validation

| Token | Command |
|---|---|
| `format` | `pre-commit run --all-files` |
| `doc-discipline` | `GITHUB_BASE_REF=main, then cmake -S examples/midi-engine -B build-docs -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TOOLS=ON && cmake --build build-docs --parallel && jk-standards all && python3 tools/check_documented.py` |
| `unit` | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build --parallel && ctest --test-dir build --output-on-failure` |
| `asan` | `cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DGROOVESPEC_SANITIZER=asan && cmake --build build-asan --parallel && ctest --test-dir build-asan --output-on-failure` |
| `gcc` | `cmake -S . -B build-gcc -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER="${GCC_CXX:-g++-16}" && cmake --build build-gcc --parallel && ctest --test-dir build-gcc --output-on-failure` |
| `fixtures` | `python3 tools/make_fixtures.py --check` |
| `schema` | `python3 tools/check_schema.py` |
| `conformance` | `python3 tools/run_conformance.py && cmake -S . -B build-command -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TESTS=OFF && cmake --build build-command --parallel && python3 tools/compare_command.py build-command/tools/groovespec/groovespec` |
| `random` | `cmake -S . -B build-command -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TESTS=OFF && cmake --build build-command --parallel && python3 tools/compare_random.py build-command/tools/groovespec/groovespec` |

Python tokens run with `.venv` active. Every task runs every token before its commit, and `wasm`, `guide` and `examples` too, since CI
does. A commit carries `Plan:`, `Slice:` and `Rows:` trailers, with `Rows:` left out when it closes none, and
`Docs-Not-Affected: <doc>: <reason>` for each mapped document it leaves alone.

The Python evaluator is changed from the language design, the schemas and the cases alone, by a subagent that does not read
`src/`, `include/`, `tests/` or `docs/plans/`.

## Task 1 — A lane names its sounds, and each hit takes one, in both evaluators

**Closes:** VC06, VC07, VC08, VC09, VC10.
**Files:** `docs/language-design.md` (§3.8 new; §4, §4.1, §4.2, §4.3), `schema/`, `conformance/`, `conformance/README.md`,
`include/groovespec/document.h`, `evaluate.h`, `perform.h` and `capabilities.h`, `src/`, `python/groovespec/`, `tools/run_conformance.py`,
`tools/check_schema.py`, `tools/groovespec/json_writer.cpp`, `tests/`.
**Consumes:** version 4, from S01.
**Produces:** `Lane::voices`; `Choice`, one `voice` or `pitch` statement, with `Document::choices` and `Passage::choices`;
`Hits::voices`, an index for each hit, empty when nothing chooses; `PerformedLane::voices`, the lane's names when something does;
`Sounding {level, voice, step}` and `hitAt(lane, pulse)`; `voice` in `TimedHit`; `Capabilities::maxVoices`; the refusal `voices`;
`voice` as a member of a case's lane and of its `sounds`.

1. The rules into the design, from `M008-design.md`: §3.8 for what a choice means, and the order of reading, evaluating and checking.
   Then the schemas, the case format and both runners.
2. The cases of the design's "Checked by" that have voices, their expected values from a script that uses neither evaluator. See the
   library fail on them.
3. The reader. The keys of a `voice`; the keys it lacks; its values in the order written; then the statement when the lane has one already.
4. Evaluation: after every `play` of a part and before its processes, each choice in statement order. The lane's period grows by the lcm, its
   levels and hits written out again over it, all counted as work. A period too long is refused at the statement of the choice.
5. `hitAt`, `heard`, `reduce` and `hitsOf`. `heard` stays as it is for a caller, and `hitAt` allocates nothing.
6. Capabilities: `capabilitiesVersion` 4 with `maxVoices`; refusals of plays, processes and choices together in statement order; the period
   checked counts the voice of each hit.
7. A law over generated patterns, in `tests/laws_test.cpp`: taking a `voice` statement out leaves every hit and level where it was.
8. The Python evaluator, by an isolated subagent. Add a case for each wrong reading that passes every case.
9. Every token, evidence, commit.

## Task 2 — The command and the README show voices, and the slice closed

**Closes:** VC11.
**Files:** `tools/groovespec/grid.cpp`, `needs.cpp` and `json_writer.cpp`, `tools/compare_random.py`, `README.md`, `docs/command.md`,
`docs/library.md`, `tests/command_show_test.cpp`, `tests/command_needs_test.cpp`, `docs/plans/voices-and-chance/`.
**Consumes:** `hitAt`, `maxVoices`.

1. Tests, seen failing: the row of voices agrees with `hitAt` at every pulse of every case; a lane with no choice is drawn as it was, by
   exact text; `needs` asks for `maxVoices`, and with one less it is not enough.
2. `show`: under a lane that has a choice, a row with a letter for each hit, and a key below. A letter is the first of the voice's name not
   taken by another voice of the lane, and otherwise the next capital not taken. `needs` writes version 4 only where it asks for voices.
3. `compare_random.py` makes specs with voices.
4. The README's section "Voices", a hat that opens, its document a case.
5. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| Approved before code | `M008-design.md` |
| A voice by position or in turn; no new field; too few voices; agreement on cases | 1 |
| `show`, `needs`, random specs, README | 2 |
