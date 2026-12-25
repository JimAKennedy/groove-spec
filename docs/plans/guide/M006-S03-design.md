---
class: gated
---

# M006/S03 — design: a page where a spec is live

**Slice:** `M006/S03` in `docs/plans/guide/ledger.md`. S04 and S05 add chapters to what this makes, and S06 publishes it.
**Classification:** architectural. The first web page here, and the form every chapter takes.
**Review:** approved 2026-12-24. See `M006-decisions.md`.

## What a reader sees

A chapter is one column of text. A spec stands where the text is about it:

```
1. A first rhythm                                              [chapters]

A lane is one drum. Its pulse is the smallest step it can play on.

+- spec ------------------------------------------------------+
|  {"schemaVersion": 1,                                       |
|   "ensemble": {"lanes": {"kick": {"pulse": "1/16"}}},       |
|   "statements": [{"play": {"lane": "kick",                  |
|    "pattern": {"euclid": [17, 16]}}}]}                      |
|               ~~~~~~~~~~~~~~~~~~~~                          |
+-------------------------------------------------------------+
|  Line 4, column 16: euclid: more hits than steps            |
+-------------------------------------------------------------+
|  not up to date           < bar >      [play]  120 bpm      |
|  kick  [mute]  |#...|o...|o...|o...|                        |
|  hat   [mute]  |o.o.|o.o.|o.o.|o.o.|                        |
+-------------------------------------------------------------+
|  [reset]                                                    |
+-------------------------------------------------------------+

Try it: give the hat twice as many hits.
[the same box, with]  [check]  [hint]  [answer]
```

- **It checks as they type,** a moment after the last key. A refusal is underlined at its place and written below with the library's
  sentence, line and column; pressing the sentence goes to the place. While a spec is refused, the last grid stays, greyed, and says so.
- **The grid** shows four bars, or as many as fit, with a mark for each hit. An accent is a taller mark and not only a darker one. A line
  follows the playback. Any bar can be gone to, and played from. A piece says which passage it is in. With no meter it counts whole notes.
- **Playing.** One example plays at a time. The tempo can be changed while it plays, from 30 to 300. Muting a lane is heard at once. A valid edit is
  heard from the next moment, without stopping.
- **An exercise** starts from a spec that is not right yet. Checking says that it is right, or which lane differs first and at which bar, without giving the
  answer. The hint and the answer are one press each.
- **The empty page** is the same box, taller, with open and save. What is typed there is kept in this browser, and nowhere else. Edits in a chapter
  are not kept, so that a chapter always opens as it was written.

## A chapter in Markdown

`docs/guide/01-a-first-rhythm.md`, and so on. It is an ordinary gated document that reads well on GitHub, where each box is
just its code block:

| Written | On the page |
|---|---|
| A `json` block after `<!-- live: name -->` | An example. The spec must perform |
| After `<!-- live: name refused -->` | An example that is refused, on purpose |
| After `<!-- exercise: name -->`, then `<details>` for the hint and for the answer | An exercise |
| Any other block | Only text |
| The citation of a test, in a comment | Nothing |

**`tools/guide_specs.py`** takes the specs out of the chapters, and is the only thing that knows this form besides the page's
builder. A test proves that the two find the same. Every spec becomes a case for both comparisons with Python, as those in `examples/` are, and the chapters'
exercises are checked too: the answer sounds like itself written another way, and the start does not sound like the answer.

**What "sounds the same" means:** the same lanes sound, at the same times, at the same accent levels, for the same length. A lane that never sounds counts as absent.
For a piece it is all of the piece. For a loop it is until the last process has finished, and then until every lane, break and accent has come round together. That is worked out from
`piece.performance`. An exercise for which it is too long to compare is refused when the guide is built.

## How it is built

- **`web/site/`:** `build.mjs` turns the chapters into pages with `markdown-it` and bundles the scripts with `esbuild`. The result is a folder of files, which any web
  server can serve from any path. Nothing is loaded from another site, and nothing is sent to one.
- **`web/site/src/`:** `editor` (CodeMirror 6), `grid`, `player`, `drums`, `exercise`, `box` (which joins them), `workspace` (the empty page). `same` and `timeline`, which decide what
  sounds alike and when to schedule, are plain functions, so that Node tests them alone.
- **`player`** asks `hitsBetween` a little ahead of the audio clock, at a steady interval, and gives each hit its exact time on that clock. The library is never
  called inside the audio callback.
- **`drums`** are synthesised, from the lane's name and then its `stratum`, by the rule the example engine uses. The hat is as clear as in the recordings the owner approved.
- **Packages** are pinned by a lock file and installed with `npm ci --ignore-scripts`. All that reaches the page is MIT. The build fails on a licence outside
  a short list, and writes the notices those licences ask for into the site. Dependabot watches them.
- The look: the reader's own light or dark, system fonts, a few colours whose contrast is tested. The text is there without JavaScript.

## Anyone can use it

- Everything works from the keyboard, in the order of the page. Tab leaves the editor after Escape, and the page says so.
- The grid has a text beside each row for a screen reader, such as "kick: beats 1, 2, 3, 4; accent on 1". The refusal is announced.
- On a phone the grid shows one or two bars. Nothing scrolls sideways but the editor.
- With reduced motion asked for, the grid turns a bar at a time and nothing glides.

## How it is proved

**Token `guide`:** `tools/check_guide.py` builds the module and the site, runs the Node tests, serves the site and drives the installed Chrome with `playwright-core`, which
downloads no browser. Each line of the definition of done has a test, and any error on the page's console fails it. The grid's marks and the scheduled sounds' times are compared with
the library. An automatic check for accessibility faults runs on every page; it finds only some, so a keyboard walk through chapter 1 is a test of its own.

CI runs it in a job of its own beside the others. **Not tested:** Firefox and Safari. The page uses nothing that is only in Chrome, and S06 opens it once in Safari.

## Approaches considered

| | For | Against |
|---|---|---|
| **A small builder of our own (chosen)** | A few hundred lines, and the chapter's form is ours | We keep it |
| A documentation framework, such as Astro | Search and navigation ready made | Hundreds of packages for thirteen pages, and its own rules for live parts |
| Markdown turned into HTML by the reader's browser | No build | No text without JavaScript, and the packages go to every reader |

## The order after this

1. S02, S03 and chapter 1. **Then a pause:** the owner opens the page on their own machine, and approves how it looks, how it sounds and how chapter 1 is written. Chapters 2 to 8 follow it.
2. S04 and S05, the chapters, without stopping.
3. S06. **Then a pause** before anything is public: GitHub Pages is turned on and the branch published once, chapter 1 is worked through there, and from then on only `main` publishes.

## Not in it

Sharing by link, samples, MIDI, a graphical editor, search, and other languages, as `vision.md` says. Completion from the schema is not in the page's editor: chapter 8
shows it in the reader's own.
