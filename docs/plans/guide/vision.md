---
class: gated
---

# A guide to groove specs — design

Status: current (2026-12-28). The owner approved it on 2026-12-24.

**Input document for `/jk:assess`.** It says what is to be built, for whom and why. The
assessment turns it into a ledger, and this document is not a plan.

## Why

The repository defines a language and proves two evaluators right, and teaches neither.
`docs/language-design.md` is written for someone building an evaluator. The README walks
through one example of each construct and stops before a whole piece. Nothing explains the
library to someone who wants to use it.

**Who it is for.** First the owner of this repository, who wants to write music with it. Then
anyone else who finds it: a drummer or producer comfortable editing a text file, and a
programmer with an engine of their own. Neither is assumed to know Poly.

**What a reader can do at the end:**

1. Write a complex arrangement that evolves: several passages, with parts that build, thin
   out, break off and shift against each other.
2. Prove that it is valid, understand any refusal, and know whether a given engine could
   play it.
3. Read the library's interface, and take working code from the guide into an engine other
   than Poly.

**What would make it a failure:** examples that do not run, a page that looks finished and
says something no longer true, or a guide that covers each construct and never shows how to
make a piece of them.

## What exists, measured on 2026-12-24 at `v3.0.0`

| Piece | State |
|---|---|
| Reference | `docs/language-design.md`, complete |
| Introduction | README, twelve documents, each run by both evaluators |
| Checking a spec | A `python3 -c` line in the README. It gives a refusal's kind and location and no sentence. The C++ library does give one, as `Refusal::reason`, and nothing prints it |
| Checking against an engine's limits | Possible in both evaluators, through code only |
| Using the library | `tests/consumer/`, which proves that it links |
| Running in a browser | The library and its tests compile to WebAssembly in CI. There is no JavaScript interface, and nothing writes a result as JSON from C++ |
| Drift checks | Document classes, ledger and the drift map are on. Claims tied to tests, generated pages, and code excerpts are off, for want of configuration. The README is outside all of them, and says that Poly "will be" the first engine |

## What is built

### 1. `groovespec`, a command

A C++ program on the public library, built by this repository's CMake when it is the top
project. It is the way to check a spec, and the guide teaches it.

| Command | What it does |
|---|---|
| `groovespec check my.json` | Says it is valid, or prints each refusal as file, line, column, and the library's sentence |
| `groovespec check my.json --engine caps.json` | The same, against an engine's declaration. A capability a statement lacks is placed at that statement, and one the whole document lacks, such as too many lanes, at what it counts |
| `groovespec needs my.json` | What an engine must have to play it: operators, lanes, pulses, longest period, accents and their levels, processes, arrangement, passages and entries, written as a declaration |
| `groovespec show my.json --bars 1-16` | A grid of what sounds, lane by lane and bar by bar, with accents |
| `groovespec json my.json` | The result as JSON, in the form `perform` gives in Python, with a refusal's place and sentence added |

It reads standard input for `-`. It exits 0 when the spec is valid, 1 when it is refused and 2
when it was used wrongly, so that a script or a commit hook can use it.

**Checked by:** `groovespec json` gives the same as the Python evaluator for every conformance
case, leaving out the places and sentences that only the library gives. `needs` is right when
an engine that declares exactly that passes `check`, and one with any item removed or any
number above 1 lowered does not, over every case that performs.

**What a bar is.** The command, the example and the page count alike:

- Bars are those of the meter in force, numbered from 1.
- In an arrangement each entry counts its own bars, as the language does, and is named with them:
  "entry 3, B, bar 2 of 4". A range such as `1-16` counts through the whole piece. A bar that an
  entry cuts short is a bar.
- Without a meter there are no bars, and nothing supposes 4/4. Lengths are then counted in whole notes,
  and are called that. The guide has a meter from its first example, as one line to be explained later.

### 2. The example engine: a spec becomes a MIDI file

`examples/midi-engine/`: a separate CMake project that uses the library as another
project would, through `groovespec::groovespec_json` alone.

