---
class: gated
---

# M009/S03 — plan: repeat or redraw is always written down

**Slice:** `M009/S03` in `docs/plans/voices-and-chance/ledger.md`
**Design:** `M009-design.md`, approved 2026-12-26

## Task status

- [ ] Task 1 — Laws in passages, `again` and `loop`, in both evaluators
- [ ] Task 2 — The programs, the README and the demo, and the slice closed

## Definition of Done

- [ ] Every law in a passage says `repeat` or `redraw`; one that says neither is refused with a sentence that names both
- [ ] `repeat` gives the same outcome each time the passage plays, and `redraw` a new one that the seed still fixes
- [ ] Two laws of one lane can differ, and each keeps to its own
- [ ] Adding an entry of another passage changes no draw, and is a case
- [ ] `loop` plays a drawn length of bars round, at the root and in a passage
- [ ] `again` at the root is refused
- [ ] The README plays one passage twice each way, and a test shows the playings equal in one and different in the other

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
| `random` | `cmake -S . -B build-command -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TESTS=OFF && cmake --build build-command --parallel && python3 tools/compare_random.py build-command/tools/groovespec/groovespec` |

Python tokens run with `.venv` active. `conformance` and `random` build in one folder, so they run one after the other. Every task runs every token before its commit, and `wasm` and
`guide` too, since CI does. A commit carries `Plan:`, `Slice:` and `Rows:` trailers, with `Rows:` left out when it closes none, and `Docs-Not-Affected: <doc>: <reason>` for each mapped
document it leaves alone.

The Python evaluator is changed from the language design, the schemas and the cases alone, by a subagent that does not read
`src/`, `include/`, `tests/` or `docs/plans/`.

## Task 1 — Laws in passages, `again` and `loop`, in both evaluators

**Closes:** VC22, VC23.
**Files:** `docs/language-design.md`, `schema/`, `conformance/`, `include/groovespec/`, `src/`, `python/groovespec/`, `tools/run_conformance.py`,
`tools/groovespec/json_writer.cpp`, `tests/`.
**Consumes:** the three kinds of law, at the root.
**Produces:** laws in a `Passage`; `again` and `loop` in `Law` and in the result; `PlacedPassage::playing`; the playing as the last argument of `hitAt`, `heard` and `sounds`.

1. The rules into the language design, the schemas and the case format.
2. The cases of the design's "Checked by" that have passages and loops, from a script that uses neither evaluator: both words, two laws of one lane that differ, an entry of
   another passage put between, a loop at the root, one longer than the entry and one that does not divide the pattern, a shift that reaches before pulse 0, and each refusal.
   See the library fail on them.
3. The reader, evaluation, `hitAt` and `hitsOf`. The count of playings is found once, when the arrangement is evaluated.
4. Laws over generated pieces: `repeat` gives every playing the same hits; the first playing is the same with both words; an added entry of another passage changes no draw.
5. The Python evaluator, by an isolated subagent. A case for each wrong reading that passes every case.
6. Every token, evidence, commit.

## Task 2 — The programs, the README and the demo, and the slice closed

**Closes:** VC24.
**Files:** `tools/groovespec/`, `tools/compare_random.py`, `examples/midi-engine/`, `examples/pieces/`, `web/`, `README.md`, `docs/command.md`, `docs/library.md`, `docs/javascript.md`,
`tests/`, `docs/plans/voices-and-chance/`.

1. Tests, seen failing: `show` over a passage that plays twice, each way; `midi-engine` ahead and live alike over the demo.
2. The programs, and random specs with passages and loops.
3. The README's section on chance: a drum spec, a seed and a law added to it, then one passage played twice with `repeat` and with `redraw`. Its documents are cases, and a test holds the
   playings equal in one and different in the other.
4. The demo as a piece in `examples/pieces/`, with a MIDI file for each word made for the owner.
5. A reader who has not seen the repository writes a spec with chance from the pages alone. Mend what stops them.
6. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| `again` required, both words, two laws, another passage between, `loop`, `again` at the root | 1 |
| The README and its test | 2 |
