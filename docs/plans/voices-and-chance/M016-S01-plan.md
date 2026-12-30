---
class: gated
---

# M016/S01 — plan: the bars of a MIDI file follow the arrangement

**Slice:** `M016/S01` in `docs/plans/voices-and-chance/ledger.md`
**Design:** `M016-design.md`, the part on S01

## Task status

- [ ] Task 1 — The last bar of an entry, and its rest
- [ ] Task 2 — A marker at each entry
- [ ] Task 3 — Every MIDI file made again, and the slice closed

## Definition of Done

- [ ] Where an entry ends within a bar, the file has a time signature for the short bar, and the meter's own again where the next entry starts
- [ ] In *Achorripsis* each of the 28 sections is six bars of 4/4 and one of 2/4, and starts on a bar
- [ ] The file has a marker at the start of every entry, which names its passage and says which playing of it this is
- [ ] Where MIDI has no time signature for a short bar, the bar is the shortest that MIDI can write and that holds it, a rest fills the difference, and the engine says so and names the entry
- [ ] `17-akea-scale-and-rest.json`, whose second section left 2/3 of a whole note, ends that section with a rest of its own and a bar of 3/4. It has the 203 notes it had before
- [ ] A piece whose entries are all whole bars has the time signatures it had before
- [ ] No note of any case or example changes its length, pitch or velocity, and none changes its time but those after such a rest, which are later by exactly its length
- [ ] The owner has opened the study's file in Cubase and found its sections by bar and by marker

## Validation

| Token | Command |
|---|---|
| `format` | `pre-commit run --all-files` |
| `doc-discipline` | `cmake -S examples/midi-engine -B build-docs -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TOOLS=ON && cmake --build build-docs --parallel && python3 tests/reference_test.py && jk-standards all && python3 tools/check_documented.py` |
| `conformance` | `python3 tests/guide_specs_test.py && python3 tools/run_conformance.py && cmake -S . -B build-command -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TESTS=OFF && cmake --build build-command --parallel && python3 tools/compare_command.py build-command/tools/groovespec/groovespec` |
| `examples` | `cmake -S examples/midi-engine -B build-examples -DCMAKE_BUILD_TYPE=Debug && cmake --build build-examples --parallel && ctest --test-dir build-examples --output-on-failure --no-tests=error` |

`doc-discipline` runs with `GITHUB_BASE_REF=main`. Every token of the repository runs before the slice closes, those of other slices included, since CI runs them.

## Task 1 — The last bar of an entry, and its rest

**Closes:** VC41.
**Files:** `examples/midi-engine/engine.h`, `engine.cpp`, `main.cpp`, `test/check_midi.py`, `docs/command.md`.
**Produces:** `Song::signatures`, each a tick, beats and unit, in place of `Song::meters`; `Song::rests`, each an entry's number and passage, its last bar and its rest; `Song::silence`, the ticks of rest after the last note's end.

1. `check_midi.py` works the bars out for itself: `laid_out(sections)` gives the sections with their starts moved by the rests, the signatures and the rests. The notes, the signatures and the end of every case are compared with that. Add to `check_options` a spec
   whose entries leave 1/2, 7/8 and 2/3 of a bar in 4/4, one shorter than a bar, one that leaves more than any bar of 255 beats can say exactly, and a last entry that needs a rest. See the token `examples` fail at *Achorripsis* or its like among the cases.
2. `load` lays the entries end to end, each from where the last bar of the one before ends. `main` prints one line for each rest.
3. `docs/command.md` says what the bars do. `examples` passes. Commit.

## Task 2 — A marker at each entry

**Closes:** VC42.
**Files:** `examples/midi-engine/midi_file.h`, `midi_file.cpp`, `engine.h`, `engine.cpp`, `main.cpp`, `test/check_midi.py`, `docs/command.md`.
**Consumes:** the moved starts of task 1.
**Produces:** `MidiSong::markers` and `Song::sections`, each a tick and a text.

1. `check_midi.py` compares the markers of every case with its arrangement: `field 3 of 28`, and none for a spec that loops. See it fail.
2. The markers, as meta events of type 6, after a signature at the same tick. `docs/command.md`. Commit.

## Task 3 — Every MIDI file made again, and the slice closed

**Closes:** VC43.
**Files:** `examples/*/*.mid`, `examples/xenakis-studies/17-akea-scale-and-rest.json`, `examples/*/README.md`, `examples/midi-engine/test/check_files.py`, `examples/midi-engine/CMakeLists.txt`.
**Consumes:** the engine of tasks 1 and 2, and the options that each folder's README gives.

1. `check_files.py` reads the options of each file from its folder's README, makes it in a scratch folder and compares the bytes. It fails for all 36. With `--write` it makes them where they are.
2. *Akea*'s rest, in its pattern and its length together, and a line in the README.
3. Compare each old file with its new one, note by note: only *Akea* moves, by 320 ticks from its third section on. Then the files are made again.
4. **The owner opens `02-achorripsis-196-cells.mid` in Cubase** and finds its sections by bar and by marker. This is a planned pause.
5. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

| Definition of done | Task |
|---|---|
| Where an entry ends within a bar, the file has a time signature for the short bar, and the meter's own again where the next entry starts | 1 |
| In *Achorripsis* each of the 28 sections is six bars of 4/4 and one of 2/4, and starts on a bar | 1 |
| The file has a marker at the start of every entry, which names its passage and says which playing of it this is | 2 |
| Where MIDI has no time signature for a short bar, the bar is the shortest that MIDI can write and that holds it, a rest fills the difference, and the engine says so and names the entry | 1 |
| `17-akea-scale-and-rest.json`, whose second section left 2/3 of a whole note, ends that section with a rest of its own and a bar of 3/4. It has the 203 notes it had before | 3 |
| A piece whose entries are all whole bars has the time signatures it had before | 1 |
| No note of any case or example changes its length, pitch or velocity, and none changes its time but those after such a rest, which are later by exactly its length | 1 and 3 |
| The owner has opened the study's file in Cubase and found its sections by bar and by marker | 3 |
