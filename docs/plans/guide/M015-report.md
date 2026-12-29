---
class: gated
---

# M015 — report: The guide looks like Poly's

Written at the review gate of `/jk:auto`, from the ledger, git and the decisions file, on branch
`milestone/M015-looks-like-poly` at `4ccf96e`. The next step is a person reading it and choosing whether
to run `/jk:ship`.

## M015 — The guide looks like Poly's

A reader who comes from Poly's guide to this one knows where they are: the same way round the site, the same type and
colours, modern and academic, on a screen, on a phone and in the dark. Nothing that the guide can do today is lost.

**Demo:** A reader opens a chapter from the sidebar, finds a word with the search, switches to dark, changes a spec and plays it. Then
they open a page that `groovespec page` wrote, with no network, and it is plainly of the same family.

Ledger: `docs/plans/guide/ledger.md`

### Slices

| Slice | Title | Rows | Status |
|---|---|---|---|
| M015/S01 | The guide is built with Starlight | GG77, GG78, GG79, GG80 | done |
| M015/S02 | The look | GG81, GG82, GG83 | done |
| M015/S03 | The page of a spec | GG84, GG85 (accepted) | done |

### Definition of done

**M015/S01**

- [x] Astro and Starlight build the site from the same files in `docs/`, which still read as plain Markdown on GitHub, and every address that the published site has today still leads to the same page and heading
- [x] Every page has the list of chapters, its own contents, the search and the switch between light and dark, and all can be used with the keyboard and on a phone
- [x] The search finds a word in a chapter and in the references, and asks nothing of any other site
- [x] The notice, the live specs, the exercises, the empty page, the references, the release described and the licences are all there, and every test of the guide that is not about the old frame passes unchanged
- [x] A page can still load nothing from another site and send nothing to one, and a test fails when the policy is loosened or a script that it does not name is added
- [x] Every licence among the packages is one that we accept by name, with the reason written down, and the notices have those of all that is served, the fonts among them

**M015/S02**

- [x] The pages have the type and colours of Poly's guide, in light and dark, and headings are 2 to 4 points smaller than in the trial
- [x] The editor, the grid, its buttons and its messages have the same colours, and nothing is told by colour alone
- [x] The check for accessibility finds no fault in any page, in light or dark, with a piece playing and with a mistake
- [x] The fonts are served by the site itself, and a page without them can be read and loses nothing
- [x] One page says what the colours, type and sizes are and what each is for, and where ours differ from Poly's and why, and a change to the stylesheet without it is refused
- [x] The owner has looked at a chapter, the empty page and the references, in light, in dark and on a phone, and approved them

**M015/S03**

- [x] The page that `groovespec page` writes has the colours of the style guide, in light and dark, and serif text with fonts that the reader's machine has
- [x] It is still one file that runs no script and asks the network for nothing, and every test of M013 passes
- [x] In print it is still black on white, with no lane cut from its hits
- [x] The colours of the site and of the page are compared by a test, so that one cannot change without the other
- [x] The owner has looked at the pages of `gathering.json` and of one of the Greek pieces, and approved them

### Validation

Every token, run on `2189e99` with a clean tree. The commits after it change only the ledger, plans, evidence, decisions and this report.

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
| `guide` | exit 0: ℹ pass 72 ℹ fail 0 |
| `random` | exit 0: compare_random: 12000 specs, 0 differ; 4718 performs, 2453 malformed, 1819 missing-capability, 1173 unknown-name, 824 invalid-argument, 403 passage-length, 398 unsupported, 184 circular-name, 28 period-too-long |
| `doc-discipline` | exit 0 |
| `references` | exit 0 |

CI has not run on these commits, and the branch has not been pushed.

### What a reader will notice

- The guide has the frame of Poly's: a bar with a search, the chapters on the left, the page's sections on the right, and a choice of light, dark or the system's.
- Paper, ink and teal, with Source Serif for text, Inter for menus and buttons, and JetBrains Mono for specs. Headings are 38, 31 and 25 pixels, and 31, 25 and 20 on a phone.
- The page that `groovespec page` writes has the same colours, and a serif of the reader's machine.
- Every address of the published site still leads to the same place: 11 pages, with 93 places in them.

