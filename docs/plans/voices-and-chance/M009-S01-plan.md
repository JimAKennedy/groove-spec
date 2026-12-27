---
class: gated
---

# M009/S01 — plan: hits are kept by chance

**Slice:** `M009/S01` in `docs/plans/voices-and-chance/ledger.md`
**Design:** `M009-design.md`, approved 2026-12-26

## Task status

- [x] Task 1 — A law keeps hits by chance at the root, in both evaluators
- [ ] Task 2 — The programs take a seed and play a law, and the slice closed

## Definition of Done

- [ ] The design settles, and the owner approves before code: the generator, its key, the order in which laws and processes act, and how a result describes a lane that never repeats
- [ ] A law keeps each hit of a lane with a stated chance, and a chance of 0 and of 1 are each a case
- [ ] A law can concern only the hits that a pattern or a level of the meter names, and leaves the others as they were
- [ ] Both evaluators give the same hits for the same seed, using whole numbers alone, and whether a hit sounds is found without playing what comes before it
- [ ] Over many seeds the number of hits kept follows the law, within a stated bound
- [ ] A document with a law and no seed is refused, and the command can take another seed
- [ ] §1 of the design no longer tests laws over many seeds alone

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

## Task 1 — A law keeps hits by chance at the root, in both evaluators

**Closes:** VC17, VC18, VC20.
**Files:** `docs/language-design.md` (§1, §3.4, a new §3.10, §4 to §4.3, §10), `schema/`, `conformance/`, `conformance/README.md`, `include/groovespec/`, a new
`src/chance.h` and `src/chance.cpp`, `src/`, `python/groovespec/`, `tools/run_conformance.py`, `tools/check_schema.py`, `tools/groovespec/json_writer.cpp`,
`tests/`, a new `tests/chance_test.cpp`.
**Consumes:** the reading, evaluation and capabilities of M008.
**Produces:** version 5 of both schemas; `Document::seed`; `Law`, one `law` statement, with `Document::laws`; `chance::output(key, i)`, `chance::key(seed, passage, lane,
kind)` and `chance::choose(draw, n)`; `PerformedLane::laws`; `hitAt`, `heard`, `sounds`, `hitsOf` and `reduce` that know them; `Capabilities::laws`; the refusal `law`.

1. The rules into the language design, from `M009-design.md`, and then the schemas, the case format and both runners. The `newer-version` cases move to version 6, and
   the run raises each case that performs to version 5.
2. `tests/chance_test.cpp`: the published outputs of SplitMix64 and FNV-1a, stated keys, and the ends of `choose`. See them fail; write `src/chance.cpp`.
3. The cases of the design's "Checked by" that have `keep` and `in`, their expected values from a script that uses neither evaluator. See the library fail on them.
4. The reader: `seed` after `comment`; a `law`, its keys, the keys it lacks, the seed, `lane`, its other values in the order written, and then a second law for the lane.
5. Evaluation: laws with the `voice` and `pitch` statements, in statement order. An `in` adds its period to the lane's.
6. `hitAt`, `heard`, `reduce` and `hitsOf`, which allocate as they did.
7. Capabilities: version 5 with `laws`.
8. Laws over generated patterns: raising `keep` only adds hits; a law leaves other lanes alone; `1/1` is the lane without the law. Over many fixed seeds the kept
   hits are within five standard deviations of the chance.
9. The Python evaluator, by an isolated subagent. A case for each wrong reading that passes every case.
10. Every token, evidence, commit.

## Task 2 — The programs take a seed and play a law, and the slice closed

**Closes:** VC19.
**Files:** `tools/groovespec/`, `include/groovespec/perform.h`, `src/perform.cpp`, `tools/compare_random.py`, `examples/midi-engine/`, `web/`, `docs/command.md`, `docs/library.md`,
`docs/javascript.md`, `tests/`, `docs/plans/voices-and-chance/`.
**Consumes:** `Document::seed`, `hitAt`, `Capabilities::laws`.

1. Tests, seen failing: `--seed` on `show`, `json` and `check` plays as the document with that seed does; a law and no seed is refused with `--seed` too; `show` agrees with
   `hitAt` at every pulse of every case; `needs` asks for `laws`, and with one less it is not enough.
2. The seed as an argument of the library, used by the command, `midi-engine` and nothing else.
3. `compare_random.py` makes specs with `keep`. `midi-engine` performs it, ahead and live alike.
4. The JavaScript module gives the hits a law keeps, or its page says what it does not do.
5. The pages. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| Approved before code | `M009-design.md` |
| `keep`, its ends, `in`; both evaluators, any pulse at once; many seeds; no seed refused; §1 | 1 |
| The command takes another seed | 2 |
