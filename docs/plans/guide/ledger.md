---
class: gated
---

# A guide to groove specs — delivery ledger

Status: current (2026-12-29)

**Source:** docs/plans/guide/vision.md

Assessed on 2026-12-24 at `v3.0.0`. The source is the design, approved that day; this file is
the plan of record. The milestones continue the numbers of `docs/plans/language-v1/ledger.md`,
since commits name their slice by ID and a second M001 would be taken for the first. Rows are `GG`
for the same reason.

## Reconciliation

The source holds 30 items. **One is satisfied:** every document under `docs/` must be in the
drift map, so a new page cannot go unregistered (`doc-completeness`). **Four are partly
satisfied:**

- A spec can be checked against an engine's declaration, through code only.
- The library compiles to WebAssembly and passes its tests there, and has no JavaScript interface.
- Both evaluators run every document in the README, and no other page's.
- The README introduces each construct, and is out of date about Poly.

None is contradicted: a review of the design against the repository found six statements that
were, and they were corrected before it was approved. The other 25 are outstanding.

The design proposed two milestones. The second was too large to review on one branch, so it is
M006 and M007 here, by agreement, and the guide is published at the end of M006.

**Changed on 2026-12-25** for `docs/plans/voices-and-chance/vision.md`, which adds steps to the language beyond drums.
The guide gains paths, and its chapters 1 to 11 are the path for drums. M006/S03 makes the paths and the tests that keep
that one to drums, before a second chapter exists. M012 holds the later paths. M008 to M011 are
in `docs/plans/voices-and-chance/ledger.md`.

**Changed on 2026-12-27:** M013 is new, a command that writes a spec as a web page. The owner asked for it, and it is not in the source.
It comes next, so it stands before M007.

**Changed on 2026-12-28:** M014 is new, the notice on the site and the audit of everything cited. The owner asked for it, and it is not
in the source. It stands before M007. M007/S01 and M012/S03 now depend on it, since their chapters cite published work.

**Also on 2026-12-28:** M015 is new, the move of the site to Astro and Starlight with the look of Poly's guide. The owner asked for it, and it is not in
the source. It stands before M007. M007/S01, M007/S02 and M012/S01 now depend on its first slice, since it changes how a chapter becomes a page.

## Milestone M005 — Anyone can check a spec, and hear it

**Vision:** A person with a spec in a file can find out whether it is right, what it plays, what an
engine needs to play it, and how it sounds, without writing any code.
**Branch:** milestone/M005-check-and-hear
**Status:** done
**Demo:** A spec with a mistake is refused with a sentence and a place; corrected, it is shown bar by
bar, and becomes a MIDI file that plays in a DAW.

**Why the slices run in this order.** S02 and S03 depend on S01, which starts the command, its build
and the way a refusal is placed and explained. S04 depends on S02 and S03 because it documents
what they make. S05 depends on S03 because the pieces are heard through the example engine. S05 does not
wait for S04.

### Slice M005/S01 — A command explains a spec

**Validation:** format, doc-discipline, unit, asan, gcc, conformance
**Evidence:** evidence/M005-S01.md
**Plan:** M005-S01-plan.md
**Status:** done

**Definition of Done**

- [x] `groovespec check` says that a spec is valid, or gives each refusal's file, line, column and sentence
- [x] A refusal against an engine's declaration has a place too: the statement that needs the capability, or for one the whole document needs, what it counts
- [x] `groovespec json` gives what the Python evaluator gives for every conformance case, leaving out the places and sentences only the library has
- [x] It reads a file or standard input, and exits 0 for a valid spec, 1 for a refused one and 2 for wrong use
- [x] A project that includes the library does not build the command, and the library gains no dependency

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG01 | A spec is checked from the command line, and a refusal is explained in a sentence at its place (source, part 1) | `tools/` | Token `unit` over a document of each kind of refusal | `done` |
| GG02 | It is checked against an engine's declaration. Partly there: both evaluators do it, from code | `tools/` | Token `unit` over the capability cases | `done` |
| GG03 | A result is written as JSON, from C++ | `tools/` | Token `conformance`, the command's output compared with Python's over every case | `done` |
| GG04 | Scripts and hooks can use it: standard input and exit codes | `tools/` | Token `unit` over the command's exit codes | `done` |

### Slice M005/S02 — A command shows what plays, and what it needs

**Depends:** M005/S01
**Validation:** format, doc-discipline, unit, asan, gcc, conformance
**Evidence:** evidence/M005-S02.md
**Plan:** M005-S02-plan.md
**Status:** done

**Definition of Done**

- [x] `groovespec show` gives a grid of what sounds for any range of bars, with accents, and it agrees with `heard` at every pulse of every conformance case that performs
- [x] Bars are those of the meter in force, an entry's bars are counted from its own start and named with it, and a bar cut short is a bar
- [x] Without a meter, lengths are given in whole notes and called that; nothing supposes 4/4
- [x] `groovespec needs` writes a declaration. An engine that declares it passes the check, and one with any item removed, or any number above 1 lowered, does not, over every case that performs

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG05 | What sounds is shown lane by lane and bar by bar | `tools/` | Token `unit` over every case that performs | `done` |
| GG06 | Bars are counted in one stated way, with a meter, without one, and across entries | `tools/` | Token `unit` over specs with no meter, two meters and an entry cut short | `done` |
| GG07 | What an engine must have to play a spec is written as a declaration | `tools/` | Token `unit` over every case that performs, each item removed in turn | `done` |

### Slice M005/S03 — An example engine writes a MIDI file

**Depends:** M005/S01
**Validation:** format, doc-discipline, examples
**Evidence:** evidence/M005-S03.md
**Plan:** M005-S03-plan.md
**Status:** done

**Definition of Done**

