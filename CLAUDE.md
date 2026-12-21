# Groove spec

A specification language for drum rhythms, independent of any engine. Read
`docs/plans/language-v1/vision.md` for what is being built and in what order, and
`docs/language-design.md` for what the language means.

## Rules

- **The design document defines the language.** Poly is one engine, not the
  reference. Where they disagree, decide which is wrong; do not copy Poly.
- **No engine's limits in the schema.** Lane counts and cycle lengths belong in an
  engine's capability declaration.
- **Keep the formula.** Computed onsets never replace the expression they came from.
- **Unknown is not malformed.** Report reserved or newer constructs as unsupported,
  by name.
- **Apache-2.0.** No code from GPL or AGPL projects, Poly included unless its
  copyright holder relicenses it.

## Delivery workflow

Planning lives in ledgers under `docs/plans/<slug>/`, in the format defined by
jk-standards and enforced by `jk-standards ledger`. The `/jk:*` commands are pinned
in `skills-lock.json`. Install them with:

```bash
jk-standards install-commands
```

Validation tokens are declared in `.jk/validations.yml`.
