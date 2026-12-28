---
class: gated
---

# M013 — report: A spec can be read as a page

Written at the review gate of `/jk:auto`, from the ledger, git and the decisions file, on branch
`milestone/M013-a-spec-as-a-page` at `fb56320`. The next step is a person reading it and choosing whether
to run `/jk:ship`.

## M013 — A spec can be read as a page

A person can turn any valid groove spec into one web page that lays it out: its parts, its passages, its
arrangement and its densities, to read, print or send to somebody who has none of these tools.

**Demo:** `groovespec page examples/pieces/gathering.json > gathering.html`, opened in a browser with no network, and printed.

Ledger: `docs/plans/guide/ledger.md`

### Slices

| Slice | Title | Rows | Status |
|---|---|---|---|
| M013/S01 | The parts, the arrangement and the densities | GG50, GG51, GG52, GG53, GG54 | done |
| M013/S02 | The passages, and a page worth printing | GG55, GG56, GG57, GG58 (accepted), GG59 (accepted) | done |

### Definition of done

**M013/S01**

- [x] `groovespec page` writes a page for every conformance case that performs. For a refused spec it writes none, and says why and exits as `show` does
- [x] The page is one file that runs no script and asks the network for nothing, and whatever a spec's texts and names hold is shown as text and never becomes markup
- [x] Every lane's pulse, voices, tuning, lengths, dynamics and comment can be read on it, and so can the piece's title, comment, meter and seed
- [x] The entries of an arrangement stand in order, each with its passage, its length and where it starts, and a spec without an arrangement is said to go round
- [x] Every cell of a `grid` can be read back from the density table in figures, and not by its shade alone, whether it holds, moves or is `null`

**M013/S02**

- [x] The design settles, and the owner approves before code: how a rule is put on the page, and which hits are drawn where a law, a break or a change makes one playing of a passage differ from another
- [x] Every statement of every passage can be read on the page with all that it says, and a test fails if the language gains a key that the page leaves out
- [x] The hits drawn agree with `heard`, at every pulse drawn, for every case that performs
- [x] The page of a long piece stays of a size a browser opens at once, and says so wherever it leaves hits out
- [x] It prints on paper without cutting a lane from its hits, and nothing on it is told by colour alone
- [x] The owner has looked at the pages of `gathering.json` and of one of the Greek pieces, and approved them

### Validation

Every token, run on `fb56320` with a clean tree. `fixtures`, `schema`, `examples` and `random` are not tokens of these slices, and were run too.

| Token | Result |
|---|---|
| `format` | exit 0 |
| `doc-discipline` | exit 0 |
| `unit` | exit 0: 100% tests passed out of 365 |
| `asan` | exit 0: 100% tests passed out of 365 |
| `gcc` | exit 0: 100% tests passed out of 365 |
| `wasm` | exit 0: 100% tests passed out of 366 |
| `fixtures` | exit 0: tests/fixtures/euclid.json is up to date tests/fixtures/sieves.json is up to date |
| `schema` | exit 0: check_schema: 50 examples, 33 documents and 2266 cases checked |
| `conformance` | exit 0: run_conformance: 2266 cases passed, and 57 specs of the guide compare_command: 2381 cases agree |
| `examples` | exit 0: 100% tests passed out of 1 |
| `random` | exit 0: compare_random: 12000 specs, 0 differ; 4780 performs, 2388 malformed, 1779 missing-capability, 1229 unknown-name, 846 invalid-argument, 404 unsupported, 367 passage-length, 172 circular-name, 35 period-too-long |
| `guide` | exit 0: ℹ pass 52 ℹ fail 0 |

CI has not run on these commits, and the branch has not been pushed. The push that opens the pull request runs it, on Linux, macOS
and Windows.

### To look at twice

- **Three faults were mended after the owner's approval and the first report**, at the owner's word. All were seen on
  `examples/xenakis-studies/02-achorripsis-196-cells.json`, which has 28 entries. On paper its density table lost entries 19 to 28, and is now printed in
  pieces, one under another. The strip cut the numbers of its entries, and shows them whole. "count 0 of every 1" is now "every pulse".
- **The strip leaves out a passage's name where it has no room for some of it**, as in the First Delphic Hymn on a narrow window. The approved page
  had a cut name there. The table below the strip has them all.
- **This report replaces one written before that.** The commit of the first is in the list below.
- **The branch was rebased at the last pause**, onto a `main` that had gained the sixteen studies of `examples/xenakis-studies/`. There was no conflict, and every token has
  run since. `page` writes a page for each of the sixteen. The page of Achorripsis was looked at, on a screen and in print. The others were only measured for their width in print.
- **Two phrases differ from the approved design**: "counts 3 and 4 of every 8", and "with 7 in place of 8". The owner was shown both and approved.
- **The tests of S02 tasks 1 and 2 were written after the code**, and not before as the plan asks. Faults were planted in the code to
  test them, and `evidence/M013-S02.md` says how many were caught.
- **Three things the new reader stumbled on are left as they are**: entries stand under their passage and so not in order, a fraction
  may be a length or a chance, and a hollow mark does not tell what silenced it.
- **A note held past the end of a row of eight bars** is not carried on to the next row.
- **Only Chrome has opened and printed the page in tests.** Safari and Firefox have not been tried with it here.

### Traceability

