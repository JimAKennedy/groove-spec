---
class: gated
---

# M005/S03 — plan: an example engine writes a MIDI file

**Slice:** `M005/S03` in `docs/plans/guide/ledger.md`
**Design:** `M005-design.md`, approved 2026-12-24

## Task status

- [x] Task 1 — A spec becomes a MIDI file, ahead and live

## Definition of Done

- [x] `midi-engine piece.json piece.mid` writes a file whose notes fall at the times the library gives, to the nearest tick, over every conformance case it declares it can play
- [x] Tempo, the number of bars of a spec that loops, and each lane's note are options with stated defaults; an accent level becomes a velocity
- [x] It states what it can play as a declaration, and refuses the rest with the library's sentences
- [x] Played ahead with `hitsOf` and played live with `heard`, a spec gives the same hits, and the live path allocates nothing
- [x] It is a project of its own that uses only the library's public headers, and CI builds it on Linux, macOS and Windows

## Validation

| Token | Command |
|---|---|
| `format` | `pre-commit run --all-files` |
| `doc-discipline` | `GITHUB_BASE_REF=main jk-standards all` |
| `examples` | `cmake -S examples/midi-engine -B build-examples -DCMAKE_BUILD_TYPE=Debug && cmake --build build-examples --parallel && ctest --test-dir build-examples --output-on-failure --no-tests=error` |

Python tokens run with `.venv` active. The other tokens of the repository are run as well, though this slice does
not touch what they test. The commit carries `Plan:`, `Slice:` and `Rows:` trailers.

## Task 1 — A spec becomes a MIDI file, ahead and live

**Files:** create `examples/midi-engine/`: `CMakeLists.txt`, `engine.h`, `engine.cpp`, `midi_file.h`,
`midi_file.cpp`, `main.cpp`, `test/ahead_and_live.cpp`, `test/check_midi.py`; change
`.github/workflows/ci.yml`. **Closes:** GG08, GG09, GG10.

One task, since a file cannot be written before the notes are known, and the notes cannot be read back before
there is a file.

1. `check_midi.py`, seen failing with no program: over every conformance case, the file is read back and each
   note's tick, number, velocity and track compared with what the Python evaluator gives, played ahead and
   with `--live`. A case the declaration does not cover is refused with exit code 1. A case the engine
   refuses in its own words is over the limit the engine states. The options and their defaults, each checked.
2. `ahead_and_live.cpp`: over the same cases, the two ways give the same notes for blocks of 1, 7, 480 and
   100,000 ticks, and playing live allocates nothing.
3. Implement, with the parts the guide will quote marked as regions.
4. A CI job on the three platforms, in `ci-complete`.
5. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

All of the definition of done is task 1's.
