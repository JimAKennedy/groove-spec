---
class: gated
---

# M007 — design: three pieces, your own engine, and the reference pages

**Slices:** M007/S01, M007/S02 and M007/S03 of `docs/plans/guide/ledger.md`

What is said here of the specs and of the release was tried on 2026-12-28.

## S01: chapters 9 to 11

They stay on the drum path. Each has the same shape:

1. **The plan.** What the piece is, its sections and their lengths, in a small table, before any spec.
2. **One section at a time.** Each is a short spec that loops, with only the lanes heard so far, to change and to hear. The text says what to listen for.
3. **A mistake,** as one makes it, shown and then found with the grid, by ear or by what the library says.
4. **The whole piece,** in one box. It is the piece in `examples/pieces/` letter for letter, and a test compares them.
5. **An exercise** on that piece, with a hint and a model answer.

| Chapter | Sections | The mistake |
|---|---|---|
| 9. A piece: phasing | alone 8, drift 28, locked 16, home 12 bars of 12/16 | To bring the hat home, `"offset": 0`, as chapter 7 did. But this section plays the pattern already rotated, so nothing moves. The offset is 7: with the 5 it makes a whole round |
| 10. A piece: a club track | intro 8, groove 16, build 8, drop 16, breakdown 8, out 8 bars of 4/4 | The snare roll is written `{"residue": [1, [0]]}`. That is one hit to the library, so it comes all at once after six bars and does not build |
| 11. A piece: polymetric | gather 16, seven_eight 16, together 20, scatter 12 bars | The snare's accents are copied into the section in 7/8, whose meter has no half. It is refused: `the meter has no level named 'half'` |

- **The pieces do not change,** so there is nothing to approve again by ear. If writing a chapter shows that one must, the work stops for the owner to listen.
- **Tempo.** A marker may say one, as `<!-- live: drift tempo 112 -->`, and the box opens with it: 112, 126 and 108, those the pieces were approved at. The
  language still has none.
- **What is said of others' music** is cited from `docs/references.md`, and nothing is said that is not in a work listed there.

## S02: chapters 12 and 13

**A second path, "Your own engine",** follows "Drums" in the list. Its first line says who it is for, a programmer who knows what a spec is. Chapter 12 needs C++ and chapter 13 JavaScript or Python.

**The text moves, and is not written twice.** Today `docs/library.md` and `docs/javascript.md` say most of what these chapters are to say.

| | Now | After |
|---|---|---|
| Drums alone: build, declare, read, refuse, play ahead, play live | `docs/library.md` | Chapter 12, on the site |
| Voices, tuning, lanes that change, chance | `docs/library.md` | Stays there |
| The module, playing, marking a mistake | `docs/javascript.md` | Chapter 13, with Python |
| The tables of every name | Both | Made by S03 |

Both files stay at their addresses, and say where the rest went. `docs/javascript.md` keeps how the module is built and what it promises.

- **Chapter 12** follows `drums.cpp`. It has a table of which calls are safe in an audio callback: `heard`, `hitAt` and `sounds` are, `perform` and `hitsOf` are not. A test
  counts the memory that `drums.cpp` allocates while it plays live, which must be none. It ends with what to do next: more voices, and the conformance cases.
- **Chapter 13** has excerpts from `web/test/example.mjs`, and from a small Python program that is new and that the token `conformance` runs. It says what the Python
  evaluator leaves out: a sentence for each refusal, and speed.

**The release.** Chapter 12 tells a reader to fetch a release of the library. The newest is `v4.0.0`, of before language versions 5 to 7. `drums.cpp` builds against it, and `engine.cpp`,
which `docs/library.md` shows, does not. So that page is wrong today for anyone who follows it.

## S03: the reference pages

Four pages in `docs/reference/`, of the class `generated`, on the site under "Reference" and on GitHub:

| Page | Made from |
|---|---|
| The C++ interface | The headers: each declaration, with the comment above it. A mention of a design section becomes a link |
| The JavaScript interface | `web/groovespec.mjs`, in the same way |
| Refusals | One small spec for each kind of refusal, and what `groovespec check` says of it. On the site they are live, so a reader can mend them |
| What a declaration can say | Each member with its versions, what leaving it out means, a spec that needs it and the sentence of the refusal without it |

- **The maker** is one Python script with no new dependency. Doxygen would be a large tool for four pages.
- **`generated-freshness`** makes each again and compares. `check_documented.py` then looks for each public name on these pages, and a test finds a kind of refusal or
  a member of a declaration that has no example.
- A comment in a header that does not read well on a page is mended in the header.
- The ledger says that S03 lands in `docs/guide/`. These are not chapters and are on no path, so they get a folder of their own.

## Ways not taken

| Way | Why not |
|---|---|
| Each section of a piece shown as a change to the last, not as a whole spec | A change alone cannot be played or checked |
| Chapters 12 and 13 short, linking to today's pages for the rest | The reader would leave the site at the point the chapter is about |
| Both the chapters and today's pages in full | Two texts on one thing, and one of them goes stale |

## Order

S01, S02, S03. Each is planned when the one before it is done, except S01, planned at once.
