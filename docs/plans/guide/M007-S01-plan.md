---
class: gated
---

# M007/S01 — Chapters 9 to 11: three whole pieces

**Slice:** M007/S01 in `docs/plans/guide/ledger.md`

**Design:** `docs/plans/guide/M007-design.md`

## Task status

- [x] Task 1 — The test of the tempo, on a busy machine
- [x] Task 2 — A tempo for a box, and a whole piece that is the one in the examples
- [x] Task 3 — Chapter 9, phasing
- [ ] Task 4 — Chapter 10, a club track
- [ ] Task 5 — Chapter 11, polymetric, and the slice closed

## Definition of Done

- [ ] Each chapter makes its approved piece as a composer works: a plan of the sections, one part at a time, listening between, with a mistake made and found on the way
- [ ] Every stage of each piece is a spec that performs, except the mistake, which is refused or sounds as the text says
- [ ] Each can be read without the other two
- [ ] If a piece changed while its chapter was written, the owner has heard it again and approved it
- [ ] The test of a tempo that changes fails for a lost beat and not for a busy machine

## Validation

Tokens `format`, `doc-discipline`, `conformance`, `wasm`, `guide` and `examples`, each as in `.jk/validations.yml`, with `GITHUB_BASE_REF=main` for `doc-discipline`. `references` runs too, since the chapters
cite. Every other token runs once more before the slice is closed.

## Task 1 — The test of the tempo, on a busy machine

**Files:** `web/site/test/browser.mjs`, `web/site/test/sound.mjs`.

**Produces:** in `browser.mjs`, `watchPauses(page)`, which starts to write down each time the page was held up, and `heldUp(page)`, a function `(from, to)` that gives the milliseconds of the
pauses that ended between two times on the audio clock.

1. Take the writing down out of "a lane is muted, and an edit is heard, while it plays" into the two functions. That test goes on as before.
2. "The tempo changes while it plays, and no hit is lost" allows a gap that is longer than the tempo gives only by what `heldUp` says of it. Shorter gaps stay refused.
3. Seen: with the page held up for 300 ms the old test fails and the new one passes. With one hit left out by the player the new one fails.

## Task 2 — A tempo for a box, and a whole piece that is the one in the examples

**Files:** `tools/guide_specs.py`, `web/site/chapters.mjs`, `web/site/src/main.js`, `web/site/test/unit.mjs`, `web/site/test/page.mjs`.

**Produces:** the markers `<!-- live: name tempo 112 -->` and `<!-- live: name piece phasing -->`, which can stand together in that order. Both also go with `exercise` and `answer`, but for `piece`, which goes with `live` alone.

1. Tests, seen failing: `chapterOf` gives a spec its `tempo` and leaves the word out of its name; Python and JavaScript find the same; a box opens with its tempo, and Reset brings it back; a marker with a tempo
   outside 30 to 300, which are those of a box, or a piece that is not in `examples/pieces/`, is refused; a `piece` whose text differs from the file by one letter is refused.
2. Both readers of a marker take the same expression. A fence gets `data-tempo`, and `main.js` hands it to the box as `bpm`.
3. The test in a browser, that a box opens with its tempo and Reset brings it back, needs a chapter that has one. It comes with task 3.

## Task 3 — Chapter 9, phasing

**Files:** `docs/guide/09-a-piece-phasing.md`, `docs/references.md`, `.github/docs-drift-map.yml`.

**Consumes:** the markers of task 2. **The piece:** `examples/pieces/phasing.json`, at tempo 112.

| Stage | What it has |
|---|---|
| `one-bell` | The ride alone, in 12/16 grouped by threes, with the accent on the bar |
| `the-hat-arrives` | The hat on the same pattern, arriving hit by hit: the passage `alone` |
| `apart` | The hat moves 5 pulses over 25 bars, heard with the ride alone |
| `ground-and-toms` | The same with the kick over two bars and the toms that build: the passage `drift` |
| `locked` | Where both patterns meet, by `intersect`, and where neither is, by `complement`: the passage `locked` |
| `home-that-stays` | The mistake: `"offset": 0` over a pattern that is already rotated |
| `home` | The offset 7, and the toms and the kick that thin out |
| `phasing` | The whole piece, `piece phasing` |
| exercise `home-the-short-way` | Bring the hat home backwards, with the offset -5 in place of 7 |

## Task 4 — Chapter 10, a club track

**Files:** `docs/guide/10-a-piece-a-club-track.md`, `.github/docs-drift-map.yml`. **The piece:** `examples/pieces/club.json`, at tempo 126.

| Stage | What it has |
|---|---|
| `four-on-the-floor` | The kick, the clap and both hats |
| `the-groove` | The conga that answers, arriving, and the break of one bar in eight: the passage `groove` |
| `intro` | The same materials, less of them: the passage `intro` |
| `a-roll-that-waits` | The mistake: the snare as `{"residue": [1, [0]]}`, which comes all at once |
| `build` | The snare as `{"euclid": [16, 16]}`: the passage `build` |
| `drop` | Everything, a level louder, with the toms and the crash: the passage `drop` |
| `breakdown` | The drums that carried it are gone: the passage `breakdown` |
| `club` | The whole piece, with `out`, `piece club` |
| exercise `two-bars-of-nothing` | Make the silence before the drop two bars long |

## Task 5 — Chapter 11, polymetric, and the slice closed

**Files:** `docs/guide/11-a-piece-polymetric.md`, `docs/references.md`, `.github/docs-drift-map.yml`. **The piece:** `examples/pieces/polymetric.json`, at tempo 108.

| Stage | What it has |
|---|---|
| `a-timeline` | The clave, and a kick of five pulses against it |
| `three-five-seven` | The hat of three and the toms of seven |
| `gather` | The same, arriving one after another: the passage `gather` |
| `together` | The bell of eleven, and the snare where the kick and the toms meet: the passage `together` |
| `copied-snare refused` | The mistake: the snare's accents copied into 7/8 |
| `seven-eight` | The passage `seven_eight` |
| `polymetric` | The whole piece, with `scatter`, `piece polymetric` |
| exercise `where-they-meet` | A second drum that marks where the kick and the hat meet |

Then, for the slice: read each chapter against the pieces and against the grid that `groovespec show` prints, check each number that the text says, run every token, look at each page on a screen and at the width of a phone. Evidence, boxes, rows, and commit.

## Coverage

| Done when | Task |
|---|---|
| Each chapter makes its piece as a composer works | 3, 4, 5 |
| Every stage performs, except the mistake | 3, 4, 5, held by `conformance` |
| Each can be read alone | 3, 4, 5: none names a stage of another |
| The owner has heard a piece that changed | 2: `piece` holds each to its file, so none can change unseen |
| The test of the tempo | 1 |
