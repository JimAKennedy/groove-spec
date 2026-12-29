---
class: gated
---

# M012/S01 — One drum, several sounds

**Slice:** M012/S01 in `docs/plans/guide/ledger.md`

**Design:** `docs/plans/guide/M012-design.md`

## Task status

- [x] Task 1 — The page plays voices and steps
- [ ] Task 2 — The page shows them, says them and compares them
- [ ] Task 3 — A chapter that builds on a spec of another
- [ ] Task 4 — Chapter 14, one drum, several sounds
- [ ] Task 5 — Chapter 15, the drums of General MIDI, and the slice closed

## Definition of Done

- [ ] A reader can name a lane's sounds, choose between them by position and in turn, and tune a drum by a few steps
- [ ] A chapter takes the instruments of the General MIDI drum map and their sounds, writes them as lanes, and maps them to MIDI notes
- [ ] Each chapter starts from a drum spec it names, and a test shows that its first spec without the additions gives that spec's onsets
- [ ] The page plays the voices of its own drums, and shows which one each hit has without relying on colour
- [ ] Each chapter ends with an exercise, and its model answer passes

## Validation

Tokens `format`, `doc-discipline`, `conformance`, `wasm` and `guide`, each as in `.jk/validations.yml`, with `GITHUB_BASE_REF=main` for `doc-discipline`. `references` runs too, since chapter 15 cites. Every other token runs
once more before the slice is closed.

## Task 1 — The page plays voices and steps

**Files:** `web/site/src/drums.js`, `web/site/src/player.js`, `web/site/src/box.js`, `web/site/test/unit.mjs`, `web/site/test/sound.mjs`.

**Produces:** `drumOf(lane, stratum, voice)`, the drum of a voice, and `speedOf(unit, step)`, how fast its sample is played. A box's `drum(hit)` takes a whole hit.

1. Tests, seen failing: the table of voices is that of `examples/midi-engine/main.cpp`, read from its text as the table of lanes is; each of its drums makes a sound that dies away; a voice that is not in the table, and is not the lane's first, still
   sounds unlike the first; a step of 12 at `1/12 octave` doubles the speed, and -12 halves it.
2. In a browser, seen failing: a hat that opens starts another sample at the open hits, at the library's times, and a tuned drum starts at the speed of its step.
3. A voice with no drum of its own is the lane's drum at another speed, a different one for each, so that no two voices of a lane sound alike.
4. Every drum a piece needs is made before its clock is read, voices included.
5. Token `guide`.

## Task 2 — The page shows them, says them and compares them

**Files:** `web/site/src/grid.js`, `web/site/src/style.css`, `web/site/src/same.js`, `web/site/src/exercise.js`, `docs/site-style.md`, `web/site/test/unit.mjs`, `web/site/test/page.mjs`, `web/site/test/anyone.mjs`.

**Produces:** `labelsOf(names)`, the shortest beginnings that tell names apart. `difference` also gives `{ lane, at, what }`, where `what` is `voice` or `step`.

1. Tests, seen failing: closed, pedal and open are `c`, `p` and `o`, and low, low-mid and high are told apart; the row of a lane with voices or steps has a label under each mark, and the text for a screen reader says each hit's voice or step; the
   labels can be read on a phone, in light and in dark, without colour; a drum spec's grid has no element that it did not have.
2. Two pieces that differ only in a voice or a step are not the same, and the verdict says `the sounds of hat are different` or `the tuning of bass is different`. A lane that says nothing of its voices is the same as one whose every hit takes the first.
3. The test that a writer of drums sees nothing new goes on unchanged.
4. Token `guide`.

## Task 3 — A chapter that builds on a spec of another

**Files:** `tools/guide_specs.py`, `web/site/chapters.mjs`, `web/site/test/unit.mjs`, `tools/run_conformance.py`.

**Produces:** the marker `<!-- live: name builds on 01-a-first-rhythm/kick-and-hat -->`, and in `PATHS` the path "One drum, several sounds" with version 4 and whether its chapters build on another.

1. Tests, seen failing: Python and JavaScript read the marker alike; the first spec of a chapter on such a path without it is refused, as is one that names no spec there is; a first spec with one onset more than the named one, once its additions are
   taken out, is refused, and one that differs only in its additions is not.
2. Taking out removes `voices`, `pitch`, `lengths` and `dynamics` from each lane, the statements `voice`, `pitch`, `length`, `dynamic` and `law`, `seed` and `grid`. Onsets are compared for every lane over 64 whole notes, by the Python evaluator.
3. Token `conformance`, then `guide`.

## Task 4 — Chapter 14, one drum, several sounds

**Files:** `docs/guide/14-one-drum-several-sounds.md`, `.github/docs-drift-map.yml`, `web/site/test/page.mjs` where the chapters are counted.

**Consumes:** the marker of task 3, and the sounds and labels of tasks 1 and 2.

1. It starts from a spec of chapter 2 or 3 with a hat. In order: naming the sounds changes nothing that is heard; `where` and `else` open the hat at the end of the bar; `cycle` gives toms their sounds in turn, and the count goes on past the pattern; `pitch`
   tunes a drum by steps, by position and in turn; what a break does to a turn.
2. One example is refused on purpose, a voice that the lane does not name, and the chapter quotes its sentence.
3. An exercise with a hint and a model answer. It ends with a link back to the drum path and on to chapter 15.
4. Each statement of what the library does cites its test. The chapter is mapped in the drift map.
5. Tokens `guide`, `conformance` and `doc-discipline`.

## Task 5 — Chapter 15, the drums of General MIDI, and the slice closed

**Files:** `docs/guide/15-the-drums-of-general-midi.md`, `docs/references.md`, `.github/docs-drift-map.yml`, `docs/plans/guide/evidence/M012-S01.md`, `docs/plans/guide/ledger.md`.

1. The entry for Hass is added first, by the rules of `docs/citing.md`, with every note that the chapter uses compared with the page.
2. The chapter takes the hat, toms, congas and triangle from the map to lanes with voices, plays them, and turns the spec into MIDI with `midi-engine`. What that prints is filled in by `tools/fill_docs.py`: which notes it finds by itself, and `--note` for those
   it does not. It says when an option of a machine is no voice.
3. An exercise with a hint and a model answer.
4. Every token of `.jk/validations.yml` runs. The evidence is written from what they print, the boxes are ticked, and the slice is `done`.
