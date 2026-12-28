---
class: gated
---

# M014 — report: Everything we cite can be checked

Written at the review gate of `/jk:auto`, from the ledger, git and the decisions file, on branch
`milestone/M014-everything-we-cite` at `e40c8f4`. The next step is a person reading it and choosing whether
to run `/jk:ship`.

## M014 — Everything we cite can be checked

A reader of anything in this repository can tell what is taken from published work and from where, can open that work, and
will find that it says what we say it does. Every page of the site says that it is unfinished and experimental.

**Demo:** A reader opens any page of the site, sees the notice, follows it to the references, and from there opens a work and finds
the page that a chapter cites. A citation with no entry, or an entry nobody has checked, is then added on purpose, and CI refuses it.

Ledger: `docs/plans/guide/ledger.md`

### Slices

| Slice | Title | Rows | Status |
|---|---|---|---|
| M014/S01 | Every page says what it is, and where its sources are | GG60, GG61, GG62, GG63, GG74 | done |
| M014/S02 | Every work we cite is the work we say it is | GG64, GG75, GG65, GG66 | done |
| M014/S03 | Every claim is what its source says | GG67, GG68, GG76, GG69 | done |
| M014/S04 | It stays that way | GG70, GG71, GG72, GG73 (accepted) | done |

S01 is on `main` already, by pull request 31. This branch has the other three.

### Definition of done

**M014/S01**

- [x] Every page of the site, the first page, the empty page and the references among them, shows the approved notice above its content, with a link to the references, and a page added later has it without anyone remembering
- [x] The notice can be read without JavaScript, by a screen reader, in light and dark, on a phone and on paper, and does not cover what is under it
- [x] The site has a page of references. It lists every work cited in the guide, the README, the language design, the examples, the conformance cases and the code, each marked as checked or not yet checked
- [x] The page says that nothing there is original research, and that the works and not this site are to be relied on
- [x] `M014-downloads.md` lists every work and link on that page, with where to get each and the file name to save it under, and says which cannot be had, so that the owner can download them
- [x] `research-provenance` runs in CI over the documents, the README and the examples' READMEs, and has been seen to fail on a citation with no entry

**M014/S02**

- [x] Every entry has been compared with the work itself, in the owner's stored copy wherever there is one: that it exists, its authors, title, year and place of publication, and that its subject can bear what it is cited for
- [x] Every entry records its verdict, the date, what was opened, and whether that was the work, a part of it or only a record of it
- [x] Every entry's link leads to the work or, where that cannot be opened, says what it leads to. The two dead links to Goldsmiths are replaced
- [x] No entry is cited as read that was not. One known through another work is cited as quoted there
- [x] Every system in the survey of §9 is linked, with its licence and description checked at its own source on a date given
- [x] No text or figure of a work, and no copy of one, is added to the repository

**M014/S03**

- [x] Every statement about music, its history or its theory in the guide, the README, the language design, the living parts of the visions, the examples, the conformance cases and the code cites a work with its page or section, is said to be our own choice or summary, or is gone
- [x] Each cited place has been read in those copies, and a list in the evidence says for each claim what was found there
- [x] The numbers in the specs of the Xenakis studies and the Greek and Byzantine pieces have been compared with the pages they are cited from, and whatever differed is mended or explained
- [x] The two published readings of the second formula of *Psappha* are both cited, their difference is stated, and the design, the cases `moduli-psappha` and `moduli-psappha-published` and study 13 claim no more than they support
- [x] A term is credited to whoever is known to have made it, and nothing about a living tradition claims more than its source does
- [x] Every page that summarises published work declares `provenance: research` where it can carry front matter, and says which of its claims are sourced and which are ours

**M014/S04**

- [x] CI refuses a work named in a document, a spec, a case or a comment that has no entry, an entry without a verdict, and an entry that nothing cites, and each has been seen to fail
- [x] That check uses no network, and an exception to it carries its reason in the same place
- [x] Each week a report says which links no longer lead to a page, telling a site that refuses scripts from a page that is gone. It blocks nothing
- [x] The drift map ties the references to the examples and cases that cite them, so that a new study cannot arrive without its sources
- [x] A page says how to add a citation and what counts as having checked it

### Validation

Every token, run on `e40c8f4` with a clean tree.

| Token | Result |
|---|---|
| `unit` | exit 0: 100% tests passed out of 365 |
| `asan` | exit 0: 100% tests passed out of 365 |
| `gcc` | exit 0: 100% tests passed out of 365 |
| `wasm` | exit 0: 100% tests passed out of 366 |
| `fixtures` | exit 0: tests/fixtures/euclid.json is up to date tests/fixtures/sieves.json is up to date |
| `schema` | exit 0: check_schema: 50 examples, 33 documents and 2267 cases checked |
| `format` | exit 0 |
| `conformance` | exit 0: run_conformance: 2267 cases passed, and 57 specs of the guide compare_command: 2382 cases agree |
| `examples` | exit 0: 100% tests passed out of 1 |
| `guide` | exit 0: ℹ pass 54 ℹ fail 0 |
| `random` | exit 0: compare_random: 12000 specs, 0 differ; 4708 performs, 2407 malformed, 1767 missing-capability, 1292 unknown-name, 868 invalid-argument, 381 passage-length, 370 unsupported, 170 circular-name, 37 period-too-long |
| `doc-discipline` | exit 0 |
| `references` | exit 0 |