- `69fe365` Plan M013: a spec as a page, its design and both slices — M013/S01
- `a405105` M013/S01: `groovespec page` writes a spec's parts, arrangement and densities as a web page — M013/S01; GG50,GG52,GG53,GG54
- `e3120a6` M013/S01: The page of a spec is opened in a browser, with no network — M013/S01; GG51
- `33efdf2` M013/S02: The page has every rule of a spec in words — M013/S02; GG56
- `66cb60a` M013/S02: The page draws the hits of every playing that differs — M013/S02; GG55
- `a7673f0` M013/S02: The page holds together on paper, and the owner has approved it — M013/S02; GG57
- `83e9f4b` M013: The report of the milestone, for its review gate — M013/S02
- `fb56320` M013/S02: A long piece keeps its densities on paper, and its numbers in the strip — M013/S02; GG57

**Untraced commits:** none.

## Decisions

The contents of `M013-decisions.md`.

### 2026-12-27 — planning M013

- **Decision:** one design covers both slices, and was put to the owner with mock-ups made from `gathering.json`, `club.json` and the First Delphic Hymn as modes — **Why:** how a page looks is better judged than described.
- **Q:** Which hits does the page draw, where one playing of a passage differs from another: every playing that differs, the first playing, or the rule alone with its uncertain hits hollow? — **A:** Every different playing, as recommended. One passage was shown drawn in all three ways.
- **Q:** How is each lane's rule written: in words, as in the JSON, or both? — **A:** In words, as recommended.
- **Q:** Are the design and the look of the mock-ups approved, so that both slices can be built? — **A:** Approve.
- **Decision:** `--seed` is taken, and `--engine` and `--bars` are not — **Why:** a seed changes what the page draws. Whether an engine can play a spec is what `check` is for, and a page is of the whole piece.
- **Decision:** rows that are the same are drawn once with their number — **Why:** the owner asked that of `show` in M005.
- **Deferred:** whether the real pages of `gathering.json` and one Greek piece are approved waits at `M013/S02` task 3 — **Why:** only the owner can say.

### 2026-12-27 — executing M013/S01

- **Decision:** the arrangement table gives each entry's bars, counted through the piece as `show` counts them, and its start and length in whole notes — **Why:** the first is the number `--bars` takes, and the second is exact where a passage is cut short or has no meter.
- **Decision:** the density table marks a cell whose passage does not play the lane with "not played here" — **Why:** a chance there has no effect, and the figure alone would mislead.
- **Decision:** the README and chapter 8 of the guide got their lines on `page` with task 1, and not with task 2 as planned — **Why:** the drift check asks for both in the change that touches the command.

### 2026-12-27 — executing M013/S02

- **Decision:** a level of the meter is "each bar of the meter", and a scale is "in members of the scale *field* counted from step 0" — **Why:** the design left both open, and the member numbers mean nothing without where they count from.
- **Decision:** the rules of a lane that its passage does not play are shown, with a line that they change nothing — **Why:** every statement is to be readable, and the rules alone would suggest that the lane sounds.
- **Decision:** a note is drawn as long as it sounds, so the next hit of its lane that sounds cuts it short, and a row ends it too — **Why:** the language gives a lane one line. A note held into the next row of eight bars is not carried over, which its start and its rule still tell.
- **Decision:** the playings of one passage share one scale, and each passage has its own — **Why:** it is within a passage that playings are compared.
- **Decision:** a hollow mark stands at the height the hit would have had — **Why:** the voice, step and loudness of a silent hit are decided by the language as if it sounded.
- **Decision:** a bar with very few pulses counts for more than them against the limit of 65,536 — **Why:** its row of drawings takes as much of a page as a full one.
- **Decision:** what a reader new to the project got wrong from the page of `gathering.json` alone is mended in its words. "3 and 4 of every 8" is "counts 3 and 4 of every 8", since it read as so many out of eight. "with 8 made 7" is "with 7 in place of 8". Chance "chooses", and only pictures are "drawn". The key says that counts start at 0, that bars are those of the passage, that a silent hit takes its turn, and that a note ends where the next sounds — **Why:** the plan asks for what misleads to be mended. The first two change words in the table of the design, which the owner approved, so the owner is shown them.
- **Decision:** left as they are, of what the reader found: entries stand under their passage and so not in order, a fraction may be a length or a chance, and which of several causes silenced a hit is not marked — **Why:** the first is the approved layout, the second is how a spec writes both, and the third is in the rules beside the lane.
- **Decision:** in print the lanes of a row of bars stay together, but for the first of a passage, which has the rules beside it — **Why:** with its rules it is often most of a sheet.
- **Q:** (deferred from planning) Are the real pages of `gathering.json` and the First Delphic Hymn approved as they are, with the two changes to the approved wording? — **A:** "yes, approved - close the slice and write the report".

### 2026-12-27 — after the report of M013, before it ships

- **Q:** Are three faults seen on the page of the Achorripsis study mended in this milestone, or does it ship as it is: a wide density table loses columns on paper, the strip cuts the numbers of its entries, and "count 0 of every 1" is not plain? — **A:** "yes", to mending them.
- **Decision:** a table is in pieces only on paper, and only where its entries do not fit; the longest figure in it says how many do — **Why:** on a screen the table scrolls, and one table is easier to read across. The page holds such a table twice, once for each.
- **Decision:** `{"residue": [1, [0]]}` is "every pulse" for what a lane plays, and "every count" elsewhere — **Why:** elsewhere it may be of the steps of a scale.
- **Decision:** an entry too short for some of its passage's name has only its number in the strip — **Why:** the table below has the name, and a lone "…" says nothing.
