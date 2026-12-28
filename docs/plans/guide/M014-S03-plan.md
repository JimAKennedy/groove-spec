---
class: gated
---

# M014/S03 — Every claim is what its source says

**Slice:** M014/S03 in `docs/plans/guide/ledger.md`

## Task status

- [x] Task 1 — The two printings of the second formula of *Psappha*
- [ ] Task 2 — The numbers of the Xenakis studies, against the pages they are cited from
- [ ] Task 3 — The Greek and Byzantine pieces, against the pages they are cited from
- [ ] Task 4 — Every other statement about music, the provenance of each page, and the slice closed

## Definition of Done

- [ ] Every statement about music, its history or its theory in the guide, the README, the language design, the living parts of the visions, the examples, the conformance cases and the code cites a work with its page or section, is said to be our own choice or summary, or is gone
- [ ] Each cited place has been read in those copies, and a list in the evidence says for each claim what was found there
- [ ] The numbers in the specs of the Xenakis studies and the Greek and Byzantine pieces have been compared with the pages they are cited from, and whatever differed is mended or explained
- [ ] The two published readings of the second formula of *Psappha* are both cited, their difference is stated, and the design, the cases `moduli-psappha` and `moduli-psappha-published` and study 13 claim no more than they support
- [ ] A term is credited to whoever is known to have made it, and nothing about a living tradition claims more than its source does
- [ ] Every page that summarises published work declares `provenance: research` where it can carry front matter, and says which of its claims are sourced and which are ours

## Validation

Tokens `format`, `doc-discipline`, `references`, `unit`, `fixtures`, `schema`, `conformance`, `wasm`, `examples` and `guide`, each as in
`.jk/validations.yml`, with `GITHUB_BASE_REF=main` for `doc-discipline`.

## Task 1 — The two printings of the second formula of *Psappha*

**Files:** `conformance/moduli-psappha*.json` and one new case, `docs/language-design.md` §3.1, §5.1 and §10, `docs/references.md`,
`examples/xenakis-studies/13-psappha-one-lane.json` with its MIDI file, and that README.

1. Read both formulas on the page, and the excerpt of the score that both works print, which tells what drum B2 plays from pulse 40.
2. Write the case of Haynes's reading. It holds the onsets that Haynes lists on p. 19, and passes without a change to the evaluators.
3. State both readings, and what the score says of the three pulses that differ, wherever one was taken for the only one.
4. Haynes gets an entry. Run the tokens and commit.

## Task 2 — The numbers of the Xenakis studies, against the pages they are cited from

**Files:** the specs of `examples/xenakis-studies/`, their MIDI files and README.

1. For each spec, take the numbers from the page by eye or from its text, into a script that is thrown away. Compute the scale, the
   grid or the odds from the spec with the Python evaluator, and compare the two.
2. Mend what differs, or say why. Check each page number, and each of the slips that the README says the sources have.
3. Evidence: one line for each file. Run the tokens and commit.

## Task 3 — The Greek and Byzantine pieces, against the pages they are cited from

**Files:** the specs of `examples/ancient-greek-and-byzantine/` and `…-as-modes/`, their MIDI files and READMEs.

1. Look at each page as a picture beside the notes that the spec gives, note by note.
2. Check each statement of the two READMEs on the page it cites. Page 821 of Villoteau was not found in the text and is read by eye.
3. Mend what differs, or say why. Evidence, tokens and commit.

## Task 4 — Every other statement about music, the provenance of each page, and the slice closed

**Files:** `docs/guide/`, `README.md`, `docs/language-design.md`, the living parts of the visions, the comments of the code, the ledger.

1. List every statement about music from a search of those files. Give each a source and a page, say that it is ours, or take it out.
2. Chapter 2 on the son clave from Toussaint (2002), and chapter 7 on Reich from Cole (2010), each with an entry.
3. Pages that summarise published work declare `provenance: research` and say what is sourced and what is ours.
4. Evidence: the list. Tick the boxes and rows, set the slice `done`, run the tokens and commit.