### To look at twice

- **Added after the review: one fault was found by CI and mended.** Every run above was on a Mac. On Linux and Windows the search button shows Ctrl and not ⌘, and its text had no space between the words, which the check for accessibility refuses. The spaces are now put in, and a test looks at the button as each of the three systems. The evidence of M015/S01 has the runs.
- **A test of what is heard was changed after the review.** It failed in one of two runs on GitHub, most likely because the machine held the page up. It now allows a longer gap between hits only where that happened, and finds lost beats that it missed before. The player was not changed. The page's own slow work would be excused in the same way.
- **It has not been on GitHub Pages.** The site was tried only on this machine, under the address it has there. A merge to `main` publishes it.
- **The policy of the pages is looser than it was,** because the search needs it. A page may now ask its own site for the search's files. It still asks no other site for anything, and a test tries that on every page.
- **Six scripts inside the pages are allowed by name.** An update of Starlight that changes one stops the build until a person has read it and named it again.
- **`sharp` is accepted by name,** for the build only. Parts of it are under LGPL-3.0. It is switched off, and nothing of it is served.
- **Three faults of Starlight are mended by us.** They are a dark page without JavaScript, a search button whose name leaves out its keys, and errors in a browser that keeps nothing. For the first the build stops when Starlight changes it, and tests hold the other two.
- **The built site is 2.9 MB, and was 1.0 MB.** The search and the fonts are most of the difference, and a reader loads the search only on searching.
- **Two pages have another title in the browser's tab:** "Write grooves as text" and "Your own spec".
- **One line of M013's tests changed,** the one that named the old grey of the page of a spec.
- **The last commit of S02 fails `doc-discipline` by itself.** It names an evidence file that the next commit adds. A squash merge leaves no trace of it.
- **The faces of the page of a spec depend on the reader's machine.** It was looked at on a Mac, where the serif is Charter.

### Traceability

- `1f5b5a6` Plan M015: the design and the three slices — M015/S01
- `38c1656` M015/S01: The packages for Starlight, and the licences they come under — M015/S01; GG80
- `7370517` M015/S01: The guide is built with Starlight — M015/S01; GG77
- `88d4597` M015/S01: The search asks only this site, and the policy is tried on every page — M015/S01; GG77, GG78, GG79, GG80
- `0f908d4` M015/S02: The pages have the type and colours of Poly's guide — M015/S02; GG81, GG82
- `78c5e7a` M015/S02: The live specs have the look of the page round them — M015/S02; GG81
- `b87cac1` M015/S02: A style guide for the site and the tools — M015/S02; GG83
- `cb6438d` M015/S02: The owner has approved the look — M015/S02; GG81, GG82, GG83
- `2189e99` M015/S03: The page of a spec has the look of the site — M015/S03; GG84
- `4ccf96e` M015/S03: The owner has approved the page of a spec — M015/S03; GG84

**Untraced commits:** none.

## Decisions

The contents of `M015-decisions.md`.

### 2026-12-28 — the shape of M015

- **Q:** Is a milestone right, before M007 and in three slices: the move to Starlight, the look, and the tools? — **A:** Yes.
- **Q:** Is search wanted? Without it, pages could go on refusing every request. — **A:** Yes.
- **Q:** What is "the toolset"? — **A:** "starlight + Astro and the page output".
- **Q:** Do the pictures of the trial look right? The headings may be large. — **A:** "we should come down 2-4 points for headings".
- **Decision:** Poly's guide is the model, and not the design system of jk.digital — **Why:** the owner named Poly and an academic style. The other is dark only, with a blue accent and no serif. The owner was told, and did not object.
- **Decision:** the colours of Poly are used as values, and its stylesheet and components are not copied — **Why:** they are under the GPL, and this repository is Apache-2.0.

### 2026-12-28 — planning M015/S01, S02 and S03

