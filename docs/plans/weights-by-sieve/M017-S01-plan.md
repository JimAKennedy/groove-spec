---
class: gated
---

# M017/S01 — plan: the forms are tried on fresh models

**Slice:** `M017/S01` in `docs/plans/weights-by-sieve/ledger.md`
**Design:** approved by the owner on 2026-12-31, and recorded in `M017-decisions.md` and `trial.md`

## Task status

- [x] Task 1 — The scoring script
- [x] Task 2 — The method is fixed
- [x] Task 3 — The runs, and what came of them
- [ ] Task 4 — The owner's decision, and the slice closed

## Definition of Done

- [ ] The brief, the models, the number of runs and the rule for scoring were fixed, and recorded with a date, before the first run
- [ ] A large and a small model have each written the brief's weights several times in each form, every time from a fresh start and with the rules of one form only
- [ ] The scoring script finds every mistake planted in answers made for its test, and none in a right answer
- [ ] Every run is counted in the result, those that could not be read among them
- [ ] The vision states the result for each form and each model, whichever way it went, and claims no more than the runs show
- [ ] No brief and no answer is in the repository
- [ ] The owner has decided, with the result in hand, to keep the form, change it or stop, and the decision is recorded

## Validation

| Token | Command |
|---|---|
| `format` | `pre-commit run --all-files` |
| `doc-discipline` | `cmake -S examples/midi-engine -B build-docs -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TOOLS=ON && cmake --build build-docs --parallel && python3 tests/reference_test.py && jk-standards all && python3 tools/check_documented.py` |
| `trial` | `python3 tests/trial_test.py` |

`doc-discipline` runs with `GITHUB_BASE_REF=main`. The other tokens run before the slice closes, since CI runs them.

## Task 1 — The scoring script

**Files:** `tests/trial_test.py`, `tools/score_trial.py`, `.github/workflows/ci.yml`.
**Produces:** `score(key, text, form)`, which gives each law of an answer a verdict, and the command `score_trial.py KEY FOLDER`, which prints the table of all runs.

1. Write `tests/trial_test.py` with a key of its own: right answers in each form, by member and by step, with weights in proportion and with an `origin` in an item; and one answer for each mistake, a changed weight, a note left out, a sieve not turned, favoured notes counted from the wrong note, a
   member that is not there, the short form under the long rules, each malformed `where` and `origin`, a law left out, and text that cannot be read. See it fail, as there is no `score_trial`.
2. Write `tools/score_trial.py`. Version 8 laws go through `groovespec.perform`. The proposed forms are turned into weights by step there, and the package is not changed.
3. Run the token `trial`, and add it to CI beside the test of references.

## Task 2 — The method is fixed

**Files:** `docs/plans/weights-by-sieve/trial.md`, and the private material outside the repository.
**Consumes:** the script of task 1.

1. Write the brief, the two texts and the key in the owner's folder. Write a right answer by hand in each form, and see the script find all twelve laws right in both.
2. Write `trial.md` with the method, the rule for scoring, what the trial can show and the sums of the private files.
3. Run the token `doc-discipline`, and commit. Nothing is asked of a model about the brief before this commit.

## Task 3 — The runs, and what came of them

**Files:** `docs/plans/weights-by-sieve/evidence/M017-S01.md`, `docs/plans/weights-by-sieve/vision.md`.
**Consumes:** the method of task 2, unchanged.

1. Check that the sums in `trial.md` are those of the private files. Make the twenty runs, and keep each answer as it came.
2. Score them, and put the whole table in the evidence, with any call that was made again.
3. Read every law that is not right, and see that the script's verdict is just. A fault in the script is put right with a test, and the evidence says what changed.
4. State the result in the vision for each form and model, and no more than the runs show.
5. Search the change for text of the brief or of an answer, and find none. Run the slice's tokens, and commit.

## Task 4 — The owner's decision, and the slice closed

**Closes:** WS01.
**Files:** `docs/plans/weights-by-sieve/M017-decisions.md`, `ledger.md`.

1. Put the result to the owner, and ask: keep the form, change it or stop. This is the pause that `M017-decisions.md` defers to.
2. Record the answer. Run every token of the repository, tick the definition of done, and set WS01 and the slice to `done`.
