---
class: gated
---

# M008/S04 — plan: a drum machine plays them

**Slice:** `M008/S04` in `docs/plans/voices-and-chance/ledger.md`
**Design:** `M008-design.md`, approved 2026-12-25

## Task status

- [x] Task 1 — The example engine plays voices and steps
- [x] Task 2 — The pages put drums alone first
- [x] Task 3 — The owner hears the demo and reads the pages, and the slice closed

## Definition of Done

- [x] `midi-engine` writes each voice as its own note, given by `--note hat.open=46`, or guessed only where General MIDI has that drum
- [x] A voice it cannot guess, and a tuned lane it was not told where to play, are refused with the option to use
- [x] Ahead and live still give the same hits, with their voices and steps, and live still allocates nothing
- [x] The command and library pages say how to write drums alone first, and then how to add voices, and every output on them is generated
- [x] The owner has heard the demo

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
| `examples` | `cmake -S examples/midi-engine -B build-examples -DCMAKE_BUILD_TYPE=Debug && cmake --build build-examples --parallel && ctest --test-dir build-examples --output-on-failure --no-tests=error` |

Python tokens run with `.venv` active. Every task runs every token before its commit, and `wasm`, `guide` and `examples` too, since CI
does. A commit carries `Plan:`, `Slice:` and `Rows:` trailers, with `Rows:` left out when it closes none, and
`Docs-Not-Affected: <doc>: <reason>` for each mapped document it leaves alone.

## Task 1 — The example engine plays voices and steps

**Closes:** VC14.
**Files:** `examples/midi-engine/`.
**Consumes:** `hitAt`, `TimedHit`, `Capabilities::maxVoices` and `pitch`.
**Produces:** `Note` with a voice and a step; the options `--note LANE.VOICE=N` and `--tuned LANE=N`; the demo,
`examples/pieces/two-sounds.json`.

1. Tests, seen failing, the file read back: the demo's hat and toms on their notes and its bass on a channel of its own; a voice
   that cannot be guessed, a tuned lane with no `--tuned`, a note beyond 0 to 127, and options that name no lane or voice, each refused
   with the option to use; the same notes ahead and live over the pieces and the demo; no allocation while live; and every piece that was
   there before giving the same bytes.
2. The declaration: `capabilitiesVersion` 4, `maxVoices` 16, the unit `1/12 octave` and the range -48 to 48.
3. The engine, then the program.
4. Every token, evidence, commit.

## Task 2 — The pages put drums alone first

**Closes:** VC15.
**Files:** `docs/command.md`, `docs/library.md`, `README.md`, `tools/fill_docs.py`.

1. Each page: drums alone first, and voices after, under a heading that says what is added. Every output is filled in by the programs.
2. A reader of each who has not seen this repository, as a subagent, writes drums and then voices from the page alone. Mend what stops them.
3. Every token, evidence, commit.

## Task 3 — The owner hears the demo and reads the pages, and the slice closed

**Files:** `docs/plans/voices-and-chance/`. **This is a planned pause:** only the owner can do it.

1. Give the owner the demo as a MIDI file, with and without its choosing statements, and the pages.
2. Record the answer in `M008-decisions.md`. Mend what they ask, with every token again.
3. The definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| Each voice its own note; refusals that name the option; ahead and live | 1 |
| The pages | 2 |
| The owner has heard the demo | 3 |
