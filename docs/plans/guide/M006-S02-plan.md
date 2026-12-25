---
class: gated
---

# M006/S02 — plan: the library can be called from JavaScript

**Slice:** `M006/S02` in `docs/plans/guide/ledger.md`
**Design:** `M006-S02-design.md`. Where this plan and the design differ, stop and ask.

## Task status

- [x] Task 1 — A text is performed from JavaScript, and agrees with Python under Node
- [ ] Task 2 — The hits between two times
- [ ] Task 3 — The same in Chrome, and the document

## Definition of Done

- [ ] A small module performs a text, with or without a declaration, and gives the result or the refusals with their places and sentences
- [ ] It answers which hits sound between two times, at which accent level, in an arrangement and in a spec that loops
- [ ] It gives what the Python evaluator gives for every conformance case
- [ ] It has no dependency at run time, and works in a page and under Node

## Validation

| Token | Command |
|---|---|
| `format` | `pre-commit run --all-files` |
| `doc-discipline` | as `.jk/validations.yml` has it; set `GITHUB_BASE_REF=main` and run it on the commit |
| `unit` | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build --parallel && ctest --test-dir build --output-on-failure` |
| `conformance` | as `.jk/validations.yml` has it |
| `wasm` | `emcmake cmake -S . -B build-wasm -DCMAKE_BUILD_TYPE=Release && cmake --build build-wasm --parallel && ctest --test-dir build-wasm --output-on-failure --no-tests=error` |

Python tokens run with `.venv` active. `wasm` needs Emscripten on the path. Every commit carries `Plan:` and `Slice:`
trailers, and task 3's also `Rows: GG19`. Each task's evidence goes in `evidence/M006-S02.md`, which task 1 creates and
registers in `.github/docs-drift-map.yml` under `cannot_drift`.

## Task 1 — A text is performed from JavaScript, and agrees with Python under Node

**Files:** create `web/CMakeLists.txt`, `web/binding.cpp`, `web/groovespec.mjs`, `web/test/module.mjs`,
`web/test/answer.mjs`, `web/test/run_node.mjs`, `tools/compare_web.py`; change `CMakeLists.txt`, `tests/CMakeLists.txt`,
`tools/compare_command.py`.
**Produces:** `load`, `perform`, and the piece's `refused`, `performance`, `json`, `lanes`, `length` and `close`. For task 2, the
`Piece` struct and `answer`. For task 3, `answer` and `compare_web.py`.

1. **Build.** In the root `CMakeLists.txt`, after `add_subdirectory(tools/groovespec)` and inside its `if`:
   `if(EMSCRIPTEN)`, `add_subdirectory(web)`, `endif()`. In `web/CMakeLists.txt`, an executable `groovespec_web` from `binding.cpp`, linked
   to `groovespec_command`, with `_groovespec_warnings`, `OUTPUT_NAME groovespec-wasm`, `SUFFIX .mjs`, and the link options
   `-sMODULARIZE=1 -sEXPORT_ES6=1 -sSINGLE_FILE=1 -sENVIRONMENT=web,worker,node -sFILESYSTEM=0 -sALLOW_MEMORY_GROWTH=1
   -sEXPORTED_FUNCTIONS=_malloc,_free -sEXPORTED_RUNTIME_METHODS=HEAPU8`, and `--no-entry`. A custom target `groovespec_web_module`, in `ALL`,
   copies `web/groovespec.mjs` beside it with `copy_if_different` at every build. These options were tried with the local
   Emscripten; CI's is older, so a refusal there is a halt and not something to work around.
2. **Tests first.** `web/test/module.mjs` uses `node:test` and `node:assert`, and takes the module's path from the environment variable
   `GROOVESPEC_MODULE`. It asserts:
   - a valid spec: `refused` is `null`, `performance.lanes` has the lane, `length` is `null`;
   - `examples/pieces/club.json`: `length` is 64, and `lanes` is in the order of the spec;
   - an arrangement whose passages play `b`, then `a` and `b`, of a spec with lanes `c`, `a`, `b`: `lanes` is `["c", "a", "b"]`;
   - `examples/specs/toms-wrong.json`: `performance` is `null`, and one refusal has line 15, column 43 and the command's sentence;
   - `toms-build.json` with `small-engine.json`: three refusals of kind `missing-capability`, each with a line and a column;
   - a declaration of `{}`: throws an `Error` whose message is not empty;
   - a string and its UTF-8 bytes give the same `json`, and so does text with `é` and `𝄞` in it;
   - `perform(5)` throws a `TypeError`; `close` twice does nothing; two pieces open at once do not disturb each other;
   - 20,000 pieces performed and closed leave `load`'s memory no larger than after the first 1,000.

   Add it to `tests/CMakeLists.txt` as `Web.Module`, before the `return()` for Emscripten and only when `groovespec_web` is a target. The command
   is `${CMAKE_CROSSCOMPILING_EMULATOR} --test web/test/module.mjs`. Build, and see it fail for want of the module's functions.
3. **`binding.cpp`.** Every exported function is `extern "C"` and `EMSCRIPTEN_KEEPALIVE`. A struct
   `Piece { int state; std::string json, lanes; double length; Performance performance; }`, with `state` 0 performed, 1 refused, 2 the declaration is wrong
   (its sentence is then in `json`).
   - `Piece* gs_perform(const char* text, std::size_t size, const char* declaration, std::size_t declarationSize)`: a null `declaration`
     is none. `readCapabilities`, `perform`, `place` when refused, then `toJson`, as `run` in `tools/groovespec/command.cpp` does for `json`.
   - `lanes` is a JSON array made with `quoted`: every lane of `performance.lanes`, or for an arrangement each lane name at its first
     place in the document's own `ensemble.lanes`, from `read`. A lane that no passage plays is in it too.
   - `length` is −1 for a loop, and otherwise the last entry's `start` plus `length`, each divided as `long double` and the sum rounded once.
   - `int gs_state(const Piece*)`, `double gs_length(const Piece*)`, `const char* gs_json(const Piece*)`,
     `std::size_t gs_json_size(const Piece*)`, `const char* gs_lanes(const Piece*)`, `std::size_t gs_lanes_size(const Piece*)`,
     `void gs_close(Piece*)`.
4. **`groovespec.mjs`.** `export function load()` keeps the promise of one instance. A class `Piece`, not exported, holds the pointer in a private field.
   Text goes in through `TextEncoder`, `_malloc` and `HEAPU8`, read afresh after every call since memory can grow, and is freed in `finally`. `json` and `lanes`
   come out through `TextDecoder` with `fatal: true`. A refused piece is closed at once. State 2 is closed and thrown as `Error`.
5. See `Web.Module` pass.
6. **Against Python.** Take from `_difference` in `compare_command.py` the part that compares two results into
   `def compare(want, printed)`, where `printed` is the text of the JSON, and have `_difference` call it. Its output does not change.
   - `web/test/answer.mjs`: `export function answer(groovespec, question)`. A question is `{ text, declaration, blocks }`, the first two in base64 and
     the second `null` for none. The answer is `{ json, parsed }`, where `parsed` says whether `JSON.stringify` of `performance`, or of
     `{ refused }`, equals that of `JSON.parse(json)`; or `{ thrown }`, a message. `blocks` is for task 2.
   - `web/test/run_node.mjs`: reads questions from standard input, one JSON value to a line, and writes an answer for each.
   - `tools/compare_web.py node <node> <module>`: every case in `conformance/`, the README's, and `example_cases()`, sent to one process. Exit
     codes as `compare_command.py`. It fails when it gets fewer answers than it asked questions.

   Add it as the test `Web.EveryCaseInNode`, with `find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)`. See it pass.
7. **See it fail.** One at a time, and undone: leave out `place`; swap `accented` for `levels` by editing the JSON in `gs_perform`; answer only the first
   half of the questions. Each must fail `Web.EveryCaseInNode`.
8. Every token, evidence, tick task 1, `jk-standards ledger`, commit: "Perform a spec from JavaScript". `tools/` changes under
   `compare_command.py` map to no document; if `doc-drift` names one, read it before writing a trailer.

## Task 2 — The hits between two times

**Files:** change `web/binding.cpp`, `web/groovespec.mjs`, `web/test/module.mjs`, `web/test/answer.mjs`, `tools/compare_web.py`.
**Uses:** `Piece`, `answer` and `compare_web.py` of task 1. **Produces:** `hitsBetween`.

1. **Tests first,** in `module.mjs`:
   - a loop of `euclid [4, 16]` in sixteenths: `hitsBetween(0, 1)` is at 0, 0.25, 0.5 and 0.75, and `hitsBetween(1000, 1001)` the same, 1000 later;
   - `from` is included and `to` is not: `(0, 0.25)` has one hit, `(0.25, 0.25)` none;
   - a lane in 1/3 and one in 1/7: 1,000 blocks end to end, their edges `i * 0.0173`, give the hits of one block over them all, in the same order;
   - `club.json`: nothing from 64 on, the hits either side of bar 9 have `pulse` counted from their own entry, and hits at one time are in the
     order of `lanes`;
   - `RangeError` for `NaN`, `Infinity`, −1, `(2, 1)`, a span of 2^20 + 1 pulses, and one past pulse 2^53. A span of exactly 2^20 pulses is given;
   - after `close`, and on a refused piece, an `Error` that says which.

   See them fail.
2. **`binding.cpp`.** `struct Hit { double at, pulse; std::int32_t lane, level; }`, and a `std::vector<Hit> hits` in `Piece`.
   `int gs_hits(Piece*, double from, double to)` gives the number of hits, −1 for too many pulses and −2 for a pulse past 2^53. `const Hit* gs_hits_data(const Piece*)`.
   - Each part is a lane, its place in `lanes`, a start and a number of pulses: for a loop, start 0 and 2^53 pulses; for an entry, `length` over `pulse`, which is
     whole (design §3.7), worked out in `__int128` and held to 2^53.
   - `double timeOf(Time start, Pulse pulse, std::int64_t p)`: `start` and `p * pulse`, each as `long double`, added and rounded once to `double`. It never falls as `p` grows, so
     the first pulse with `timeOf >= from`, and the first with `timeOf >= to`, are found by halving.
   - Add up the pulses between them over all parts before anything else. More than 2^20 is −1. When the pulse found for `to` in a loop is 2^53, it is −2.
   - Then `heard` for each pulse, and `std::stable_sort` by `at`, then `lane`.
3. **`groovespec.mjs`.** Checks the times, calls `_gs_hits`, turns −1 and −2 into `RangeError`s with a sentence each, and reads the hits with a `DataView`, 24
   bytes each, little-endian, from `HEAPU8.buffer` after the call. See `Web.Module` pass.
4. **Against Python.** `compare_web.py` adds to each question that performs its `blocks`, a list of edges:
   - the anchors are 0 and 1000 for a loop, and for an arrangement 0, the start of each of the first 20 entries and the end;
   - around each anchor *a*, the edges *a* − *w*, *a* − *w*/7, *a*, *a* + *w*/3, *a* + *w*, those below 0 left out, with *w* the smaller of 2 whole notes and 500
     of the shortest pulses. Edges are floats, sent with `repr`;
   - a group is left out when it reaches a pulse past 2^53, and the script prints how many were.

   `answer` returns for each group a list of `[lane, at, level, pulse]` for each block. Python works out the same with `heard` and `Fraction`, a time being `float` of the exact fraction, and
   compares for equality. It fails if no block with a hit came from an arrangement, or none from a loop.
5. **See it fail.** One at a time, and undone: include `to`; count `pulse` from the start of the piece; leave the last entry out; ignore `level`. Each must
   fail `Web.EveryCaseInNode`.
6. Every token, evidence, tick task 2, `jk-standards ledger`, commit: "Say which hits sound between two times".

## Task 3 — The same in Chrome, and the document

**Files:** create `web/test/page.html`, `web/test/example.mjs`, `docs/javascript.md`; change `tools/compare_web.py`,
`tests/CMakeLists.txt`, `tools/fill_docs.py`, `tools/check_documented.py`, `jk-standards.yaml`, `.github/docs-drift-map.yml`, `README.md`, and `.github/workflows/ci.yml` only if step 3 needs it.
**Uses:** `answer`, and the whole interface. **Closes:** GG19.

1. **In a page.** `compare_web.py chrome <module>` serves the module, `answer.mjs` and `page.html` from the standard library's `http.server` on a free port of 127.0.0.1. It
   starts Chrome with `--headless=new --no-first-run --user-data-dir=<a new temporary folder>`. The page fetches `/questions`, answers each, and posts the answers to `/answers`; a
   `window.onerror` or a rejected promise is posted to `/failed`. The script compares as in Node, allows 90 seconds, and stops the Chrome it started.
   Chrome is the environment variable `CHROME`, or `google-chrome` on the path, or the usual place on macOS; with none, exit 1 and say so. Add the test as
   `Web.EveryCaseInChrome`. See it fail first, with the page posting to `/failed`.
2. See it fail again on a wrong answer, by one of task 2's faults, and on a script error in the page.
3. The `wasm` token runs all three through `ctest`, so CI's `wasm` job needs no new step. GitHub lists Chrome on its Ubuntu image. If the job cannot
   start it, stop and ask.
4. **The example.** `web/test/example.mjs`, run by Node as the test `Web.Example`: reads `examples/specs/toms-build.json`, with regions `load`, `perform`, `ahead` (blocks of a quarter note from
   a timer's point of view, a hit's time turned into seconds from a tempo) and `column` (a line and a column turned into an index into the string, by
   walking code points). It asserts what each gives, the `column` one on a line with `𝄞` before the fault.
5. **The document.** `docs/javascript.md`, `class: gated`, with a dated `Status:`: building the module, performing, refusals and columns, playing ahead, `close`, the limits, and a table of
   every name. Excerpts by `<!-- from: web/test/example.mjs region:… -->`. Then `.mjs` in `LANGUAGES` of `fill_docs.py` as `js`; an entry under `generated:`; `web` with `.mjs` among the
   `snippet_regions` sources; a mapping in the drift map from `web/groovespec.mjs`, `web/binding.cpp`, `web/CMakeLists.txt` and `web/test/example.mjs`; a link in the README's list.
6. `check_documented.py` reads `web/groovespec.mjs` for `export function` names, and for the methods and getters of its classes that are not private and not `constructor`. Each must be on
   `docs/javascript.md`. See it fail with `hitsBetween` taken off the page, and `generated-freshness` with an excerpt edited.
7. Every token, evidence, tick task 3 and the definition of done, GG19 `done`, the slice `done`, `jk-standards ledger`, commit: "Run the library in a page, and
   document it".

## Coverage

| Definition of done | Task |
|---|---|
| Performs a text, with or without a declaration, with places and sentences | 1 |
| Which hits sound between two times, in an arrangement and in a loop | 2 |
| What Python gives, for every case | 1 for the result, 2 for the hits |
| No dependency at run time; a page and Node | 1 for Node, 3 for a page |

GG19 is closed by task 3, and verified by token `wasm`, which runs the module over every conformance case in both.