CI has not run on these commits, and the branch has not been pushed.

### What was wrong, and is mended

- **The second formula of *Psappha*** was printed two ways, and we had followed the one that the score does not support. Study 13 and its MIDI file changed.
- **The date of the *Orestes* papyrus** was a guess. It is of the 3rd century BC. The Hymn to the Sun is given to Mesomedes by one editor and to Dionysius by another, and we had named only the first.
- **Two numbers in the table of cents** of the pieces as modes: 7.3 is 7.5, and 9.6 is 9.4.
- **"A new order every time"** in *Shaar*: there are six orders, and each comes twice.
- **The vision** had the third layer of *Psappha* one pulse late, and it is one pulse early.
- **Statements with no source** are gone, among them the "15 seconds" of *Achorripsis*, "court musician", "128 BC in recent work", and an 808's bass drum as a drum that is tuned.
- No other number, note or rhythm in a spec was wrong. All sixteen Xenakis studies and all ten Greek and Byzantine pieces were compared with their pages.

### To look at twice

- **The weekly report has never run on GitHub.** It can start only once it is on `main`. Then it runs each Monday, may open an issue in the repository, and writes over that issue by itself. It can be
  started by hand from the Actions page.
- **One link gave no answer on 2026-12-28:** <https://hdl.handle.net/1808/32765>, for Haynes (2009). The copy in the owner's folder came from it, so it was there. If it is still down, the first report will open an issue about it.
- **Notes were compared by eye, by Claude and nobody else.** The evidence says which page each piece was compared with, so that a person can repeat any of them.
- **The check sees a work by its surname and year, or by its address.** A work named in any other way, and a claim that its source does not support, are for a reader to find. `docs/citing.md` says so.
- **Two pages of Wikipedia are cited**, each by the version that was read, for what scholars say of the Seikilos epitaph and for the date of the *Orestes* papyrus.
- **A remark that cites nothing** on how drummers play or how a rhythm feels is said to be ours in one place, on the references page, and not where it stands.
- **Four files were added to the owner's folder of copies** in S03, besides `gibson-2022.pdf`: `steele-2014.pdf`, `splitmix64.c`, `rfc9923.txt` and `orestes-papyrus-wikipedia.txt`.

### Traceability

- `4acb8a0` M014/S02: Every work we cite has been opened, and says so — M014/S02; GG64, GG65, GG75
- `e5c8dfa` M014/S02: The survey of other systems says what their own sources say — M014/S02; GG66
- `bd18f9f` M014/S03: Psappha's second formula was printed two ways, and the score decides — M014/S03; GG76
- `326fd35` M014/S03: Every number of the Xenakis studies agrees with its page — M014/S03; GG68
- `f6e5b4a` M014/S03: Every note of the Greek and Byzantine pieces agrees with its page — M014/S03; GG68
- `c1fa5d3` M014/S03: Every statement about music has a source, or says that it is ours — M014/S03; GG67, GG68, GG69, GG76
- `e62b0d8` M014/S04: A work that is cited anywhere has an entry, and every entry is cited — M014/S04; GG70
- `7862512` M014/S04: Each week an issue says which links have died — M014/S04; GG71
- `8f78908` M014/S04: A new study cannot arrive without its sources — M014/S04; GG72
- `e40c8f4` M014/S04: A page says how to cite a work, and what counts as checked — M014/S04; GG70, GG71, GG72, GG73

**Untraced commits:** none.

## Decisions

The contents of `M014-decisions.md`.

### 2026-12-28 — the shape of M014

- **Q:** Is the milestone right, before M007 and in four slices: notice and references page, check every work, trace every claim, checks that keep it so? — **A:** Yes, notice live first, as recommended. S01 is a pull request of its own and the other three follow in a second.
- **Q:** What does the notice say? It is always shown, has no close button and links to the references. — **A:** Two sentences, as recommended: "Under construction and subject to change. Any music theory here is included for experimental purposes: always refer to the references."
- **Q:** What happens to a claim whose source nobody can open, such as Xenakis's *Formalized Music* or Flint's 1993 study? — **A:** Cite what was read, as recommended, with "as quoted in". A claim with no source that can be opened is removed.
- **Q:** What happens to the survey of other systems and their licences in §9 of the language design? — **A:** Check and link every row, as recommended. "Nobody has formalized" and "novel" become what the survey found, or go.
- **Decision:** plans, reports, decisions and evidence are not audited — **Why:** they are dated records, and changing them would falsify what was thought at the time.
- **Decision:** nothing that blocks a merge fetches a link — **Why:** the skill of jk-standards advises against it, and one of our own cited sites already answers a script with 403.
- **Added by the owner:** a list of all the links we reference, to be downloaded and stored, so that the works can be checked offline. — It is `M014-downloads.md`. S01 completes it, and S02 waits for the copies.
- **Decision:** the copies are kept outside the repository — **Why:** it is public, and most of the works are in copyright. The evidence records each file's name and SHA-256, so that what was checked can be told later.
- **Q:** Is Haynes (2009) recorded in place of Flint (1993), and its disagreement with Besada (2021) over the second formula of *Psappha* as a finding for S03? — **A:** Yes. It is GG76.
- **Added by the owner:** Ariza's paper for the International Computer Music Conference stands in for Ariza (2005) — **Why it can:** the survey names Ariza only for the model behind music21's `sieve` module. That module's own file gives Ariza as its author and names no paper, so "after Ariza (2005)" goes, and the entry says that Ariza wrote the module and described the model.

