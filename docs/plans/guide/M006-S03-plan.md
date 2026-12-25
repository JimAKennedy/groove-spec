---
class: gated
---

# M006/S03 — plan: a page where a spec is live

**Slice:** `M006/S03` in `docs/plans/guide/ledger.md`
**Design:** `M006-S03-design.md`. Where this plan and the design differ, stop and ask.

## Task status

- [x] Task 1 — Chapter 1 is written, and its specs are run by both evaluators
- [x] Task 2 — The chapters become a site
- [x] Task 3 — A spec is edited, checked and shown
- [x] Task 4 — It is heard
- [x] Task 5 — Exercises, and the empty page
- [x] Task 6 — Anyone can use it, and CI tests it
- [x] Task 7 — Every chapter is on a path, and the drum path stays about drums

## Definition of Done

- [x] Chapter 1 works from end to end: its text reads well on GitHub, and on the page its specs can be changed, checked as they are typed, seen on a grid and heard
- [x] A refusal is marked at its place in the text, with the library's sentence
- [x] The grid follows the playback from any bar; tempo can be changed and a lane muted
- [x] An exercise accepts any answer that sounds the same as the model answer, refuses its own starting text, and can show a hint and the answer
- [x] The empty page opens and saves a file, keeps what was typed in the browser and sends it nowhere
- [x] It works with the keyboard alone and on a phone-sized screen, and tells nothing by colour alone
- [x] A test in a real browser covers each of these, and fails when the page logs an error
- [x] Every spec, exercise and model answer in a chapter is run by both evaluators
- [x] Every chapter is on a path and says which at its start, and the drum path says that a reader who writes drums needs nothing else
- [x] A spec, exercise or answer on the drum path that uses anything from after version 3 fails the build, seen by making it
- [x] With a drum spec the page shows no control for a seed, a voice or a pitch, and a browser test holds it to that

## Validation

| Token | Command |
|---|---|
| `format`, `doc-discipline`, `conformance`, `wasm` | as `.jk/validations.yml` has them |
| `guide` | `python3 tools/check_guide.py`, which task 2 creates |

Python tokens run with `.venv` active; `wasm` and `guide` need Emscripten on the path, and `guide` needs npm and Chrome. Every commit carries `Plan:` and
`Slice:` trailers, and `Rows:` where a task closes one. Evidence goes in `evidence/M006-S03.md`, which task 1 creates and registers.
Each task starts with tests that are seen failing, and ends with one or more faults made on purpose, seen refused, and undone.

## Task 1 — Chapter 1 is written, and its specs are run by both evaluators

**Files:** create `docs/guide/01-a-first-rhythm.md`, `tools/guide_specs.py`; change `tools/run_conformance.py` (`example_cases`), `.github/docs-drift-map.yml`.
**Produces:** the form of a chapter, and `guide_specs.specs()`, which gives `{chapter, name, kind, text}` with `kind` one of `live`, `refused`, `exercise` and `answer`. **Closes:** GG26.

1. The form, as the design has it. The answer is a `json` block after `<!-- answer: name -->`, inside the second `<details>`. `guide_specs.py` refuses: a marker with no `json` block after it; a
   name used twice in a chapter; an exercise with no answer or an answer with no exercise; a `json` block with no marker that is a whole spec. As a program it prints what it finds as JSON.
2. `example_cases()` adds every one, so that `compare_command.py`, `compare_web.py` and `check_midi.py` all run them. `run_conformance.py` calls its `faults`, which says
   whether each `live`, `exercise` and `answer` performs and each `refused` is refused, by Python.
3. The chapter: what a spec is, lanes and pulses, `euclid`, two lanes of different pulses, a refusal read on purpose, and an exercise. Claims cite tests. It is mapped in the drift map to
   the schema and to `include/groovespec/pattern.h`.

## Task 2 — The chapters become a site

**Files:** create `web/site/package.json`, its lock file, `web/site/build.mjs`, `web/site/chapters.mjs`, `web/site/src/style.css`, `web/site/test/unit.mjs`,
`web/site/test/page.mjs`, `tools/check_guide.py`; change `.gitignore`, `.github/dependabot.yml`.
**Uses:** the form of task 1. **Produces:** `chapterOf(markdown)`, giving `{ title, html, specs }`; a site in `build-guide/site`; the token `guide`.

1. `node web/site/build.mjs <module folder> <site folder>`. A page for each chapter, an index, the notices, `main.js` and `style.css`. The two files of the module are copied and not bundled. The page's
   content security policy allows no connection to anywhere, so that it cannot send what is typed.
2. A link to another chapter becomes a link to its page, and one to another file of the repository a link to it on GitHub. A link to a file that does not exist fails the build. Citations are left out of the page.
3. The licences of the packages that reach the page must be MIT, ISC, BSD or Apache-2.0, and their notices are written into the site; the others may also be MPL-2.0, PSF or 0BSD.
4. `check_guide.py`: builds the module in a folder of its own, `npm ci --ignore-scripts` when the lock file has changed, the Node tests, the site, and the tests in Chrome.
5. Tests: `chapterOf` finds the specs `guide_specs.py` finds; a missing link and a refused licence fail; in Chrome the chapter's text is there with JavaScript turned off, and the console has no error.

