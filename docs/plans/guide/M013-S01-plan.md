---
class: gated
---

# M013/S01 — plan: the parts, the arrangement and the densities

**Slice:** `M013/S01` in `docs/plans/guide/ledger.md`
**Design:** `M013-design.md`, approved 2026-12-27

## Task status

- [x] Task 1 — The command, and every section but the passages
- [ ] Task 2 — The page in a browser, the documents, and the slice closed

## Definition of Done

- [ ] `groovespec page` writes a page for every conformance case that performs. For a refused spec it writes none, and says why and exits as `show` does
- [ ] The page is one file that runs no script and asks the network for nothing, and whatever a spec's texts and names hold is shown as text and never becomes markup
- [ ] Every lane's pulse, voices, tuning, lengths, dynamics and comment can be read on it, and so can the piece's title, comment, meter and seed
- [ ] The entries of an arrangement stand in order, each with its passage, its length and where it starts, and a spec without an arrangement is said to go round
- [ ] Every cell of a `grid` can be read back from the density table in figures, and not by its shade alone, whether it holds, moves or is `null`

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

## Task 1 — The command, and every section but the passages

**Closes:** GG50, GG52, GG53, GG54.
**Files:** `tools/groovespec/page.h`, `tools/groovespec/page.cpp`, `tools/groovespec/section.h`, `tools/groovespec/section.cpp`, `tools/groovespec/grid.cpp`, `tools/groovespec/command.cpp`, `tools/groovespec/CMakeLists.txt`, `tests/command_page_test.cpp`, `docs/command.md`.
**Consumes:** `Document` from `read`, `Performance` from `perform`, and what `show` knows of bars.
**Produces:** `std::string page(const Document&, const Performance&, const std::string& name)`; `section.h` with `Row`, `Section`, `sectionOf` and `ratio`, moved out of `grid.cpp` unchanged, for S02 to draw with.

1. `tests/command_page_test.cpp`, seen failing since `page` is no command: every case that performs gives a page and exit 0; every refused one gives nothing on standard output, and on standard error and as exit code what `show` gives.
2. In the same file, a small reader of the page that finds elements by class and fails on a tag left open. With it, over every case: the parts table has each lane with every key it has in the spec; the arrangement table has each entry's passage, start and length; the density table has each cell's figures, and its slope at the heights of its chances.
3. Also there: markup, quotes and `&` in the title, every comment and every name give a page with the elements of the same spec without them, and the text comes back whole. No page has a script, a link, an address or an attribute that runs one.
4. Move `Row`, `Section`, `sectionOf` and `ratio` to `section.{h,cpp}`. `show`'s tests pass unchanged.
5. `page.cpp`: the escaping, the style, the heading, Parts, Arrangement and Density. `command.cpp`: `page SPEC [--seed N]` and its line in the usage. The tests pass.
6. `docs/command.md`: a section on `page`, and its line in the usage, which is filled in.
7. Every token, evidence, commit.

## Task 2 — The page in a browser, the documents, and the slice closed

**Closes:** GG51.
**Files:** `web/site/test/spec-page.mjs`, `tools/check_guide.py`, `README.md`, `docs/command.md`, plans.
**Consumes:** the command, built by `tools/check_guide.py` for this machine beside the module, into `build-guide/command`.

1. `spec-page.mjs`, run beside the other browser tests: for `gathering.json`, `club.json`, a Greek piece, a spec without an arrangement, and one with markup in every text, the page opens from a file with the network off, asks for nothing and logs nothing. It passes the check for accessibility faults in both colour schemes, and is no wider than a screen of 320 pixels. Prove the test: a page with an image, and one with a colour too faint, each fail it.
2. Mend what it finds.
3. The README's list of what the command does names `page`.
4. Every token, evidence, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| `groovespec page` writes a page for every conformance case that performs. For a refused spec it writes none, and says why and exits as `show` does | Task 1, steps 1 and 5 |
| The page is one file that runs no script and asks the network for nothing, and whatever a spec's texts and names hold is shown as text and never becomes markup | Task 1, step 3, and Task 2, step 1 |
| Every lane's pulse, voices, tuning, lengths, dynamics and comment can be read on it, and so can the piece's title, comment, meter and seed | Task 1, step 2 |
| The entries of an arrangement stand in order, each with its passage, its length and where it starts, and a spec without an arrangement is said to go round | Task 1, step 2 |
| Every cell of a `grid` can be read back from the density table in figures, and not by its shade alone, whether it holds, moves or is `null` | Task 1, step 2 |