- [x] `midi-engine piece.json piece.mid` writes a file whose notes fall at the times the library gives, to the nearest tick, over every conformance case it declares it can play
- [x] Tempo, the number of bars of a spec that loops, and each lane's note are options with stated defaults; an accent level becomes a velocity
- [x] It states what it can play as a declaration, and refuses the rest with the library's sentences
- [x] Played ahead with `hitsOf` and played live with `heard`, a spec gives the same hits, and the live path allocates nothing
- [x] It is a project of its own that uses only the library's public headers, and CI builds it on Linux, macOS and Windows

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG08 | A spec becomes a MIDI file, with the choices the language leaves open as options (source, part 2) | `examples/midi-engine/` | Token `examples`, the file read back and compared with the library's times | `done` |
| GG09 | It shows both ways an engine can play, ahead and live | `examples/midi-engine/` | Token `examples`, the two compared over the conformance cases, with allocations counted | `done` |
| GG10 | It declares what it can play and refuses the rest | `examples/midi-engine/` | Token `examples` over specs beyond its declaration | `done` |

### Slice M005/S04 — The documents of the new tools cannot drift

**Depends:** M005/S02, M005/S03
**Validation:** format, doc-discipline, conformance, examples
**Evidence:** evidence/M005-S04.md
**Plan:** M005-S04-plan.md
**Status:** done

**Definition of Done**

- [x] The README teaches the command in place of the `python3 -c` line, and says of Poly only what Poly then does
- [x] The command's reference and every code excerpt are made from the code and the running command, and the build fails when the committed text differs
- [x] A sentence about behaviour can cite a test, and one that cites a test which does not exist fails
- [x] A count written in prose fails
- [x] A public function or an option that no page mentions fails
- [x] Each of those failures has been seen, by making the mistake on purpose, and is in the evidence
- [x] The local `doc-discipline` token and its CI job build the command they need

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG11 | The README is brought up to date and put under the drift map. Partly there: its specs already run in both evaluators | `README.md`, `.github/docs-drift-map.yml` | Token `doc-discipline`; token `conformance` over its documents | `done` |
| GG12 | Excerpts and the command's reference are generated and compared | `jk-standards.yaml`, `tools/` | Check `generated-freshness`, seen failing on a changed excerpt | `done` |
| GG13 | Claims about behaviour cite tests that exist | `jk-standards.yaml` | Check `behavioral-claims`, seen failing on a wrong name | `done` |
| GG14 | Counts are not written in prose | `jk-standards.yaml` | Check `count-drift`, seen failing on one | `done` |
| GG15 | No public function or option goes undocumented | `tools/` | Token `doc-discipline` or `conformance`, seen failing on one left out | `done` |

### Slice M005/S05 — Three pieces are drafted and heard

**Depends:** M005/S03
**Validation:** format, doc-discipline, examples, conformance
**Evidence:** evidence/M005-S05.md
**Plan:** M005-S05-plan.md
**Status:** done

**Definition of Done**

- [x] There is a spec of about 64 bars for each piece: phasing, a club track, and polymetric
- [x] Both evaluators perform each and give the same hits, and the example engine writes its MIDI file
- [x] Between them they use every pattern operator, accent levels, meters, passages, and all four kinds of process
- [x] The owner of the repository has listened to each and approved it, and the approval is in the decisions file

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG16 | Three whole pieces exist before the chapters that teach them, and are worth writing (source, chapters 9 to 11) | `examples/pieces/` | Tokens `conformance` and `examples`; the owner's approval by ear, recorded in `M005-decisions.md` | `done` |

## Milestone M006 — Anyone can learn the language

**Vision:** A person who has never seen a groove spec can open a web page and learn to write one,
seeing and hearing each change as they make it, and nothing on the page can quietly stop
being true.
**Branch:** milestone/M006-learn-the-language
**Status:** done
**Demo:** On the published page, a reader works through chapters 1 to 8, passes the exercises, and then
writes a spec of their own on the empty page and saves it.

**S01 waited for another repository.** One `Docs-Not-Affected` line excused every document a change
affects. jk-standards had to let the line name the document it excuses, and to have a setting that
requires it, in a release. S02 did not wait for it.

**Why the slices run in this order.** S03 depends on S02 because the page runs on the JavaScript
interface, and on S01 because it holds the first chapter. The chapters, S04 and S05, depend on
S03, which makes the page that shows them, and S05 on S04 because each chapter builds on the last.
S06 publishes what the others made.

### Slice M006/S01 — An excuse names the document it excuses

**Waited for:** jk-standards v0.20.0, which has the rule and the setting; its tag is published, and its changelog lists both
**Validation:** format, doc-discipline
**Evidence:** evidence/M006-S01.md
**Plan:** M006-S01-plan.md
**Status:** done

**Definition of Done**

- [x] This repository uses the jk-standards release that has the rule, in CI, pre-commit and `skills-lock.json` alike, and turns it on
- [x] A change that affects two documents and excuses one by name fails for the other, seen by making it
- [x] The commits already on `main` are not affected

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG17 | jk-standards lets an excuse name its document, and can require it. **Accepted here:** it changes jk-standards, so it is planned and released there | jk-standards | A release of jk-standards | `accepted` |
| GG18 | The rule is on in this repository | `jk-standards.yaml`, `skills-lock.json`, `.pre-commit-config.yaml`, `.github/workflows/ci.yml` | Check `doc-drift`, seen failing on an excuse for another document | `done` |

### Slice M006/S02 — The library can be called from JavaScript

**Depends:** M005/S01
**Validation:** format, doc-discipline, unit, conformance, wasm
**Evidence:** evidence/M006-S02.md
**Plan:** M006-S02-plan.md
**Status:** done

**Definition of Done**

- [x] A small module performs a text, with or without a declaration, and gives the result or the refusals with their places and sentences
- [x] It answers which hits sound between two times, at which accent level, in an arrangement and in a spec that loops
- [x] It gives what the Python evaluator gives for every conformance case
- [x] It has no dependency at run time, and works in a page and under Node

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG19 | A JavaScript interface to the library (source, part 4). Partly there: the library compiles to WebAssembly and passes its tests | `web/` | Token `wasm`, the module run over every conformance case | `done` |

