---
class: gated
---

# M006/S05 — plan: chapters 5 to 8

**Slice:** `M006/S05` in `docs/plans/guide/ledger.md`
**Design:** none: `vision.md` lists what each chapter teaches, and `M006-S03-design.md` has the form.

## Task status

- [x] Task 1 — Chapters 5 to 7: breaks, building and thinning, shifting
- [ ] Task 2 — Chapter 8, on using every tool to check a spec

## Definition of Done

- [ ] A reader can write breaks, builds, reductions and shifts, and predict what they do together
- [ ] Chapter 8 takes a reader through every command, reading refusals, completion from the schema in an editor, and checking a spec against an engine; each command shown was run to make its output
- [ ] Each of its chapters ends with an exercise, and its model answer passes
- [ ] Each chapter is in the drift map against the sources it is about
- [ ] Each sentence about behaviour that a reader relies on cites a test, and the page does not show the citation

## Validation

| Token | Command |
|---|---|
| `format`, `doc-discipline`, `conformance`, `wasm`, `guide` | as `.jk/validations.yml` has them |

## Task 1 — Chapters 5 to 7

**Files:** create `docs/guide/05-breaks.md`, `06-building-and-thinning.md`, `07-shifting.md`; change `.github/docs-drift-map.yml`. **Closes:** GG30.

The steps are those of `M006-S04-plan.md`, and one more: print what each spec plays bar by bar, and read each sentence about bars beside it. The three are one task, since they are one construct of the
language and chapter 7 joins them: what a build, a shift and a break do together. Mapped to the schema, `document.h` and `perform.h`.

## Task 2 — Chapter 8

**Files:** create `docs/guide/08-is-it-right.md`; change `jk-standards.yaml`, `.github/docs-drift-map.yml`, `web/site/package.json`, its lock file, `web/site/test/unit.mjs`. **Closes:** GG31.

1. All four commands of `groovespec`, and `midi-engine`, by `runs:` markers that `tools/fill_docs.py` fills, and an entry under `generated:`. See the check fail with a line of output changed.
2. The settings for VS Code. A test reads them out of the chapter, sees that the address is that of a file in this repository, and asks `vscode-json-languageservice`, which VS Code itself uses, what it
   offers in a process and in a pattern, and that it finds nothing wrong with `toms-wrong.json`, as the chapter says. See it fail with another address.
3. The commands that build the program, run as written in a fresh clone.
4. An exercise on a spec that is valid and not what was meant.

## Coverage

| Definition of done | Task |
|---|---|
| Breaks, builds, reductions, shifts, and what they do together | 1 |
| Every command, refusals, completion, an engine; each command run | 2 |
| An exercise each; the drift map; citations | 1, 2 |
