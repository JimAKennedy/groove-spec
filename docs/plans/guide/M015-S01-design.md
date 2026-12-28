---
class: gated
---

# M015 — design: the guide on Starlight, with the look of Poly's

**Slices:** M015/S01, M015/S02 and M015/S03 of `docs/plans/guide/ledger.md`

What is said here to work was tried on 2026-12-28 in two trial builds, which are not kept.

## Ways it could be built

| Way | For | Against |
|---|---|---|
| **A. Starlight reads our Markdown through a loader of our own** (chosen) | `docs/` stays as it is. The code that turns a chapter into HTML today, with its live specs, links and heading addresses, goes on doing so | A loader of about forty lines, on an interface that Astro documents |
| B. The chapters become `.mdx` in the site, as Poly's are | The usual way, with components in the text | The chapters would no longer read as plain Markdown on GitHub, and every check that reads them would change |
| C. Our own build stays, with a stylesheet that imitates Starlight | No new packages | A sidebar, a search and a theme switch to write and keep, and it would drift from Poly's |

## S01: the frame

- **Build.** `tools/check_guide.py` and its token stay. `web/site/build.mjs` runs Astro, then bundles the live editor as today, then puts the policy on each page.
  Versions are pinned exactly, at those that Poly has. CI's Node goes from 22 to 24, as Poly's.
- **Pages.** The addresses stay, such as `02-patterns-from-parts.html#try-it`. The title stays "Patterns from parts - Groove spec".
  Starlight writes some links from the root, so the built site works only under `/groove-spec`. Today's works from any folder.
- **Sidebar.** The chapters with their numbers, under the name of their path, then "Empty page" and "References". A chapter added to `docs/guide/` appears by itself.
- **On each page.** Its contents, "Previous" and "Next", the search, the switch between light, dark and automatic, and a link to GitHub. The foot has the release described and the licences.
- **The notice** stands where Poly has its own: under the bar with the search, above the title. Today it is above everything.
  Its words, its link and that it cannot be closed stay. It scrolls away with the page, as now.
- **What a reader without JavaScript gets.** All of the text and the chapter list, as now. The search and the switch need JavaScript.

### The policy

Every page still says that nothing may come from another site or go to one. Three things are let in, all of our own site: the five small scripts that Starlight
writes into a page, the fonts, and requests, which the search makes for its index.

The five are named one by one, by their hashes, in a file that is reviewed. The build stops at a script that is not named there, so an update of Starlight
that changes one has to be looked at. A test breaks each rule once.

### Licences

What is served to a reader is under MIT, ISC, BSD, Apache-2.0 and, new, the fonts' OFL-1.1. `notices.txt` has the text of each.

What only builds the site may now also be under BlueOak-1.0.0 and CC0-1.0, and one package is accepted by its name: `sharp`, with its parts under LGPL-3.0. Astro
installs it to resize pictures. We have no pictures, it is switched off, and nothing of it is served or kept in this repository.

## S02: the look

| | Light | Dark |
|---|---|---|
| Paper, raised | `#f7f6f2`, `#f0edea` | `#1a1916`, `#252320` |
| Text, quiet text | `#28251d`, `#5a5957` | `#e0ddd8`, `#a5a29e` |
| Teal: links, buttons, accents of a rhythm | `#01696f` | `#4dbcc2` |
| Headings | `#0c4e54` | `#a9e0e3` |
| Numbers in a spec, strings, mistakes | `#8a5300`, `#2f6b34`, `#a5281b` | `#e3b04b`, `#8fd3a0`, `#ff9d94` |

The first four rows are Poly's or near them. Where Poly's grey or amber is too faint for text, ours is darker. S02 may still move a value by a shade, where the check for contrast asks for it.

- **Type.** Source Serif 4 for text and headings, Inter for menus, tables, buttons and the grid, JetBrains Mono for specs. The site serves them itself.
- **Headings** are 3 points smaller than in the trial: 38, 31 and 25 pixels on a wide window, and 31, 25 and 20 on a phone.
- **The style guide** is `docs/site-style.md`, tied to the stylesheet in the drift map.

## S03: the page of a spec

It takes the colours above, and a serif that the reader's machine has: Charter, Georgia, or the default. Labels and tables stay in the system's sans. Layout, print and the rule that it is
one file with no script and no request stay as M013 has them. A test reads the colours out of both and compares them.

## Not in this milestone

Pictures, a domain of its own, a logo, Poly's components, and any change to what a chapter says.
