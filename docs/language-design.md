---
class: gated
provenance: research
---

# Groove Spec — Language Design

Status: current (2027-01-01)

Revised from Poly's archived `docs/reviews/2026-07-23-groove-spec-design.md`,
which stays unchanged as the dated record. This document fixes the language's
semantics, strata and method *before* the schema is frozen;
`groove-spec.schema.json` is written by hand from the kernel defined here, in
`schema/groove-spec.schema.json`, since nothing exists yet to generate it from. Why the
language exists and in what order it is built is in
`docs/plans/language-v1/vision.md`.

The music theory and the published methods here are not original research.
**Attribution:** what this document says of a work links to the work's entry in the [references](references.md), or in §9 to the source itself. The language,
its names and rules, and the verdicts of §9 are ours.

## Changes from the July design

| Change | Where |
| --- | --- |
| The language is standalone, and Poly is its first engine | throughout |
| Patterns are periodic sets of integers, closed under union, intersection and complement; `residue` added | §3.1 |
| Named patterns, so the depth limit no longer restricts what can be said | §2, §3.1 |
| `play` added, with optional accents, so a spec can be performed without a search | §3.5 |
| Lanes declare a `pulse`; July's patterns had step counts but no step length | §4 |
| Engines declare capabilities; engine limits are not language limits | §4.1 |
| Laws, reserved until version 5, and transitions reserved | §1, §3.4, §3.10 |
| `archetype` moved out of version 1, as it needs a library that does not exist | §3.1 |
| Parameter mapping moved to Poly's repository | §8 |
| Reuse verdicts revisited for a permissively licensed repository | §9 |

**Milestone letters.** The July design refers to Poly roadmap milestones that were
never scheduled and are no longer in `ROADMAP.md`. They are kept as names for the
work: **M-A** measurement and recognition, **M-B** pattern library, **M-C**
proposal search, **M-D** UI reorganisation, **M-E** lane relationships, **M-F**
articulation, **M-G** arrangement timeline, **M-H** prose compiler. None has
been built as described.

---

A groove spec is an ordinary JSON document. Its first consumer is an **engine**,
which performs it. Three later consumers share the same contract:

1. the **LLM compiler** (M-H) — emits specs from prose via structured output;
2. the **proposal engine** (M-C) — searches patch space for states satisfying a
   spec;
3. the **eval harness** (M-H) — asserts spec clauses against analyzed output.

None of the three is needed to write a spec by hand and hear it.

---

## 1. Semantic domain

A spec denotes **a set of acceptable performances plus a preference ordering over
them**. A performance is what an engine emits: timed onsets on named
lanes, each accented at some level or not. How an
engine reaches it, and what state it keeps, is outside the language. July defined
this over Poly's `GrooveState`; a standalone language cannot.

```
⟦spec⟧ = ( H : (Performance, Analysis) → bool,           -- hard predicate
           S : (Performance, Analysis) → ℝ≥0,            -- soft objective (lower = better)
           G : generator hints,                           -- non-semantic search guidance
           L : seed → events )                            -- generating laws
```

- **H (hard)** — locks, structural requirements (roles, relationships,
  archetype identity), and bound constraints. A candidate violating H is
  rejected, never ranked.
