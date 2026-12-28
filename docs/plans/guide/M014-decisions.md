---
class: gated
---

# M014 — decisions

Append-only. Every question asked while planning and executing M014, its answer,
and every choice made on the owner's behalf.

## 2026-12-28 — the shape of M014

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

## 2026-12-28 — planning M014/S01

- **Q:** Is the design right: a notice on every page from the template, printed too, a References page in the menu that lists every published work with what it is cited for, and every entry "Not yet checked" at first? Does the notice stand above the menu or below it? — **A:** Approve, notice at the top.
- **Decision:** S02 to S04 are planned at their boundaries — **Why:** each is about what the one before it finds. Their questions are answered below and above.
- **Decision:** the run stops when S01 is done, for `/jk:ship --slice M014/S01` — **Why:** S01 is a pull request of its own, and more work on the branch would be in it.
- **Decision:** the references page lists published works. The programs and formats of the survey stay in §9 of the language design, which S02 links to their sources — **Why:** they are not works that are cited for a claim about music, and a survey is read as a table.

## 2026-12-28 — answers for M014/S02 and M014/S04

- **Q:** S02: can it start, once S01 is merged, with the copies now in the folder, and the 2007 arXiv preprint for Demaine and others (2009)? — **A:** Yes, cite the preprint, as recommended.
- **Q:** S04: where does the weekly report of dead links go? — **A:** One GitHub issue, as recommended: opened when a link dies, updated each week, and closed when all are well.

## 2026-12-28 — executing M014/S01

- **Decision:** Haynes (2009), and the works proposed for chapters 2 and 7, have no entry yet — **Why:** nothing cites them. S03 adds each with the claim it bears.
- **Decision:** the two dead links to Goldsmiths went in S01, with the lists they stood in — **Why:** the entries needed an address, and the university's present site has both papers. S02 still opens and compares them.
- **Decision:** the README's list of documents names the references — **Why:** someone who reads on GitHub does not see the site's notice.

## 2026-12-28 — planning M014/S02

- **Decision:** a verdict says whether the whole work, a part of it or only a record of it was opened — **Why:** the slice asks for it, and "checked" alone would hide the difference.
- **Decision:** S02 checks the work and its subject, and S03 whether each claim is on the page it is cited from — **Why:** they fail in different ways, and the page of references says which one its verdict means.

## 2026-12-28 — executing M014/S02

- **Decision:** the row of small Euclidean libraries left the survey — **Why:** it named none, so there was nothing to link or check, and its verdict was to ignore them.
- **Decision:** the survey says which licenses were not checked: SoundFont 2, DLS, Live Sets, MIDI 2.0 and MPE — **Why:** they are read for ideas and nothing would be copied from them. Saying so is truer than the "proprietary" and "various" that stood there.
- **Decision:** the works that the survey's own sources cite, such as Witek's, got no entry — **Why:** what the row says is what the tool's own source says of itself.

## 2026-12-28 — executing M014/S03

- **Decision:** study 13 follows Haynes's printing of the second formula of *Psappha*, and its MIDI file was made again — **Why:** the score that both works print has the three hits which the other printing lacks. The case `moduli-psappha-published` keeps the other printing, and says so.
- **Decision:** the 808 is gone from the examples of drums that are tuned — **Why:** nothing we had read says that its bass drum is, and toms make the same point.
- **Decision:** a remark that cites nothing, on what drummers usually play or on how a rhythm feels, is said to be ours in one place, on the references page — **Why:** a note at each of them would bury the lessons, and none of them is a claim about a work, a place or a tradition.
- **Decision:** two pages of Wikipedia are cited, for the scholars on the Seikilos epitaph and for the date of the *Orestes* papyrus — **Why:** they are what was read. Each link is to the version that was read, and the entry says that it is Wikipedia.

## 2026-12-28 — planning M014/S04

- **Decision:** a citation is a surname and a year, or the address of a paper — **Why:** a search of the tree found that every work is named so, and a check that guessed at titles would cry wolf and be switched off. What it cannot see is said on the page about citing.
- **Decision:** a site that does not answer three times counts as dead in the weekly report, under a heading of its own, and one that refuses scripts does not — **Why:** a server that was switched off never says 404, and a page behind a 403 is there for a reader.
- **Decision:** the report runs only by its schedule and by hand from `main`. The run by hand that the row asks for is made on this machine, without an issue — **Why:** GitHub offers a workflow to be started only once it is on the default branch, and opening an issue is for the owner to see first.
