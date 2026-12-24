---
class: gated
---

# M005/S04 — plan: the documents of the new tools cannot drift

**Slice:** `M005/S04` in `docs/plans/guide/ledger.md`
**Design:** none; bounded. The rules are in `vision.md`, under "Keeping it true".

## Task status

- [x] Task 1 — Two pages and the README, filled from the code and the programs, and every check seen failing

## Definition of Done

- [x] The README teaches the command in place of the `python3 -c` line, and says of Poly only what Poly then does
- [x] The command's reference and every code excerpt are made from the code and the running command, and the build fails when the committed text differs
- [x] A sentence about behaviour can cite a test, and one that cites a test which does not exist fails
- [x] A count written in prose fails
- [x] A public function or an option that no page mentions fails
- [x] Each of those failures has been seen, by making the mistake on purpose, and is in the evidence
- [x] The local `doc-discipline` token and its CI job build the command they need

## Validation

| Token | Command |
|---|---|
| `format` | `pre-commit run --all-files` |
| `doc-discipline` | the two programs built, `jk-standards all` and `tools/check_documented.py`, as `.jk/validations.yml` has it |
| `conformance` | as `.jk/validations.yml` has it |
| `examples` | as `.jk/validations.yml` has it |

Python tokens run with `.venv` active. The commit carries `Plan:`, `Slice:` and `Rows:` trailers.

## Task 1 — Two pages and the README, filled from the code and the programs

**Files:** create `docs/command.md`, `docs/library.md`, `examples/specs/`, `tools/fill_docs.py` and
`tools/check_documented.py`; change `README.md`, `jk-standards.yaml`, `.github/docs-drift-map.yml`,
`.jk/validations.yml`, `.github/workflows/ci.yml`. **Closes:** GG11 to GG15.

1. `check_documented.py`, seen failing on empty pages with every public name.
2. `fill_docs.py` writes the block after each marker: a command and its output, a region of a file, or a file.
   One entry under `generated:` for each document.
3. The two pages, and the README's part on checking a spec.
4. Claims, regions and counts switched on.
5. Make each mistake on purpose and see its check fail: an excerpt and an output edited by hand, code changed
   under an excerpt, a region renamed, a claim that cites no test, a count, a function and an option left out,
   and a function added.
6. Every token, evidence, the definition of done ticked, the slice closed, commit.

## Coverage

All of the definition of done is task 1's.