```
midi-engine piece.json piece.mid --bpm 120 --bars 32 --note kick=36 --note toms=45
```

- The language has no tempo and names no sounds, so both are options, with defaults: 120, and a
  General MIDI drum guessed from the lane's name or else its `stratum`.
- `--bars` is how much of a document that loops to write. An arrangement has its own length.
- An accent level becomes a velocity.
- It states what it can play as a declaration, and refuses the rest with the library's reasons.
- It holds both ways an engine can play: **ahead of time**, listing an entry's hits with
  `hitsOf`, and **live**, asking `heard` pulse by pulse as an audio callback would, with
  no allocation. A test proves that the two give the same hits.

It is short enough to read in one sitting, since reading it is its purpose. Every C++ excerpt in the
guide comes from it.

### 3. The browser guide

A static website, with no server and no account, made from Markdown chapters in
`docs/guide/` that also read well on GitHub. Beside the text, each example is live:

```
6. Building up                          [bar 5 of 16]  > play
+- your spec -------------+  +- what plays ----------------+
| {"process": {           |  | kick  x...x...x...x...      |
|   "type": "construction"|  | toms  x...x...........      |
|   "span": [0, 8] }}     |  | valid    needs: 16 steps    |
+-------------------------+  +-----------------------------+
Try it: make the toms arrive over 4 bars instead.   [check]
```

- **It checks as you type,** using the library itself in WebAssembly, and marks a refusal at its place
  in the text, as the command does, with the library's sentence.
- **It shows what plays:** a grid that follows the playback, with accents, from any bar.
- **It makes a sound:** a few drums synthesised in the browser, a tempo control, and mute per lane.
- **It has exercises.** A chapter ends with one or more. An answer is right when it sounds the same as
  the model answer, however it is written. A hint and the model answer are one press away.
- **An empty page** with the same editor is there for the reader's own work, which can be
  opened from and saved to a file. What was typed is kept in the browser and sent nowhere.
- It works with the keyboard alone, on a phone, and never tells anything by colour alone.

**Chapters**, each building on the last:

| | Chapter | At its end the reader can |
|---|---|---|
| 1 | A first rhythm | write lanes, pulses and an even pattern |
| 2 | Patterns from parts | combine, rotate, name and invert patterns |
| 3 | Accents and meter | make a groove lean, in any time signature |
| 4 | Passages | put sections in order, in different meters |
| 5 | Breaks | leave space on a cycle |
| 6 | Building and thinning | bring a part in and take it away |
| 7 | Shifting | move one part against another, and predict what processes do together |
| 8 | Is it right? | use the command, read refusals, get completion from the schema in an editor, and check a spec against an engine |
| 9 | **A piece: phasing** | write two cymbal parts that drift apart and lock again over toms that build, in the spirit of Reich's phase pieces ([Cole, 2010](../../references.md#ref-cole-2010)) |
| 10 | **A piece: a club track** | write kick, hats and percussion that build, drop out before a change and return |
| 11 | **A piece: polymetric** | write parts of different lengths over a steady timeline, with sections in different meters |
| 12 | Your own engine | follow the example engine: read, refuse, declare, play ahead, play live |
| 13 | From JavaScript and Python | call the browser interface and the Python evaluator |

Chapters 9 to 11 are what the others are for. Each makes one piece of about 64 bars as a composer
works: a plan of the sections, one part at a time, listening between changes, with a mistake made and
found on the way. Each can be read without the other two. Between them they use every construct
that chapters 1 to 7 teach, and each leans on a different part: chapter 9 on shifts and builds, 10 on breaks,
builds and accents, 11 on patterns, meter and passages.

**The owner listens first.** The three specs are drafted before their chapters are written, and each
is heard, as a MIDI file from the example engine, and approved by the owner of the repository. A test can prove a
piece valid and not that it is worth writing.

**Reference pages**, generated: the C++ interface from the headers' own comments, the JavaScript
interface, the command's options, every kind of refusal with an example that causes it, and what a
declaration can say.

