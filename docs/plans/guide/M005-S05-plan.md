---
class: gated
---

# M005/S05 — plan: three pieces are drafted and heard

**Slice:** `M005/S05` in `docs/plans/guide/ledger.md`
**Design:** none; bounded. `vision.md` says what each piece is, in chapters 9 to 11.

## Task status

- [ ] Task 1 — Three pieces, checked by both evaluators, and heard by the owner

## Definition of Done

- [ ] There is a spec of about 64 bars for each piece: phasing, a club track, and polymetric
- [ ] Both evaluators perform each and give the same hits, and the example engine writes its MIDI file
- [ ] Between them they use every pattern operator, accent levels, meters, passages, and all four kinds of process
- [ ] The owner of the repository has listened to each and approved it, and the approval is in the decisions file

## Validation

| Token | Command |
|---|---|
| `format` | `pre-commit run --all-files` |
| `doc-discipline` | as `.jk/validations.yml` has it |
| `examples` | as `.jk/validations.yml` has it |
| `conformance` | as `.jk/validations.yml` has it |

Python tokens run with `.venv` active. The commit carries `Plan:`, `Slice:` and `Rows:` trailers.

## Task 1 — Three pieces, checked by both evaluators, and heard by the owner

**Files:** create `examples/pieces/phasing.json`, `club.json` and `polymetric.json`; change
`tools/run_conformance.py`, `tools/compare_command.py` and `examples/midi-engine/test/check_midi.py`.
**Closes:** GG16.

1. Draft each piece, with `groovespec check` and `groovespec show` to see that it does what was meant.
2. Every spec in `examples/` joins both comparisons: the command against Python, and the notes in the
   engine's MIDI file against Python. See each fail on a program that is wrong.
3. `groovespec needs` over the three shows that between them they use all that the definition of done lists.
4. Write each as a MIDI file. **Pause: the owner listens to each and approves it or asks for changes.**
   Record the answer in `M005-decisions.md`.
5. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

All of the definition of done is task 1's.
