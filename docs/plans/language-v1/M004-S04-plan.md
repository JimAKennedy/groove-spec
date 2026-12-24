---
class: gated
---

# M004/S04 — plan: an engine says how long an arrangement it holds

**Slice:** `M004/S04` in `docs/plans/language-v1/ledger.md`
**Classification:** bounded. Two limits beside `maxLanes`, read and checked as it is.

## Task status

- [x] Task 1 — `maxPassages` and `maxEntries`, in both evaluators, and the slice closed

## Definition of Done

- [x] The design says how an engine declares the most passages and the most entries it
      holds, what counts, and where in the order the refusals come
- [x] A document with more of either than an engine declares is refused with the number it
      needs and the number the engine holds, and one with as many is not
- [x] An engine that says nothing has no limit, and declarations of versions 1 and 2 keep
      their meaning
- [x] The two evaluators agree on every new case

## Design

A version 3 declaration may have `maxPassages` and `maxEntries`, each a positive integer:

```json
{"capabilitiesVersion": 3, "operators": ["euclid"], "arrangement": true, "maxPassages": 8, "maxEntries": 64}
```

- Absent means no limit, as for `maxLanes`.
- `maxPassages` is compared with every passage the document has, one that no entry names
  included, as §3.7 evaluates and checks those too. `maxEntries` is compared with the
  arrangement's entries, each counted however often its passage is named.
- A refusal is `unsupported` `passages` or `entries`, with `needs` and `limit`, and with no
  statement, lane or passage. They come after `arrangement` and before the statements,
  `passages` first.
- An engine that does not perform arrangements is told only that, as one without `accent` is
  not told of the levels. A document with `statements` has neither.

## Validation

| Token | Command |
|---|---|
| `format` | `pre-commit run --all-files` |
| `doc-discipline` | `GITHUB_BASE_REF=main jk-standards all` |
| `unit` | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build --parallel && ctest --test-dir build --output-on-failure` |
| `asan` | `cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DGROOVESPEC_SANITIZER=asan && cmake --build build-asan --parallel && ctest --test-dir build-asan --output-on-failure` |
| `gcc` | `cmake -S . -B build-gcc -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER="${GCC_CXX:-g++-16}" && cmake --build build-gcc --parallel && ctest --test-dir build-gcc --output-on-failure` |
| `fixtures` | `python3 tools/make_fixtures.py --check` |
| `schema` | `python3 tools/check_schema.py` |
| `conformance` | `python3 tools/run_conformance.py` |

Python tokens run with `.venv` active. Every task runs every token before its commit.
A commit carries `Plan:`, `Slice:` and `Rows:` trailers, with `Rows:` left out when it
closes none. A change under `src/`, `include/` or `schema/` changes the language design
in the same commit, or carries `Docs-Not-Affected: <reason>`.

The Python evaluator is changed from the language design, the schemas and the cases
alone, by a subagent that does not read `src/`, `include/`, `tests/` or `docs/plans/`.

## Task 1 — `maxPassages` and `maxEntries`, in both evaluators, and the slice closed

**Files:** `docs/language-design.md` (§4.1), `schema/capabilities.schema.json`,
`schema/case.schema.json`, `conformance/`, `include/groovespec/capabilities.h`,
`src/capabilities.cpp`, `python/groovespec/capabilities.py`, `tests/capabilities_test.cpp`.
**Consumes:** the version 3 declaration, from S01.
**Produces:** `Capabilities::maxPassages` and `maxEntries`.
**Closes:** GS64, GS65.

1. The rules into §4.1, the schemas and the case format.
2. Cases, seen failing in both evaluators: each limit passed by one, met exactly, both
   passed, a passage no entry names, a passage named twice, the order among the other
   refusals, an engine without arrangements, and a document with `statements`.
3. The library, with reading and refusing the two keys tested in `tests/capabilities_test.cpp`.
4. The Python evaluator, by the same isolated subagent as S01's, with its wrong readings.
5. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| All four | 1 |