## Task 3 — A spec is edited, checked and shown

**Files:** create in `web/site/src/`: `main.js`, `box.js`, `editor.js`, `grid.js`, `timeline.js`. **Produces:** `openBox(element, options)`, `Timeline`. **Closes:** GG20, GG21.

1. `timeline.js`: `new Timeline(piece)` with `bars` (a number, or `Infinity`), `bar(i)` giving `{ start, end, passage, inEntry, ofEntry, beats }`, and `barAt(time)`. Whole notes stand for bars where there is no meter. Node tests over a loop, the
   three pieces, a piece whose entry ends inside a bar, and one with a passage without a meter.
2. `editor.js`: CodeMirror with JSON colours. `placeOf(text, line, column)` gives the first and last index of the value refused. Tab always leaves the editor.
3. `box.js`: performs the text a quarter of a second after the last key, closes the piece before, marks and lists refusals, and keeps the last grid, marked as out of date.
4. `grid.js`: as the design has it, with a sentence for each lane for a screen reader.
5. In Chrome: typing a mistake marks the right characters and gives the sentence the command gives; putting it right clears it; reset; the marks drawn for every bar of a piece equal `hitsBetween`.

## Task 4 — It is heard

**Files:** create in `web/site/src/`: `player.js`, `drums.js`, `clock.js`; change `box.js`. **Closes:** GG22.

1. `clock.js`: the time on the audio clock of a place in the piece, through changes of tempo. Node tests.
2. `drums.js`: each drum worked out once into an `AudioBuffer`, chosen by the names and strata of `guessNote` in the example engine; a test compares the two lists.
3. `player.js`: one box at a time, a lane's own gain for mute, a new piece taken from the next block on.
4. In Chrome, with every `start` of a sound recorded: the times are those of the library to within a thousandth of a second, from the start and from a bar in the middle, through a change of tempo; a muted lane's gain is 0; an edit is heard; a piece
   stops at its end; starting one box stops another; the grid shows the bar that sounds.

## Task 5 — Exercises, and the empty page

**Files:** create in `web/site/src/`: `same.js`, `exercise.js`, `workspace.js`. **Closes:** GG23, GG24.

1. `same.js`: `difference(a, b)` between two pieces, `null` or `{ lane, at }` or `{ length }`, by the design's rule. Node tests over a pattern written two ways, an accent level, a lane that is silent, a construction that ends later, a break, and lengths. And
   over every exercise: its answer is right, and its start is not.
2. The page of an exercise says right, or which lane differs first and at which bar, or that the spec must be put right first.
3. `workspace.html`: open, save, and what was typed kept in this browser. It works, and says so, where the browser keeps nothing.
4. In Chrome: the answer written another way is accepted, the start refused; a file opened and saved comes back the same; a reload keeps the text; no request leaves the page's own address.

## Task 6 — Anyone can use it, and CI tests it

**Files:** change `web/site/src/`, `web/site/test/page.mjs`, `.github/workflows/ci.yml`, `docs/plans/guide/M006-decisions.md`. **Closes:** GG25, GG27.

1. In Chrome: chapter 1 worked through with the keyboard alone, to a right answer; `axe-core` finds no fault, in light and in dark; at 360 pixels nothing scrolls sideways but the editor; hits and accents differ in shape; with reduced motion
   nothing glides.
2. A job `guide` in CI, needed by `ci-complete`.
3. Evidence, the definition of done, the slice closed. **Pause:** the owner opens the page, and approves how it looks, how it sounds and how chapter 1 is written.

## Task 7 — Every chapter is on a path, and the drum path stays about drums

Added on 2026-12-25, when `docs/plans/voices-and-chance/vision.md` had given the slice GG44 and GG45. Eight chapters existed by then.

**Files:** change `tools/guide_specs.py`, `web/site/chapters.mjs`, `web/site/build.mjs`, `web/site/test/unit.mjs`, `web/site/test/page.mjs`, every chapter. **Closes:** GG44, GG45.

1. The line after a chapter's title says its path and what the path says of itself. `guide_specs.py` has the paths, and refuses a chapter with none, an unknown one or other words. The first page lists chapters by path.
2. It has the newest version each path may use, 3 for drums, and refuses any spec that states a later one. A later key in a spec of version 3 is refused by the library, so a test sees that no example is refused
   for that reason on purpose.
3. In Chrome, every control on each drum chapter and on the empty page with each example piece is one of a list, so that a new one has to be added to it.
4. Faults: a chapter with no path, an unknown one, a later version in a refused example and in an answer, a later key in version 3, a control for a seed in a chapter, one for a voice on the empty page.

## Coverage

| Definition of done | Task |
|---|---|
| Chapter 1 from end to end | 1 to 5 |
| A refusal marked at its place | 3 |
| The grid follows; tempo; mute | 3, 4 |
| Exercises | 5 |
| The empty page | 5 |
| Keyboard, phone, colour | 6 |
| A real browser, and no errors | 2 on, every task |
| Both evaluators run every spec | 1 |
| Paths, and a drum path about drums alone | 7 |
