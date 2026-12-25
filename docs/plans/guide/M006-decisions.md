---
class: gated
---

# M006 — decisions

Append-only. Every question asked while planning and executing M006, its answer,
and every choice made on the user's behalf.

## 2026-12-24 — planning M006/S02

- **Q:** Is the design for the JavaScript interface approved, and is an explicit `close()` all right? — **A:** Start the plan. The
  recommendation, an explicit `close()`, stood without a change.
- **Decision:** S02 before S01 — **Why:** S01 waits for a jk-standards release that has issue 154 there, and S02 does not depend on it.
- **Decision:** two names beyond the draft that was approved, `piece.performance` and `piece.lanes` — **Why:** the draft gave the result only as text,
  and a JavaScript object does not keep the order of lanes that are named with numbers.
- **Decision:** the comparison with Python runs in Chrome too, over every case, and fails where there is no Chrome — **Why:** the definition of
  done says it works in a page, and a test that can be skipped does not show that.

## 2026-12-24 — planning and executing M006/S01

- **Q:** (the owner) Plan and build M006/S01 now. — **A:** Done ahead of S02, whose order was decided before jk-standards v0.20.0
  was published that evening.
- **Decision:** the secrets scan, a workflow of jk-standards, moves to v0.20.0 as well — **Why:** one version of it in this repository
  is easier to follow than two.
- **Decision:** plans that have run keep the old form of the excuse in their text — **Why:** they record what was done.
- **Left out:** 0.20.0 can check a single file such as the README for claims and counts. It is not part of this slice.

## 2026-12-24 — planning M006/S03 to M006/S06

- **Q:** S06 must be done before M006 merges, and the guide is published only from `main`, after it. How is the published page proved? — **A:** Publish
  once from the milestone branch, with the owner's go-ahead at that point; after that only `main` publishes.
- **Q:** Which editor? — **A:** CodeMirror 6.
- **Q:** How is a chapter laid out? — **A:** One column of text with live examples in it.
- **Deferred to M006/S06:** the owner's go-ahead to turn on GitHub Pages and publish the branch once.
- **Decision:** S04 to S06 are bounded and get no design — **Why:** `vision.md` lists what each chapter teaches, and S03's design has the form they take.
- **Decision:** each of S03 to S06 is planned at its boundary — **Why:** their plans name code that the slices before them write.
- **Q:** Is the design for the page approved, with a pause after chapter 1 and one before anything is public? — **A:** Yes, approved; go ahead
  with S02 and S03.
- **Deferred to the end of M006/S03:** the owner opens the page and approves how it looks, how it sounds and how chapter 1 is written.

## 2026-12-24 — executing M006/S02

- **Correction:** `piece.lanes` was justified above by lanes named with numbers. No lane can be: a name starts with a letter (design §4.2).
  The name stays, since the performance of an arrangement has its lanes passage by passage and nothing else gives their order in the spec.
  The design and the plan were corrected.

## 2026-12-24 — executing M006/S03

- **Decision:** Tab always leaves the editor, where the design had it do so after Escape — **Why:** nobody has to learn how to get out, and a spec does not need
  Tab to indent.
- **Decision:** stopping, or reaching the end, takes the grid back to the bar it was played from — **Why:** pressing play again then repeats what was just heard.
- **Decision:** the drums are those of the approved recordings, with the hat raised — **Why:** the owner asked for a louder hat. The owner hears it at the pause.
- **Decision:** a piece with too many hits at once to start is stopped, and the page says so — **Why:** a spec may ask for a million in a bar, and the browser would stop answering.
- **Decision:** two loops that agree for 20,000 whole notes are not compared further, and the page says so. An exercise that long is refused when the guide is tested — **Why:** patterns of
  coprime lengths may take years to come round.
- **Decision:** the empty page opens with one kick on it, not with nothing — **Why:** nothing at all is refused, and a first visit would begin with an error.
- **Q:** (the pause after S03) Is the owner happy with how the page looks, how it sounds and how chapter 1 is written? — **A:** Yes: "all looks good except for the Reset button
  doesn't do anything (e.g. doesn't reset the tempo etc.)". Reset now puts back the tempo, the mutes and the bar as well as the text, and stops playing.

## 2026-12-24 — executing M006/S04 and S05

- **Decision:** `vscode-json-languageservice` 5.7.2 joins the packages for testing, and not the prerelease that npm calls the latest — **Why:** the chapter makes a claim about completion, and
  this is what VS Code runs. It is MIT and never reaches the page.
- **Decision:** the last exercise is a spec that is valid and not what was meant — **Why:** no tool finds that, and it is what the chapter ends on.

## 2026-12-24 — executing M006/S06

- **Q:** (deferred from planning) May GitHub Pages be turned on, and the guide be published publicly once from the milestone branch? — **A:** Yes.

## 2026-12-25 — executing M006/S06

- **Q:** Does the published chapter 1 work in Safari? — **A:** "Safari is fine"
- **Decision:** a drum's sound is made before the audio clock is read, and the test for it gives each drum a fixed 100 ms — **Why:** CI's machine was slow enough to make the first hit late, and a test that slows the browser depends on the machine.

## 2026-12-25 — executing M006/S03 again

- **Q:** `main` has given M006/S03 two more rows, GG44 and GG45. Rebase and build them in M006, or move them to a later milestone? — **A:** "yes, rebase and build GG44 and GG45 in M006"
- **Decision:** a chapter says its path in its text, "Everything here is for drums. You need nothing else to write them." — **Why:** a reader on GitHub sees it too. The last three words are added to the vision's, since
  chapter 8 goes on to ask for a compiler.
- **Decision:** the browser test lists every control allowed, and does not look for the words seed, voice and pitch — **Why:** a control by another name would pass.