### Slice M006/S03 — A page where a spec is live

**Depends:** M006/S01, M006/S02
**Validation:** format, doc-discipline, conformance, wasm, guide
**Evidence:** evidence/M006-S03.md
**Plan:** M006-S03-plan.md
**Status:** done

**Definition of Done**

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

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG20 | A live editor that checks as the reader types (source, part 3) | `web/` | Token `guide` | `done` |
| GG21 | What plays is shown and follows the playback | `web/` | Token `guide`, the grid compared with the library | `done` |
| GG22 | It is heard: synthesised drums, tempo and mute | `web/` | Token `guide`, the times of the scheduled sounds compared with the library | `done` |
| GG23 | Exercises are marked by what they sound like | `web/`, `docs/guide/` | Token `guide`; token `conformance` over every answer and starting text | `done` |
| GG24 | An empty page for the reader's own work | `web/` | Token `guide` | `done` |
| GG25 | Anyone can use it: keyboard, small screens, no meaning by colour alone | `web/` | Token `guide` | `done` |
| GG26 | Specs in chapters are run by both evaluators. Partly there: the README's are | `tools/`, `tests/` | Tokens `conformance` and `unit`, seen failing on a wrong result | `done` |
| GG27 | The page itself is tested in a real browser | `web/`, `.github/workflows/ci.yml` | Token `guide` in CI | `done` |
| GG44 | Every chapter is on a path, and says so (voices and chance vision, The guide) | `web/`, `docs/guide/` | Token `guide`, seen failing on a chapter with no path | `done` |
| GG45 | The drum path stays about drums (the same, Tests that keep it clear) | `web/`, `docs/guide/`, `tools/` | Token `guide`, seen failing on a later construct in a drum chapter | `done` |

### Slice M006/S04 — Chapters 2 to 4: patterns, accents, passages

**Depends:** M006/S03
**Validation:** format, doc-discipline, conformance, wasm, guide
**Evidence:** evidence/M006-S04.md
**Plan:** M006-S04-plan.md
**Status:** done

**Definition of Done**

- [x] A reader can combine, rotate, name and invert patterns; accent from a pattern and from the meter; and put passages in order in different meters
- [x] Each of its chapters ends with an exercise, and its model answer passes
- [x] Each chapter is in the drift map against the sources it is about
- [x] Each sentence about behaviour that a reader relies on cites a test, and the page does not show the citation

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG28 | Chapters 2 to 4 | `docs/guide/` | Tokens `guide` and `conformance` over their specs and exercises | `done` |
| GG29 | Each chapter is mapped to what it teaches | `.github/docs-drift-map.yml` | Checks `doc-drift` and `doc-completeness` | `done` |

### Slice M006/S05 — Chapters 5 to 8: change over time, and checking

**Depends:** M006/S04
**Validation:** format, doc-discipline, conformance, wasm, guide
**Evidence:** evidence/M006-S05.md
**Plan:** M006-S05-plan.md
**Status:** done

**Definition of Done**

- [x] A reader can write breaks, builds, reductions and shifts, and predict what they do together
- [x] Chapter 8 takes a reader through every command, reading refusals, completion from the schema in an editor, and checking a spec against an engine; each command shown was run to make its output
- [x] Each of its chapters ends with an exercise, and its model answer passes
- [x] Each chapter is in the drift map against the sources it is about
- [x] Each sentence about behaviour that a reader relies on cites a test, and the page does not show the citation

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG30 | Chapters 5 to 7 | `docs/guide/` | Tokens `guide` and `conformance` over their specs and exercises | `done` |
| GG31 | Chapter 8, on using every tool to check a spec | `docs/guide/` | Check `generated-freshness` over its commands and their output | `done` |

### Slice M006/S06 — The guide is published

**Depends:** M006/S05
**Validation:** format, doc-discipline, conformance, wasm, guide
**Evidence:** evidence/M006-S06.md
**Plan:** M006-S06-plan.md
**Status:** done

**Definition of Done**

- [x] The guide is public on GitHub Pages, and published again from `main` whenever its tests pass there, and not when they fail
- [x] The page says which release it describes, or which release and later changes
- [x] The README links to it
- [x] The published page has been opened, and chapter 1 worked through on it

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG32 | The guide is public (source, decided by the owner) | `.github/workflows/` | The publishing job's run on `main`; the page opened and recorded in the evidence | `done` |
| GG33 | It says what version it describes | `web/` | Token `guide` | `done` |

## Milestone M013 — A spec can be read as a page

**Vision:** A person can turn any valid groove spec into one web page that lays it out: its parts, its passages, its
arrangement and its densities, to read, print or send to somebody who has none of these tools.
**Branch:** milestone/M013-a-spec-as-a-page
**Status:** done
**Demo:** `groovespec page examples/pieces/gathering.json > gathering.html`, opened in a browser with no network, and printed.

The owner asked for this on 2026-12-27, while M011 was at its gate: "a groove-spec utility option that outputs a webpage laying out
a groove-spec nicely on the page, with a section for parts, passages, the arrangement and the density table". The source does not
have it. The same day the owner approved this shape, and that it comes after M011 as a milestone of its own:

- It is a command, `groovespec page SPEC`, which writes one HTML file that needs nothing else.
- **Parts** are the lanes: each one's pulse, voices, tuning, lengths and dynamics.
- **Arrangement** is a strip of the entries, each as wide as it is long.
- **Density** is a table of lanes by entries, each cell shaded by its chance, with a slope where the chance moves. It is left out where there is no `grid`.
- **Passages** give each lane's rule as it is written, with its hits drawn beside it. Named patterns have a short list of their own.

Two other ways were put to the owner: a view in the browser guide, which could write no file from the command line, and a
Python script over `json`, which lacks the rules as they are written.

It stands before M007 and M012 because the owner wants it next. Neither needs it, and it needs neither.

