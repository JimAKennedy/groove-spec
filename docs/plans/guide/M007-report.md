---
class: gated
---

# M007 — report: Anyone can write a piece, or build an engine

Written at the review gate of `/jk:auto`, from the ledger, git and the decisions file, on branch
`milestone/M007-pieces-and-engines` at `ee66861`. The next step is a person reading it and choosing whether
to run `/jk:ship`.

## M007 — Anyone can write a piece, or build an engine

A reader of the guide can plan and write a whole piece that evolves, and a programmer can
take groove specs into an engine of their own from code that is known to work.

**Demo:** A reader builds one of the three pieces a part at a time and hears it whole; a programmer
finds in the guide the code to read a spec, refuse one and play one, and every line of it is
from a program that CI builds.

Ledger: `docs/plans/guide/ledger.md`

### Slices

| Slice | Title | Rows | Status |
|---|---|---|---|
| M007/S01 | Chapters 9 to 11: three whole pieces | GG34, GG86 | done |
| M007/S02 | Chapters 12 and 13: your own engine, JavaScript and Python | GG35, GG36 | done |
| M007/S03 | Reference pages | GG37, GG38 (accepted), GG39 (accepted), GG40 (accepted), GG41 (accepted), GG42 (accepted), GG43 (accepted) | done |

### Definition of done

**M007/S01**

- [x] Each chapter makes its approved piece as a composer works: a plan of the sections, one part at a time, listening between, with a mistake made and found on the way
- [x] Every stage of each piece is a spec that performs, except the mistake, which is refused or sounds as the text says
- [x] Each can be read without the other two
- [x] If a piece changed while its chapter was written, the owner has heard it again and approved it
- [x] The test of a tempo that changes fails for a lost beat and not for a busy machine

**M007/S02**

- [x] Chapter 12 follows the example engine through reading, refusing, declaring, playing ahead and playing live, and says which calls are safe in an audio callback
- [x] Chapter 13 calls the JavaScript module and the Python evaluator, and says what the second leaves out
- [x] Every excerpt is copied from code that CI compiles and runs, and none is typed into the page

**M007/S03**

- [x] There is a page for the C++ interface, made from the headers' own comments, and one for the JavaScript interface
- [x] There is a page of every kind of refusal, each with a spec that causes it and the sentence it gives, and one of what a declaration can say
- [x] All are generated, and each public name appears on one

### Validation

Every token, run on the tree of the last commit of S03, before its evidence was added to it.

| Token | Result |
|---|---|
| `unit` | exit 0: 100% tests passed out of 365 |
| `asan` | exit 0: 100% tests passed out of 365 |
| `gcc` | exit 0: 100% tests passed out of 365 |
| `wasm` | exit 0: 100% tests passed out of 366 |
| `fixtures` | exit 0: tests/fixtures/euclid.json is up to date tests/fixtures/sieves.json is up to date |
| `schema` | exit 0: check_schema: 50 examples, 33 documents and 2267 cases checked |
| `format` | exit 0 |
| `conformance` | exit 0: run_conformance: 2267 cases passed, and 96 specs of the guide compare_command: 2419 cases agree |
| `examples` | exit 0: 100% tests passed out of 2 |
| `guide` | exit 0: ℹ pass 79 ℹ fail 0 |
| `random` | exit 0: compare_random: 12000 specs, 0 differ; 4718 performs, 2462 malformed, 1774 missing-capability, 1181 unknown-name, 851 invalid-argument, 411 passage-length, 391 unsupported, 180 circular-name, 32 period-too-long |
| `doc-discipline` | exit 0 |
| `references` | exit 0 |

CI has not run on these commits, and the branch has not been pushed.

### What a reader will notice

- Chapters 9 to 11 each make one of the three pieces: a plan, a section at a time, one mistake found, the whole piece, and an exercise. Each can be read without the other two.
- A second path, "Your own engine", has chapter 12 on C++ and chapter 13 on JavaScript and Python.
- "Reference" has what a declaration can say, every kind of refusal with a box in which it can be mended, and the two interfaces.
- `docs/library.md` and `docs/javascript.md` are where they were, and shorter. Each says at its start where the rest is.

### To look at twice

- **Nobody but their writer has read the chapters.** That was agreed: the owner reads them now. The music in them is the three pieces as they were heard and approved, and a check holds chapter and file together.
- **The three mistakes are chosen by us.** Chapter 10's is a snare roll that is silent for six bars and then comes at once, and chapter 11's is an accent on half a bar in 7/8.
- **`v7.0.0` was tagged on `main` before this milestone,** with the owner's yes. Until then the page on the library told a reader to fetch `v4.0.0`, with which the engine that it shows does not build.
- **The comments of the public headers changed,** since the reference pages are made of them. Fourteen types and functions had none. No declaration changed but for the names of three parameters.
- **The Python evaluator has no limits.** The library refuses a small spec that asks for a great deal of work, and the evaluator plays it, in many seconds. It was always so. Chapter 13 and the page of refusals now say it.
- **The test of a tempo is less strict when the machine stalls.** It allows a gap only where the page itself was held up, so a stall of the page's own making would be allowed as well. A lost hit is still found.
- **`stratum` has one sentence at each whole piece,** and no chapter teaches it.
- **The last commit of a slice was tested as a temporary commit** with the same content, since the check for drift looks only at commits.
- **The example engine of chapter 12 fetches `v7.0.0`,** and the reference pages describe the library as it is on this branch. Only comments and three names of parameters differ.
- **One line of code is typed into a chapter:** the `import` of the module in chapter 13, since the test loads the module in another way. The commands for a shell are typed too. Every other excerpt is
  copied from code that CI runs.

