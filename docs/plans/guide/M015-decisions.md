---
class: gated
---

# M015 — decisions

Append-only. One section per planning or execution session.

## 2026-12-28 — the shape of M015

- **Q:** Is a milestone right, before M007 and in three slices: the move to Starlight, the look, and the tools? — **A:** Yes.
- **Q:** Is search wanted? Without it, pages could go on refusing every request. — **A:** Yes.
- **Q:** What is "the toolset"? — **A:** "starlight + Astro and the page output".
- **Q:** Do the pictures of the trial look right? The headings may be large. — **A:** "we should come down 2-4 points for headings".
- **Decision:** Poly's guide is the model, and not the design system of jk.digital — **Why:** the owner named Poly and an academic style. The other is dark only, with a blue accent and no serif. The owner was told, and did not object.
- **Decision:** the colours of Poly are used as values, and its stylesheet and components are not copied — **Why:** they are under the GPL, and this repository is Apache-2.0.

## 2026-12-28 — planning M015/S01, S02 and S03

- **Q:** Is the design approved: Starlight reads the Markdown as it is, the addresses stay, Poly's paper, teal and fonts, and headings of 38, 31 and 25 pixels? — **A:** Approve, as recommended.
- **Q:** Where does the notice stand, above everything as today or under the bar and above the title as in Poly? — **A:** Where Poly has it, as recommended.
- **Q:** May the build accept `sharp`, which Astro installs, with parts under LGPL-3.0? It is switched off, and nothing of it is served or kept here. — **A:** Accept it by name, as recommended.
- **Q:** When does the owner look, after S02 and again after S03, or once at the end? — **A:** Two stops, as recommended.
- **Decision:** the five scripts that Starlight writes into a page are named by hand and not by whatever the build finds — **Why:** a list made by the build would let in any script, and prove nothing.
- **Deferred:** the approval of the site's look waits at `M015/S02` task 3, and that of the page of a spec at `M015/S03` task 2 — **Why:** only the owner can say, and on real pages.

## 2026-12-28 — executing M015/S01

- **Decision:** the site has a page of its own for an address that is not there — **Why:** Starlight's has no list of chapters and no way on.
- **Decision:** the titles of two pages in the browser's tab are now those at the head of the page, "Write grooves as text" and "Your own spec" — **Why:** Starlight has one title for both. The list of chapters still says "Empty page".
- **Decision:** what Starlight does badly is mended on our side: a dark page without JavaScript, a search button whose name leaves out its keys, and errors where the browser keeps nothing — **Why:** the old site had none of these faults. The build stops when Starlight no longer writes what is mended.
- **Decision:** the site has a small plain icon, three bars — **Why:** Starlight's pages ask for one, and a page that asks for a missing file fails our tests. It is not a logo.

## 2026-12-28 — executing M015/S02

- **Q:** Do you approve this look? (Seven pictures of the site were sent, in light, in dark and on a phone, and the site was served on this machine.) — **A:** Approved; close S02 and start S03.
- **Decision:** the colours are in a file of their own, `colours.css` — **Why:** the page of a spec is compared with it by a test.
- **Decision:** what can be typed in, and buttons, have a colour of their own, a little lighter than the paper in light and darker in dark — **Why:** they are told from the page round them.
- **Decision:** the live specs are light on a light page, where Poly's code is dark on both — **Why:** the editor and the grid are one box, and are read with the text.

## 2026-12-28 — executing M015/S03

- **Q:** Do you approve these pages? (The pages of `gathering.json` and the First Delphic Hymn were sent, with pictures of them in light, in dark and in print, and were served on this machine.) — **A:** Approved; close S03 and write the report.
- **Decision:** the shading of the densities has a colour of its own, `shade`, and the figures over it are in the colour of the text — **Why:** the other tint is too faint to see as a height, and the figures were under the contrast that we ask for.
- **Decision:** hits on the page of a spec stay in the colour of the text, accented or not — **Why:** the page tells an accent by its height, as it did, and its key says so.
- **Decision:** one line of M013's tests changed, the one that named the old grey — **Why:** it makes that grey faint on purpose, and has to find it first.
- **Correction:** the section on M015/S01 says that the build stops when Starlight no longer writes what is mended. That is so for one of the three, the dark page without JavaScript. The search button's name and the browser that keeps nothing are held by tests of the site.

## 2026-12-28 — after the review, M015/S01

- **Q:** The `guide` check failed on GitHub, on the search button as Linux and Windows show it. Mend it on this branch, run every check again, push, and merge if every check on GitHub passes? — **A:** Yes.
- **Decision:** the page puts a space before each key on the button, and a test looks at the button as each of the three systems — **Why:** a Mac shows another key, so no run on this machine could find the fault.
- **Q:** One of two runs of `guide` then failed on GitHub, in a test of what is heard, most likely because the machine held the page up. Change the test so that it allows a gap only where the page was held up, run every check again, push, and merge if every check on GitHub passes? — **A:** Yes.
- **Decision:** the same test now looks at the hat and the clap alone — **Why:** a clap that was lost at the same time as a kick was not seen.