**Why the slices run in this order.** S02 depends on S01, which makes the command, the file and the checks on it, and adds the passages
to them. S01 is of use alone: it says what a piece is made of and how it is laid out in time.

### Slice M013/S01 — The parts, the arrangement and the densities

**Depends:** M006/S06
**Validation:** format, doc-discipline, unit, asan, gcc, wasm, conformance, guide
**Evidence:** evidence/M013-S01.md
**Plan:** M013-S01-plan.md
**Status:** done

**Definition of Done**

- [x] `groovespec page` writes a page for every conformance case that performs. For a refused spec it writes none, and says why and exits as `show` does
- [x] The page is one file that runs no script and asks the network for nothing, and whatever a spec's texts and names hold is shown as text and never becomes markup
- [x] Every lane's pulse, voices, tuning, lengths, dynamics and comment can be read on it, and so can the piece's title, comment, meter and seed
- [x] The entries of an arrangement stand in order, each with its passage, its length and where it starts, and a spec without an arrangement is said to go round
- [x] Every cell of a `grid` can be read back from the density table in figures, and not by its shade alone, whether it holds, moves or is `null`

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG50 | A command writes a spec as a web page (the owner's request) | `tools/groovespec/` | Token `unit` over every case that performs and each kind of refusal | `done` |
| GG51 | The page stands alone and is safe to open: no script, nothing fetched, and no text of a spec taken for markup | `tools/groovespec/` | Token `unit` with markup in every text and name a spec may hold; token `guide`, the page opened in the browser with the network shut off | `done` |
| GG52 | A section for the parts (the owner's request) | `tools/groovespec/` | Token `unit`, every key a lane may have found on the page | `done` |
| GG53 | A section for the arrangement (the owner's request) | `tools/groovespec/` | Token `unit` over the cases with an arrangement, with meters that differ and an entry cut short | `done` |
| GG54 | A section for the density table (the owner's request) | `tools/groovespec/` | Token `unit`, every cell of every case with a grid read back from the page | `done` |

### Slice M013/S02 — The passages, and a page worth printing

**Depends:** M013/S01
**Validation:** format, doc-discipline, unit, asan, gcc, wasm, conformance, guide
**Evidence:** evidence/M013-S02.md
**Plan:** M013-S02-plan.md
**Status:** done

**Definition of Done**

- [x] The design settles, and the owner approves before code: how a rule is put on the page, and which hits are drawn where a law, a break or a change makes one playing of a passage differ from another
- [x] Every statement of every passage can be read on the page with all that it says, and a test fails if the language gains a key that the page leaves out
- [x] The hits drawn agree with `heard`, at every pulse drawn, for every case that performs
- [x] The page of a long piece stays of a size a browser opens at once, and says so wherever it leaves hits out
- [x] It prints on paper without cutting a lane from its hits, and nothing on it is told by colour alone
- [x] The owner has looked at the pages of `gathering.json` and of one of the Greek pieces, and approved them

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG55 | A section for the passages, with each lane's rule and its hits (the owner's request) | `tools/groovespec/` | Token `unit`, the hits compared with `heard`, and every key of a statement in the schema found on a page | `done` |
| GG56 | Named patterns are listed, each as it is written | `tools/groovespec/` | Token `unit` over every operator | `done` |
| GG57 | It is laid out nicely, on a screen and on paper (the owner's request) | `tools/groovespec/` | Token `guide` over the page's layout, narrow, wide and as print; the owner's approval, recorded in `M013-decisions.md` | `done` |
| GG58 | Playing or changing a spec on the page. **Accepted:** the guide's page does both, and this one is to read | — | The approved shape above | `accepted` |
| GG59 | The same page made inside the browser guide. **Accepted:** the owner chose a command | — | The approved shape above | `accepted` |

## Milestone M014 — Everything we cite can be checked

**Vision:** A reader of anything in this repository can tell what is taken from published work and from where, can open that work, and
will find that it says what we say it does. Every page of the site says that it is unfinished and experimental.
**Branch:** milestone/M014-everything-we-cite
**Status:** done
**Demo:** A reader opens any page of the site, sees the notice, follows it to the references, and from there opens a work and finds
the page that a chapter cites. A citation with no entry, or an entry nobody has checked, is then added on purpose, and CI refuses it.

The owner asked for this on 2026-12-28, once M013 was merged: "an 'under construction and subject to change' disclaimer banner to the
site (each page)", a note "that any music theory is included here for experimental purposes and to always refer to the references", and
that we "audit all references comprehensively and ensure that everything we cite is robustly verified". The source does not have it. The
same day the owner approved this shape:

- **It comes before M007,** whose chapters will cite works too. S01 is a pull request of its own, so that the public site has the
  notice before the audit ends. S02 to S04 follow in a second.
- **The notice** is always shown, cannot be closed, and links to the references: "Under construction and subject to change. Any music
  theory here is included for experimental purposes: always refer to the references."
- **A work that nobody here can open** is not cited as if it had been read. The work that was opened is cited, with "as quoted in".
  A claim with no source that can be opened is removed.
- **The survey of other systems** in §9 of the language design is checked at its sources and linked, row by row. That "nobody has
  formalized" something, and that ours is "novel", becomes what the survey found, or goes.
- **The owner keeps copies.** `M014-downloads.md` lists every link we cite. The owner downloads and stores the works, outside this
  repository, and the citations are compared with those copies, offline.

**What was found on 2026-12-28.** No page of the site has a notice or lists a reference. The guide's statements about the son clave
and Steve Reich cite nothing. Toussaint (2005), after whom `euclid` is defined, and Flint (1993) are nowhere given in full. The survey
in §9 has no links. Of 17 addresses that the examples' READMEs cite, 14 open: two are on Goldsmiths hosts that no longer resolve,
though the university's present site has a record of both papers, and the site of the Greek inscriptions answers a script with 403.

**What the tools can and cannot prove.** The check `research-provenance` of jk-standards proves that a citation leads to an entry in one
bibliography. It cannot tell that the work exists, or says what is claimed, and its skill asks for a person's recorded verdict there and
advises against a gate that fetches. It sees neither a citation in plain words nor one in JSON or code. So the verdicts are written
down, a check of our own finds citations without one, and what fetches only reports.

Plans, reports, decisions and evidence are dated records, and are left as they are.

**Why the slices run in this order.** S02 depends on S01, which makes the page that its verdicts are written on. S03 depends on S02,
since a claim can be compared only with a work known to be the right one. S04 depends on S03, because its check
would refuse every citation that S03 has yet to mend.

### Slice M014/S01 — Every page says what it is, and where its sources are

**Depends:** M006/S06
**Validation:** format, doc-discipline, conformance, wasm, guide
**Evidence:** evidence/M014-S01.md
**Plan:** M014-S01-plan.md
**Status:** done

**Definition of Done**

- [x] Every page of the site, the first page, the empty page and the references among them, shows the approved notice above its content, with a link to the references, and a page added later has it without anyone remembering
- [x] The notice can be read without JavaScript, by a screen reader, in light and dark, on a phone and on paper, and does not cover what is under it
- [x] The site has a page of references. It lists every work cited in the guide, the README, the language design, the examples, the conformance cases and the code, each marked as checked or not yet checked
- [x] The page says that nothing there is original research, and that the works and not this site are to be relied on
- [x] `M014-downloads.md` lists every work and link on that page, with where to get each and the file name to save it under, and says which cannot be had, so that the owner can download them
- [x] `research-provenance` runs in CI over the documents, the README and the examples' READMEs, and has been seen to fail on a citation with no entry

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG60 | A notice on each page that the site is under construction and subject to change (the owner's request) | `web/site/` | Token `guide`, every file of the built site opened and the notice found | `done` |
| GG61 | A note that music theory is here for experimental purposes, and to refer to the references (the owner's request) | `web/site/` | Token `guide`, the link followed from every page | `done` |
| GG62 | One bibliography, as a page of the site | `docs/references.md`, `web/site/` | Token `guide`; check `research-provenance` | `done` |
| GG63 | The provenance check and skill of jk-standards are in use (the owner's request) | `jk-standards.yaml`, `skills-lock.json` | Token `doc-discipline`, seen failing on a dangling citation | `done` |
| GG74 | A list of all the links we reference, for the owner to download and store (the owner's request) | `docs/plans/guide/M014-downloads.md` | Every entry of the references page found on the list, and the reverse | `done` |

### Slice M014/S02 — Every work we cite is the work we say it is

**Depends:** M014/S01
**Waited for:** the owner's copies of the works in `M014-downloads.md`; they were in place on 2026-12-28, and the owner accepted the 2007 preprint of Demaine and others
**Validation:** format, doc-discipline, references, guide
**Plan:** M014-S02-plan.md
**Evidence:** evidence/M014-S02.md
**Status:** done

**Definition of Done**

- [x] Every entry has been compared with the work itself, in the owner's stored copy wherever there is one: that it exists, its authors, title, year and place of publication, and that its subject can bear what it is cited for
- [x] Every entry records its verdict, the date, what was opened, and whether that was the work, a part of it or only a record of it
- [x] Every entry's link leads to the work or, where that cannot be opened, says what it leads to. The two dead links to Goldsmiths are replaced
- [x] No entry is cited as read that was not. One known through another work is cited as quoted there
- [x] Every system in the survey of §9 is linked, with its licence and description checked at its own source on a date given
- [x] No text or figure of a work, and no copy of one, is added to the repository

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG64 | Every reference is audited against the work it names (the owner's request) | `docs/references.md` | Token `references`, which refuses an entry without a verdict; the record of what was opened, in the evidence | `done` |
| GG75 | The works are checked offline, from the copies the owner stored (the owner's request) | `docs/references.md` | The evidence names the file and its SHA-256 for each work that was opened | `done` |
| GG65 | Links that no longer lead anywhere are replaced | `docs/references.md`, `examples/` | The record of each link opened, in the evidence | `done` |
| GG66 | The survey of other systems is checked again and linked | `docs/language-design.md` | The record of each source opened, in the evidence | `done` |

### Slice M014/S03 — Every claim is what its source says

**Depends:** M014/S02
**Validation:** format, doc-discipline, references, unit, fixtures, schema, conformance, wasm, examples, guide
**Plan:** M014-S03-plan.md
**Evidence:** evidence/M014-S03.md
**Status:** done

**Definition of Done**

- [x] Every statement about music, its history or its theory in the guide, the README, the language design, the living parts of the visions, the examples, the conformance cases and the code cites a work with its page or section, is said to be our own choice or summary, or is gone
- [x] Each cited place has been read in those copies, and a list in the evidence says for each claim what was found there
- [x] The numbers in the specs of the Xenakis studies and the Greek and Byzantine pieces have been compared with the pages they are cited from, and whatever differed is mended or explained
- [x] The two published readings of the second formula of *Psappha* are both cited, their difference is stated, and the design, the cases `moduli-psappha` and `moduli-psappha-published` and study 13 claim no more than they support
- [x] A term is credited to whoever is known to have made it, and nothing about a living tradition claims more than its source does
- [x] Every page that summarises published work declares `provenance: research` where it can carry front matter, and says which of its claims are sourced and which are ours

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG67 | Every claim in the guide and the documents is traced to its source (the owner's request) | `docs/`, `README.md` | Check `research-provenance`; the list of claims in the evidence | `done` |
| GG68 | Every claim and number in the examples, the cases and the code is traced to its source (the owner's request) | `examples/`, `conformance/`, `python/`, `tools/` | Tokens `conformance`, `fixtures` and `examples`; the list of claims in the evidence | `done` |
| GG76 | Besada (2021, p. 9) and Haynes (2009, p. 17), both after Flint, differ in one term of the second formula of *Psappha*. Haynes has 7₆ beside 7₅, which gives 27 onsets in 42 pulses and not 24, and is what `moduli` gives. The design says Xenakis took that term out | `docs/language-design.md`, `conformance/`, `examples/xenakis-studies/` | Token `conformance`, with a case for each reading | `done` |
| GG69 | Claims that nothing supports are removed, the claims to be first among them | `docs/language-design.md` | The list of claims in the evidence | `done` |

### Slice M014/S04 — It stays that way

**Depends:** M014/S03
**Validation:** format, doc-discipline, references, guide
**Plan:** M014-S04-plan.md
**Evidence:** evidence/M014-S04.md
**Status:** done

**Definition of Done**

- [x] CI refuses a work named in a document, a spec, a case or a comment that has no entry, an entry without a verdict, and an entry that nothing cites, and each has been seen to fail
- [x] That check uses no network, and an exception to it carries its reason in the same place
- [x] Each week a report says which links no longer lead to a page, telling a site that refuses scripts from a page that is gone. It blocks nothing
- [x] The drift map ties the references to the examples and cases that cite them, so that a new study cannot arrive without its sources
- [x] A page says how to add a citation and what counts as having checked it

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG70 | A check finds the citations that jk-standards cannot see | `tools/`, `.jk/validations.yml`, `.github/workflows/` | Token `references`, seen failing on each fault | `done` |
| GG71 | A weekly report of links that have died | `.github/workflows/`, `tools/` | A run of it by hand, on a dead link and on one that answers 403 | `done` |
| GG72 | Drift rules for the references (the owner's request) | `.github/docs-drift-map.yml` | Check `doc-drift`, seen failing on a study added without them | `done` |
| GG73 | Fetching every link in the blocking checks. **Accepted:** sites refuse scripts and go down for reasons that say nothing of a citation, and such a gate gets switched off | — | The skill `research-provenance` of jk-standards | `accepted` |

## Milestone M015 — The guide looks like Poly's

**Vision:** A reader who comes from Poly's guide to this one knows where they are: the same way round the site, the same type and
colours, modern and academic, on a screen, on a phone and in the dark. Nothing that the guide can do today is lost.
**Branch:** milestone/M015-looks-like-poly
**Status:** done
**Demo:** A reader opens a chapter from the sidebar, finds a word with the search, switches to dark, changes a spec and plays it. Then
they open a page that `groovespec page` wrote, with no network, and it is plainly of the same family.

The owner asked for this on 2026-12-28, once M014 was merged: "move the style of the website and the toolset to be consistent with
poly", "starlight etc and the same style guide and look and feel", and "a color scheme that's similar to poly, with a nice modern, academic
style". The source does not have it. The same day the owner saw a trial of chapter 2 and approved this shape:

- **It comes before M007,** so that the chapters and reference pages to come are built and looked at once.
- **The toolset** is Astro and Starlight, which Poly's guide is built with, and the page that `groovespec page` writes.
- **Poly's guide is the model.** Its type is Source Serif 4 for text, Inter for menus and tables, and JetBrains Mono for code. Its colours
  are warm paper and a deep teal. The design system of jk.digital is another style, dark only with a blue accent, and is not followed.
- **The site has a search.**
- **Headings are 2 to 4 points smaller than in the trial,** where on a wide window they were 42, 35 and 29 pixels at the first three levels.
- **No code of Poly's is taken.** It is under the GPL. The values of its colours and the names of its fonts are used, and the stylesheet is written here.

**What the trial found on 2026-12-28.** It was made outside this repository with the versions that Poly locks, Astro 7.5.2 and Starlight
0.43.3, and is not kept. The eight chapters were built from their Markdown at the addresses they have now, under `/groove-spec`, and the live editor ran in
them. Four things stand in the way:

- **The policy of our pages** refuses Starlight's inline scripts, a font written into a stylesheet, and every request. The scripts can be named by their
  hashes. The search has to fetch its index from our own site, so "nothing can be sent anywhere" becomes "nothing can be sent to any other site".
- **Contrast.** Poly's lightest greys for text are at 2.0 and 3.3 to 1 on its paper, and its amber at 2.4, where our check asks for 4.5. Ours are darker.
- **Licences.** The fonts are under the OFL. Among the packages for the build are some under the LGPL, BlueOak and CC0. The build accepts none of these today.
- **Size.** The site was 2.8 MB, and is 1.0 MB now. The trial installed 283 packages, and the lock file has 57 now.

**Why the slices run in this order.** S02 depends on S01, which makes the pages that it styles. S03 depends on S02, which settles the
colours that it takes.

### Slice M015/S01 — The guide is built with Starlight

**Depends:** M006/S06, M014/S04
**Validation:** format, doc-discipline, references, conformance, wasm, guide
**Plan:** M015-S01-plan.md
**Evidence:** evidence/M015-S01.md
**Status:** done

**Definition of Done**

- [x] Astro and Starlight build the site from the same files in `docs/`, which still read as plain Markdown on GitHub, and every address that the published site has today still leads to the same page and heading
- [x] Every page has the list of chapters, its own contents, the search and the switch between light and dark, and all can be used with the keyboard and on a phone
- [x] The search finds a word in a chapter and in the references, and asks nothing of any other site
- [x] The notice, the live specs, the exercises, the empty page, the references, the release described and the licences are all there, and every test of the guide that is not about the old frame passes unchanged
- [x] A page can still load nothing from another site and send nothing to one, and a test fails when the policy is loosened or a script that it does not name is added
- [x] Every licence among the packages is one that we accept by name, with the reason written down, and the notices have those of all that is served, the fonts among them

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG77 | The site is built with Astro and Starlight, as Poly's is (the owner's request) | `web/site/`, `tools/check_guide.py` | Token `guide`; every address of the site published before it opened on the new one | `done` |
| GG78 | A search (the owner's answer) | `web/site/` | Token `guide`, a word searched for with every request written down | `done` |
| GG79 | The page policy holds with Starlight's scripts | `web/site/` | Token `guide`, seen failing on an added script and on a request to another site | `done` |
| GG80 | The licences of what is new | `web/site/` | Token `guide`, seen failing on a package whose licence is not accepted | `done` |

### Slice M015/S02 — The look

**Depends:** M015/S01
**Validation:** format, doc-discipline, conformance, wasm, guide
**Plan:** M015-S02-plan.md
**Evidence:** evidence/M015-S02.md
**Status:** done

**Definition of Done**

- [x] The pages have the type and colours of Poly's guide, in light and dark, and headings are 2 to 4 points smaller than in the trial
- [x] The editor, the grid, its buttons and its messages have the same colours, and nothing is told by colour alone
- [x] The check for accessibility finds no fault in any page, in light or dark, with a piece playing and with a mistake
- [x] The fonts are served by the site itself, and a page without them can be read and loses nothing
- [x] One page says what the colours, type and sizes are and what each is for, and where ours differ from Poly's and why, and a change to the stylesheet without it is refused
- [x] The owner has looked at a chapter, the empty page and the references, in light, in dark and on a phone, and approved them

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG81 | The colours and type of Poly's guide, modern and academic (the owner's request) | `web/site/` | Token `guide`, the accessibility check in both schemes; the owner's approval, recorded in `M015-decisions.md` | `done` |
| GG82 | Smaller headings (the owner's answer) | `web/site/` | Token `guide`, the sizes measured on a page | `done` |
| GG83 | A style guide for the site and the tools | `docs/` | Check `doc-drift`, seen failing on a change to the stylesheet alone | `done` |

### Slice M015/S03 — The page of a spec

**Depends:** M015/S02
**Validation:** format, doc-discipline, unit, asan, gcc, conformance, wasm, guide
**Plan:** M015-S03-plan.md
**Evidence:** evidence/M015-S03.md
**Status:** done

**Definition of Done**

- [x] The page that `groovespec page` writes has the colours of the style guide, in light and dark, and serif text with fonts that the reader's machine has
- [x] It is still one file that runs no script and asks the network for nothing, and every test of M013 passes
- [x] In print it is still black on white, with no lane cut from its hits
- [x] The colours of the site and of the page are compared by a test, so that one cannot change without the other
- [x] The owner has looked at the pages of `gathering.json` and of one of the Greek pieces, and approved them

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG84 | The page output has the look of the site (the owner's request) | `tools/groovespec/` | Tokens `unit` and `guide`, on a screen and in print; the owner's approval, recorded in `M015-decisions.md` | `done` |
| GG85 | The fonts of the site inside that page. **Accepted:** they would make each file many times larger, and the machine's own serif will do | — | Stated under this milestone, 2026-12-28 | `accepted` |

## Milestone M007 — Anyone can write a piece, or build an engine

**Vision:** A reader of the guide can plan and write a whole piece that evolves, and a programmer can
take groove specs into an engine of their own from code that is known to work.
**Branch:** milestone/M007-pieces-and-engines
**Status:** done
**Demo:** A reader builds one of the three pieces a part at a time and hears it whole; a programmer
finds in the guide the code to read a spec, refuse one and play one, and every line of it is
from a program that CI builds.

**Why the slices run in this order.** S01 needs the pieces M005/S05 approved and the published chapters they
build on, and M014 for what it cites. S02 needs the same page. Neither needs the other. S03 needs S02, whose chapters its
pages are linked from.

### Slice M007/S01 — Chapters 9 to 11: three whole pieces

**Depends:** M005/S05, M006/S06, M014/S04, M015/S01
**Validation:** format, doc-discipline, conformance, wasm, guide, examples
**Plan:** M007-S01-plan.md
**Evidence:** evidence/M007-S01.md
**Status:** done

**Definition of Done**

- [x] Each chapter makes its approved piece as a composer works: a plan of the sections, one part at a time, listening between, with a mistake made and found on the way
- [x] Every stage of each piece is a spec that performs, except the mistake, which is refused or sounds as the text says
- [x] Each can be read without the other two
- [x] If a piece changed while its chapter was written, the owner has heard it again and approved it
- [x] The test of a tempo that changes fails for a lost beat and not for a busy machine

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG34 | Three chapters that each make a piece of about 64 bars | `docs/guide/` | Tokens `guide` and `conformance` over every stage; the owner's approval, recorded in `M007-decisions.md` | `done` |
| GG86 | The sound test of a tempo that changes is as strict as the other, and no stricter on a slow machine (found while shipping M015) | `web/site/test/` | Token `guide`, seen failing for a lost hit and passing with the page held up | `done` |

### Slice M007/S02 — Chapters 12 and 13: your own engine, JavaScript and Python

**Depends:** M005/S04, M006/S06, M015/S01
**Validation:** format, doc-discipline, conformance, wasm, guide, examples
**Plan:** M007-S02-plan.md
**Evidence:** evidence/M007-S02.md
**Status:** done

**Definition of Done**

- [x] Chapter 12 follows the example engine through reading, refusing, declaring, playing ahead and playing live, and says which calls are safe in an audio callback
- [x] Chapter 13 calls the JavaScript module and the Python evaluator, and says what the second leaves out
- [x] Every excerpt is copied from code that CI compiles and runs, and none is typed into the page

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG35 | A chapter on using the library in an engine other than Poly | `docs/guide/`, `examples/midi-engine/` | Check `generated-freshness` over its excerpts; token `examples` | `done` |
| GG36 | A chapter on calling it from JavaScript and Python | `docs/guide/` | Check `generated-freshness` over its excerpts; tokens `wasm` and `conformance` | `done` |

### Slice M007/S03 — Reference pages

**Depends:** M007/S02
**Validation:** format, doc-discipline, conformance, wasm, guide
**Plan:** M007-S03-plan.md
**Evidence:** evidence/M007-S03.md
**Status:** done

**Definition of Done**

- [x] There is a page for the C++ interface, made from the headers' own comments, and one for the JavaScript interface
- [x] There is a page of every kind of refusal, each with a spec that causes it and the sentence it gives, and one of what a declaration can say
- [x] All are generated, and each public name appears on one

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG37 | Generated reference pages for both interfaces, refusals and declarations | `docs/reference/`, `tools/` | Check `generated-freshness`; the check for undocumented names from M005/S04 | `done` |
| GG38 | A graphical editor. **Accepted:** the guide teaches the text, and an editor is another product | — | Stated under "Limits on the work" in the source | `accepted` |
| GG39 | Accounts, and sharing a spec by link. **Accepted:** the page has no server, and a spec is a file to send | — | Stated under "Limits on the work" in the source | `accepted` |
| GG40 | Samples, and MIDI written by the page. **Accepted:** the example engine writes MIDI, and a DAW has the samples | — | Stated under "Limits on the work" in the source | `accepted` |
| GG41 | Packages for npm and PyPI. **Accepted:** nothing asks for them yet, and a published name has to be kept | — | Stated under "Limits on the work" in the source | `accepted` |
| GG42 | Translations. **Accepted:** the English text has to settle first | — | Stated under "Limits on the work" in the source | `accepted` |
| GG43 | Changes to the language. **Accepted:** a flaw found by writing the guide is recorded, and decided in the language's own ledger | — | Stated under "Limits on the work" in the source | `accepted` |

## Milestone M012 — Anyone can learn the later steps

**Vision:** A reader who can write drums can give one drum several sounds, let a rhythm vary, and draw pitches
from a sieve, always knowing which of these a page is about and how to go back to drums alone.
**Branch:** milestone/M012-later-paths
**Status:** in-progress
**Demo:** A reader opens a drum spec from chapter 1, gives its hat an open sound, then lets it vary, and hears one passage
played twice, first with `repeat` and then with `redraw`.

**Each slice waits for the other ledger.** `Depends` can name only slices in this one, so whoever starts a slice must
check: S01 needs M008 of `docs/plans/voices-and-chance/ledger.md`, S02 needs its M009, S03 its M010, and S04 its M011.

**Why the slices run in this order.** S01 needs the published page. S02 depends on S01 and S03 on S02
because each starts from a spec that the one before it made. S04 depends on S03, whose scales it changes. The owner added it on 2026-12-29.

### Slice M012/S01 — One drum, several sounds

**Depends:** M006/S06, M015/S01
**Validation:** format, doc-discipline, conformance, wasm, guide
**Plan:** M012-S01-plan.md
**Evidence:** evidence/M012-S01.md
**Status:** done

**Definition of Done**

- [x] A reader can name a lane's sounds, choose between them by position and in turn, and tune a drum by a few steps
- [x] A chapter takes the instruments of the General MIDI drum map and their sounds, writes them as lanes, and maps them to MIDI notes
- [x] Each chapter starts from a drum spec it names, and a test shows that its first spec without the additions gives that spec's onsets
- [x] The page plays the voices of its own drums, and shows which one each hit has without relying on colour
- [x] Each chapter ends with an exercise, and its model answer passes

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG46 | The path on voices and tuning, with the drum map of General MIDI worked through | `docs/guide/` | Tokens `guide` and `conformance` over its specs and exercises | `done` |
| GG47 | A later chapter builds on a drum spec, and a test proves it | `tools/`, `docs/guide/` | Token `guide`, seen failing on a chapter whose first spec has other onsets | `done` |

### Slice M012/S02 — Chance, and whether it repeats

**Depends:** M012/S01
**Validation:** format, doc-discipline, conformance, wasm, guide
**Plan:** M012-S02-plan.md
**Evidence:** evidence/M012-S02.md
**Status:** done

**Definition of Done**

- [x] The path says at its start that it goes beyond a fixed drum rhythm, and links back to the drum path
- [x] One passage is played twice with `repeat` and twice with `redraw`, side by side on the grid, and a test shows that the two playings are equal in the first and differ in the second
- [x] A reader can say what `loop`, `again` and the seed each decide
- [x] Each chapter starts from a spec the reader has met, and ends with an exercise whose model answer passes

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG48 | The chapters on chance, and on repeat and redraw | `docs/guide/` | Tokens `guide` and `conformance` over their specs, both playings compared | `done` |

### Slice M012/S03 — A scale from a sieve, and a piece

**Depends:** M012/S02, M014/S04
**Validation:** format, doc-discipline, conformance, wasm, guide, examples
**Plan:** M012-S03-plan.md
**Evidence:** evidence/M012-S03.md
**Status:** done

**Definition of Done**

- [x] A reader can write a pitch sieve, choose from it, and move to other moduli in the next passage, and the page plays its pitches
- [x] What the chapters say of Xenakis cites a published source that has been read
- [x] The path ends with a whole piece, which the owner has heard and approved
- [x] Each chapter starts from a spec the reader has met, and ends with an exercise whose model answer passes

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG49 | The chapters on pitch sieves, and a piece | `docs/guide/`, `examples/pieces/` | Tokens `guide` and `conformance`; the owner's approval, recorded in `M012-decisions.md` | `done` |

### Slice M012/S04 — A field that changes

**Depends:** M012/S03
**Validation:** format, doc-discipline, conformance, wasm, guide, examples
**Plan:** M012-S04-plan.md
**Evidence:** evidence/M012-S04.md
**Status:** in-progress

**Definition of Done**

- [ ] A reader can change the moduli of a sieve from a bar on within a passage, and say what happens to the notes chosen from it
- [ ] A reader can move a chance over a span of bars, and give chances by lane and by section in a grid
- [ ] The chapter ends with a whole piece written as densities, which the owner has heard and approved
- [ ] It starts from a spec the reader has met, and ends with an exercise whose model answer passes

| ID | Item | Lands in | Verification | Status |
|---|---|---|---|---|
| GG87 | The chapter on fields and densities that change, of version 7 | `docs/guide/` | Tokens `guide` and `conformance` over its specs; the piece is the one approved in M011 | `open` |