- **S (soft)** — a weighted sum of distances from descriptor targets. M-C ranks
  surviving candidates by S (plus a diversity term that is *not* part of the
  spec's meaning).
- **G (hints)** — seeds, style-space narrowing, iteration budgets. Hints may
  change *which* satisfying states are found, never *whether* a state
  satisfies the spec. Two specs differing only in G are semantically equal.
- **L (laws)** — a statement that events are *drawn from* a stated
  distribution, such as each hit being kept with a chance (§3.10). H and S judge
  a finished groove; L produces one. A draw is exact: the same seed gives the same events in every
  engine, so conformance cases state them. That the draws follow the law cannot be seen in one of them,
  so an implementation's own tests check it over many seeds, which are fixed, so that no such test fails by chance.
  Laws are version 5, and the statement key `law` is reserved before it.

A spec in which every lane has a `play` statement (§3.5), and which has no law, determines its onsets
outright. S, G and L are then empty and no search is needed. This is the whole of
version 1.

Everything below is surface syntax for denoting (H, S, G, L). The
algebra-vs-calculus question is resolved per stratum (§3); the semantics is
sets and orderings throughout.

**Determinism:** ⟦spec⟧ is a pure value. A proposal batch is
`f(spec, basePatch, batchSeed)`; re-running with identical inputs yields
identical candidates. Laws obey the same rule: a draw is a pure function of the
seed, the names it is made for and the position, so playback can start anywhere. Nothing in the language may depend on wall-clock, RNG
outside the seed, or LLM state.

---

## 2. Design principles

1. **Declarative only.** A spec states what must/should be true. The "how"
   belongs to M-C. No construct in the language sequences engine operations.
2. **Hard/soft is first-class.** Every clause is explicitly a `require`
   (contributes to H) or a `prefer` (contributes to S, with a weight). The
   same comparison syntax works in both.
3. **Flat carrier, bounded expression depth.** The wire format is a flat JSON
   statement list. Pattern expressions (the one genuinely recursive stratum)
   are depth-bounded (≤ 4 per definition, counting the leaf). A reference to a
   named pattern counts as a leaf, so the bound limits how deeply one definition
   nests and never what can be expressed. Rationale: LLM structured-output
   schemas do not support recursion, and flat statement lists
   diff/inspect/version better than nested trees.
4. **Defunctionalized processes.** No lambdas. Temporal processes are a
   closed, versioned enum of parameterized record types. Higher-order
   composition lives in the compiler, not the wire format.
5. **Kernel + sugar.** The kernel is minimal; idioms ("shimmer", "backbeat",
   named ensemble templates) are derived forms that desugar to kernel
   statements. The LLM emits sugar freely; only the kernel is consumed by M-C
   and golden-tested. The spec inspector displays desugared form — this is an
   educational surface ("here is what *shimmer* means").
6. **The descriptor spec is the standard library.** Goal-stratum clauses name
   descriptors defined in `docs/descriptor-spec.md` and nothing else.
   Descriptor names are API names; choose them accordingly. **That document does
   not exist yet**, so goal clauses are not part of version 1.
7. **Adjoint to analysis.** For any groove an engine can perform, analysis +
   recognition must be able to produce a spec that it satisfies
   (decompilation, possibly lossy). Gaps in either direction are defects:
   an indescribable state is a language gap; an unsatisfiable-by-construction
   spec shape is an engine gap.
8. **Versioned like every other contract.** `schemaVersion` at top level;
   kernel changes are breaking (major), new sugar is additive (minor); drift
   checks generated alongside `bridge.schema.json` and friends.
9. **The formula is the pattern.** Tools keep the expression as written. The onset
   list is computed from it and never replaces it, because operations such as
   changing a sieve's moduli act on the formula and cannot be recovered from the
   hits.
10. **The language has no engine's limits.** An engine that cannot perform a spec
    says so (§4.1). Performing an approximation silently is non-conformant.
11. **Unknown is not malformed.** A reserved or newer construct is reported as
    *unsupported*, by name. It is never skipped.

---

## 3. The four strata

The domain has four natural levels; each gets the paradigm that fits it.
Mixing them is the design error this section exists to prevent.

### 3.1 Pattern stratum — a term algebra

A pattern denotes a **periodic set of integers**: the pulses on which it has an
onset, extending without end in both directions. Bar lines, tempo and sound are
not part of it.

| Expression | Meaning | Period |
| --- | --- | --- |
| `{"euclid": [k, n]}` | *k* onsets spread as evenly as possible over *n*, in the rotation Bjorklund's pairing algorithm produces | *n* |
| `{"residue": [m, [r, …]]}` | every pulse whose remainder modulo *m* is listed | *m* |
| `{"cells": [2, 2, 3]}` | an onset at the start of each cell | sum of cells |
| `{"fixed": [0, 3, 6, 10, 12], "steps": 16}` | literal onset list | `steps` |
| `{"union": [P, Q, …]}` | onsets in any | lcm of the parts |
| `{"intersect": [P, Q, …]}` | onsets in all | lcm of the parts |
| `{"complement": P}` | onsets ↔ rests of P | that of P |
| `{"rotate": [P, r]}` | P delayed by *r* pulses; negative is earlier | that of P |
| `{"ref": "name"}` | a pattern from the spec's `patterns` block | that of the target |
| `{"moduli": [P, {"8": 7, …}]}` | P with other moduli in its `residue`s (version 7) | that of P so changed |

`residue`, `union`, `intersect` and `complement` together express Xenakis's
sieves, whose residue classes are joined by the same three operations ([Ariza, 2004](references.md#ref-ariza-2004)).

**References.** A `ref` names a pattern in the `patterns` block, and references
must not form a cycle. A cycle is a name met again while it is still being read:
reading a `ref` puts its name on the path of refs from the pattern evaluated,
until that name's pattern has been read, and a `ref` to a name already on the path
is the cycle. The name reported is the first such, reading depth-first and left to
right. A name read twice without being on the path the second time is no cycle:
in `union [ref a, ref a, ref c]` with `c` referring to `c`, the name reported is
`c`. The pattern being evaluated is on the path only when a `ref` to it is read,
so for an unused `p` that refers to `q` that refers to `p` the name reported is
`q`, while for a statement that reads `{"ref": "p"}` it is `p`.

The language bounds no chain of refs, and a named pattern has one value however
often it is referred to, so a chain of two thousand names, or a name used twice by
each of sixty-four levels, is read and performed like any other; a document is
refused only for §4.3's reasons.

**Which problem is reported.** When an expression has several problems, the one
reported is the first met reading depth-first and left to right, a reference being
read as its target at the point it is met.

**Definition of `euclid`.** `euclid [k, n]` follows the sequence-pairing
procedure [Toussaint (2005)](references.md#ref-toussaint-2005) describes for Bjorklund's algorithm, and whose rhythms he calls Euclidean. Start with *k*
sequences `[1]` and *n* − *k* sequences `[0]`. While more than one remainder
sequence is left, pair the remainders onto the leading sequences: the first
*min(leading, remainder)* leading sequences each take the matching remainder
sequence on the end. These paired sequences become the new leading sequences, and
the sequences left unpaired, from whichever side had more, become the new
remainder. The pattern is the leading sequences followed by
the remainder, read as one string of pulses. `euclid [5, 8]` is `x.xx.xx.`, so
its onsets are 0, 2, 3, 5 and 6. `euclid [0, n]` is silent and does not run the
procedure.

**Arguments.** These rules apply to the four leaf expressions and to `union`,
`intersect` and `rotate`:

- A remainder in `residue` runs from 0 to *m* − 1. `residue [8, [9]]` is refused,
  because 9 and 1 would be one class written two ways. A remainder appears at most
  once: `residue [8, [1, 1, 3]]` is refused, as a repeated onset is in `fixed`.
- `euclid [0, n]` is legal and silent. *k* greater than *n* is refused, and so is a
  negative *k*.
- An empty `residue` or `cells` list is refused.
- An onset in `fixed` is unique and less than `steps`, and not negative. An empty
  `fixed` list is legal and silent, so a rest bar can be written.
- Every period is positive: *n* in `euclid`, *m* in `residue`, `steps` in `fixed`,
  and every cell size in `cells`.
- An empty `union` or `intersect` is refused, since an empty intersection would
  have to mean every pulse, and no period says how many that is.
- `rotate` takes any integer, negative or larger than the period; the rotation is
  taken modulo the period.

**`euclid` must fix the rotation, not only the spacing.** Two common formulas,
rounding *i·n/k* down or up, give the same rhythms and also start on an onset, yet
begin on a different one. Against the procedure above, over all 2080 pairs with
1 ≤ *k* ≤ *n* ≤ 64, rounding down matches 490 exactly and rounding up 869; all
match once rotated. For (5,8) Bjorklund gives `x.xx.xx.` and rounding down gives
`xx.xx.x.`. Poly's generator matches Bjorklund on all 2080, so the full table is a
conformance case.

**Changing moduli (version 7).** `{"moduli": [P, {"8": 7, "5": 6}]}` is *P* with each modulus 8 in its formula made 7 and each 5 made 6:

<!-- example: pattern -->
```json
{"moduli": [{"union": [{"residue": [8, [3, 4]]}, {"residue": [5, [1]]}]}, {"8": 7, "5": 6}]}
{"moduli": [{"ref": "sieve"}, {"8": 7}, "drop"]}
```

The first is `union [residue [7, [3, 4]], residue [6, [1]]]`.

- **It acts on the formula, and not on the set.** It changes every `residue` in *P*, those reached through a `ref` too, and nothing else: the other leaves, the operations and the turns of a `rotate` stay as they are. So two ways of writing one sieve can
  become two different sieves. Where *P* holds a `moduli` itself, that one is made first, and this one changes the formula it gives.
- All the changes are made at once, so `{"11": 13, "13": 11}` exchanges two moduli.
- **A remainder with no room wraps.** From 8 to 7, the remainder 7 has no class of its own, and is taken modulo 7, which is 0. With `"drop"` as a third argument it is left out instead. `"wrap"` may be written there too, and is what holds without it.
- A remainder that comes to one already there is the same class and counts once. A `residue` that loses every remainder is silent, and still has its modulus.
- *P* is read first, with the arguments it is written with, so a fault in it is a fault still. Then it is refused to change nothing, with `{}`; to give a new modulus below 1; or to change a modulus that no `residue` in the formula of *P* has, which is likely a slip.

It is a way to vary a sieve. It gives the second formula of *Psappha* as one of its two printings has it, and not the change in *Nomos Alpha*, where the remainders changed too (§10).

**Reserved:** `archetype`, a reference into a shared pattern library (M-B).

**Equality.** Two patterns are equal when they denote the same set. `euclid [2,4]`
and `residue [2,[0]]` are equal although their periods are written differently.
The period in the table is carried for display and for anything defined relative
to a cycle; it takes no part in equality.

**Laws** (tests must hold them):

- `rotate(rotate(P,a),b) = rotate(P,a+b)`, and rotating by the period is no change
- `complement(complement(P)) = P`
- De Morgan: `complement(union(P,Q)) = intersect(complement(P),complement(Q))`
- rotation passes through union, intersection and complement, and so does a change of moduli through them and through rotation
- for coprime moduli, intersecting two single-remainder classes gives exactly one
  pulse per combined period: `residue[8,[3]] ∩ residue[5,[1]] = residue[40,[11]]`

**Periods can grow quickly.** Combining moduli 11 and 7 gives 77; adding 13 gives
1001. That is legal. An evaluator may refuse a period beyond its declared limit,
and must name the limit when it does.

Pattern expressions appear only in *pattern positions* of statements, in the `patterns`
block and in the levels of a meter — they are not themselves statements.

### 3.2 Structure stratum — relations

A typed graph over lanes. Facts, not functions:

<!-- example: statement -->
```json
{"role": {"lane": "kick", "is": "anchor"}}
{"relation": {"type": "answer", "from": "toms", "to": "kick"}}
{"relation": {"type": "interlock", "between": ["cym_a", "cym_b"]}}
```

- **Roles** (one per lane, optional): `anchor`, `backbeat`,
  `subdivision-carrier`, `cross-rhythm`, `response`, `fill`, `bass-support`.
- **Relationships** (directed unless symmetric): `reinforce`, `interlock`
  (symmetric), `displace`, `shadow`, `anticipate`, `answer`, `phase-against`,
  `avoid-overlap` (symmetric).

Each relationship type is *defined* by a predicate over M-A relational
descriptors (e.g. `interlock` ⇔ bidirectional complementarity ≥ θ;
`avoid-overlap` ⇔ overlap ≤ θ). The predicate definitions live in
`docs/descriptor-spec.md` §relationships and are shared verbatim with M-E —
the spec language and the layering grammar are the same vocabulary.

Lanes are referenced by stable symbolic names declared in the spec's
`ensemble` block (mapped to lane indices at cast time), never by raw index —
specs survive lane reordering.

### 3.3 Goal stratum — constraints over descriptors

Comparisons over named descriptors, in `require` (→ H) or `prefer` (→ S)
position:

<!-- example: statement -->
```json
{"require": {"descriptor": "supercycle.bars", "in": [12, 36]}}
{"require": {"descriptor": "lane.kick.pattern", "is": {"archetype": "four-on-floor"}}}
{"prefer":  {"descriptor": "composite.syncopation.lhl", "target": 0.65, "weight": 1.0}}
{"prefer":  {"descriptor": "composite.density", "target": 0.4, "weight": 0.5, "tolerance": 0.1}}
```

- Comparison forms: `in: [lo, hi]`, `min:`, `max:`, `eq:`, `is:` (pattern/
  archetype identity, exact or rotation-equivalent), `target:` (+ optional
  `tolerance`, soft only).
- Descriptor paths: `lane.<name>.<metric>`, `pair.<a>.<b>.<metric>`,
  `composite.<metric>`, `supercycle.<metric>`, `evolution.<metric>` — the
  five tiers of `docs/descriptor-spec.md`. Only descriptors flagged
  `targetable: yes` there are legal in `prefer` clauses.
- Weights are relative within one spec; M-C normalizes.

Locks are hard constraints with dedicated sugar:
`{"lock": {"lane": "kick"}}` ≙ require the lane to perform exactly as in the base
spec.

### 3.4 Processes (version 3)

A process changes what a lane plays over time. It is a statement beside the `play`s, at
the root or in a passage (§3.7), and its `type` is one of a closed list:

<!-- example: statement -->
```json
{"process": {"type": "break", "lanes": ["toms", "cymbals"], "every": {"bars": 8}, "length": {"bars": 1}}}
```

| `type` | From |
| --- | --- |
| `break`, `construction`, `reduction`, `phase-shift-lock` | version 3 |
| `konnakol-transform`, `korvai-cadence`, `transition` | reserved |

**What bars count from.** The bars of a process count from the start of whatever holds the
statement: at the root the start of the spec, and in a passage the start of the entry, each
time an entry plays the passage, as its patterns and its meter do. So a passage played again
does the same again, and an entry that ends early loses what lies past its end. A bar is that
of the meter in force where the statement stands (§3.7), and with none in force a process that
is not reserved is malformed.

**A process is computed, never searched for or drawn at random** (that is for a law, §3.10), so what a lane plays at
any time follows from that time alone and playback can start anywhere.

**`break`.** The `lanes` named are silent for the last `length` of every `every`. With *l* bars
in every *e*, a hit is silent when the time since the start, less the greatest whole number of
*e* bars in it, is *e* − *l* bars or more.

- A hit is judged by its time alone. So an edge of the break that falls between two pulses of
  a lane is not refused: a hit exactly at the edge where the silence begins is silent, and one
  exactly where it ends is heard.
- A silent hit takes its accent with it. The pattern goes on counting through the silence, and
  comes back where it would have been.
- A lane the break does not name is unchanged. One it names that has no `play` in the same
  passage is silent there already, and the break has no effect on it. A process does not play
  a lane, so at the root a lane named only by a break is still unconstrained (§1).

**`construction` and `reduction`.** A lane gains its hits one after another over a span, or
loses them:

<!-- example: statement -->
```json
{"process": {"type": "construction", "lane": "toms", "span": [0, 8]}}
{"process": {"type": "reduction", "lane": "toms", "span": [16, 24]}}
```

- `span` is `[from, to]` in bars, with 0 ≤ `from` < `to`. It starts `from` bars after the start
  and ends `to` bars after it, and *B* = `to` − `from` is its length.
- **The hits counted** are the *n* hits of one period of the play's `pattern` as written, numbered
  from 1 in the order of their pulses. Every later repeat of the pattern numbers them alike. So
  `euclid [4, 16]` has four, which come in one at a time, though it repeats every four pulses. The
  accents play no part. Where the pattern changes (§3.5) they are those of the pattern in force.
- **A construction** has hits 1 to ⌊*n*·*i* / *B*⌋ when *i* whole bars of the span have passed, for
  *i* from 0 to *B*. So it starts from silence, and the whole pattern is there exactly when the
  span ends. **A reduction** is the same backwards: when *i* bars have passed it has hits 1 to
  ⌊*n*·(*B* − *i*) / *B*⌋. So it starts whole and ends in silence, and the last hit to come is the first to go.
- Five hits over eight bars:

  | Bars passed | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
  |---|---|---|---|---|---|---|---|---|---|
  | `construction` | 0 | 0 | 1 | 1 | 2 | 3 | 3 | 4 | 5 |
  | `reduction` | 5 | 4 | 3 | 3 | 2 | 1 | 1 | 0 | 0 |

- A hit is there or not by its own time, and what is there changes only at the start of a bar of the
  span. A pattern longer than a bar, or one that does not fit it, needs no other rule. A
  hit that is there has the accent level it always has.
- Before its span a construction is silent and a reduction whole, and after it the other way about.
  With several on one lane, at any time the one whose span began last decides, one that begins at
  that moment included, and before any has begun the first to begin does. The spans of two
  on one lane, of either type, may touch and not overlap, whatever the lengths; an overlap is malformed.
- A lane that has no `play` in the same passage is silent there, and the process has no effect.

**`phase-shift-lock`.** A lane moves against the others over a span, and then holds where it is:

<!-- example: statement -->
```json
{"process": {"type": "phase-shift-lock", "lane": "cym_b", "span": [8, 24], "offset": 1}}
```

- `span` is as in a construction. `offset` is where the lane ends up, in its own pulses from its
  pattern as written. As in `rotate`, positive is later and negative earlier. It may be 0, which brings
  a lane that has moved back.
- **The lane moves in whole pulses, at the start of a bar.** The first shift of a lane starts from 0,
  and each later one from the `offset` of the one before it in time in the same `statements`. From *a* to *b* over *B* bars, when
  *i* bars of the span have passed the lane is at *a* + (*b* − *a*)·*i* / *B*, rounded towards *a*. So it
  arrives at *b* exactly when the span ends, and stays there. An `offset` of 1 over 16 bars waits
  16 bars and moves once.
- From 0 to 3 over eight bars, and then back over eight more:

  | Bars passed | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
  |---|---|---|---|---|---|---|---|---|---|
  | to 3 | 0 | 0 | 0 | 1 | 1 | 1 | 2 | 2 | 3 |
  | back to 0 | 3 | 3 | 3 | 2 | 2 | 2 | 1 | 1 | 0 |

- **What sounds.** While the lane is at an offset of *s*, its pulse *p* plays what pulse *p* − *s* of the lane
  would without the shift, the lane repeating before pulse 0 as it does after. The offset is
  the one at the time of pulse *p*. So a hit may be missed or heard twice where the lane moves.
- **Accents move with the hits**, those taken from the meter too (§3.6). Once it has arrived the
  lane is its `pattern` and each of its accents under `rotate` by `offset`, and a shift by the lane's
  whole period then sounds the same as none.
- The spans of two on one lane may touch and not overlap; an overlap is malformed. A shift may overlap a
  construction or a reduction. On a lane that has no `play` in the same passage it has no effect.
- A lane that slides smoothly, at times between its pulses, cannot be written.

**Several processes on one lane** act in one order, whatever order they are written in, because
the order of statements means nothing (§4). The lane's pattern and accents come first, then its laws (§3.10), then
its constructions and reductions, then its shifts, and breaks last. So pulse *p* sounds when:

1. no break is silent at its time. Breaks stay on their bars however the lane has moved, and of several
   any one is enough;
2. the pattern has a hit at pulse *p* − *s*, where *s* is the offset at the time of pulse *p*, and no law drops it (§3.10);
3. the constructions and reductions have that hit at the time of pulse *p*. What they add and take are the
   hits of the pattern, wherever those have moved to.

**Reserved — `transition`.** A process that moves between named sections with
given probabilities, as the screens of Xenakis's *Analogique A* follow each other ([Gibson, 2023](references.md#ref-gibson-2023)). The path is computed from
the seed before playback, so position still determines output and playback can
start anywhere. Because its statements are ordinary process records, reserving it
costs only the name.

**Reserved — `section`.** It scopes goal clauses (§3.3) to a span, and is the bridge between
goals and time:

<!-- example: statement -->
```json
{"section": {"name": "build", "span": [0, 16], "prefer": [{"descriptor": "composite.density", "target": 0.7}]}}
```

### 3.5 The `play` statement

<!-- example: statement -->
```json
{"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}
```

The lane's onsets are exactly the pattern, before what processes (§3.4) and laws (§3.10) silence or move. It is a hard clause: it states what is
true, not what to do, so it keeps to principle 1. A lane has at most one `play`
statement, or with an arrangement at most one in each passage (§3.7).

**Accents.** `accent` is optional and is any pattern expression, or from version 2 a
list of them:

<!-- example: statement -->
```json
{"play": {"lane": "hat", "pattern": {"euclid": [8, 16]}, "accent": {"residue": [8, [4]]}}}
```

- A hit is accented when its pulse is in both patterns. The accent pattern never
  adds a hit, so an accent on a rest has no effect and is not an error.
- Its pulse is the lane's. Its period may differ from the pattern's, and accents
  then move against the hits. When it differs, the lane's period is the lcm of the
  two, which is how long it takes for the accents to line up with the hits again.
  The periods are those as written, so against an accent of period 3, `euclid [2, 4]`
  gives a lane of period 12 and `residue [2, [0]]` one of period 6. When several patterns are
  invalid, the problem reported is the first, taking the hit pattern before the accents.
- Without `accent`, no hit is accented.

**Accent levels (version 2).** `accent` may be a list of pattern expressions,
strongest first:

<!-- example: statement -->
```json
{"play": {"lane": "hat", "pattern": {"euclid": [16, 16]}, "accent": [{"residue": [16, [0]]}, {"residue": [16, [8]]}]}}
```

- A hit's **accent level** is the position, counting from 1, of the first pattern in
  the list that contains its pulse, so level 1 is the strongest. A hit in none of them
  is not accented. Here the first hit of sixteen has level 1 and the ninth level 2.
- One pattern written alone means the same as a list holding only it.
- The lane's period is the lcm of the pattern's and every accent pattern's, as written.
- The list is not empty: leaving `accent` out already says that nothing is accented.
- How much an accent changes the sound belongs to the engine. An engine that
  cannot stress a hit reports `accent` as unsupported, and one that renders fewer
  levels than a list has reports `accent-levels` (§4.1).

**A lane that changes (version 7).** A `play` may have `then`, a list of changes, each a new `pattern` from a bar on:

<!-- example: document -->
```json
{"schemaVersion": 7, "meter": "4/4",
 "ensemble": {"lanes": {"rim": {"pulse": "1/16"}}},
 "patterns": {"sieve": {"union": [{"residue": [8, [0, 3]]}, {"residue": [5, [1]]}]}},
 "statements": [
   {"play": {"lane": "rim", "pattern": {"ref": "sieve"}, "accent": {"meter": "bar"},
             "then": [{"at": 4, "pattern": {"moduli": [{"ref": "sieve"}, {"8": 7, "5": 6}]}},
                      {"at": 8, "pattern": {"ref": "sieve"}}]}}]}
```

- `at` is a number of whole bars, at least 1, from where the bars of a process count (§3.4). Each is later than the one before. A pulse is in the new stretch from that time on, that time included.
- **From then on the lane is what it would be if the new pattern had stood there from the start.** That is the whole rule. So the new pattern counts from the start of the spec or of the entry, and not from the change; one that should begin at the
  change is put there with `rotate`. The accents, what is chosen for each hit (§3.8), the laws (§3.10) and the processes (§3.4) are, in each stretch, those that the lane with that pattern has. A pulse that a `phase-shift-lock` moves belongs to the stretch of the
  time at which it is heard.
- The new pattern may be any pattern, a silent one included, and not only one with changed moduli.
- A `pitch` statement and a law for `pitch` may have a `then` too, each a new `from` (§3.9). Where several statements change one lane, each stretch has of each what is in force at its time.
- Each stretch has a period of its own. A `then` for a lane that has no `play` in the same passage has no effect, though it is read and evaluated as any other.

`play` replaces July's `{"require": {"descriptor": "lane.kick.pattern", "is": …}}` as
the kernel form for pattern identity. That form needed the descriptor vocabulary
to exist before a spec could name a rhythm.

### 3.6 Meter (version 2)

A meter says where the strong beats are. It is a reference laid over the pulses: it
moves no hit and accents nothing by itself. A document may have one, `meter` at its
root, and so may each passage of an arrangement (§3.7), written in one of three forms:

<!-- example: meter -->
```json
{"pulse": "1/16", "levels": [{"name": "bar", "pattern": {"residue": [16, [0]]}}, {"name": "half", "pattern": {"residue": [8, [0]]}}, {"name": "beat", "pattern": {"residue": [4, [0]]}}]}
{"groups": [2, 2, 3], "pulse": "1/8"}
"4/4"
```

The first is the kernel form: a pulse, and **levels**, strongest first, each a name and
a pattern expression counted in the meter's pulse. The other two stand for it:

| Written | Pulse | Levels, strongest first |
| --- | --- | --- |
| `"4/4"` | 1/4 | `bar` `residue [4, [0]]`, `half` `residue [2, [0]]`, `beat` `residue [1, [0]]` |
| `"3/4"` | 1/4 | `bar` `residue [3, [0]]`, `beat` `residue [1, [0]]` |
| `"6/8"` | 1/8 | `bar` `residue [6, [0]]`, `beat` `residue [3, [0]]` |
| `groups` *g* | as given | `bar` `residue [`sum of *g*`, [0]]`, `beat` `cells` *g* |

There are no other strings. Any other signature is written with `groups`, which also
says how its beats fall: 5/4 is `[3, 2]` or `[2, 3]` in quarter notes. The language does not
bound a bar's length; one beyond 64 bits meets the evaluator's own limit (§4.3).

- **The bar.** Every meter has a level named `bar`, whose pattern must denote exactly
  the multiples of one number of pulses, pulse 0 among them. That number is the bar's
  length. Any other pattern there is an `invalid-argument`. A level may stand above
  `bar`, for groups of bars.
- **Metric weight.** The weight of one of the meter's pulses is the number of levels
  that contain it. In 4/4 beat 1 has 3, beat 3 has 2, and beats 2 and 4 have 1. A time
  that falls between the meter's pulses has weight 0. Weights repeat with the meter's
  period, the lcm of its levels' periods as written.

**Accenting from the meter.** Where `accent` takes a pattern, alone or in a list, it
may take the name of a level instead:

<!-- example: statement -->
```json
{"play": {"lane": "hat", "pattern": {"euclid": [8, 16]}, "accent": [{"meter": "bar"}, {"meter": "half"}]}}
```

- `{"meter": name}` is not a pattern expression, so it stands only there and never
  inside an operator or under `patterns`.
- It holds a hit when the level contains the hit's time, before any shift of the lane (§3.4). Pulse *p* of a lane falls *p*
  times the lane's pulse after the start, and pulse *q* of the meter *q* times the
  meter's pulse; the level contains the hit when the two times are equal for some *q* in
  the level's pattern. So a lane of any pulse can use any meter, and a hit between the
  meter's pulses is in no level.
- Its period, in the lane's pulses, is the least positive number of them that lasts a
  whole number of the level's periods as written. That period counts in the lane's
  period (§3.5) as an accent pattern's does. A level of period 4 in quarter notes has a
  period of 16 for a lane in sixteenths and 6 for one in 1/6.
- A name the meter in force has no level for, or any name where no meter is in force, is
  an `unknown-name`. The meter in force is the document's, or in a passage as §3.7 says.

A lane that does not name a level performs the same whether the document has a meter or
not.

### 3.7 Arrangement (version 2)

A document says what its lanes play in one of two ways. It has `statements`, which
repeat for as long as an engine plays, or it has **passages** and an **arrangement**,
which last a stated time:

<!-- example: document -->
```json
{
  "schemaVersion": 2,
  "ensemble": {"lanes": {"kick": {"pulse": "1/16"}, "hat": {"pulse": "1/16"}}},
  "meter": "4/4",
  "passages": {
    "A": {"statements": [{"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]},
    "B": {"meter": "3/4",
          "statements": [{"play": {"lane": "hat", "pattern": {"euclid": [6, 12]}}}]}
  },
  "arrangement": [
    {"passage": "A", "bars": 8},
    {"passage": "B", "bars": 12},
    {"passage": "A", "pulses": 64, "of": "kick"}
  ]
}
```

- **A passage** has a name and `statements`, which mean in it what they mean at the root
  of a document. It may have its own `meter`. The meter **in force** in a passage is its
  own, or the document's when it has none. The accents of the passage name the levels of
  the meter in force and of no other.
- **The arrangement** is a list of entries, not empty, played one after the other. Each
  names a passage and gives its length: `bars` of the meter in force in the passage, or
  `pulses` `of` a declared lane, which the passage need not play. Naming a passage again
  plays its one definition again. Whether the whole starts over at its end is the engine's
  business.
- **Time.** The first entry starts at 0, and each other entry where the one before it
  ends. An entry counts from its own start: pulse 0 of every pattern in the passage, and
  of its meter, falls there each time the passage is played. A hit at pulse *p* of a lane
  falls at the entry's start plus *p* times the lane's pulse, for every *p* whose time is
  before the entry's end. So a pattern longer than the entry is cut off, and one that is
  shorter repeats.
- **Whole pulses.** The length of an entry must be a whole number of pulses of every
  lane its passage plays, hits or none. Otherwise the entry is refused as
  `passage-length`.
- A lane a passage does not play is silent in it, so in a document with an arrangement no
  lane is unconstrained (§1).
- `patterns` belongs to the document, and a lane has the pulse `ensemble` gives it in
  every passage.
- A passage no entry names is legal, and is evaluated and checked as the others are.

**A length of its own, and a repeat count (version 8).** An entry may give its length in whole notes, and say how many times it is played:

<!-- example: document -->
```json
{"schemaVersion": 8, "seed": 7, "meter": "4/4",
 "ensemble": {"lanes": {"flute": {"pulse": "1/20"}, "rim": {"pulse": "1/16"}}},
 "passages": {
   "intro": {"statements": [{"play": {"lane": "rim", "pattern": {"euclid": [5, 16]}}}]},
   "field": {"statements": [
     {"play": {"lane": "flute", "pattern": {"euclid": [20, 20]}}},
     {"law": {"lane": "flute", "keep": "1/8", "again": "redraw"}}]}},
 "arrangement": [
   {"passage": "intro", "bars": 4},
   {"passage": "field", "length": "13/2", "times": 28}]}
```

- **`length`** is a fraction of a whole note, written as a pulse is and read reduced, so `"13/2"` is six and a half whole notes and `"6/1"` is six. It needs no meter and names no lane. An entry gives its length in exactly one of the three ways: `bars`, `pulses` with `of`, or `length`.
- **`times`** is an integer of at least 1, and is 1 when absent. It goes with any of the three. **An entry with `times` *n* means *n* entries without it, one after the other in its place.** Nothing else is said of it, since everything follows from that:
  each starts where the one before it ends, the passage starts again from pulse 0 in each, and each is a playing of its own (§3.10).
- One playing of an entry is a **section**, so an entry without `times` is one section. What this document says of the entries of an arrangement, of their starts, their playings, their cells in a grid (§3.10) and how many an engine holds (§4.1), it says of the sections. Only the place of a refusal is that of the
  entry as it is written (§4.3).
- The language sets no greatest `times`. An evaluator may refuse one for the work it takes, as it may a long period (§4.3).

A passage is what is played. The reserved `section` (§3.4) states goals over a span, and
is not a passage.

### 3.8 Voices (version 4)

A drum can have more than one sound: a hat is closed or open, a set of toms has several drums. A
lane names them as its **voices**, and a `voice` statement says which of them each hit takes:

<!-- example: document -->
```json
{"schemaVersion": 4,
 "ensemble": {"lanes": {
   "hat":  {"pulse": "1/16", "voices": ["closed", "open"]},
   "toms": {"pulse": "1/16", "voices": ["low", "high"]}}},
 "statements": [
   {"play": {"lane": "hat", "pattern": {"euclid": [8, 16]}}},
   {"voice": {"lane": "hat", "where": [{"use": "open", "in": {"residue": [16, [14]]}}], "else": "closed"}},
   {"play": {"lane": "toms", "pattern": {"euclid": [5, 16]}}},
   {"voice": {"lane": "toms", "cycle": ["low", "low", "high"]}}]}
```

- `voices` is a list, not empty, of different names, each formed as a lane's is. The first is the lane's
  ordinary sound. The order has no other meaning but in how a law draws among them (§3.10), and what a name sounds like is the engine's business.
- A lane that no `voice` statement names, nor a law for its voices, plays its first voice throughout. So naming voices changes nothing
  that is heard, and a result says nothing of them (§4.3).
- A lane has at most one `voice`, or with an arrangement at most one in each passage. It chooses among
  the hits its lane has, and never adds or takes one, nor changes an accent. It does not play the lane: at the root a
  lane with only a `voice` is still unconstrained (§1), and in a passage that does not play the lane it has no effect.

**By position.** `where` is a list, not empty, of objects with `use`, a voice, and `in`, a pattern
expression or a level of the meter, as an accent is (§3.5, §3.6). They are tried in order, and a hit takes
the `use` of the first whose `in` contains its pulse, or for a level its time. A hit in none of them takes the
voice that `else` gives, which must be there. Above, the hat opens on the last eighth of every sixteen.

**In turn.** `cycle` is a list, not empty, of voices, in which one may come more than once. The hits counted are
those of the play's `pattern` as written, in the order of their pulses from pulse 0 on, and hit *k*, counting
from 1, takes item ((*k* − 1) mod *c*) + 1 of the *c* there are. The count goes on from one repeat of the pattern
to the next, and starts again only where pulse 0 does, at the start of the document or of each entry that plays the
passage. So the five toms above, over three repeats of 16 pulses:

| Pulse | 0 | 3 | 6 | 9 | 12 | 16 | 19 | 22 | 25 | 28 | 32 | 35 | 38 | 41 | 44 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Voice | low | low | high | low | low | high | low | low | high | low | low | high | low | low | high |

**With processes** (§3.4). A hit has the voice its position in the pattern gives it, whatever else is heard:

- One that a break silences, or that a construction or a reduction leaves out, still takes its turn. So the
  voices of the others are the same as without the process.
- A `phase-shift-lock` carries a hit's voice with it, as it does the accent. While the lane is at an offset of
  *s*, its pulse *p* takes the voice of pulse *p* − *s*, the lane repeating before pulse 0 as it does after.

**The period.** The lane's period (§3.5) is then the lcm of what it was and of these: for `where`, the period of each `in`, as
an accent's would count there; for a `cycle` of *c* items over a pattern of period *m* with *n* hits, both as written,
*m*·*c* / gcd(*n*, *c*), which is how long it takes for the count and the pattern to start again together. With no hits
a cycle adds nothing. The toms above have a period of 48. A construction still counts the hits of
one period of the pattern alone (§3.4).

### 3.9 Tuning (version 4)

A drum can be tuned round its own sound, as toms or a set of rototoms are. A lane says how finely and how far
with `pitch`, and a `pitch` statement gives each hit a **step**:

<!-- example: document -->
```json
{"schemaVersion": 4,
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/16", "pitch": {"unit": "1/12 octave", "range": [-3, 3]}}}},
 "statements": [
   {"play": {"lane": "bass", "pattern": {"euclid": [3, 8]}}},
   {"pitch": {"lane": "bass", "cycle": [0, 0, 3, -2]}}]}
```

- `unit` is how far apart two steps are: a fraction of an octave, written as a pulse is and then ` octave`. It is read reduced, so
  `"2/24 octave"` is `"1/12 octave"`.
- `range` is `[low, high]`, two integers with *low* ≤ 0 ≤ *high*: the steps the lane's hits may have.
- **Step 0 is the drum's own sound**, and a step of *k* is *k* units above it, or below for a negative *k*. The language names no
  note, no key and no frequency: what the drum's own sound is belongs to the engine. A lane that plays notes has an `origin`, below.
- A lane that no `pitch` statement names, nor a law for its steps, plays step 0 throughout.
- A `pitch` statement is a `voice` statement with steps in place of names. It has a `lane`, which must have `pitch`, and either `cycle`,
  or `where` and `else`, and everything §3.8 says holds for it: how a hit takes its item, that the statement neither
  plays nor accents, what processes do, and what it adds to the period.
- A lane may have both `voices` and `pitch`, and a `voice` and a `pitch` statement. Each counts for itself, and the lane's
  period takes in both.

**An origin (version 6).** A lane that plays notes has an `origin` in its `pitch`, the note that step 0 is, and any pattern can be its scale:

<!-- example: document -->
```json
{"schemaVersion": 6,
 "ensemble": {"lanes": {
   "cello": {"pulse": "1/16", "pitch": {"unit": "1/24 octave", "origin": "C3", "range": [-24, 24]}}}},
 "patterns": {
   "field": {"union": [{"residue": [8, [3, 4]]}, {"residue": [5, [1]]}]}},
 "statements": [
   {"play": {"lane": "cello", "pattern": {"euclid": [5, 16]}}},
   {"pitch": {"lane": "cello", "from": {"ref": "field"}, "cycle": [0, 2, 1, -1]}}]}
```

The cello plays quarter tones round C3. Its scale is the steps that `field` contains, and its notes are at the steps 1, 4, 3 and −4, in turn.

- An `origin` is a letter from `A` to `G`, then nothing, `#` for a semitone higher or `b` for one lower, and then an octave from `0` to `9`. `C4` is middle C. In an octave `C`, `D`, `E`, `F`, `G`, `A` and `B` are
  0, 2, 4, 5, 7, 9 and 11 semitones above its `C`, each semitone a twelfth of an octave.
- The octave is that of the letter, so `Cb4` is the note `B3`, and `B#3` is `C4`. Two names of one note mean the same. `Cb0` and `B#9` are not origins, since the notes they would be have no name here.
- Step *k* is exactly *k* units above the origin. How many hertz a note has is the engine's tuning, as tempo is the engine's.
- Without an `origin` a lane is a drum tuned round its own sound, as above. With one, all that is said above of steps still holds.

**A pattern as a scale (version 6).** `from`, beside `lane` in a `pitch` statement or in a law for `pitch` (§3.10), is a pattern expression, counted in steps from step 0 and not in pulses. Its **members** are the steps in the lane's
range that it contains, those below 0 as well, since a pattern repeats both ways (§3.1). Where there is a `from`, each number that the statement or the law gives counts members, and not steps:

- **Member 0 is the lowest at step 0 or above it**, member 1 is the next above that, and member −1 is the next below member 0. The members of `field` above are …, −9, −5, −4, 1, 3, 4, 6, …, so member 0 is at step 1 and
  member −1 at step −4. If every member is below step 0, the highest is member −1 and there is no member 0.
- When the pattern has no member in the range, that is an `invalid-argument` at the `from`. When a number counts a member that the pattern does not have in the range, that is one at the number. Neither is bent to the nearest or wrapped
  round, which would play a note that nobody wrote.
- Only what the pattern contains counts, and not how it is written. A performance gives steps (§4.3), so two ways of writing one sieve give the same.
- It goes with a tuned drum as with an `origin`.
- **A scale can change (version 7).** A `pitch` statement and a law for `pitch` may have `then`, a list as a `play` has (§3.5), with a new `from` in each item: `"then": [{"at": 4, "from": {"moduli": [{"ref": "field"}, {"8": 11, "5": 13}]}}]`. From that bar on the numbers of the
  statement or the law count members of the new scale, though without a `from` before it they were steps, and each scale must have every member they count. It may be written with a `from` or without.
- The period of a `from` has no part in the lane's, nor in what an engine must hold. Whether a pattern contains a step follows from its parts, so an evaluator need not list its period: only the range is looked through. How wide a range it looks through,
  for a `from`, or for the `any` or the `where` of §3.10, is a limit of its own (§4.3), of less than 2^31 steps.

**A sieve counted from a note (version 9).** A `from` is counted from the lane's own origin, so lanes with different origins need different sieves for one chord. An `origin` beside it says from which note it counts:

<!-- example: document -->
```json
{"schemaVersion": 9,
 "ensemble": {"lanes": {
   "flute": {"pulse": "1/8", "pitch": {"unit": "1/12 octave", "origin": "D5", "range": [-12, 12]}},
   "cello": {"pulse": "1/4", "pitch": {"unit": "1/12 octave", "origin": "E2", "range": [-4, 24]}}}},
 "patterns": {"white": {"residue": [12, [0, 2, 4, 5, 7, 9, 11]]}},
 "statements": [
   {"play": {"lane": "flute", "pattern": {"euclid": [8, 8]}}},
   {"play": {"lane": "cello", "pattern": {"euclid": [4, 4]}}},
   {"pitch": {"lane": "flute", "from": {"ref": "white"}, "origin": "C4", "cycle": [0, 1, 2, 3, 4, 3, 2, 1]}},
   {"pitch": {"lane": "cello", "from": {"ref": "white"}, "origin": "C4", "cycle": [0, 2, 4, 2]}}]}
```

Both lanes play the white notes. The flute goes up from D and the cello from E, each from its own step 0.

- It is a note, written as a lane's `origin` is. The lane's own origin is *d* of the lane's units above it, or below it where *d* is negative, and step *k* is then in the sieve when the pattern contains *k* + *d*. The cello's E2 is 20 semitones below C4, so *d* is −20 and its step 0
  is in `white` because that contains −20.
- ***d* is a whole number** within 64 bits, or the `origin` is refused. *k* + *d* need not be within them, since a pattern has no end either way. It is never rounded: a lane in thirds of a tone has no step on some notes. The lane must have an `origin` too, since a drum tuned round its own sound has no note to measure from.
- **The sieve moves, and the numbers do not.** Member 0 is the lowest at the lane's step 0 or above it, as without an `origin`. A note an octave away says the same for a pattern that repeats at the octave.
- **The nearest holds.** An `origin` stands beside the `from` of a `pitch` statement or of a law for `pitch`, beside the one in an item of their `then`, and in a law beside an `in` that gives weights (§3.10). An item without one takes that of its statement or law, and where that has none either the sieve counts from the lane's.
  The `in` of a `pitch` statement counts pulses, and has none.
- In a statement or a law it needs something to count: a `from`, a `then` or, in a law, a `where`. In one that has none of them it is refused.
- It says where a sieve counts from and nothing else, so it is no operator, and an engine needs nothing for it (§4.1).

### 3.10 Laws (version 5)

A `law` draws what a lane does from a stated chance, so that a rhythm varies and still varies the same way everywhere:

<!-- example: document -->
```json
{"schemaVersion": 5, "seed": 7,
 "ensemble": {"lanes": {"snare": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "snare", "pattern": {"euclid": [16, 16]}, "accent": {"residue": [8, [4]]}}},
   {"law": {"lane": "snare", "keep": "1/4", "in": {"complement": {"residue": [8, [4]]}}}}]}
```

The snare has its backbeat every time, and each of the quieter hits between sounds about once in four. A law can also draw which
voice (§3.8) or which step (§3.9) each hit takes:

<!-- example: document -->
```json
{"schemaVersion": 5, "seed": 7,
 "ensemble": {"lanes": {
   "hat":  {"pulse": "1/16", "voices": ["closed", "pedal", "open"]},
   "bass": {"pulse": "1/16", "pitch": {"unit": "1/12 octave", "range": [-3, 3]}}}},
 "statements": [
   {"play": {"lane": "hat", "pattern": {"euclid": [16, 16]}}},
   {"law": {"lane": "hat", "voice": {"closed": 5, "open": 2, "pedal": 1}}},
   {"play": {"lane": "bass", "pattern": {"euclid": [16, 16]}}},
   {"law": {"lane": "bass", "pitch": {"0": 5, "3": 1, "-2": 1}}}]}
```

In a passage (§3.7) a law also says what happens when the passage plays again, and anywhere a law can draw a few bars and play them round:

<!-- example: document -->
```json
{"schemaVersion": 5, "seed": 7, "meter": "4/4",
 "ensemble": {"lanes": {"hat": {"pulse": "1/16", "voices": ["closed", "open"]}}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "hat", "pattern": {"euclid": [16, 16]}}},
     {"law": {"lane": "hat", "keep": "3/4", "loop": {"bars": 2}, "again": "redraw"}},
     {"law": {"lane": "hat", "voice": {"closed": 7, "open": 1}, "again": "repeat"}}]}},
 "arrangement": [{"passage": "A", "bars": 4}, {"passage": "A", "bars": 4}]}
```

Two bars of the hat are drawn and played twice, and the second time the passage plays, two others are. The voice of each pulse is the same both times.

From version 6 a law can draw from a scale (§3.9), and a law in a passage can draw as it would in another, so that one line is heard in two scales:

<!-- example: document -->
```json
{"schemaVersion": 6, "seed": 7, "meter": "4/4",
 "ensemble": {"lanes": {"cello": {"pulse": "1/8", "pitch": {"unit": "1/24 octave", "origin": "C3", "range": [-24, 24]}}}},
 "patterns": {
   "field_a": {"union": [{"residue": [8, [3, 4]]}, {"residue": [5, [1]]}]},
   "field_b": {"union": [{"residue": [11, [0, 3, 4]]}, {"residue": [13, [1, 6]]}]}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "cello", "pattern": {"euclid": [8, 8]}}},
     {"law": {"lane": "cello", "pitch": "any", "from": {"ref": "field_a"}, "again": "repeat"}}]},
   "B": {"statements": [
     {"play": {"lane": "cello", "pattern": {"euclid": [8, 8]}}},
     {"law": {"lane": "cello", "pitch": "any", "from": {"ref": "field_b"}, "again": "repeat", "like": "A"}}]}},
 "arrangement": [{"passage": "A", "bars": 2}, {"passage": "B", "bars": 2}]}
```

From version 7 the chance of a hit can move from one value to another over a span of bars:

<!-- example: document -->
```json
{"schemaVersion": 7, "seed": 7, "meter": "4/4",
 "ensemble": {"lanes": {"hat": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "hat", "pattern": {"euclid": [16, 16]}}},
   {"law": {"lane": "hat", "keep": "1/8", "to": "1/2", "span": [0, 8]}}]}
```

From version 9 the steps that a law draws more often can be given by a pattern, and need not be counted out:

<!-- example: document -->
```json
{"schemaVersion": 9, "seed": 7,
 "ensemble": {"lanes": {"flute": {"pulse": "1/8", "pitch": {"unit": "1/12 octave", "origin": "C4", "range": [0, 24]}}}},
 "patterns": {
   "white": {"residue": [12, [0, 2, 4, 5, 7, 9, 11]]},
   "major_triad": {"residue": [12, [0, 4, 7]]}},
 "statements": [
   {"play": {"lane": "flute", "pattern": {"euclid": [8, 8]}}},
   {"law": {"lane": "flute", "from": {"ref": "white"},
            "pitch": {"where": [{"weight": 2, "in": {"ref": "major_triad"}}], "else": 1}}}]}
```

The flute plays the white notes, and each C, E and G is twice as likely as each of the others.

A law names a `lane` and has exactly one of `keep`, `voice` and `pitch`, or from version 6 `length` or `dynamic` (§3.11), which is its **kind**.

- **`seed`**, at the root, is an integer from 0 to 9007199254740991, the greatest that every JSON tool holds exactly. Here and in a weight, `-0` is the integer 0. A document
  of version 5 with a law must have one. Without a law it is allowed and does nothing.
- **`keep`** is how likely a hit is to sound: `p/q`, two decimal integers without sign or leading zero, with 0 ≤ *p* ≤ *q* and
  1 ≤ *q* ≤ 2147483647. The limit is on *q* as written, and the chance is then read reduced. At `0/1` no hit sounds, and at `1/1` every one does.
- **`to`** and **`span`** (version 7), which go with `keep` and with each other, make the chance move. `to` is written as `keep` is, and `span` is `[from, to]` in bars, as a construction has it (§3.4), counted from where the lane's pulses count. The chance is
  `keep` until the span begins and `to` from its end on. Between them it moves with every pulse, in a straight line: at a pulse whose time is *x* of the way through the span it is `keep` + (`to` − `keep`) · *x*, found exactly and never rounded. An edge of the span
  need not fall on a pulse of the lane. `to` may be above `keep`, below it or the same.
- **`voice`** gives a **weight** to each voice that a hit may take, and **`pitch`** to each step. The hat above is open about twice as
  often as it is played with the pedal, and closed five times as often. A weight is an integer of at least 0. One at least is above 0,
  and together they are at most 2147483647. A voice or a step that is left out has the weight 0, and none with that weight is ever taken.
- The keys of `voice` are voices of the lane. Those of `pitch` are steps in the lane's range, each a decimal integer written in the one shortest way:
  no `+`, no leading zero, and 0 without a sign.
- **`from`** (version 6), which goes with `pitch` alone, is a scale (§3.9). The keys of `pitch` then count its members, and are integers within 64 bits, written as above. A key whose member the scale does not have is refused though its weight be 0.
- **`"pitch": "any"`** (version 6) gives the weight 1 to every member of `from` or, without a `from`, to every step in the lane's range.
- **`where`** and **`else`** (version 9), as the two keys of `pitch`, give the weights by pattern. `where` is a list, not empty, of objects with `weight`, an integer as above, and `in`, a pattern expression. `else` is a weight too.
  - The steps in question are the members of `from` or, without a `from`, all those in the lane's range. Each has the `weight` of the first item whose `in` contains it, and that of `else` where none does.
  - `in` counts steps from step 0, those below 0 as well, as a `from` does (§3.9). It does not count members, nor pulses, so it cannot be a level of the meter.
  - An item may have an `origin` beside its `in`, a note from which that counts (§3.9). Without one it counts from the law's `origin`, or else from the lane's.
  - `where` never adds a step. What an `in` contains besides the steps in question has no effect, and it may contain none of them.
  - The law is then the one that gives those weights step by step, and draws the same. Its weights add up to between 1 and 2147483647, as any law's do. With a `then` they must for each scale, against which the `where` is read anew. That depends on what the patterns contain, so it is found as the
    law is evaluated and not as it is read: where they do not, that is an `invalid-argument` at the `pitch`.
- **`then`** (version 7), which goes with `pitch` alone, changes the scale from a bar on (§3.9). The law has the same key throughout, so a line keeps its shape while its scale turns.
- **`in`**, as a key of the law itself, goes with `keep` alone. It is a pattern expression or a level of the meter, as an accent is (§3.5, §3.6). The law then
  **concerns** only the hits it contains, and the others always sound. Without it the law concerns every hit.
- **A law chooses among the hits its lane has.** It never adds one, nor changes an accent, and one for voices or steps drops none. It does not play the lane:
  at the root a lane with only a law is still unconstrained (§1).
- **`loop`** is a length, `{"bars": n}` with *n* at least 1, in bars of the meter in force. The draws of that many bars from pulse 0 of the lane are played round, before and
  after. It must be a whole number of the lane's pulses, else it is an `invalid-argument`, and it need not be one of the pattern's periods. Without it the draws never repeat.
  Where the chance moves it goes on moving while the draws repeat.
- **`again`** says what the law does when its passage plays again. With `repeat` it draws the same each time, and with `redraw` it draws anew each time. Every
  law in a passage has it, since neither is what everyone expects, and a law at the root, where nothing plays again, has not. Two laws of one lane may differ in it.
- **`like`** (version 6) is the name of a passage. The law then draws as if it stood there: that name goes into its key in place of its own passage's, and nothing else changes. A law of any kind in a passage may have it, and one at the root may not.
  The passage named may be any of the document's, its own included, and need not have such a law or play the lane. The playings counted for `redraw` are still those of the passage the law stands in. When two scales have about as many members, a line drawn from one
  and `like` it from the other keep nearly the same shape.
- A lane has at most one law of each kind, or with an arrangement at most one in each passage. It has not both a `voice` statement and a law for its voices, nor both a `pitch` statement and a law
  for its steps, in the same `statements`. In a passage that does not play the lane a law has no effect, though it is read, evaluated and checked as any other.

**The draw belongs to the pulse.** Each pulse of the lane has one draw for each kind of law, which depends on nothing but the seed, the passage's name, the lane's name, the kind of law,
the number of the pulse, counted from the start of the piece or of the entry and not from the repeat of the pattern, and, for a law with `redraw`, the **playing**: how many sections (§3.7) before this one are of the same passage, 0 for the first.
Other passages do not count, however many come between. So:

- whether a pulse sounds is found at once, without playing what comes before it;
- raising `keep` with the same seed only adds hits, and lowering it only takes some away. So while a chance rises, each pulse that would sound at the chance the span began with still does;
- changing the pattern in one place, or another lane anywhere, changes nothing elsewhere;
- drawing the voices of a lane changes none of its steps, nor which of its hits are kept;
- the first time a passage plays it is the same with `repeat` as with `redraw`, so changing one to the other changes only the times after it;
- adding an entry of another passage anywhere changes no draw;
- renaming a lane or a passage draws it anew. The order in which lanes are written means nothing, as everywhere.

An engine that starts the whole arrangement over at its end plays the same piece again: its playings count from 0 each time.

**How a draw is made.** Everything here is on whole numbers modulo 2^64, `>>` moves bits to the right, and constants are hexadecimal.

- *S*(*k*, *i*) is output *i*, counting from 0, of the published generator SplitMix64 ([Steele, Lea and Flood, 2014](references.md#ref-steele-2014)) started from *k*. With *z* = *k* + (*i* + 1) · `9E3779B97F4A7C15`,
  *z* becomes (*z* xor (*z* >> 30)) · `BF58476D1CE4E5B9`, then (*z* xor (*z* >> 27)) · `94D049BB133111EB`, and the output is *z* xor (*z* >> 31).
- The **key** of a law is a 64-bit FNV-1a hash ([RFC 9923](references.md#ref-rfc-9923)): starting from `CBF29CE484222325`, each byte in turn is put into the hash by xor and the result
  multiplied by `100000001B3`. The bytes are the seed as eight, the lowest first; the name of the law's passage, or the one that `like` gives, and none at the root; a zero; the lane's name; a zero; and the word `keep`, `voice` or `pitch`.
- The **draw** of pulse *n* in playing *r* is *S*(*S*(key, *r*), *n*). *r* is 0 at the root and with `repeat`. With a `loop` of *L* pulses, *n* is first taken modulo *L*, from 0 to *L* − 1 though *n* be below 0. Without one, a pulse before 0, which a shift can reach, is counted modulo 2^64
  here; whether a law concerns it is found as for any pulse, the lane repeating before pulse 0 as it does after.
- With *u* the upper 32 bits of the draw, the **choice among *w*** is ⌊*u* · *w* / 2^32⌋. For a `keep` of *p*/*q* the hit is kept when the choice among *q* is less than *p*.
  That is when *u* / 2^32 < *p*/*q*, and where the chance moves the hit is kept when *u* / 2^32 is less than the chance at its pulse, compared exactly.
- For weights, those of members taken as those of their steps, *w* is their sum, and the hit takes the first voice or step whose weight, added to the weights before it, is greater than the choice.
  Voices go in the order the lane names them and steps from the lowest up. So the order in which weights are written means nothing.

To check an implementation by: *S*(0, 0) is `e220a8397b1dcdaf`; the hash of the one byte `a` is `af63dc4c8601ec8c`; in the first document above
the key is `62cf1f80de286a44` and the first sixteen pulses are `....xxx...xxx.xx`; in the second the hat's key is `ec79f99336fe6211` and
its first sixteen voices are `ccpppccccocccccc`; and in the third the keys are `d9a5a5a544d0b67d` for `keep` and `d21bbfe4eae0e3d6` for `voice`, and the first two bars are
`xxxx..xx..xx.xxxx...xx..xx.x..x.` in the first playing and `.xxxxxx....x.xx..xxxx.x..xxxxxxx` in the second.

**With processes** (§3.4). Laws act on the pattern, before every process:

- a break silences without changing a draw beneath it;
- a construction or a reduction counts the hits of the pattern as written, kept or not, and a hit sounds when it is there and is kept;
- a `phase-shift-lock` carries the draws with the hits. While the lane is at an offset of *s*, its pulse *p* has the draw of pulse *p* − *s*, and is
  concerned when that pulse is. Where the chance moves it has the chance of pulse *p* − *s* too, which before pulse 0 is the chance before any span, `keep`;
- a hit that is not kept still takes its turn in a `cycle` (§3.8);
- a hit that a process silences, or that is not kept, has its own draw of a voice or a step all the same, so those of the others do not change.

**The period.** A law with `in` lengthens the lane's period (§3.5) to the lcm of what it was and of the period of `in`, as an accent's would count
there. The draws are no part of it, those of a `loop` included, nor is a chance that moves: the period is that of the pattern and what is chosen by position. So a loop is no reason
for an engine with few steps to refuse a document.

**A grid of densities (version 7).** A document with an arrangement may have a `grid` at its root, which gives chances by lane and by section. Its **sections** are the entries of the arrangement, and from version 8 an entry with `times` is that many (§3.7):

<!-- example: document -->
```json
{"schemaVersion": 7, "seed": 7, "meter": "4/4",
 "ensemble": {"lanes": {"cello": {"pulse": "1/8"}, "rim": {"pulse": "1/16"}}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "cello", "pattern": {"euclid": [8, 8]}}},
     {"play": {"lane": "rim", "pattern": {"euclid": [16, 16]}}}]}},
 "arrangement": [{"passage": "A", "bars": 8}, {"passage": "A", "bars": 8}, {"passage": "A", "bars": 8}],
 "grid": {"again": "redraw", "keep": {
   "cello": ["1/8", ["1/8", "1/2"], "1/4"],
   "rim":   [null, "1/16", ["1/16", "1/1"]]}}}
```

The cello is sparse, then grows, then settles. The rim plays every hit in the first section, few in the second, and fills up in the third.

- `keep` has a **row** for each lane it names, and a row has a **cell** for each section, in order, so a row beside one entry with `"times": 28` has 28. A lane without a row is as its passages have it.
- A cell is a chance, written as a law's `keep` is, or a list of two, which move over the whole of that section: at pulse *n* of the *N* pulses of the lane that the entry lasts, the chance is the first + (the second − the first) · *n* / *N*. `null` leaves the lane as its passage has it.
- **A cell is a law.** The lane plays in that entry as if the entry's passage held `{"law": {"lane": …, "keep": …, "again": …}}` for it, with the `again` of the grid, and for a cell of two, `to` and a `span` that is the whole entry. Everything above holds of it: it has the same key, made with the name
  of the entry's passage, and the same draws, and it chooses among the hits that the passage gives the lane there. So `"1/1"` plays them all, and `"0/1"` none.
- `again` is given once, for every cell. With `redraw` each entry draws by its playing, as a law in a passage does, and with `repeat` two entries of one passage with the same cell play the same.
- A lane has not both a cell and a `keep` law in the passage of that cell's entry. Laws of the other kinds, and every other statement, go on as the passage has them.
- A cell of a lane that the entry's passage does not play has no effect, though it is read as any other.

### 3.11 Lengths and dynamics (version 6)

A lane can say how long its notes last and how loud they are. It lists what it uses, as it does its voices (§3.8), and a `length` or a
`dynamic` statement says which of them each hit takes:

<!-- example: document -->
```json
{"schemaVersion": 6,
 "ensemble": {"lanes": {
   "cello": {"pulse": "1/16", "pitch": {"unit": "1/12 octave", "origin": "C3", "range": [0, 12]},
             "lengths": ["1/16", "1/8", "1/2"], "dynamics": ["mf", "pp", "ff"]}}},
 "statements": [
   {"play": {"lane": "cello", "pattern": {"euclid": [5, 16]}}},
   {"pitch": {"lane": "cello", "cycle": [0, 7, 3]}},
   {"length": {"lane": "cello", "where": [{"use": "1/2", "in": {"residue": [16, [12]]}}], "else": "1/16"}},
   {"dynamic": {"lane": "cello", "cycle": ["mf", "pp"]}}]}
```

- `lengths` is a list, not empty, of different fractions of a whole note, each written as a pulse is and read reduced, so `"2/16"` and `"1/8"` are the same length.
- `dynamics` is a list, not empty, of different **marks** out of eight: `ppp`, `pp`, `p`, `mp`, `mf`, `f`, `ff` and `fff`, from the softest to the loudest.
  The language names them, so that every engine agrees which of two is louder. How loud each is belongs to the engine.
- The first of each list is the lane's **ordinary** one, which every hit takes where nothing chooses. The order has no other meaning but in how a law draws.
- A `length` or a `dynamic` statement is a `voice` statement with lengths or marks in place of names. It has a `lane`, which must have `lengths` or `dynamics`,
  and either `cycle`, or `where` and `else`, and everything §3.8 says holds for it. A length it gives is one of the lane's, compared reduced.
- A law (§3.10) can draw either: `length` and `dynamic` are two more kinds, with weights as `voice` has, and everything §3.10 says of voices holds for them. They are drawn in the order the lane lists them, and the word that goes
  into the key is `length` or `dynamic`. A length that is a key of a law is written reduced, `"1/8"` and never `"2/16"`.
- Each counts for itself. Choosing a length changes no hit, accent, voice, step or dynamic, and so for the others. The lane's period takes in all of them.

**A lane is one line.** A note lasts for its length, or until the next hit of its lane that sounds, whichever is sooner. A hit that a process silences or that a law leaves out does not sound, so it ends nothing. A note may
last past the start of a break, which silences hits and not a note begun before it, and past the end of its entry, where the next hit of the lane may be in a later one. The end of the last entry ends it. Where a piece loops, having no arrangement or being played again, the next hit may be in the next round, and a note lasts into it. Two notes at once are two lanes. A lane with no `lengths` says
nothing of how long its hits last, as a drum's own sound decides.

**A dynamic and an accent.** An accent (§3.5) is a stress upon a dynamic, and a performance gives both. Of two hits of one lane with the same mark, one with an accent is louder than one without, and of two levels
the stronger is no softer. How an accented hit compares with one of another mark is the engine's business. A lane with no `dynamics` has its accents alone.

---

## 4. Top-level spec shape

<!-- example: document -->
```json
{
  "schemaVersion": 1,
  "ensemble": {
    "lanes": {
      "kick":  {"pulse": "1/16", "stratum": "low"},
      "snare": {"pulse": "1/16", "stratum": "mid"}
    }
  },
  "patterns": {
    "backbeat": {"fixed": [4, 12], "steps": 16}
  },
  "statements": [
    {"play": {"lane": "kick",  "pattern": {"euclid": [4, 16]}, "accent": {"residue": [16, [0]]}}},
    {"play": {"lane": "snare", "pattern": {"ref": "backbeat"}}}
  ]
}
```

| Part | From |
| --- | --- |
| `schemaVersion`, `ensemble.lanes`, `patterns` | version 1 |
| `statements`: `play`, including `accent` | version 1 |
| `accent` as a list of patterns | version 2 |
| `meter`, and `accent` naming its levels | version 2 |
| `passages` and `arrangement`, in place of `statements` | version 2 |
| `statements`: `process`, with `type` `break`, `construction`, `reduction` or `phase-shift-lock` | version 3; `process` is reserved in versions 1 and 2 |
| `title`, and `comment` at the root, in a lane and in a passage | version 4 |
| `lanes.*.voices`, and `statements`: `voice` | version 4 |
| `lanes.*.pitch`, and `statements`: `pitch` | version 4 |
| `statements`: `role`, `relation`, `section`, `require`, `prefer`, `lock` | reserved |
| `seed`, and `statements`: `law` | version 5 |
| `origin` in a lane's `pitch`; `from` in a `pitch` statement; `from`, `"pitch": "any"` and `like` in a `law` | version 6 |
| `lanes.*.lengths` and `lanes.*.dynamics`; `statements`: `length` and `dynamic`; `length` and `dynamic` in a `law` | version 6 |
| pattern expressions: `moduli`; `then` in a `play`, a `pitch` and a `law` | version 7 |
| `to` and `span` in a `law`; `grid` at the root, beside an `arrangement` | version 7 |
| `length` and `times` in an entry of an `arrangement` | version 8 |
| `where` and `else` in the `pitch` of a `law` | version 9 |
| `origin` beside a `from`, and beside an `in` that gives weights | version 9 |
| `statements`: `law` before version 5; process types `konnakol-transform`, `korvai-cadence`, `transition` | reserved |
| `ensemble.template`, `lanes.*.articulation`, `style`, `hints` | reserved |
| pattern expressions: `archetype` | reserved |

- **Versions.** Version 2 has every rule of version 1 and adds what this document
  marks as version 2. A version 1 document means what it always did, and using a
  version 2 construct in it is malformed, as any key or shape it does not have is.
  Version 3 has every rule of version 2 and adds processes. `process` was reserved from
  the start, so in versions 1 and 2 it is unsupported and not malformed. Version 4 has every
  rule of version 3 and adds `title`, `comment`, voices (§3.8) and tuning (§3.9). Version 5 has every rule of version 4 and
  adds `seed` and laws (§3.10). `law` was reserved from the start, so in an earlier version it is unsupported and not malformed. Version 6 has every rule of version 5 and adds origins and scales (§3.9),
  `like` (§3.10), and lengths and dynamics (§3.11). Version 7 has every rule of version 6 and adds the operator `moduli` (§3.1), lanes that change (§3.5), and chances that move and a `grid` of them (§3.10). Version 8 has every rule of version 7 and adds
  `length` and `times` in an entry (§3.7). Version 9 has every rule of version 8 and adds weights by pattern in a law for `pitch` (§3.10) and an origin for a sieve (§3.9). A document of an earlier version that performs gives the same result with its `schemaVersion` raised to 9.

- `title` names a document, and `comment` says something of it, of a lane or of a passage, to
  whoever reads it. Each is optional, and is any
  JSON string, of any length and empty or not. Neither has any part in what is
  played, in what an engine must have, or in a performance (§4.3).

- `pulse` is the length of one pattern pulse as a fraction of a whole note, so
  `"1/16"` is a sixteenth. It is required, and it may differ between lanes. Pulse
  0 of every pattern falls at the start of the spec, or, in a passage, at the start of
  each entry that plays it (§3.7).

- `patterns` holds named pattern expressions, which statements and other named
  patterns refer to with `ref` (§3.1). Reading a document does not evaluate it.
  When a document is checked or performed, every named pattern is evaluated, used
  or not: the document is refused when any named pattern is invalid, whether or
  not a statement uses it. One problem is reported, the first met: the meter's
  levels are evaluated first, in order, `bar` being judged by its own rule (§3.6) as
  soon as it is evaluated, then each statement's `play` is evaluated in statement order, its pattern and then its
  accent, a list's patterns in
  order, and then the pattern of each item of its `then`, then each `voice`, `pitch`, `length`, `dynamic` and `law` together, in statement order, and then each named pattern that neither a meter nor a statement reaches, in
  the order the names are written. In each of these it is first the `from`, its arguments and then whether it has a member in the range; then each number that counts in it, those of a `cycle` or of a law in the
  order written, or the `use` of each `where` in order and then the `else`; then the `in` of each `where` in order, or of the law; and then the law's `loop`; and last each item of its `then` in order, its `from` and the numbers that count in it as before. A law whose `pitch` has `where` has no such numbers. In their place come, after its own `from`, the `in` of each item in order and then
  whether the weights add up as they must, and after the `from` of each item of its `then` whether they do again. A statement reaches a pattern that its `from`, its `then` or an `in` names.
  The document's meter and every passage count here,
  whether or not an entry comes to use them. With an arrangement, each passage is evaluated in
  place of the statements, in the order the passages are written, its own meter and then
  its statements. The entries of the arrangement come last, after the named patterns,
  each one's length judged in order. The document's meter is evaluated even when every
  passage has its own. The problem's kind is reported and, for an unknown or
  circular name, the name; it is located as §4.3 says.

- `ensemble` declares symbolic lane names (+ optional stratum, and later
  articulation and an M-B ensemble template to start from).
- `style.space` narrows archetype retrieval and mutation norms (M-B `norms`) —
  a generator hint with soft influence on S via style-typicality, never a
  hard filter unless a `require` says so.
- `statements` is the flat list; order is not semantically significant
  (H is a conjunction; S is a sum). Conflicting hard constraints make the
  spec unsatisfiable — M-C reports *which* clauses conflict (min-unsat
  reporting is a v1 deliverable; it is the chat loop's repair signal).

### 4.1 Capabilities

An engine publishes what it can perform, in the language's own terms: the
constructs it supports, and its limits on lanes, arrangements, period and pulse. Given a spec it
returns either a performance or a list of reasons. Each names the capability that
is missing and, for a statement's capability, the statement; a lane count beyond
`maxLanes` belongs to the document, not to a statement, so it names none.

<!-- example: refusal -->
```json
{"statement": 0, "lane": "b2", "unsupported": "period", "name": "", "needs": 77, "limit": 64}
```

A refusal has up to seven fields, and an engine sets all that apply:

- `passage` names the passage the statement is in, and is there only when the document
  has an arrangement and the refusal has a `statement`.

- `statement` and `lane` name the statement (its index in the document's or the passage's
  `statements`) and its lane. A `break` may name several lanes, so its refusal has no
  `lane`; that of any other process has one. For `lanes`, `arrangement`, `passages`, `entries` and `grid`, and for the `law` and the `moving-keep` that a grid needs, both are absent, or empty in
  a reader that has no absent: they belong to no statement.
- `unsupported` is one of `operator`, `accent`, `accent-levels`, `lanes`,
  `arrangement`, `passages`, `entries`, `period`, `pulse`, `process`, `voices`,
  `pitch`, `pitch-origin`, `pitch-unit`, `pitch-range`, `lengths`, `dynamics`, `law`, `changes`, `moving-keep` and `grid`.
- `name` is the operator's name for `operator`, the type for `process`, the kind for `law`, the lane's pulse reduced and
  written `p/q` for `pulse`, the lane's unit reduced and written `p/q octave` for `pitch-unit`, and empty otherwise.
- `needs` and `limit` are set for `lanes`, the document's lane count and
  `maxLanes`, for `passages` and `entries`, how many the document has and `maxPassages` or
  `maxEntries`, for `accent-levels`, the length of the accent list and `accentLevels`, for `voices`, how many
  voices the lane names and `maxVoices`, for `pitch-range`, an end of the lane's range and the same end of the engine's, or for a lane with an `origin` the furthest step that way that the engine's notes allow,
  for `period`, the period needed and `maxPeriod`, and for `changes`, how often the lane changes and `maxChanges`; they are 0 otherwise.

A declared pulse is compared with a lane's pulse reduced, so a declaration of
`"2/32"` matches a lane of `"1/16"`.

An engine's declaration is a JSON object:

<!-- example: capabilities -->
```json
{"capabilitiesVersion": 1, "operators": ["euclid", "fixed", "rotate"],
 "accent": true, "maxLanes": 8, "maxPeriod": 64, "pulses": ["1/16", "1/8"]}
```

`capabilitiesVersion` is an integer from 1 to 7 and `operators` is required; the other keys
are optional and no key beyond these six is allowed in version 1. Version 2 adds
`accentLevels` and `arrangement`:

<!-- example: capabilities -->
```json
{"capabilitiesVersion": 2, "operators": ["euclid", "residue"], "accentLevels": 2, "arrangement": true}
```

Version 3 adds `processes`, `maxPassages` and `maxEntries`:

<!-- example: capabilities -->
```json
{"capabilitiesVersion": 3, "operators": ["euclid"], "processes": ["break", "construction"]}
{"capabilitiesVersion": 3, "operators": ["euclid"], "arrangement": true, "maxPassages": 8, "maxEntries": 64}
```

Version 4 adds `maxVoices` and `pitch`:

<!-- example: capabilities -->
```json
{"capabilitiesVersion": 4, "operators": ["euclid", "residue"], "maxVoices": 2}
{"capabilitiesVersion": 4, "operators": ["euclid"], "pitch": {"units": ["1/12 octave", "1/24 octave"], "range": [-12, 12]}}
```

Version 5 adds `laws`:

<!-- example: capabilities -->
```json
{"capabilitiesVersion": 5, "operators": ["euclid", "complement", "residue"], "laws": ["keep"]}
{"capabilitiesVersion": 5, "operators": ["euclid"], "maxVoices": 4, "laws": ["keep", "voice"]}
```

Version 6 adds `notes` in `pitch`, whose `units` and `range` may then be left out, `lengths` and `dynamics`:

<!-- example: capabilities -->
```json
{"capabilitiesVersion": 6, "operators": ["euclid", "residue", "union", "ref"], "pitch": {"notes": ["C0", "G9"]}, "laws": ["pitch"]}
{"capabilitiesVersion": 6, "operators": ["euclid"], "pitch": {"units": ["1/12 octave"], "range": [-12, 12], "notes": ["E2", "E6"]}}
{"capabilitiesVersion": 6, "operators": ["euclid"], "lengths": true, "dynamics": true, "laws": ["length", "dynamic"]}
```

Version 7 adds `maxChanges`, `movingKeep` and `grid`, and `moduli` among the `operators`:

<!-- example: capabilities -->
```json
{"capabilitiesVersion": 7, "operators": ["residue", "union", "ref", "moduli"], "maxChanges": 4}
{"capabilitiesVersion": 7, "operators": ["euclid"], "laws": ["keep"], "movingKeep": true, "arrangement": true, "grid": true}
```

A declaration of any version is checked against a document of any version.

- `operators` lists the §3.1 names an engine performs, `ref` included.
- `accent` defaults to true.
- `accentLevels` is a positive integer, the number of accent levels an engine renders,
  and is 1 when absent. It has no effect when `accent` is false, though it is
  still read.
- `arrangement` is a boolean, whether the engine performs a document with an
  arrangement, and is false when absent. An engine that only loops would otherwise
  accept such a document and play part of it.
- `processes` lists the §3.4 types an engine performs, each at most once, and is empty when
  absent. A type §3.4 reserves cannot be listed.
- `maxLanes`, `maxPeriod` and `pulses`, when absent, mean no limit. `maxLanes` is
  compared with the lanes the document declares, however few each passage plays.
- `maxPassages` and `maxEntries` are positive integers, the most passages and the most entries of an
  arrangement (§3.7) that an engine holds, and mean no limit when absent. Every passage counts, one that
  no entry names included, and every section, however often its passage is named, so an entry with `times` 28 counts as 28. When `arrangement`
  is false or absent they have no effect, though they are still read, so such an engine is told only of the arrangement.
- `maxVoices` is a positive integer, the most voices of one lane that an engine holds, and is 1 when absent. It is
  compared with the voices the lane names, whether or not a hit takes each, and only where a `voice` statement or a law for its voices
  names the lane, since every engine can play a lane's one ordinary sound.
- `pitch` says that an engine can tune a lane, and absent, that it tunes nothing. It is an object with exactly, before version 6, `units`, a list of the
  units it can step by, each written as a lane's is and compared reduced, and `range`, the lowest and the highest step it can give, formed as a
  lane's is. Both are compared with what the lane declares, whether or not a hit takes such a step, and only where a `pitch`
  statement or a law for its steps names the lane. The two ranges are compared as numbers, though the units differ.
  From version 6 each may be left out, and then there is no such limit.
- `notes`, in `pitch` from version 6, is the lowest and the highest note an engine can play, each written as an `origin` is (§3.9), the first no higher than the second. Without it the engine plays no lane that has an `origin`. A lane with an `origin` is compared with
  `units` and `notes`, and not with `range`, which is about a drum's own sound. It is compared wherever a `play` names it, since each of its hits is a note though nothing chooses among its steps. The furthest step that the notes allow is the highest whose pitch is no higher than the highest note, or the
  lowest whose pitch is no lower than the lowest, found exactly. One that 64 bits do not hold is given as the nearest that they do.
- `lengths` and `dynamics`, from version 6, are booleans, whether the engine plays a note for the length it has and at the mark it has (§3.11), and are false when absent. Each is compared wherever a `play` names a lane that lists any, since each of its hits then has one though nothing chooses.
- `laws` lists the kinds of law (§3.10) an engine performs, each at most once, and is empty when absent. The kinds are `keep`, `voice` and `pitch`, and from version 6 `length` and `dynamic`. An engine that
  performs a kind performs it with `loop` and both words of `again`, and `keep` with `in`. A law needs its kind listed though it changes nothing, and what it concerns counts in the period checked
  whatever its chance and whether or not the engine performs it.
- `maxChanges`, from version 7, is an integer of at least 0, the most times that one lane may change in a passage (§3.5), and is 0 when absent. It is compared with how many items the lane has in the `then` of a performance (§4.3), however short the entries that play it.
- `movingKeep` and `grid`, from version 7, are booleans, whether the engine performs a chance that moves and a `grid` (§3.10), and are false when absent. When `arrangement` is false or absent `grid` has no effect, though it is still read, so such an engine is told only of the arrangement. A grid
  needs `grid` whatever its cells. Where the engine has that, a grid with a cell that is not `null` needs `keep` among the `laws` as well, and one with a cell of two needs `movingKeep`, though the lane is not played there.
- The check reports every missing capability, not the first. `lanes` comes
  first, then `arrangement`, `passages` and `entries`, and then for a grid `grid` alone, or `law`, with the name `keep`, and then `moving-keep`, each at most once. Then the statements in order, passage by
  passage in the order they are written where there is an arrangement. A `process` whose type is
  not listed has the one refusal `process`, whether or not it has any effect. A `play` has its refusals
  together: each operator it uses that is not listed, once, in the order first
  met reading depth-first and left to right through the pattern, then the
  accent and then the pattern of each item of its `then`, a `ref` counting as the operator `ref` and then read as its target, and a
  meter level counting as nothing;
  then that play's `accent`, then its `accent-levels`, then its `pulse`, then its
  `period`, then `changes`, and then, where its lane has an `origin`, `pitch-origin` alone when the engine has no `notes`, or else `pitch-unit` and then `pitch-range`, once for each end of the lane's range that is beyond the engine's notes, the low one first; and last `lengths` and then `dynamics`, each where the lane lists them and the engine has not that key as true. A `voice` has its refusals together too, in the passage whether or not the lane is played there: each operator
  in its `where` that is not listed, counted in the same way, and then `voices`. So does a `pitch`: its operators, those in its `from` before those in its `where` and those in its `then` last, and then, where its lane has no `origin`, `pitch` alone, or where the engine
  has `pitch`, `pitch-unit` and then `pitch-range`, once for each end of the lane's range that is beyond the engine's, the low one first. A `length` and a `dynamic` have their operators alone. A `law` has the operators
  in its `in` or its `from`, then in each `in` of its `pitch`, and then in its `then`, counted in the same way, then what a `voice` or a `pitch` statement for its lane would have where it is for voices or steps, and then `law` when its kind is not listed, and then `moving-keep` when it has a `to` and the engine has not `movingKeep` as true. Then the next
  statement. So two plays that each lack an operator and `accent` are reported as
  the first play's operator and accent, then the second's, never all operators
  first.
- The period checked is the shortest one after which the lane repeats, hits and
  accents together, never the period as written: the least divisor *d* of the lane's
  period (§3.5) for which moving every hit *d* pulses later gives the same hits, each at the
  same accent level, or at none, and with the same voice, step, length and dynamic where a statement chooses them, as before, and concerned by a law (§3.10) or not as before. All must repeat: the hits, and what each of them has. What a law draws has no part in it. It
  is found from the lane they make, not from the periods of the patterns, so an
  accent that falls only on rests does not lengthen it. Hits on every second pulse,
  with an accent of period 70 that no hit meets, need 2. A break does not change it, for the lane goes on
  counting. A construction or a reduction may: moving every hit *d* pulses later must also give each
  the same times in `changes` (§4.3). So `euclid [4, 16]` needs 4 pulses, and with a construction that brings its
  hits in one at a time it needs 16, whether or not the engine performs constructions. A `phase-shift-lock`
  does not change it, for every hit moves alike. In a passage it is the same
  period, even where every entry that plays the passage is shorter. For a lane that changes it is the greatest of those of its stretches.
- A `play` that states an `accent` needs the `accent` capability, whether or not the
  accent meets a hit. Likewise it needs as many accent levels as its list has patterns,
  whether or not a hit takes each. An engine without `accent` is not also
  told of the levels; its other refusals for that play stand.
- A meter needs no capability, and the operators in its levels are not counted: an
  engine performs the hits, and their levels, and not the meter. A named level counts in
  `accent`, `accent-levels` and `period` as a pattern in its place would.
- References are followed, so an operator in a named pattern counts against each
  statement that uses it.
- A document that fails to evaluate, including through a named pattern no
  statement uses, is refused for that, before any capability is checked.

Poly's current limits are 8 lanes and 64 steps per cycle. They belong in Poly's
declaration and nowhere in the schema.

### 4.2 Reading a document

A reader either returns the document or refuses it, with the location of each
problem as a JSON Pointer.

**JSON text.** The text is JSON as RFC 8259 defines it, with no byte order mark.
It must be well-formed UTF-8 as RFC 3629 defines it (Unicode Table 3-7), so the
second byte after `E0`, `ED`, `F0` and `F4` is range-limited, and a string holds
no raw control character (below U+0020). No key appears twice in one object, keys being
compared after escapes are read. An integer is written without a fraction or
exponent, so `4.0` and `4e0` are not integers, and every integer in the text,
inside a reserved construct too, fits in 64 bits, as a signed integer: from
-9223372036854775808 to 9223372036854775807. Arrays and objects nest at most
64 deep, counting the root, which no document of the language approaches. A `\u`
escape of a surrogate that is not paired with the other half is not JSON text: a
low surrogate with no high one before it, a high surrogate not followed by a `\u`
escape, and a high surrogate followed by a `\u` escape that is not a low
surrogate.

**Where a fault is.** Lines and columns count from 1. Only `\n` ends a line; `\r`
is an ordinary character. Columns count Unicode code points, so `é` is one
column. A value's position is that of its first character. Syntax faults come
first: text that is not JSON is reported with no pointer, at the first character
that cannot continue a JSON text, or one past the last character when the text
ends too soon; an unpaired surrogate
escape is reported with no pointer, at the backslash of the unpaired escape, or
for a high surrogate followed by a `\u` that is not a low one, at the backslash
of the first. A surrogate's pairing is judged only once the escape after it is
complete, so `"\ud800\uZZZZ"` is a syntax fault at the first `Z`, the first
character that is not a hex digit, and not an unpaired surrogate; a `\` after a
high surrogate that begins no escape is a syntax fault at the character after it,
so `["\ud800\x"]` is faulted at the `x`, column 10, while a complete simple
escape such as `\n` after it leaves the surrogate unpaired, faulted at the
surrogate's backslash; a high surrogate
that ends the text, as in `["\ud800`, is a text that ends too soon, one past the
last character. A byte of 0x80 or more outside a string cannot continue a JSON
text: it is a syntax fault at that byte, and its sequence is not decoded, so the
bytes `[1,` `E2 28` `]` are reported at the `E2`, column 4. UTF-8 is checked as the text is scanned, so a syntax fault earlier
in the text wins over a bad byte later in it. A byte that cannot start a sequence
is reported at itself; otherwise the fault is at the first byte that cannot
continue the sequence, one column per byte read, or one past the end of the text
when it is cut short. So `["\xE2\x82` is reported at 1:5, one past its last byte,
and `["\x80"]` at 1:3. Only when the whole text is known to be
JSON are the value rules checked, and the first fault in text order is reported,
each with its JSON Pointer: a repeated key at its second value, an integer beyond
64 bits at its first character, a sixty-fifth level at its bracket. That the root
is an object is not a rule of the JSON text but of the document reader, which
enforces it after the text has been read.

**Expressions.** An expression is an object with exactly one operator key, except
`fixed`, which has `steps` beside it. `euclid` holds an array of two integers;
`residue` an array of an integer and an array of integers; `cells` and `fixed`
arrays of integers; `steps` an integer; `union` and `intersect` arrays of
expressions; `complement` an expression; `rotate` an array of an expression and
an integer; `moduli` an array of an expression, an object whose keys are integers within 64 bits, written as the keys of a law's `pitch` are (§3.10), and whose values are integers, and optionally the string `wrap` or `drop`. `ref` holds a name: a letter followed by letters, digits, `_` and
`-`, in ASCII, and at most 128 characters in all. An expression nests at most four levels, counting the leaf, a
`ref` being a leaf; an expression at the fifth level is the fault. Reading checks
shape only: argument values, and whether a named pattern exists, are refused when
the pattern is evaluated (§3.1), not when it is read. A `ref` whose value is not a
name is malformed at read time.

**Malformed.** A document is refused as malformed, with one problem, when any of
these holds, each a case in the test suite `Malformed` or in `conformance/`:

| Rule | Example |
|---|---|
| The text is JSON, and the root is an object | `[]` |
| No key appears twice in one object | two `"kick"` lanes |
| Integers are written as integers within 64 bits | `{"euclid": [4.0, 16]}` |
| `schemaVersion` is present, and is the integer 1 or greater | `"schemaVersion": "1"` |
| `ensemble.lanes` is present and is an object | `"ensemble": {}` |
| A lane, pattern, passage or meter level name starts with a letter, contains only letters, digits, `_` and `-`, and has at most 128 characters | `"kick.low"` |
| A lane has a `pulse`, written as `"p/q"` with positive integers | `"pulse": "1/0"` |
| `stratum`, when present, is `low`, `mid` or `high` | `"stratum": "loud"` |
| `patterns`, when present, is an object of named expressions | `"patterns": []` |
| An expression is an object with exactly one operator, except `fixed`, which has `steps` beside it | `{"euclid": [4, 16], "rotate": 1}` |
| Each operator's arguments have the shape above | `{"residue": [8, 3]}` |
| An expression nests at most four levels, counting the leaf; a `ref` is a leaf | five nested `complement`s |
| The root has `statements`; or, only from version 2, both `passages` and `arrangement`, and no `statements` | `"passages"` alone |
| `statements` is an array of objects with exactly one key | `[{}]` |
| `passages` is an object of named passages, each an object with `statements` | `"A": {}` |
| `arrangement` is an array of entries, not empty | `"arrangement": []` |
| An entry names a declared passage and has `bars`, or both `pulses` and `of`, or from version 8 `length`, and only one of the three | `{"passage": "A"}` |
| `bars` and `pulses` are at least 1, `of` names a declared lane, and `bars` stands only where a meter is in force | `"bars": 0` |
| A `length` and a `times` are written in an entry only from version 8: `length` as a pulse is, and `times` an integer of at least 1 | `"times": 0` |
| A `play` names a declared lane and has a `pattern` | `"lane": "cowbell"` |
| An `accent` list is written only from version 2, and is not empty | `"accent": []` |
| A `meter` is written only from version 2, in one of §3.6's forms | `"meter": "5/4"` |
| A meter's levels have different names, `bar` among them | `"levels": []` |
| An accent names a level only from version 2, by a name standing alone | `"accent": {"meter": 4}` |
| A lane has at most one `play`, or one in each passage | two `play`s for `kick` |
| From version 3 a `process` is an object with a `type` that §3.4 gives | `"type": "pause"` |
| A `break` has `lanes`, `every` and `length`; `lanes` is a list, not empty, of different declared lanes | `"lanes": []` |
| A `construction` or `reduction` has `lane`, a declared lane, and `span`, two integers in order from 0, where a meter is in force; two on one lane do not overlap | `"span": [8, 8]` |
| A `phase-shift-lock` has a `lane` and a `span` alike, and `offset`, an integer; two on one lane do not overlap | `"offset": "1"` |
| `every` and `length` are each an object with only `bars`, at least 1, where a meter is in force; `length` is less than `every` | `"every": {"pulses": 4}` |
| A `title` and a `comment` are written only from version 4, where §4 places them, and are strings | `"title": 4` |
| `voices` is written only from version 4, in a lane, and is a list, not empty, of different names | `"voices": []` |
| A `voice` is written only from version 4, and names a declared lane that has `voices` | a `voice` for a lane without |
| A `voice` has either `cycle` alone, or both `where` and `else` | `where` without `else` |
| `cycle` and `where` are lists, not empty; an item of `where` has `use` and `in`; each voice given is one of the lane's | `"cycle": []` |
| A lane has at most one `voice`, or one in each passage | two `voice`s for `hat` |
| A lane's `pitch` is written only from version 4, and has a `unit`, `"p/q octave"`, and a `range`, two integers, the first 0 or less and the second 0 or more | `"range": [1, 12]` |
| An `origin` is written only from version 6, in a lane's `pitch`, and is a note's name as §3.9 gives it | `"origin": "H3"` |
| A `pitch` statement keeps every rule of a `voice`, for a lane that has `pitch`, and each step given is an integer in the lane's range, or beside a `from` any integer | a step of 13 in `[-12, 12]` |
| A `from` is written only from version 6, in a `pitch` statement or beside a law's `pitch`, and is a pattern expression | `"from": "field"` |
| `lengths` is written only from version 6, in a lane, and is a list, not empty, of different fractions `"p/q"` | `"lengths": ["1/8", "2/16"]` |
| `dynamics` is written only from version 6, in a lane, and is a list, not empty, of different marks out of §3.11's eight | `"dynamics": ["loud"]` |
| A `length` and a `dynamic` are written only from version 6, and keep every rule of a `voice`, for a lane that has `lengths` or `dynamics` | a `length` of `1/4` that the lane does not list |
| A `seed` is written only from version 5, at the root, and is an integer from 0 to 9007199254740991 | `"seed": -1` |
| A `law` names a declared lane and has one of `keep`, `voice`, `pitch` and from version 6 `length` and `dynamic`, in a document that has a `seed` | `keep` beside `voice` |
| A `keep` is `p/q` from `0/1` to `1/1`, with *q* at most 2147483647 | `"keep": "5/4"` |
| A law's `voice` gives voices of a lane that has `voices`, and its `pitch` steps in the range of a lane that has `pitch`, each an integer of at least 0; together they are above 0 and at most 2147483647, which for weights by pattern is found by evaluating (§3.10) | `"voice": {"open": 0}` |
| A law's `length` and `dynamic` give those of a lane that lists them, a length reduced, with weights as a `voice` has | `"length": {"2/16": 1}` |
| From version 6 a law's `pitch` may be the string `any`, and its keys are any integers beside a `from` | `"pitch": "all"` |
| From version 9 a law's `pitch` may be an object with `where` and `else` and no other key: `where` a list, not empty, of objects with `weight` and `in`, `in` a pattern expression, and each weight an integer from 0 to 2147483647 | `{"where": [{"weight": 2, "in": {"euclid": [3, 8]}}]}` |
| From version 9 an `origin` may stand in a `pitch` statement, in a law, in an item of a `then` beside its `from`, and in an item that gives a weight. It is a note's name, for a lane that has an `origin`, which lies a whole number of its units from it. In a statement or a law it stands beside a `from`, a `then` or, in a law, a `where` | `"origin": "C4"` for a tuned drum |
| A `like` is written only from version 6, in a law in a passage, and names a passage of the document | `"like": "Z"` |
| A law's `in` goes with `keep`, and is what one item of an `accent` list may be | `"in": []` |
| A law's `loop` is `{"bars": n}` with *n* at least 1, where a meter is in force | `"loop": 2` |
| A law in a passage has `again`, `repeat` or `redraw`, and one at the root has not | a `law` in a passage without `again` |
| A lane has at most one `law` of each kind, or one in each passage, and there none for voices beside a `voice`, and so for `pitch`, `length` and `dynamic` | two `law`s with `keep` for `hat` |
| `moduli` is an operator only from version 7 | `{"moduli": [{"ref": "a"}, {"8": 7}]}` in version 6 |
| A `then` is written only from version 7, in a `play`, a `pitch` statement or a law for `pitch`, where a meter is in force, and is a list, not empty, of objects with `at` and `pattern`, or for a `pitch` and a law `from` | `"then": []` |
| Each `at` is an integer of at least 1, above that of the item before | `"at": 0` |
| A `to` and a `span` are written only from version 7, in a law with `keep`, both or neither: `to` as a `keep` is, and `span` as a construction has it | `keep` and `to` without `span` |
| A `grid` is written only from version 7, at the root of a document that has an `arrangement` and a `seed`, and has `again`, as a law has it, and `keep`, an object of rows for declared lanes | a `grid` beside `statements` |
| A row of a grid is a list with an item for each section, each item `null`, a chance as a `keep` is, or a list of two such | `["1/2"]` where there are two sections |
| A cell of a grid that is not `null` is for a lane that has no `law` with `keep` in the passage of its section | a cell for `hat` in an entry of a passage with such a law |
| No other key appears anywhere | `"colour": "red"` |

Lane, pattern and passage names exclude `.` because descriptor paths (§3.3) use it as
their separator. A name has at most 128 characters, wherever it is declared or referred to and
whatever the `schemaVersion`. The limit is the language's, not an engine's, so that every reader accepts the
same documents, and it keeps short documents cheap to refuse: a refusal's location holds the names it
is under. A name or a pulse matches its form in full, with nothing after it, not
even a newline. A pulse is `p/q`: two decimal integers, each without sign, leading zero
or fraction, each at least 1 and within 64 bits (at most 9223372036854775807), with nothing around them; it is
read reduced, so `"2/32"` is the pulse 1/16. `stratum` is `low`, `mid` or `high`.
`statements` and `ensemble.lanes` may be empty, since silence is a rhythm. A lane
is played when a `play` names it, whatever its pattern or accent yields, and it
has at most one `play`, or in a passage at most one there. `passages` may be empty as an
object, though no arrangement can then name one. Keys the design reserves for later versions are not
malformed; they are reported as unsupported, by name.

**Unsupported.** A reserved construct is reported by its name in the §4 table,
located at its value, and its content is not read, since a later version defines
it. A reserved key is allowed where the table places it: at the root, in
`ensemble`, in a lane, in a statement, and in an expression, where `archetype`
counts as the expression's one operator, so it stands alone. In versions 1 and 2, `process` with type
`transition` is reported as `transition`: the test is that `type` is the string `transition`, and a `process`
of any other type, or of any other shape, is reported as `process`. From version 3 a
`process` whose type is reserved is reported by its type, located at the value of `process`, and is not read
further, so `lanes` beside it is not judged. A `schemaVersion` above 9 stops reading
with the one problem `schemaVersion N`, located at `/schemaVersion`, because a reader cannot know what else a
newer version changed. In a document with
`statements`, a lane with no `play` is unsupported as `unconstrained lane`, at the lane's value (§1: it accepts any performance, and choosing one needs
a search the language does not have); a lane that a `play` names is played even when
that `play` holds an unsupported construct, whatever the order of its values. A
document with no malformed fault is refused with every unsupported construct, in
the order they appear in the text; reading continues so that every reserved
construct is reported. Any malformed fault is reported alone, so a document
that holds both reports only the malformed one.

**Where a malformed fault is.**

- A value of the wrong type or out of range: that value.
- A key that is not allowed: that key's value, `/ensemble/lanes/kick/colour`.
- A key that is missing: the object that lacks it.
- A lane, pattern or passage name that is not a name: that key's value, such as
  `/ensemble/lanes/kick.low`.
- A root with neither `statements` nor both `passages` and `arrangement`, or with
  `statements` and either of the others: the root.
- Two `play` statements for one lane: the second statement, `/statements/1`, or in a
  passage `/passages/A/statements/1`.
- Two `voice` statements for one lane, or two `pitch`, `length` or `dynamic` statements, or two `law`s of one kind, or a `voice` and a `law` for voices, and so for the other three: the second statement, likewise.
- A `law` in a document with no `seed`, one with none or more than one of its kinds, one with `in`, `to` or `span` and no `keep`, with one of `to` and `span` and not the other, or with `from` or `then` and no `pitch`, or one in a passage with no `again`: the value of `law`. A law at the root with `again` or `like`: the value of that key, which is not allowed there. Weights given one by one whose sum is 0 or too
  great: the value of `voice`, `pitch`, `length` or `dynamic`. A `pitch` with one of `where` and `else` and not the other: the value of `pitch`.
- A `voice` with neither or both of `cycle` and `where`, with `where` and no `else`, or with `cycle` and `else`: the value of
  `voice`.
- A `voice` for a lane that has no `voices`: the value of `lane`. A voice that its lane does not name: that value. For a
  `pitch` statement the same, with a lane that has no `pitch`, and a step that is not an integer in its range. For a `length` or a `dynamic` the same, with a lane that has no `lengths` or `dynamics`.
- A `range` that leaves out 0 or is out of order: the value of `range`.
- An entry with neither `bars` nor both `pulses` and `of`, nor from version 8 `length`, or with more than one of
  the three, or with a part of another: the entry, `/arrangement/0`.
- A `grid` in a document with `statements`, or with no `seed`, or one that lacks `again` or `keep`: the value of `grid`.
- A row of a grid that has not as many cells as the arrangement has sections: the row. A cell for a lane that has a `law` with `keep` in the passage of that section: the cell.
- `bars` where no meter is in force: the value of `bars`; in a process, that of `every`.
- A break's `length` not less than its `every`: the value of `length`.
- A `span` where no meter is in force: the value of `span`.
- A construction or reduction that overlaps an earlier statement's on its lane, or a `phase-shift-lock` that
  overlaps an earlier `phase-shift-lock`: the later statement, `/statements/2`.
- Nesting beyond four levels: the expression that is the fifth level.
- A repeated key: the second value.
- Text that is not JSON: no pointer; the line and column where parsing failed.

**Which fault is reported.** Reading stops at the first malformed fault, so the
order of checks decides which one, and each fault has a place. In an expression
the checks run in this order. First, the level: an expression at the fifth level
is the fault, at that expression, whatever it holds. Second, the value must be an
object, else the fault is at it. Third, the keys, in the order written: a key
that is neither an operator nor the reserved `archetype`, which counts as an
operator, is the fault at its value, as `moduli` is before version 7, and `steps` is a key only
beside `fixed`, so anywhere else it is such an unknown key. Fourth, the count of
operators, `archetype` included: other than one is the fault at the expression, and so is `fixed`
without `steps`, checked after the count. Last, the arguments in the order
written: an argument of the wrong type is the fault at that value; an array of
the wrong length is the fault at the array, checked before any of its elements,
so `{"euclid": [4.0]}` is reported at the `euclid` value and not at its first
element; an element of the wrong type is the fault at that element. The array of `moduli` has two elements or three, and in its object each key in the order written is judged with its value: the fault is at that value where either is not an integer of the
form above.

In a whole document the order is this. The text as JSON, then that the root is an
object. Then `schemaVersion`: absent is the fault at the root, and not an integer
of at least 1 is the fault at its value; it comes before any other check of the
root, so a document with no `schemaVersion` and a stray key reports the missing
version. Then a `schemaVersion` above 9 ends reading with the one unsupported
problem `schemaVersion N`; it comes after the integer check and before the root's
keys, so nothing else in a newer document is reported. Then the root's keys in the
order written, each one of `schemaVersion`, `ensemble`, `patterns` or `statements`, from
version 2 `meter`, `passages` or `arrangement`, from version 4 `title` or `comment`, from version 5 `seed`, from version 7 `grid`, or the reserved `style` or `hints`; then
`ensemble` must be present, and then `statements`, or from version 2 `passages` and
`arrangement` without it. Then `title` and then `comment`, where they are written, must each be a string, else it is the fault, and then `seed` an integer from 0 to 9007199254740991, else it is. Then `ensemble`, `patterns`, `meter`, and `statements` or
`passages` and then `arrangement`, and last `grid`, are read in that order, whatever order they are written in, so a fault in `ensemble` is
reported before one in an earlier-written `statements`. Within every object
below the root, its keys in the order written come first, each of them allowed
there; then the keys it requires and lacks; then its values, in the order
written. So a lane `{"stratum": "loud", "colour": "red", "pulse": "1/16"}` is
refused at `colour`, and a lane `{"colour": "red"}` too, not for its missing
`pulse`. From version 4 a lane allows `comment`, a string, else it is the fault, and `voices`: an array, not empty, else it is
the fault, and then each item in order must be a name that no earlier item is, else that item is the fault. It allows `pitch` too: an object
with the keys `unit` and `range`, both required, and from version 6 `origin`, read in the order written, `origin` a string of the form §3.9 gives, else it is the fault, `unit` a string of the form above and `range` an array of two, else it is
the fault, each then an integer, else that item is, and then `range` is the fault when the first is above 0 or the second below. From version 6 it allows `lengths` and `dynamics`, each an array, not empty, else it is the fault, and then each item in order must be a string of the form of a pulse, or one of the eight marks, that no earlier item is, lengths compared reduced, else that item is the fault. A `lanes`, `patterns` or `passages` object checks every name before it reads any
value. In a statement the keys are checked first, each `play`, from version 4 `voice` or `pitch`, from version 5 `law`, from version 6 `length` or `dynamic`, or a reserved statement key,
and then the statement must have exactly one key, else the fault is at the
statement, so `play` beside `role` is refused. A statement whose one key is
reserved is reported as unsupported and is not read further. From version 3 `process` is not
reserved, and is read as below, and from version 5 `law` likewise. A `play` requires `lane` and
`pattern`, and allows `accent`, and from version 7 `then`. The `lane` value must name a declared lane, else
the fault is at that value, and a lane that already has a `play` makes this
statement the fault. A play's `lane`, `pattern`, `accent` and `then` are its values and are read in the
order written, so a `pattern` written before an undeclared `lane` reports the
pattern's fault first. Each `pattern` and `accent` is an expression read at level 1. A `then` is an array, not empty, else it is the fault, and then each item in order is an object with the keys `at` and `pattern`, both required, read in the order written: `at` is the fault when it is not an integer of at least 1, or is not above that of the item
before, and then where no meter is in force, and `pattern` is an expression read at level 1. From version 2 an
`accent` that is an array is a list: empty, it is the fault, and otherwise each of its
items is an expression read at level 1, in order. In version 1 an array is the fault,
as any value that is not an object is.

From version 4 a statement may be a `voice`, whose value must be an object, else it is the fault. Its keys come first, in the order
written, each `lane`, `cycle`, `where` or `else`, the first other being the fault at its value. Then the value of `voice` is the fault
when `lane` is missing, or when it does not have, of the other three, either `cycle` alone or both `where` and `else`. Then `lane`
is read, wherever it is written, since the rest depends on it: it must name a declared lane that has `voices`, else the fault is at that value. Then
the others, in the order written. `cycle` is an array, not empty, else it is the fault; then each item in order must be a voice
of the lane, else that item is. `else` is a voice of the lane. `where` is an array, not empty, else it is the fault, and each item in
order is an object with the keys `use` and `in`, both required, read in the order written: `use` is a voice of the
lane, and `in` is what one item of an `accent` list may be, an expression read at level 1 or a level of the meter. An `in` that is an array is
the fault. When all have been read, the statement is the fault where an earlier one of the same `statements` is a `voice` or, from version 5, a `law` with `voice`, for the lane.

A `pitch` statement is read as a `voice` is, its `lane` being the fault when that has no `pitch`, and each step where a voice would
stand being the fault when it is not an integer in the lane's range. A lane may have one of each in the same `statements`.
From version 6 it allows one key more, `from`, an expression read at level 1. Beside one, wherever it is written, a number is the fault only when it is not an integer.
From version 7 it allows `then` too, read as a play's is with `from` in place of `pattern`. A number is judged by the statement's own `from`, or by its having none, and not by those of its `then`.
From version 9 it allows `origin`, and so does each item of its `then`, read in the order written among the other values. An `origin` is the fault when it is not a string that is a note's name, when the lane has no `origin`, when the one is not a whole number of the lane's units from the other, or that number is not within 64 bits, or when it stands in the statement itself and that has neither `from` nor `then`.

From version 6 a statement may be a `length` or a `dynamic`, read as a `voice` is, its `lane` being the fault when that has no `lengths` or no `dynamics`, and each item where a voice would stand being the fault when it is not a string of the form of a pulse that is, reduced, one of the lane's lengths, or not one of the lane's marks.

From version 5 a statement may be a `law`, whose value must be an object, else it is the fault. Its keys come next, in the order written, each `lane`, `keep`, `voice`, `pitch`, `in`, `loop`, from version 6 `length`, `dynamic` or `from`, from version 7 `then`, `to` or `span`, from version 9 `origin`, or, in a passage, `again` and from version 6 `like`, the first other being the fault at
its value. Then the value of `law` is the fault when `lane` is missing, when it does not have exactly one of `keep`, `voice`, `pitch`, `length` and `dynamic`, when it has `in`, `to` or `span` without `keep`, when it has one of `to` and `span` without the other, when it has `from` without `pitch` or `then` without it, or when it stands in a passage and has no `again`, and then when the root has no key `seed`. Then `lane` is read, wherever it
is written: it must name a declared lane, which has `voices` where the law has `voice` and `pitch` where it has `pitch`, and so with `lengths` and `dynamics`, else the fault is at that value. Then the others, in the order written. `keep` is a string of the form §3.10 gives, else it is the
fault, and `to` is too. `span` is read as a construction's is, and is then the fault where no meter is in force. `in` is what one item of an `accent` list may be, and an array is the fault. `loop` is a length as a process has (§3.4), and then its `bars` is the fault where no meter is in force. `again` is
the string `repeat` or `redraw`, else it is the fault. `from` is an expression read at level 1, and `then` is read as a `pitch` statement's is. `like` is a string that names a passage of the document, wherever that is written, else it is the fault. From version 6 `pitch` may be the string `any`, which has no weights to judge. From version 9 it may be an object that has the key `where` or the key `else`: then each key in the order written is one of the two, the first other being the fault at its value, and the
object is the fault when either is missing. Its values follow in the order written. `where` is an array, not empty, else it is the fault, and each item in order is an object, else it is the fault, whose keys are `weight`, `in` and `origin`, the first other being the fault at its value, and the item is the fault when `weight` or `in` is missing; then its values in
the order written, `in` being an expression read at level 1 and `origin` read as a `pitch` statement's is. So is a law's own `origin`, which is the fault, too, where the law has no `from`, no `then` and no `pitch` that is an object with the key `where`, whatever else that lacks. Each `weight`, and `else`, is an integer from 0 to 2147483647, else it is the fault. What they add up to is not judged here. Otherwise `voice`, `pitch`, `length` and `dynamic` are each an object, else it is the fault. Its
weights are judged in the order written, each being the fault when its key is not a voice of the lane, or not one of its marks, or not one of its lengths written reduced, or not a step in the lane's range written as §3.10 says, or beside a `from` not an integer within 64 bits so written, or
when it is not an integer from 0 to 2147483647; and then the object is the fault when their sum is 0 or above 2147483647. When all have been read, the statement is the fault where
an earlier one of the same `statements` is a `law` of the same kind for the lane, or for a law with `voice` a `voice` statement, and so for the other three.

From version 2 an accent, alone or in a list, that is an object with the key `meter`
names a level. Any other key in it is the fault, at that key's value, and then a value
of `meter` that is not a name. Everywhere else, and in version 1, `meter` is a key that
is not an operator.

A `meter` that is a string must be `4/4`, `3/4` or `6/8`. Otherwise it must be an
object, its keys among `pulse`, `levels` and `groups`; it is the fault itself when
`pulse` is missing, or when it has both or neither of the others. Its values are then
read in the order written. A `pulse` is as a lane's. `groups` is an array, not empty, of
integers of at least 1. `levels` is an array of objects with the keys `name` and
`pattern`, both required, read in the order written: `name` is a name as a lane's is,
and one an earlier level has makes this level the fault; `pattern` is an expression read
at level 1. When every level has been read, `levels` is the fault if none is named
`bar`.

From version 3 the value of `process` must be an object, else it is the fault. Then `type`: absent, the
`process` value is the fault; not one of §3.4's types, the value of `type` is; and a reserved type
is reported and ends the reading of the statement. Then, for a `break`, the keys in the order written, each `type`, `lanes`, `every`
or `length`, the first other being the fault at its value; then the `process` value is the fault when any of the
three is missing. Then their values in the order written. `lanes` is an array, not empty, else it is the fault,
and each item in order must name a declared lane that no earlier item names, else that item is the fault. `every` and `length`
are read alike: an object, whose one key is `bars`, an integer of at least 1; any other key is
the fault at its value, before a missing `bars` is at the object. When all have been read, the value of `bars` in `every` is the
fault where no meter is in force, and then `length` when its bars are not fewer than those of `every`. A
meter is in force when the document, or the passage the statement is in, has the key `meter`, wherever it is
written.

For a `construction` or a `reduction` the keys are `type`, `lane` and `span`, judged as a break's are, and then the
`process` value is the fault when `lane` or `span` is missing. Then their values in the order written.
`lane` must name a declared lane, else it is the fault. `span` is an array of two, else it is the fault; then each item in
order is an integer, the first at least 0, else that item is the fault; then `span` is the fault when the
second is not greater than the first. When both have been read, `span` is the fault where no meter is in force, and then
the statement is when its span overlaps that of a construction or reduction of the same lane in an
earlier statement of the same `statements`. A `phase-shift-lock` is judged alike with one key more, `offset`, which is
the fault when it is not an integer, and its span is compared only with those of others of its type.

A passage allows `meter` and `statements`, and from version 4 `comment`, and requires `statements`. They are read in
the order written, as the root's are, and faults in them are
located under `/passages/<name>`. An entry of `arrangement` allows `passage`, `bars`,
`pulses` and `of`, and from version 8 `length` and `times`. An entry without `passage` is the fault, and then so is an entry that does not have,
of the keys other than `passage` and `times`, either `bars` alone, or `length` alone, or both `pulses` and `of` and no other. Its values are
read in the order written: `passage` is the name of a declared passage and `of` that of
a declared lane, else the fault is at that value; `bars`, `pulses` and `times` are integers of at
least 1; and `length` is a string of the form of a pulse, else it is the fault. When they have all been read, `bars` is the fault where the passage has no
`meter` and neither has the document. Each entry is read whole before the next.

From version 7 `grid` comes last. It is the fault where the document has `statements`, whatever its value, and then its value must be an object, else it is the fault. Then its keys in the order written, each `again` or `keep`, the first other being the fault at its value, and then `grid` is the fault when it lacks either, and
then when the root has no key `seed`. Then its values in the order written. `again` is read as a law's is. `keep` is an object, which may be empty, else it is the fault, and each of its keys in order, with its value, is read whole before the next: the key must name a declared lane, else the fault is at its value; the value is an array with as
many items as the arrangement has sections, else it is the fault; and then each item in order is `null`, or a string read as a law's `keep` is, or an array, else it is the fault. An array has two items, else it is the fault, each read as a law's `keep` is, and an item that is not `null` is then the fault where the passage of its section has a
`law` with `keep` for the lane.

**Schema.** `schema/groove-spec.schema.json` checks every rule of this section
except these, which a reader checks: duplicate keys; integers written as `4.0`; a
`play` naming an undeclared lane; two `play`s for one lane; a pulse whose parts
exceed 64 bits; integers written with an exponent, `4e0` and `1e2`; an
unconstrained lane; two levels of a meter with one name; an entry naming an undeclared passage or lane; a
process naming an undeclared lane; a `law` for one, or for a lane without the `voices`, `pitch`, `lengths` or `dynamics` it needs, a second of one kind for one lane, one beside a statement that chooses the same, one in a document with no `seed`, one whose *p* is above its *q* or whose *q* is too great, or one with a weight for a voice, a step, a length or a mark the lane does not have, or with weights whose sum is 0 or too great; a `voice` for an undeclared lane or one without `voices`, a second for one lane, or one
that gives a voice its lane does not name; the same of a `pitch` and its steps, a `length` and a `dynamic`; two lengths of a lane that are the same reduced, or one whose parts exceed 64 bits; an entry's `length` whose parts do; a key of a law's weights beyond 64 bits; a `like` naming an undeclared passage; a unit whose parts exceed 64 bits; an `origin` beside a sieve whose lane has none, or is not a whole number of its units from it; `bars` where no meter is in force; a `length` not less than its `every`; a `span` out of order, or that overlaps another; an `at` not above the one before, or where no meter is in force; a `grid` that names an undeclared lane, that has a row that has not a cell for each section or a cell beside a law of the passage, or that is in a document with no `seed`; nesting beyond 64 levels and integers beyond 64 bits inside
reserved content, which the schema accepts whole; and the JSON text rules,
including those inside a document whose `schemaVersion` is above 9: the byte
order mark, UTF-8, lone surrogates and the rest. It accepts reserved constructs with any
content, and any document whose `schemaVersion` is above 9. The declaration of
§4.1 and a refusal have their own schema, `schema/capabilities.schema.json`. Every
JSON block in this document carries a label, and `tools/check_schema.py` validates
each against the schema for its kind. `schema/case.schema.json` describes a
conformance case (§4.3), and `tools/check_schema.py` validates every case, and each
case's document and declaration against their schemas.

### 4.3 Performing a document

Performing a document reads it (§4.2), then evaluates it (§4), then, when an
engine's declaration is given, checks it (§4.1). Each stage runs only when the
one before refused nothing, so a document that fails to read is never evaluated,
and one that fails to evaluate is never checked.

A refusal of reading is final: a `malformed` refusal stands alone, and
`unsupported` refusals come together, every reserved construct the document holds,
in text order as §4.2 gives them, except that a document whose `schemaVersion` is
above 9 holds only the one problem `schemaVersion N`. Evaluation reports one refusal; the check
reports every missing capability, in §4.1's order.

**A performance** gives, for each lane, its name, its pulse, its stratum when the
document states one, its period as written (§3.5), its hits, which of them are
accented, and the accent level of each that is (§3.5). The pulse is reduced, so a lane written `"2/32"` is given as 1/16. Without
it nobody could tell how long a step lasts: two lanes with the same hits and
different pulses are different rhythms. The period as written may be longer than the
one §4.1 checks, so an engine with a limit reduces the lane before filling its steps.
Lanes are given in the order
`ensemble.lanes` writes them. That order is for display and does not change the rhythm: two documents that differ only in it perform the
same.

A lane that a `voice` statement names also gives its **voices**: a list as long as its hits and in their order, the voice
each hit takes (§3.8), by name. It is there though the lane has no hits. In a passage only the statements of that
passage count. Any other lane gives none, whether or not it names voices.

A lane that a `pitch` statement names gives in the same way its **steps**, an integer for each hit, and the **unit** they count, as
`p/q` of an octave, reduced (§3.9). They are steps too where the statement counts members of a `from`, of which a result says nothing more.

A lane with an `origin` gives its unit, its steps and its **origin** whether or not anything chooses among them, each hit being at step 0 where nothing does. The origin is a note's name as §3.9 gives it, with a sharp and not a
flat where it needs one, and never `E#` or `B#`, so `Db3` is given as `C#3` and `Cb4` as `B3`.

A lane with `lengths` gives the **length** of each hit, as `p/q` of a whole note, reduced, and one with `dynamics` the **dynamic** of each, its mark, in the same way and likewise whether or not anything chooses, the ordinary one where nothing does (§3.11). A length is as the
lane has it, here and where it is asked what sounds, and not cut where the next hit comes sooner.

A lane that a law names gives its **laws**, one for each, in statement order: `keep`, reduced, and where the chance moves `to`, reduced, and `span`, the two times at which it begins and ends, in whole notes as `p/q`, reduced, from where the lane's pulses count; `voice`, `pitch`, `length` or `dynamic`, the weights that are above 0, as an object like the document's but with its members in the order they are counted (§3.10), those of `pitch` always steps, whatever `from`, `any` or `where` it was written with; `in`, the hits of the lane the law
concerns, ascending, only where the law has an `in`; `loop`, in the lane's pulses, only where it has a `loop`; `again`, only in a passage; and `key`, the law's key (§3.10) as 16 hexadecimal digits in lowercase. The lane's hits
are given as if there were no law. So the result says all that is needed to find whether any pulse sounds, and stays small though
the lane never repeats. A lane whose voices a law draws gives no voices of its hits, and one whose steps a law
draws gives the unit, and the origin if it has one, and no steps, and so for lengths and dynamics, since each is found from the draw. A tool that puts the members of an object in another order loses that of the voices, lengths and marks, which is then to be taken from the document; that of the steps is found again from their numbers. A lane no law names has no laws, and a `seed` that no law uses leaves no trace.

A lane that a break names also gives its **breaks**, one for each, in statement order: `every`
and `length`, both in whole notes as `p/q`, reduced, so a bar in every eight of 4/4 is `8/1`
and `1/1`. They count from where the lane's pulses do, and a lane no break names has none. The
hits are given as if there were no break. Writing the silence into them would make a lane of
16 pulses one of 128, and an engine that can fill 64 steps and mute a bar could then not
play it.

A lane with constructions or reductions gives its **changes**, one for each, in the order their spans
begin: its `type`; `start`, when its span begins; and `at`, a list as long as the lane's hits and in
their order: for a construction when that hit comes, and for a reduction when it goes. The times are in whole notes as `p/q`,
reduced, from where the lane's pulses count. A hit is there from its time in a construction on, that time
included, and in a reduction until it, that time not included. In five hits over the first
eight bars of 4/4 they come at `2/1`, `4/1`, `5/1`, `7/1` and `8/1`. So the result is as long as the lane's hits,
however long the span, and an engine need not know how the hits were spread.

A lane with a `phase-shift-lock` gives its **shifts**: the moments at which its offset changes, in order, each
with `at`, the time in whole notes as `p/q`, reduced, from where the lane's pulses count, and `offset`, what
it is from then on, that time included. Before the first the lane is at 0. A shift that moves the lane by
several pulses at once gives one, and one that ends where it starts gives none. Moving by 1 over the
bars from 8 to 24 of 4/4 gives `24/1` and 1. The hits, and the times in `changes`, are given as if there were no
shift. The number of moments counts towards an evaluator's limit on work.

A lane that changes (§3.5) is given in all of the above as it starts, and also gives its **`then`**: one item for each time at which a statement of the same passage changes it, in order, several at one time being one. Each has `at`, the time in whole notes as `p/q`, reduced, from
where the lane's pulses count, and `lane`, the whole lane as it is from then on, that time included: all that is given above for a lane, its pulse and what does not change included, as if it had been so from the start. So an engine holds each as it holds any
lane, and changes from one to the next. An item is there though what it changes to is the same. Such a `lane` has no `then` of its own.

An implementation also gives a way to ask whether a given pulse of a lane
**sounds**, by the rules of §3.4 and §3.10, in a given playing of its passage, the first unless another is asked for, and under a law that a grid gives the lane in an entry, if one is given, at which accent level, and where a statement or a law gives its hits voices or steps, or the lane has an `origin`, `lengths` or `dynamics`, with which.

A performance of a document with a meter also gives the meter: its pulse, reduced, the
length of its bar in its own pulses, and the weight of each pulse in its period (§3.6).

**With an arrangement** a performance gives two things instead. First each passage, in
the order written, whether an entry names it or not: its name, the lanes it plays, each
given as above and in the order `ensemble.lanes` writes them, and the meter in force in it, when there is one. A lane it does not play
is not among them. Then each section of the arrangement in order, so that `times` is not given but carried out: the name of its passage,
its start and its length, both in whole notes as `p/q`, reduced, so the first start is
`0/1` and a length of eight bars of 4/4 is `8/1`. An entry in which a cell of a grid (§3.10) concerns a lane that its passage plays also gives its **`laws`**: for each such lane, by name, the law that the cell is, with the members that a lane's own laws have: `keep`, for a cell of two `to` and
`span`, which goes from `0/1` to the section's length, `again` and `key`. The lanes of the passage are given without it. An entry that has a law with `redraw` among these, or whose passage has a lane that, as given above, has one, also has `playing`, how many sections before it are of the same passage; any other
has none, and there it makes no difference. Every hit's time follows from these
(§3.7), and a performance stays small however long its entries are. Whole notes, because
no one lane's pulse need fit every start.

A refusal has a kind. Seven kinds are part of the language, not of one evaluator:

| Kind | Meaning | Fields |
| --- | --- | --- |
| `malformed` | the document is not well formed (§4.2) | `pointer` (absent when the text is not JSON), `line`, `column` |
| `unsupported` | the document uses a reserved or newer construct (§4, §4.2) | `pointer`, `construct`, `line`, `column` |
| `invalid-argument` | a pattern's operator is given arguments it does not accept (§3.1), a meter's `bar` a pattern that is not one length repeated (§3.6), a law a `loop` that is not a whole number of its lane's pulses (§3.10), or a `from`, one in a `then` included, that has no member in its lane's range, or not the one that a number counts (§3.9), or a law a `where` by which its weights add up to 0 or to more than 2147483647 (§3.10) | `pointer` |
| `unknown-name` | a `ref` names a pattern that is not declared, or an accent names a level the meter in force does not have, or names one where no meter is in force; an `in` is judged as an accent | `pointer`, `name` |
| `circular-name` | named patterns refer to each other in a cycle | `pointer`, `name` |
| `passage-length` | the length of an entry is not a whole number of pulses of a lane its passage plays (§3.7) | `pointer`, `name`, the passage, and `lane`, the first such lane in the order of the passage's statements |
| `missing-capability` | the engine lacks something the document needs (§4.1) | the seven fields of §4.1; no `pointer`, since §4.1's refusal names its statement by index |

An evaluator that refuses a period beyond its own limit (§3.1) reports
`period-too-long` with the `pointer`, `needs` and `limit`. One that refuses a
document because evaluating it would take more work than it allows reports
`too-much-work` with the `pointer` and `limit`; the unit of work is the evaluator's
own. A small document can ask for a great deal of work, so an evaluator that reads
documents from strangers should have such a limit. These two refusals are the
evaluator's own, not rules of the language, and no conformance case expects them.
An evaluator's own limit is outside conformance: it may report the limit wherever
it meets it, even before a language refusal later in the expression, and no case
depends on an evaluator's limit.

A refusal located by a pointer may also carry a line and a column. They are
informative: the pointer locates the refusal, and cases compare the pointer. Line
and column locate only a refusal that has no pointer.

**Where an evaluation refusal is.** Evaluation reports one refusal, the first met
in §4's order, located where its evaluation started: a level of the meter at
`/meter/levels/<i>/pattern`, a statement's pattern at
`/statements/<i>/play/pattern`, its accent at `/statements/<i>/play/accent`, or, in a
list, at `/statements/<i>/play/accent/<k>` for the item it starts from, an `in` at
`/statements/<i>/voice/where/<k>/in`, or under `pitch`, `length` or `dynamic` likewise, or a law's at `/statements/<i>/law/in`, a `from` at `/statements/<i>/pitch/from` or `/statements/<i>/law/from`, what an item of a `then` changes to at `/statements/<i>/play/then/<k>/pattern`, `/statements/<i>/pitch/then/<k>/from` or `/statements/<i>/law/then/<k>/from`, a number that counts a member it has not at that number, as `/statements/<i>/pitch/cycle/<k>`,
`/statements/<i>/pitch/where/<k>/use`, `/statements/<i>/pitch/else` or `/statements/<i>/law/pitch/<key>`, whichever scale it is that lacks it, an `in` of a law's `pitch` at `/statements/<i>/law/pitch/where/<k>/in`, weights by pattern that add up to 0 or to too much at `/statements/<i>/law/pitch`, whichever scale it is that makes them, a law's `loop` at `/statements/<i>/law/loop`, and a named pattern neither a meter nor a statement
reaches at `/patterns/<name>`, even when the fault lies
in a pattern it refers to. A lane whose combined period exceeds the evaluator's
limit is located at `/statements/<i>/play`, or where it is a `voice` that makes it so long, at `/statements/<i>/voice`, or another statement that chooses or a `law`, at that, and a meter whose own does at `/meter`, as is
one written in a short form whose level does. A process whose times are beyond those an evaluator holds is refused at
`/statements/<i>/process`, as `period-too-long` with `needs` 0, a law whose `loop` or `span` is, at `/statements/<i>/law` likewise, and a lane whose changes are, at `/statements/<i>/play`. A level too long in a lane's pulses is
located at the accent, or the `in`, that names it. In a passage each of these stands under
`/passages/<name>`, as in `/passages/B/meter/levels/0/pattern` and
`/passages/B/statements/0/play`. An entry's length is refused at `/arrangement/<i>`, and
so is an entry whose start, length or end is beyond the times an evaluator holds, as
`period-too-long` with `needs` 0. Here *i* counts the entries as they are written, whichever section of one is at fault. Like any limit of an evaluator's own, it may be met
before or after a refusal of the language, such as `passage-length`. Within that expression, which fault is
reported is §3.1's rule, and for a cycle the name reported is §3.1's too: the first
name met again while still being read (§3.1), reading depth-first and left to right from the pattern evaluated,
which is a meter's level, the statement's pattern or accent, or the named pattern
neither reaches. Why: the expression where evaluation started is the one a
person or a tool reading the refusal edits or replaces; S01's evaluation reports
what failed and not where, and locating a fault inside a chain of names would
require every implementation to track a path through them, which no case needs to
tell two right implementations apart.

**Conformance cases.** The cases in `conformance/`, whose format
`conformance/README.md` defines, hold documents with their expected performances
or refusals. An implementation conforms when it passes every one.

---

## 5. Worked examples

### 5.1 Version 1: the opening of *Psappha*

A 40-pulse sieve, its complement, and that complement one pulse earlier.

<!-- example: document -->
```json
{
  "schemaVersion": 1,
  "ensemble": {
    "lanes": {
      "b1": {"pulse": "1/16"},
      "b2": {"pulse": "1/16"},
      "b3": {"pulse": "1/16"}
    }
  },
  "patterns": {
    "sieve": {"union": [
      {"intersect": [{"residue": [8, [0, 1, 7]]}, {"residue": [5, [1, 3]]}]},
      {"intersect": [{"residue": [8, [0, 1, 2]]}, {"residue": [5, [0]]}]},
      {"residue": [8, [3, 4]]},
      {"intersect": [{"residue": [8, [5, 6]]}, {"residue": [5, [2, 3, 4]]}]},
      {"intersect": [{"residue": [8, [1]]}, {"residue": [5, [2]]}]},
      {"intersect": [{"residue": [8, [6]]}, {"residue": [5, [1]]}]}
    ]},
    "gap": {"complement": {"ref": "sieve"}}
  },
  "statements": [
    {"play": {"lane": "b2", "pattern": {"ref": "sieve"}}},
    {"play": {"lane": "b1", "pattern": {"ref": "gap"}}},
    {"play": {"lane": "b3", "pattern": {"rotate": [{"ref": "gap"}, -1]}}}
  ]
}
```

It evaluates to 27 onsets per 40 pulses for the sieve and 13 for each other layer.
The layer structure, period, moduli and onset count agree with [Besada, Barthel-Calvet and Pagán Cánovas (2021)](references.md#ref-besada-2021).
**The formula was checked against that paper,** which gives Flint's transcription
of Xenakis's sieve ([Flint 1993](references.md#ref-flint-1993), p. 232) and lists its 27 onsets. The six terms
expand to exactly that list, with the 22 the paper restores. The paper's account
of the lower layer, its instrument B3, which "replicates the beat pattern of the
upper one, but preceding it by one pulse", the upper one being its instrument B1,
fixes the rotation at −1. B1 and B3 are the paper's names; here `b1` is the
complement and `b3` is the complement rotated. The document and the
paper's onsets are case `conformance/psappha.json`. The `pulse` value is a choice
made here, not Xenakis's.

### 5.2 Later: a groove described by its goals

This is the July example, and it uses reserved constructs throughout. Lane
`pulse` values are omitted.

Prose: *"an EDM bass and snare combination with toms that support a
call-and-response interaction with other instruments over a 4-bar period, with
other layers that combine to create a shimmering cymbals effect with phase
effects over a 12–36 bar period, and breaks built into the tom and cymbal
cycles to create interest and variety."*

Kernel transcription (post-desugar):

<!-- example: later -->
```json
{
  "schemaVersion": 1,
  "ensemble": {
    "lanes": {
      "kick": {"stratum": "low"}, "snare": {"stratum": "mid"},
      "toms": {"stratum": "mid"},
      "cym_a": {"stratum": "high"}, "cym_b": {"stratum": "high"}
    }
  },
  "style": {"space": "house-techno"},
  "statements": [
    {"role": {"lane": "kick", "is": "anchor"}},
    {"require": {"descriptor": "lane.kick.pattern", "is": {"euclid": [4, 16]}}},
    {"role": {"lane": "snare", "is": "backbeat"}},
    {"require": {"descriptor": "lane.snare.backbeatStrength", "min": 0.8}},

    {"role": {"lane": "toms", "is": "response"}},
    {"relation": {"type": "answer", "from": "toms", "to": "kick"}},
    {"require": {"descriptor": "lane.toms.phraseBars", "eq": 4}},

    {"relation": {"type": "interlock", "between": ["cym_a", "cym_b"]}},
    {"prefer": {"descriptor": "pair.cym_a.cym_b.complementarity", "target": 0.9, "weight": 1.0}},
    {"prefer": {"descriptor": "lane.cym_a.density", "target": 0.7, "weight": 0.5}},
    {"relation": {"type": "phase-against", "from": "cym_b", "to": "cym_a"}},
    {"require": {"descriptor": "supercycle.bars", "in": [12, 36]}},

    {"process": {"type": "break", "lanes": ["toms"], "every": {"bars": 8}, "length": {"bars": 1}}},
    {"process": {"type": "break", "lanes": ["cym_a", "cym_b"], "every": {"bars": 12}, "length": {"bars": 2}}},

    {"prefer": {"descriptor": "evolution.novelty", "target": 0.5, "weight": 0.7}}
  ],
  "hints": {"batchSeed": 41, "candidates": 8}
}
```

The LLM would more likely emit the sugared form —
`{"idiom": {"shimmer": {"lanes": ["cym_a", "cym_b"]}}}` expanding to the
interlock + complementarity + density + phase-against block above — but the
kernel is what M-C consumes and what this doc specifies.

---

## 6. Sugar layer (v1 candidates)

| Idiom | Expansion sketch |
| --- | --- |
| `shimmer(lanes)` | interlock + high complementarity target + high-stratum density floor + phase-against + micro-timing spread |
| `four-on-floor(lane)` | anchor role + `euclid(4,16)` identity + downbeat-weight floor |
| `backbeat(lane)` | backbeat role + backbeatStrength floor + protect constraint |
| `call-response(a, b, bars)` | response role + `answer` relation + phrase length + anti-coincidence preference |
| `groove-template(name)` | ensemble block + per-lane archetype identities from an M-B ensemble template |

Sugar definitions are data (JSON expansion rules with parameter slots), not
code, so the library can grow without schema changes; each carries a
`references` field like archetypes (the education hook).

---

## 7. Method (how this design gets validated before freezing)

1. **Corpus.** ≥ 50 utterances: user prompts (real and constructed), the
   research paper's tradition descriptions, every Poly factory preset description,
   refinement turns ("sparser", "delay the break two bars", "swap toms and
   snare roles"). Hand-transcribe each; log every awkward or impossible
   transcription as a candidate construct, every ambiguous pair as a missing
   distinction. The corpus becomes the M-H eval benchmark seed.
2. **Denotation check.** Every construct must denote into (H, S, G, L). Anything
   that wants to sequence engine operations is rejected or reformulated.
3. **Kernel/sugar split.** Kernel admission test: needed by ≥ 3 corpus
   utterances *and* not expressible as sugar over existing kernel.
4. **Round-trip audit.** Decompile every Poly factory preset via analysis +
   recognition into specs; re-run M-C against each spec and confirm the
   original preset satisfies it. Gaps → language or engine defects (§2.7).
5. **Unsatisfiability behavior.** Author deliberately conflicting specs;
   confirm min-unsat clause reporting is actionable.
   Steps 1, 4 and 5 need the later strata. Version 1 freezes the pattern language
   on step 2, step 3 and the laws in §3.1, with the corpus restricted to rhythms
   that can be written as patterns.
6. **Freeze** kernel as `groove-spec.schema.json` v1 + goldens.

---

## 8. Concept → Poly parameter concordance

Which Poly parameter performs which concept is Poly's to say, so the table that was
here belongs in Poly's repository. Its last version in this one is
[§8 at commit dec4496](https://github.com/JimAKennedy/groove-spec/blob/dec44962b38c7c42a67920f4418b22356ebbecd1/docs/language-design.md#8-concept--poly-parameter-concordance).
The section number stays, so that references to later sections still hold.

---

## 9. Prior art and licensing

First surveyed on 2026-07-23. On 2026-12-28 each system was looked up again at its own source: the link in its row leads
there, its license is the one its source states, and what the row says of it is what that source says. The verdicts are ours.
**Verify again before vendoring anything.** They assume that this repository is Apache-2.0.

**This reverses some July verdicts.** July assumed the code would live in Poly,
which is GPLv3, and so treated GPL code as reusable. GPL code cannot be copied
into an Apache-2.0 repository. TidalCycles, SuperCollider and Grids are therefore
design references here, although Poly itself may still use their code. MIT, BSD
and Apache-2.0 sources remain reusable with their notices kept.

**What the survey found:** none of the systems below describes a groove as this language does, with cyclic patterns, envelopes
relative to a cycle, processes over time and a timeline of sections in one text. That is a statement about this list and not
about everything that exists. Each part has ancestors to borrow from, several of them under a license that allows it.

### 9.1 Pattern algebra / rhythm DSLs

| System | License | Relevance | Verdict |
| --- | --- | --- | --- |
| [**TidalCycles**](https://codeberg.org/uzu/tidal) (Haskell; its GitHub repository is archived) | GPL-3.0 | Patterns are functions of time, and time is a rational number of cycles: `euclid`, `euclidInv` (our complement), `rotL` and `rotR`, stacking, and polymeter with `%` in the mini-notation, which was inspired by Bel's Bol Processor. [McLean (2021)](references.md#ref-mclean-2021) says so, and discusses how rhythms might be represented beside such functions. | **Primary design reference** for §3.1 semantics; do not copy code here |
| [**Strudel**](https://codeberg.org/uzu/strudel) (JavaScript, `@strudel/core`) | AGPL-3.0-or-later | A port of Tidal to JavaScript, with its mini-notation: the nearest thing here to what a web interface needs. | **Design reference only**; do not vendor |
| [**total-serialism**](https://github.com/tmhglnd/total-serialism) (JavaScript) | MIT | Euclidean and clave generators, both of which its README traces to papers by Toussaint, and transforms. | **Reusable (MIT)** for utilities of a web interface; reference for names |
| [**Sonic Pi**](https://github.com/sonic-pi-net/sonic-pi) (`spread`, `ring`) | AGPL-3.0-or-later since the survey of July, which had MIT; parts are still MIT | `spread` gives a ring of booleans, as evenly as possible, after [Toussaint (2005)](references.md#ref-toussaint-2005). | Design reference; do not copy code here |
| [**Nestup**](https://github.com/cutelabnyc/nested-tuplets) (JavaScript) | MIT | A small language for nested tuplets. It divides time, and has no circle. | Reference for the ergonomics of a grammar |
| [**Bol Processor**](https://github.com/bolprocessor/bolprocessor) (BP3, C) | BSD-style, with three clauses | Makes music from the rules of a [grammar](https://bolprocessor.org/). Tidal's mini-notation was inspired by it. | Design reference |
| [Toussaint (2005)](references.md#ref-toussaint-2005) and [Demaine and others (2007)](references.md#ref-demaine-2007) | Published mathematics | Necklaces and rotation, and a proof that Euclidean rhythms are the most even by one measure of distance: for the laws of §3.1. | **Implement from the papers** |

### 9.2 Envelope / modulation / timeline formats

| Format | License | Relevance | Verdict |
| --- | --- | --- | --- |
| [**SuperCollider `Env`**](https://doc.sccode.org/Classes/Env.html) | GPL-3.0 | An envelope as arrays of `levels`, `times` and `curve`, where a curve is the name of a shape or a number for its curvature. | **Strongest design model for the envelope record**; design reference only here |
| [**DAWproject**](https://github.com/bitwig/dawproject) (Bitwig) | MIT, with an XML schema | Automation as `Points` that hold `RealPoint`s, in a `timeUnit` that can be beats; an `Arrangement` with `Lanes`, markers and tempo automation. | **Reuse schema shapes (MIT)** for envelopes in beats and for the timeline |
| [**OpenTimelineIO**](https://github.com/AcademySoftwareFoundation/OpenTimelineIO) | Apache-2.0 | Timeline containers that nest, and an `"OTIO_SCHEMA": "Name.version"` key in [every object](https://github.com/AcademySoftwareFoundation/OpenTimelineIO/blob/main/docs/tutorials/otio-file-format-specification.md). | **Adopt the versioned-record idiom** for spec and process records |
| [**Web Audio `AudioParam`**](https://www.w3.org/TR/webaudio/#AudioParam) | W3C document license | Kinds of segment: a step, linear, exponential, towards a target, and a sampled curve, each with its formula. | Borrow the definitions of interpolation, so that engines agree |
| [**Tone.js**](https://github.com/Tonejs/Tone.js) | MIT | Musical time as `bars:beats:sixteenths`, and note values such as `4n`. | **Adopt time-literal conventions (MIT)** |
| [SFZ](https://sfzformat.com/), [SoundFont 2](https://www.synthfont.com/sfspec24.pdf), [DLS](https://midi.org/dls), [CLAP](https://github.com/free-audio/clap), [VST 3](https://github.com/steinbergmedia/vst3sdk) | SFZ: the site that documents it is CC0. SoundFont 2 and DLS: published specifications, whose terms were not checked. CLAP and VST 3: MIT | A modulator in SoundFont 2 has a source, a destination, an amount and a transform. In CLAP a modulation is added to a parameter's value and does not replace it. Both are models for how an envelope joins a base value. | Design references only |
| [MNX](https://w3c-cg.github.io/mnx/docs/), [MusicXML](https://www.w3.org/2021/06/musicxml40/), [Ableton Live Sets](https://www.ableton.com/en/manual/managing-files-and-sets/), [MIDI 2.0](https://midi.org/midi-2-0), [MPE](https://midi.org/mpe-midi-polyphonic-expression), [note-seq](https://github.com/magenta/note-seq) | MNX and MusicXML: W3C community agreements. note-seq: Apache-2.0, and archived. The others were not checked | Notation, project files, protocols and lists of notes. note-seq is a good model for a *rendered* groove, and not for the spec. | Ignore for the spec itself |

### 9.3 Analysis metrics and constraint systems

| System | License | Relevance | Verdict |
| --- | --- | --- | --- |
| [**GrooveToolbox**](https://github.com/fredbru/GrooveToolbox) ([Bruford and others, 2020](references.md#ref-bruford-2020); Python) | Apache-2.0 | Syncopation of one part, after Longuet-Higgins and Lee, and between parts, after Witek; density, swing ratio, microtiming; and similarity by weighted Hamming, fuzzy Hamming and structural distance. | **Best license and coverage** of the measures; may be ported to C++ |
| **SynPy** ([Song, Pearce and Harte, 2015](references.md#ref-song-2015)) | The paper is CC BY 3.0. Its code was not found: the site the paper names did not answer on 2026-12-28 | Seven models of syncopation: Longuet-Higgins and Lee, Pressing, Keith, Sioros and Guedes, WNBD, and Toussaint's metric complexity and off-beatness. | Reimplement from the published definitions; don't copy code |
| [**rhythmtoolbox**](https://github.com/danielgomezmarin/rhythmtoolbox) ([Gómez-Marín and others, 2020](references.md#ref-gomez-marin-2020)) | **None stated** | Descriptors of a drum pattern, balance and evenness among them. The paper compared descriptors with how alike listeners find two patterns. Those it settled on measure density and syncopation in the low, middle and high instruments; it did not test balance or evenness. | Design reference only; implement from the papers |
| [**XronoMorph**](https://www.dynamictonality.com/xronomorph.htm) ([Milne and others, 2016](references.md#ref-milne-2016)) | Free to download; its page states no license | Makes perfectly balanced and well-formed rhythms: the nearest thing here to our targets for balance and evenness. | Implement from the papers |
| [**music21**](https://github.com/cuthbertLab/music21) | BSD-3-Clause | A `sieve` module by Christopher Ariza, who describes a model of the sieve in [Ariza (2004)](references.md#ref-ariza-2004). `beatStrength` gives the metrical accent of a note. | **Independent check for `residue`, `union`, `intersect` and `complement`** in tests; design reference for the metric-weight model |
| [**Strasheela**](https://github.com/tanders/strasheela) (Anders; Oz) | GPL-2.0-or-later | Music from rules that its user states: what is known, what is not, and what must hold between them. No commit since 2014. | Design reference; do not copy code here |
| [**Cluster Engine**](https://github.com/tanders/cluster-engine) (Sandred; Common Lisp) | BSD-2-Clause ("Simplified BSD", in its `.asd` file) | Solves for the pitch and rhythm of several voices under any number of rules, within a voice and between voices: the closest system here to our lane relations. | Design reference; study its rules for §3.2 |
| [**Mutable Instruments Grids**](https://github.com/pichenettes/eurorack/tree/master/grids) (C++ firmware) | GPL-3.0 (AVR projects) | Makes drum patterns by interpolating between stored maps of density. | Reusable in Poly, not here; its fixed grid differs from our variable lanes |
| [OpenMusic](https://github.com/openmusic-project/openmusic), [OM#](https://github.com/cac-t-u-s/om-sharp) | GPL-3.0 | Visual programming in Lisp, with [libraries](https://openmusic-project.github.io/libraries.html) for constraints. | Reference for algorithms only |

### 9.4 Recommendations

1. **Build the spec language ourselves** — nothing in the survey could be adopted
   whole; the strata borrow *shapes*, not implementations:
   - §3.1 semantics validated against TidalCycles' pattern algebra (and its
     rational-cycle-time model);
   - envelope record modeled on SuperCollider `Env` (numeric curvature
     replacing part of our shape enum is worth considering for v2);
   - beats-domain point lists and timeline structure modeled on DAWproject;
   - every spec/process record carries the OTIO-style versioned-type tag;
   - time literals use Tone.js `bars:beats:sixteenths` conventions.
2. **For M-A implementation**: port GrooveToolbox (Apache-2.0) where it
   covers a metric; implement the rest (off-beatness, balance, evenness,
   distances) from Toussaint/Milne/SynPy *papers*, never from unlicensed or
   CC-licensed code. What [Gómez-Marín and others](references.md#ref-gomez-marin-2020)
   found of listeners speaks for density and syncopation as `targetable`, and says
   nothing of balance or evenness.
3. **Do not vendor Strudel** (AGPL) although it is the nearest JavaScript pattern
   algebra; treat as design reference. total-serialism (MIT) covers the
   WebUI-side utility needs.
4. **Consider embedding the Grids density maps** (GPL-3.0, so Poly only)
   in Poly as an M-C style prior for the house/techno space — the one piece of
   third-party *data* in the survey that would be useful to it.
5. Record all borrowings in a `THIRD_PARTY.md` with upstream commit hashes
   and license texts at vendoring time.

---

## 10. Open questions

1. **Probability.** Patterns stay binary, permanently: a pattern is a set. Chance
   enters as a law (§3.10) that draws events, not as a pattern that is sometimes
   true. "Occasionally drop the third hit" is a law over a pattern, its `in`, and not a property of the lane.
2. **Articulation in specs** — blocked on M-F; the `ensemble.lanes.*.
   articulation` slot is reserved but unspecified.
3. **Negative relations** ("nothing on the anchor's downbeats except kick") —
   expressible as `avoid-overlap` + protect today; decide whether a dedicated
   exclusion construct earns kernel status via the corpus.
4. **Tempo.** A spec does not set tempo, which the host owns. A meter (§3.6) says where
   the strong beats are and does not change the host's time signature. Open: whether a
   spec should ever suggest a tempo.
5. **Crescendos.** Accents are graded by a list of patterns, and dynamics (§3.11) give each
   note a mark. A mark that grows over time, as a process or otherwise, is undecided.
6. **Changing a sieve's moduli.** Answered: from version 7 there is an operator, `moduli` (§3.1), as a way to vary a sieve, and not as a transcription of what Xenakis did. Two published examples decided it:
   - *Psappha*, from pulse 40, goes from moduli 8 and 5 to 7 and 6. [Besada, Barthel-Calvet and Pagán Cánovas (2021)](references.md#ref-besada-2021), p. 9, give the formula after [Flint (1993)](references.md#ref-flint-1993). [Haynes (2009)](references.md#ref-haynes-2009), pp. 17–19, gives it after Flint's dissertation. In both, the
     remainders are kept as they were, and the old 7 is the class of 0 modulo 7. So a remainder without room wraps. The two differ in one term, where Haynes has the remainders 5 and 6 and Besada and others have 5 alone.
     Haynes's formula has 27 onsets in 42 pulses, which are what the operator gives. The other has 24, without 20, 27 and 34. Both works print the score from pulse 40, one to pulse 70 and the other to 80. There drum B2 plays at 60, 67 and 74, which are 20, 27 and 34.
     So the shorter formula has most likely lost a remainder in print. That is our reading, and neither work mentions the difference. The score leaves out 15, which both formulas have. The cases are `moduli-psappha-haynes` and `moduli-psappha-published`.
   - *Nomos Alpha* exchanges the moduli 11 and 13 between two sieves. [Besada (2022)](references.md#ref-besada-2022), §5.12 to §5.14, after [Xenakis (1992)](references.md#ref-xenakis-1992), 230–231, shows that the remainders changed too: 3, 5, 7 and 9 modulo 13 became 2, 4, 7 and 9 modulo 11.

   Both keep the operations and change the numbers. The change of remainders in *Nomos Alpha* follows no rule that we could find, so such a change is still written as a second formula. The new pattern takes its place with `then` (§3.5).
7. **Irregular pulses.** `pulse` assumes equal steps. Poly's `subdivisionProfile`
   does not. Whether unevenness belongs to the pulse or to a later feel layer is
   undecided.