### 2026-12-28 — planning M014/S01

- **Q:** Is the design right: a notice on every page from the template, printed too, a References page in the menu that lists every published work with what it is cited for, and every entry "Not yet checked" at first? Does the notice stand above the menu or below it? — **A:** Approve, notice at the top.
- **Decision:** S02 to S04 are planned at their boundaries — **Why:** each is about what the one before it finds. Their questions are answered below and above.
- **Decision:** the run stops when S01 is done, for `/jk:ship --slice M014/S01` — **Why:** S01 is a pull request of its own, and more work on the branch would be in it.
- **Decision:** the references page lists published works. The programs and formats of the survey stay in §9 of the language design, which S02 links to their sources — **Why:** they are not works that are cited for a claim about music, and a survey is read as a table.

### 2026-12-28 — answers for M014/S02 and M014/S04

- **Q:** S02: can it start, once S01 is merged, with the copies now in the folder, and the 2007 arXiv preprint for Demaine and others (2009)? — **A:** Yes, cite the preprint, as recommended.
- **Q:** S04: where does the weekly report of dead links go? — **A:** One GitHub issue, as recommended: opened when a link dies, updated each week, and closed when all are well.

### 2026-12-28 — executing M014/S01

- **Decision:** Haynes (2009), and the works proposed for chapters 2 and 7, have no entry yet — **Why:** nothing cites them. S03 adds each with the claim it bears.
- **Decision:** the two dead links to Goldsmiths went in S01, with the lists they stood in — **Why:** the entries needed an address, and the university's present site has both papers. S02 still opens and compares them.
- **Decision:** the README's list of documents names the references — **Why:** someone who reads on GitHub does not see the site's notice.

### 2026-12-28 — planning M014/S02

- **Decision:** a verdict says whether the whole work, a part of it or only a record of it was opened — **Why:** the slice asks for it, and "checked" alone would hide the difference.
- **Decision:** S02 checks the work and its subject, and S03 whether each claim is on the page it is cited from — **Why:** they fail in different ways, and the page of references says which one its verdict means.

### 2026-12-28 — executing M014/S02

- **Decision:** the row of small Euclidean libraries left the survey — **Why:** it named none, so there was nothing to link or check, and its verdict was to ignore them.
- **Decision:** the survey says which licenses were not checked: SoundFont 2, DLS, Live Sets, MIDI 2.0 and MPE — **Why:** they are read for ideas and nothing would be copied from them. Saying so is truer than the "proprietary" and "various" that stood there.
- **Decision:** the works that the survey's own sources cite, such as Witek's, got no entry — **Why:** what the row says is what the tool's own source says of itself.

### 2026-12-28 — executing M014/S03

- **Decision:** study 13 follows Haynes's printing of the second formula of *Psappha*, and its MIDI file was made again — **Why:** the score that both works print has the three hits which the other printing lacks. The case `moduli-psappha-published` keeps the other printing, and says so.
- **Decision:** the 808 is gone from the examples of drums that are tuned — **Why:** nothing we had read says that its bass drum is, and toms make the same point.
- **Decision:** a remark that cites nothing, on what drummers usually play or on how a rhythm feels, is said to be ours in one place, on the references page — **Why:** a note at each of them would bury the lessons, and none of them is a claim about a work, a place or a tradition.
- **Decision:** two pages of Wikipedia are cited, for the scholars on the Seikilos epitaph and for the date of the *Orestes* papyrus — **Why:** they are what was read. Each link is to the version that was read, and the entry says that it is Wikipedia.

### 2026-12-28 — planning M014/S04

- **Decision:** a citation is a surname and a year, or the address of a paper — **Why:** a search of the tree found that every work is named so, and a check that guessed at titles would cry wolf and be switched off. What it cannot see is said on the page about citing.
- **Decision:** a site that does not answer three times counts as dead in the weekly report, under a heading of its own, and one that refuses scripts does not — **Why:** a server that was switched off never says 404, and a page behind a 403 is there for a reader.
- **Decision:** the report runs only by its schedule and by hand from `main`. The run by hand that the row asks for is made on this machine, without an issue — **Why:** GitHub offers a workflow to be started only once it is on the default branch, and opening an issue is for the owner to see first.
