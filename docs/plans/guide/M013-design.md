---
class: gated
---

# M013 — design: a spec as a page

`groovespec page SPEC` writes one HTML file on standard output. It lays out a groove spec to be read, printed or sent. This design covers both slices of M013 in `docs/plans/guide/ledger.md`,
approved by the owner on 2026-12-27 with mock-ups of three pieces. S01 makes the command and every section but Passages and Named patterns, and S02 makes those.

## The command

- `groovespec page SPEC [--seed N]`, with `SPEC` a file or `-`. `--seed` does what it does for `show`.
- Exit codes and refusals are as `show` has them: a refused spec writes nothing on standard output, and its sentences go to standard error.
- It is C++ beside `show`, in `tools/groovespec/page.cpp`. It reads the parsed `Document` for the rules and the `Performance` for the hits. The library does not change.

## The file

- One HTML document, with its style inside it. It has no script, link, image, font or address of any kind, and says so to the browser with a content security policy that allows inline style alone.
- Everything a spec can hold as text, which is titles, comments, and names of lanes, passages, patterns, voices and levels, is escaped wherever it stands.
- It follows the reader's light or dark setting, folds to one column on a narrow screen, and prints black on white.
- Nothing is told by colour alone.

## The sections, in order

1. **Heading.** The title, or the file's name without one. Below it the meter, the number of entries, the length, the seed where there is one, and the comment.
2. **Parts.** A row for each lane, and a column for each thing that some lane has: pulse, sounds, pitch, lengths, loudness, register, comment.
3. **Arrangement.** A strip with a block for each entry, as wide as the entry is long, and below it a table of each entry's number, passage, start and length. A spec without an arrangement has a sentence in its place: it goes round for ever.
4. **Density.** Only where there is a `grid`. A row for each lane of it and a column for each entry. A cell gives its chance in figures, `none` for `0/1` and `all` for `1/1`, and is filled to that height, with a slope where it moves. `null` is `as written`. A sentence
   says what `again` says. On paper, a table with more entries than fit across is in pieces, one under another.
5. **Passages.** For each, its name, comment and own meter, then its lanes. A spec with statements has one such block, called "What it plays".
6. **Named patterns.** Each name with its rule.

Bars are counted as `show` counts them, and a part of a piece without a meter is counted in whole notes.

## A rule in words

A rule is written in words, on the lane it concerns. Every key of a statement has its words, and a pattern inside a pattern stands in brackets.

| In the spec | On the page |
|---|---|
| `{"euclid": [5, 16]}` | 5 in 16, spread evenly |
| `{"residue": [8, [3, 4]]}` | counts 3 and 4 of every 8 |
| `{"residue": [1, [0]]}` | every pulse, for what a lane plays; every count, anywhere else |
| `{"fixed": [0, 6, 10], "steps": 16}` | 0, 6, 10 of 16 steps |
| `{"cells": [3, 3, 2]}` | cells of 3 + 3 + 2 |
| `{"union": [{"ref": "a"}, {"residue": [5, [1]]}]}` | *a* or (count 1 of every 5) |
| `{"moduli": [{"ref": "a"}, {"8": 7}]}` | *a* with 7 in place of 8 |
| a `then` at 4 | from bar 5: … |
| a law with `keep`, `to` and `span` | Chance 1/16 moving to 1/1 over bars 1 to 6 |

## The hits

- Each lane is a drawing of eight bars to a row. The lanes of a passage stand under one another on one scale, and the rule is beside the first row.
- A solid mark is a hit that sounds. A hollow one is a hit of the lane's pattern that is silent there, through chance, a break, or a lane that fills in or thins out.
- A lane without pitch has upright marks, taller for a louder or an accented hit, and a row for each sound where it has several. A lane with pitch has bars as long as the notes, placed by step, thicker for louder.
- **Which playings are drawn**, as the owner chose: every playing of a passage that differs from those before it, once, under the numbers of the entries that sound like it. A shorter entry that sounds as a longer one begins is counted with it.
- Rows in a row that are the same are drawn once, with how many times they come, as `show` does.
- A passage that no entry plays is drawn as its first playing would be, for its period, up to 16 bars.
- A page visits at most 65,536 pulses, shared out from the first passage on. Where it stops, it says which bars it leaves out and that `show --bars` has them.

## How it is tested

- Every case that performs makes a page, and the page is read back: the lanes, entries and cells against the spec, and every mark drawn against `heard`. Marks have whole-number coordinates, so nothing is rounded.
- Every key that the schema allows in a lane, a statement, a pattern and a cell has a spec whose page is searched for its words. A key with no such spec fails the test, so a new one cannot be forgotten.
- A spec with markup in every text it may hold gives a page with no element of the spec's making.
- In the browser, with no network: nothing is requested or logged, nothing is wider than a narrow screen, both colour schemes pass the contrast that the guide asks of itself, and a lane is not cut in two when printed.

## Not in it

Playing, editing, and a version inside the guide, as the ledger says.