- **Q:** Is the design approved: Starlight reads the Markdown as it is, the addresses stay, Poly's paper, teal and fonts, and headings of 38, 31 and 25 pixels? — **A:** Approve, as recommended.
- **Q:** Where does the notice stand, above everything as today or under the bar and above the title as in Poly? — **A:** Where Poly has it, as recommended.
- **Q:** May the build accept `sharp`, which Astro installs, with parts under LGPL-3.0? It is switched off, and nothing of it is served or kept here. — **A:** Accept it by name, as recommended.
- **Q:** When does the owner look, after S02 and again after S03, or once at the end? — **A:** Two stops, as recommended.
- **Decision:** the five scripts that Starlight writes into a page are named by hand and not by whatever the build finds — **Why:** a list made by the build would let in any script, and prove nothing.
- **Deferred:** the approval of the site's look waits at `M015/S02` task 3, and that of the page of a spec at `M015/S03` task 2 — **Why:** only the owner can say, and on real pages.

### 2026-12-28 — executing M015/S01

- **Decision:** the site has a page of its own for an address that is not there — **Why:** Starlight's has no list of chapters and no way on.
- **Decision:** the titles of two pages in the browser's tab are now those at the head of the page, "Write grooves as text" and "Your own spec" — **Why:** Starlight has one title for both. The list of chapters still says "Empty page".
- **Decision:** what Starlight does badly is mended on our side: a dark page without JavaScript, a search button whose name leaves out its keys, and errors where the browser keeps nothing — **Why:** the old site had none of these faults. The build stops when Starlight no longer writes what is mended.
- **Decision:** the site has a small plain icon, three bars — **Why:** Starlight's pages ask for one, and a page that asks for a missing file fails our tests. It is not a logo.

### 2026-12-28 — executing M015/S02

- **Q:** Do you approve this look? (Seven pictures of the site were sent, in light, in dark and on a phone, and the site was served on this machine.) — **A:** Approved; close S02 and start S03.
- **Decision:** the colours are in a file of their own, `colours.css` — **Why:** the page of a spec is compared with it by a test.
- **Decision:** what can be typed in, and buttons, have a colour of their own, a little lighter than the paper in light and darker in dark — **Why:** they are told from the page round them.
- **Decision:** the live specs are light on a light page, where Poly's code is dark on both — **Why:** the editor and the grid are one box, and are read with the text.

### 2026-12-28 — executing M015/S03

- **Q:** Do you approve these pages? (The pages of `gathering.json` and the First Delphic Hymn were sent, with pictures of them in light, in dark and in print, and were served on this machine.) — **A:** Approved; close S03 and write the report.
- **Decision:** the shading of the densities has a colour of its own, `shade`, and the figures over it are in the colour of the text — **Why:** the other tint is too faint to see as a height, and the figures were under the contrast that we ask for.
- **Decision:** hits on the page of a spec stay in the colour of the text, accented or not — **Why:** the page tells an accent by its height, as it did, and its key says so.
- **Decision:** one line of M013's tests changed, the one that named the old grey — **Why:** it makes that grey faint on purpose, and has to find it first.
- **Correction:** the section on M015/S01 says that the build stops when Starlight no longer writes what is mended. That is so for one of the three, the dark page without JavaScript. The search button's name and the browser that keeps nothing are held by tests of the site.

### 2026-12-28 — after the review, M015/S01

- **Q:** The `guide` check failed on GitHub, on the search button as Linux and Windows show it. Mend it on this branch, run every check again, push, and merge if every check on GitHub passes? — **A:** Yes.
- **Decision:** the page puts a space before each key on the button, and a test looks at the button as each of the three systems — **Why:** a Mac shows another key, so no run on this machine could find the fault.
- **Q:** One of two runs of `guide` then failed on GitHub, in a test of what is heard, most likely because the machine held the page up. Change the test so that it allows a gap only where the page was held up, run every check again, push, and merge if every check on GitHub passes? — **A:** Yes.
- **Decision:** the same test now looks at the hat and the clap alone — **Why:** a clap that was lost at the same time as a kick was not seen.
