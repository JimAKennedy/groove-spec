---
class: gated
---

# M005/S02 — plan: a command shows what plays, and what it needs

**Slice:** `M005/S02` in `docs/plans/guide/ledger.md`
**Design:** `M005-design.md`, approved 2026-12-24

## Task status

- [x] Task 1 — `groovespec needs`
- [x] Task 2 — `groovespec show`

## Definition of Done

- [x] `groovespec show` gives a grid of what sounds for any range of bars, with accents, and it agrees with `heard` at every pulse of every conformance case that performs
- [x] Bars are those of the meter in force, an entry's bars are counted from its own start and named with it, and a bar cut short is a bar
- [x] Without a meter, lengths are given in whole notes and called that; nothing supposes 4/4
- [x] `groovespec needs` writes a declaration. An engine that declares it passes the check, and one with any item removed, or any number above 1 lowered, does not, over every case that performs

## Validation

| Token | Command |
|---|---|
| `format` | `pre-commit run --all-files` |
| `doc-discipline` | `GITHUB_BASE_REF=main jk-standards all` |
| `unit` | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build --parallel && ctest --test-dir build --output-on-failure` |
| `asan` | `cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DGROOVESPEC_SANITIZER=asan && cmake --build build-asan --parallel && ctest --test-dir build-asan --output-on-failure` |
| `gcc` | `cmake -S . -B build-gcc -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER="${GCC_CXX:-g++-16}" && cmake --build build-gcc --parallel && ctest --test-dir build-gcc --output-on-failure` |
| `conformance` | `python3 tools/run_conformance.py`, then the command built and `python3 tools/compare_command.py` |

Python tokens run with `.venv` active. Every task runs every token before its commit, and `wasm`
too, since the tests of the command are compiled there. A commit carries `Plan:`, `Slice:` and
`Rows:` trailers, with `Rows:` left out when it closes none.

## Task 1 — `groovespec needs`

**Files:** create `tools/groovespec/needs.h`, `needs.cpp`, `tests/command_needs_test.cpp` and `tests/cases.h`; change
`tests/conformance_test.cpp`, `tools/groovespec/command.cpp`. **Produces:** `needsOf(document)`, a declaration;
`toJson` of one; and `testing::performingCases()`, the text of every case that performs. **Closes:** GG07.

1. Move what turns a case back into text out of `tests/conformance_test.cpp` into `tests/cases.h`, with that
   test unchanged in what it does.
2. Tests, seen failing: over every case that performs, the declaration read back passes `check`; and with each
   operator, process and pulse taken out, each flag turned off and each number above 1 lowered by 1, it does
   not. One example's exact text. A refused spec gives its refusals on standard error, and 1.
3. Implement as the design says: ask `check`, add what is missing, repeat.
4. Every token, evidence, commit.

## Task 2 — `groovespec show`

**Files:** create `tools/groovespec/grid.h`, `grid.cpp` and `tests/command_show_test.cpp`; change
`tools/groovespec/command.cpp`. **Consumes:** `performingCases`. **Closes:** GG05, GG06.

1. Tests, seen failing: over every case that performs, the printed text is read back, its blocks written out as
   many times as they say, and each character compared with `heard` at its pulse. The exact text for: two
   pulses that line up and two that cannot; accent levels; repeated bars; a bar cut short; two meters; no
   meter; a range within a piece; and one that starts after its end. Too many pulses is refused before any
   is worked out, for the longest piece 64 bits can hold.
2. Implement.
3. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| The grid agrees with `heard`; how bars are counted; no 4/4 without a meter | 2 |
| `needs` is enough, and no more than enough | 1 |
