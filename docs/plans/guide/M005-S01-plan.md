---
class: gated
---

# M005/S01 — plan: a command explains a spec

**Slice:** `M005/S01` in `docs/plans/guide/ledger.md`
**Design:** `M005-design.md`, approved 2026-12-24

## Task status

- [ ] Task 1 — `groovespec json`, the same as Python for every case
- [ ] Task 2 — `groovespec check`, every refusal with a place and a sentence

## Definition of Done

- [ ] `groovespec check` says that a spec is valid, or gives each refusal's file, line, column and sentence
- [ ] A refusal against an engine's declaration has a place too: the statement that needs the capability, or for one the whole document needs, what it counts
- [ ] `groovespec json` gives what the Python evaluator gives for every conformance case, leaving out the places and sentences only the library has
- [ ] It reads a file or standard input, and exits 0 for a valid spec, 1 for a refused one and 2 for wrong use
- [ ] A project that includes the library does not build the command, and the library gains no dependency

## Validation

| Token | Command |
|---|---|
| `format` | `pre-commit run --all-files` |
| `doc-discipline` | `GITHUB_BASE_REF=main jk-standards all` |
| `unit` | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build --parallel && ctest --test-dir build --output-on-failure` |
| `asan` | `cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DGROOVESPEC_SANITIZER=asan && cmake --build build-asan --parallel && ctest --test-dir build-asan --output-on-failure` |
| `gcc` | `cmake -S . -B build-gcc -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER="${GCC_CXX:-g++-16}" && cmake --build build-gcc --parallel && ctest --test-dir build-gcc --output-on-failure` |
| `conformance` | `python3 tools/run_conformance.py`, and from task 1 the command built and `python3 tools/compare_command.py` |

Python tokens run with `.venv` active. Every task runs every token before its commit, and `wasm`
too, since the tests of the command are compiled there. A commit carries `Plan:`, `Slice:` and
`Rows:` trailers, with `Rows:` left out when it closes none.

## Task 1 — `groovespec json`, the same as Python for every case

**Files:** create `tools/groovespec/CMakeLists.txt`, `main.cpp`, `command.h`, `command.cpp`, `json_writer.h`,
`json_writer.cpp`, `place.h`, `place.cpp`, and `tools/compare_command.py`; change `CMakeLists.txt`,
`tests/CMakeLists.txt`, `.jk/validations.yml`, `.github/workflows/ci.yml`.
**Produces:** `run(args, in, out, err)`, which is the whole command without a process, `writeResult`, and
`placed`, which gives a refusal its line. **Closes:** GG03.

1. Write `compare_command.py`: for every case, the README's included, the command's output and exit code
   against `perform` in Python. `reason` is left out of the comparison, and `line` and `column` where Python
   gives none. A refusal without a line, or without a sentence, fails. See it fail with no command.
2. Build the command as an internal library and an executable, off when another project includes this one.
   Write the result and the refusals.
3. Extend the `conformance` token and its CI job to build the command and run the comparison.
4. A test that a project including the library gets no command: the consumer project fails to configure if the
   target exists.
5. Every token, evidence, commit.

## Task 2 — `groovespec check`, every refusal with a place and a sentence

**Files:** `tools/groovespec/`; create `tests/command_test.cpp`. **Consumes:** `run` and `placed`.
**Closes:** GG01, GG02, GG04.

1. Tests, seen failing: a valid spec; one spec for each kind of refusal, with the exact line; each kind of
   missing capability at the place the design's table gives; standard input; exit codes 0, 1 and 2, the
   last for each kind of wrong use; and where each text goes.
2. Implement.
3. Run the built program itself on a file and on standard input, on each platform CI has.
4. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| Valid or refused with file, line, column and sentence | 2 |
| A place for a refusal against a declaration | 1 makes it, 2 tests each |
| `json` equal to Python for every case | 1 |
| Standard input and exit codes | 2 |
| Not built by a project that includes the library | 1 |
