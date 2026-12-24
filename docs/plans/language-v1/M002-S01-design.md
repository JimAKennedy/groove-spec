---
class: gated
---

# M002/S01 — design: accents have levels

**Slice:** `M002/S01` in `docs/plans/language-v1/ledger.md`
**Classification:** architectural. It introduces version 2 of the language and
changes what a performance holds.
**Review:** approved 2026-12-23. See `M002-decisions.md`.

## Writing it

In a version 2 document `accent` is one pattern, as before, or an ordered list of
them, strongest first:

```json
{"play": {"lane": "hat", "pattern": {"euclid": [16, 16]},
          "accent": [{"residue": [16, [0]]}, {"residue": [16, [8]]}]}}
```

- A hit's **accent level** is the position, counting from 1, of the first pattern in
  the list that contains its pulse. A hit in none of them is unaccented.
- One pattern means the same as a list holding only it.
- An empty list is malformed, at the list: leaving `accent` out already says it.
- Each entry is read at nesting level 1 and may be any pattern expression.
- The lane's period is the lcm of its pattern's and every accent pattern's, as
  written.
- An evaluation refusal in a list is located at its entry, `…/play/accent/1`. A
  single pattern keeps `…/play/accent`. Entries are evaluated in order.

## Version 2

`schemaVersion` 2 allows everything version 1 does and what M002 adds. A version 1
document keeps its rules exactly, so a list there is malformed. A reader of version 2
reports `schemaVersion 3` and above as unsupported. The cases `newer-version` and
`newer-version-before-stray-key`, and the test document `newer-version.json`, move to
version 3; every other version 1 case is untouched.

M002 lands as one release, so S02 and S03 extend version 2 and do not make a third.

## What a performance gives

Each hit's level: 0 for unaccented, 1 for the strongest. In C++,
`Hits::accented` (a flag for each hit) becomes `Hits::levels` (a number for each hit),
and `reduce` compares levels.

In a case, `accented` stays and `levels` may stand beside it, giving each accented
hit's level in the same order:

```json
{"pulse": "1/16", "period": 16, "onsets": [0, 4, 8, 12], "accented": [0, 8], "levels": [1, 2]}
```

A case that leaves `levels` out expects level 1 for every accented hit. So no version 1
case changes, and a result with the wrong levels still fails one.

## Capabilities

A declaration may say `"capabilitiesVersion": 2`, which adds `accentLevels`, a positive
integer. A version 1 declaration still reads. Without `accentLevels` an engine that has
`accent` renders one level.

A `play` needs as many levels as its list has entries, whether or not a hit takes each,
as an accent needs `accent` whether or not it meets a hit. Too many is refused with
`"unsupported": "accent-levels"`, `needs` and `limit`, after `accent` and before `pulse`.
An engine without `accent` is told only that.

## Checked by

Cases for: two levels; a hit in both patterns taking the first; a list of one; an entry
that only meets rests; entry periods that lengthen the lane; an empty list; a list in a
version 1 document; an invalid second entry; the capability refusal, its default and its
version 1 form. Every existing version 1 case.