### Traceability

- `1f049eb` Plan M007: the design and the first slice — M007/S01
- `e1b98b5` M007/S01: The test of the tempo allows for a busy machine — M007/S01; GG86
- `3de3e8c` M007/S01: A chapter can say a tempo, and show a piece of the examples — M007/S01; GG34
- `35014b8` M007/S01: Chapter 9 makes a piece whose parts drift and lock — M007/S01; GG34
- `a55a26f` M007/S01: Chapter 10 makes a track that builds and drops out — M007/S01; GG34
- `b9e0067` M007/S01: Chapter 11 makes a piece whose parts have their own lengths — M007/S01; GG34, GG86
- `0ab03fb` Plan M007/S02: your own engine, JavaScript and Python — M007/S02
- `42d4374` M007/S02: What the chapters on your own engine stand on — M007/S02; GG35, GG36
- `e28a8a2` M007/S02: Chapter 12 builds an engine for drums — M007/S02; GG35
- `e83631f` M007/S02: Chapter 13 calls the library from JavaScript and Python — M007/S02; GG35, GG36
- `672f65f` Plan M007/S03: reference pages — M007/S03
- `497ff58` M007/S03: The two interfaces have pages made from their comments — M007/S03; GG37
- `1a80e27` M007/S03: Every refusal and every member of a declaration has an example — M007/S03; GG37
- `ee66861` M007/S03: The reference pages are on the site — M007/S03; GG37

**Untraced commits:** none.

## Decisions

The contents of `M007-decisions.md`.

### 2026-12-28 — planning M007/S01, S02 and S03

- **Q:** Is the design approved: chapters 9 to 11 build the three approved pieces a section at a time, chapters 12 and 13 are a second path with their text moved out of `docs/library.md` and `docs/javascript.md`, and four
  reference pages are generated? — **A:** Approve, as recommended.
- **Q:** Chapter 12 names a release to fetch, and `v4.0.0` is too old for the later parts of the example engine. Tag a new one? — **A:** Tag `v7.0.0` now, as recommended.
- **Q:** The sound test of a tempo that changes can fail when a machine on GitHub stalls. Mend it in M007? — **A:** Add it to S01, as recommended.
- **Q:** When does the owner read the chapters? — **A:** All at the end, as recommended.
- **Decision:** `v7.0.0` is on `main` as M015 left it — **Why:** its checks had passed there. The example engine was then built from the release as another project would fetch it, and plays.
- **Decision:** the three pieces do not change, so the owner need not hear them again — **Why:** they were approved by ear on 2026-12-24. If one has to change, the work stops.
- **Decision:** the reference pages are in `docs/reference/`, and not in `docs/guide/` as the ledger said — **Why:** what is in `docs/guide/` is a chapter with a number and a path.
- **Decision:** S02 and S03 are planned at their boundaries — **Why:** their plans name text and code that the slices before them write.

### 2026-12-28 — executing M007/S01

- **Decision:** `stratum` is left out of the specs of the sections, and explained in a sentence at the whole piece. **Why:** no chapter teaches it, and it changes no hit
- **Decision:** the test that a box opens with its chapter's tempo came with chapter 9. **Why:** until then no chapter had a tempo to test
- **Decision:** a name in the first column of a table is not broken on a phone. **Why:** the plan of a piece could not be read there otherwise
- **Decision:** the conga of `club.json` has an accent on a pulse where it has no hit. It stays, and chapter 10 says that it does nothing. **Why:** a changed piece would have to be heard again

### 2026-12-28 — executing M007/S02

- **Decision:** `docs/library.md` keeps a part on Python, though chapter 13 has one. **Why:** only it says how a law and a redraw are asked for, which drums do not need
- **Decision:** a change that maps a new document to a file that this branch had changed already is tested on a temporary commit. **Why:** the drift check looks at commits, and not at what is about to be one

### 2026-12-28 — executing M007/S03

- **Decision:** three parameters in `capabilities.h` that had no names got them. **Why:** the page shows the declaration, and a comment cannot speak of what has no name
- **Decision:** the specs on the page of declarations are not live. **Why:** a box has no engine to be refused by, so each would play
- **Decision:** the two refusals that come from the library's `Limits` are not put to the Python evaluator. **Why:** it has no limits, and plays them slowly. Chapter 13 now says so
- **Decision:** the tables of names in `docs/library.md` and `docs/javascript.md` are gone, and `check_documented.py` looks on the new pages. **Why:** a second list by hand would go out of date