### 4. The JavaScript interface

What the guide itself runs on: a small module around the WebAssembly library that performs a text,
with or without a declaration, and answers which hits sound between two times. It is
documented and tested, since a web engine would start from it. It is versioned with the library and not
published to a package registry.

## Keeping it true

The rule: **nothing in the guide is trusted because someone wrote it carefully.**

| What could go stale | What fails |
|---|---|
| A spec in a chapter, its result, an exercise or its answer | A test: every one runs in both evaluators, each model answer is accepted, and each exercise's starting text is not |
| A C++, JavaScript or shell excerpt | `generated-freshness`: excerpts are copied from marked regions of code that CI compiles and runs, output from running the command. The CI job and the local token that run jk-standards build the command first |
| A reference page | `generated-freshness`: made again and compared |
| A sentence about behaviour | `behavioral-claims`: it cites a named test, which must exist. The page hides the citation |
| A public function or option that no page covers | A test over the headers and the command's options |
| A chapter when what it teaches changes | `doc-drift`: each chapter is mapped to the sources it is about. A change there must touch the chapter, or a commit must name that chapter and say why it is unaffected |
| A new page nobody registered | `doc-completeness` |
| A count, such as how many cases there are | `count-drift` refuses one written in a chapter's prose |
| The page itself | A test in a real browser: every chapter loads, every model answer passes, and nothing is logged as an error |

**This needs a change to jk-standards first.** Today one `Docs-Not-Affected` line excuses every document
a change affects, so a reason written for the language design would excuse all the chapters. It
is to gain a way for the line to name the document it excuses, and a setting that requires it, off
unless a repository turns it on. That is made and released in the jk-standards repository. The
chapters wait for it, and the command and the example engine do not.

The README comes under the same map. Its sentence about Poly is brought up to date with what Poly then plays.

## Approaches considered

| | For | Against |
|---|---|---|
| **Browser guide (chosen)** | The reader sees and hears a change as they make it, which evolving arrangements need | The most to build, and a JavaScript interface to keep |
| Terminal guide | The least to build and keep | Nothing is seen or heard while writing |
| Python notebook | Quick, step by step | Needs Jupyter, and never touches the library an engine would use |

## Limits on the work

- **Not in it:** a graphical editor, accounts, sharing by link, samples, MIDI from the page, packages
  for npm or PyPI, translations, and anything the language reserves. No change to the language: a flaw
  found by writing the guide is recorded and decided separately.
- **Licence.** Everything is Apache-2.0. Poly's web preview is not copied or consulted.
- **The library stays as it is:** no new dependency, and no command, page or example is built by a
  project that includes it.
- **CI stays quick:** the guide adds jobs that run beside the others.

## Order

Three milestones, each useful alone. The ledger beside this file has them in full.

1. **Anyone can check a spec, and hear it.** The command, the example engine, the README, and the
   drift checks switched on for them. It ends with the drafts of the three pieces, to listen to.
2. **Anyone can learn the language.** The JavaScript interface, the page, chapters 1 to 8, and
   publication. Its chapters start once jk-standards has the change above.
3. **Anyone can write a piece, or build an engine.** Chapters 9 to 13 and the reference pages.

## Left to the builder

The look of the page, the Markdown renderer and the editor component (Apache-compatible, and
served from the site itself), how citations are hidden, how the drums are synthesised, and the
wording of everything.

## Decided by the owner, 2026-12-24

- The guide runs in a browser.
- It makes three pieces, a chapter each, rather than one.
- An excuse for an unchanged document names the document, by a change to jk-standards.
- It is public, on GitHub Pages, published from `main` once its tests pass. Pages is turned on when
  the guide is ready.

## Calls made here, not asked

- The command is C++ and not Python, because only the library explains a refusal in a sentence. The
  Python evaluator remains the way to check a spec with nothing to compile.
- The guide describes `main`. It says which release that is, or "`v3.0.0` and later changes", from the
  git tags, so the library needs no version number of its own.
