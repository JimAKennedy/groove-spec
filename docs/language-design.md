---
class: gated
---

# Groove Spec — Language Design

Status: current (2026-12-22)

Revised from Poly's archived `docs/reviews/2026-07-23-groove-spec-design.md`,
which stays unchanged as the dated record. This document fixes the language's
semantics, strata and method *before* the schema is frozen;
`groove-spec.schema.json` is written by hand from the kernel defined here, in
`schema/groove-spec.schema.json`, since nothing exists yet to generate it from. Why the
language exists and in what order it is built is in
`docs/plans/language-v1/vision.md`.

## Changes from the July design

| Change | Where |
| --- | --- |
| The language is standalone, and Poly is its first engine | throughout |
| Patterns are periodic sets of integers, closed under union, intersection and complement; `residue` added | §3.1 |
| Named patterns, so the depth limit no longer restricts what can be said | §2, §3.1 |
| `play` added, with optional accents, so a spec can be performed without a search | §3.5 |
| Lanes declare a `pulse`; July's patterns had step counts but no step length | §4 |
| Engines declare capabilities; engine limits are not language limits | §4.1 |
| Laws and transitions reserved | §1, §3.4 |
| `archetype` moved out of version 1, as it needs a library that does not exist | §3.1 |
| Parameter mapping brought up to date with Poly's engine | §8 |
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
lanes, each accented or not. How an
engine reaches it, and what state it keeps, is outside the language. July defined
this over Poly's `GrooveState`; a standalone language cannot.

```
⟦spec⟧ = ( H : (Performance, Analysis) → bool,           -- hard predicate
           S : (Performance, Analysis) → ℝ≥0,            -- soft objective (lower = better)
           G : generator hints,                           -- non-semantic search guidance
           L : seed → events )                            -- reserved: generating laws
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
- **L (laws, reserved)** — a statement that events are *drawn from* a named
  distribution, such as onsets at a mean density per unit of time. H and S judge
  a finished groove; L produces one. A single draw cannot show that a law was
  followed, so conformance for laws is tested over many seeds. Version 1 defines
  no laws and reserves the statement key `law`.

A spec in which every lane has a `play` statement (§3.5) determines its onsets
outright. S, G and L are then empty and no search is needed. This is the whole of
version 1.

Everything below is surface syntax for denoting (H, S, G, L). The
algebra-vs-calculus question is resolved per stratum (§3); the semantics is
sets and orderings throughout.

**Determinism:** ⟦spec⟧ is a pure value. A proposal batch is
`f(spec, basePatch, batchSeed)`; re-running with identical inputs yields
identical candidates. Laws obey the same rule: a draw is a pure function of the
seed and the position, so playback can start anywhere. Nothing in the language may depend on wall-clock, RNG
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

`residue`, `union`, `intersect` and `complement` together express Xenakis's
sieves.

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
procedure Toussaint (2005) describes for Bjorklund's algorithm. Start with *k*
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

**Reserved:** `archetype`, a reference into a shared pattern library (M-B).

**Equality.** Two patterns are equal when they denote the same set. `euclid [2,4]`
and `residue [2,[0]]` are equal although their periods are written differently.
The period in the table is carried for display and for anything defined relative
to a cycle; it takes no part in equality.

**Laws** (tests must hold them):

- `rotate(rotate(P,a),b) = rotate(P,a+b)`, and rotating by the period is no change
- `complement(complement(P)) = P`
- De Morgan: `complement(union(P,Q)) = intersect(complement(P),complement(Q))`
- rotation passes through union, intersection and complement
- for coprime moduli, intersecting two single-remainder classes gives exactly one
  pulse per combined period: `residue[8,[3]] ∩ residue[5,[1]] = residue[40,[11]]`

**Periods can grow quickly.** Combining moduli 11 and 7 gives 77; adding 13 gives
1001. That is legal. An evaluator may refuse a period beyond its declared limit,
and must name the limit when it does.

Pattern expressions appear only in *pattern positions* of statements and in the
`patterns` block — they are not themselves statements.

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

### 3.4 Temporal stratum — defunctionalized processes

Time-directed change as a closed enum of record types over bar spans (M-G's
process objects, referenced — not redefined — here):

<!-- example: statement -->
```json
{"process": {"type": "construction", "lane": "toms", "span": [0, 8]}}
{"process": {"type": "phase-shift-lock", "lane": "cym_b", "span": [8, 24], "targetOffsetSteps": 1}}
{"process": {"type": "break", "lanes": ["toms", "cymbals"], "every": {"bars": 8}, "length": {"bars": 1}}}
{"section": {"name": "build", "span": [0, 16], "prefer": [{"descriptor": "composite.density", "target": 0.7}]}}
```

- Process types v1: `construction`, `reduction`, `phase-shift-lock`,
  `konnakol-transform`, `korvai-cadence`, `break` (compiles to phrase
  gating / FillLikelihood until M-G lands, to a process object after).
- `section` scopes goal-stratum clauses to a span — the bridge between the
  goal and temporal strata, and the spec-side view of the M-G arrangement
  timeline.
- Spans are in bars relative to spec start; the compiler resolves to PPQ.
  All processes are PPQ-derived and deterministic, per engine invariants.

**Reserved — `transition`.** A process that moves between named sections with
given probabilities, as in Xenakis's Markov "screens". The path is computed from
the seed before playback, so position still determines output and playback can
start anywhere. Because its statements are ordinary process records, reserving it
costs only the name.

**Compilation note (pre-M-G):** until the arrangement timeline exists,
`section`/`process` statements compile to the nearest existing mechanism
(envelopes, phrase gating, scene chains) with documented fidelity limits.
The spec is stable; the compilation target improves.

### 3.5 The `play` statement

<!-- example: statement -->
```json
{"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}
```

The lane's onsets are exactly the pattern. It is a hard clause: it states what is
true, not what to do, so it keeps to principle 1. A lane has at most one `play`
statement.

**Accents.** `accent` is optional and is any pattern expression:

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
  gives a lane of period 12 and `residue [2, [0]]` one of period 6. When both patterns are invalid,
  the problem reported is the hit pattern's.
- Without `accent`, no hit is accented.
- How much an accent changes the sound belongs to the engine. An engine that
  cannot stress a hit reports `accent` as unsupported.

`play` replaces July's `{"require": {"descriptor": "lane.kick.pattern", "is": …}}` as
the kernel form for pattern identity. That form needed the descriptor vocabulary
to exist before a spec could name a rhythm.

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

| Part | Version 1 |
| --- | --- |
| `schemaVersion`, `ensemble.lanes`, `patterns` | yes |
| `statements`: `play`, including `accent` | yes |
| `statements`: `role`, `relation`, `process`, `section`, `require`, `prefer`, `lock` | reserved |
| `statements`: `law`; process type `transition` | reserved |
| `ensemble.template`, `lanes.*.articulation`, `style`, `hints` | reserved |
| pattern expressions: `archetype` | reserved |

- `pulse` is the length of one pattern pulse as a fraction of a whole note, so
  `"1/16"` is a sixteenth. It is required, and it may differ between lanes. Pulse
  0 of every pattern falls at the start of the spec.

- `patterns` holds named pattern expressions, which statements and other named
  patterns refer to with `ref` (§3.1). Reading a document does not evaluate it.
  When a document is checked or performed, every named pattern is evaluated, used
  or not: the document is refused when any named pattern is invalid, whether or
  not a statement uses it. One problem is reported, the first met: each
  statement's `play` is evaluated in statement order, its pattern and then its
  accent, and then each named pattern that no statement reaches, in the order the
  names are written. The problem's kind is reported and, for an unknown or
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
constructs it supports, and its limits on lanes, period and pulse. Given a spec it
returns either a performance or a list of reasons. Each names the capability that
is missing and, for a statement's capability, the statement; a lane count beyond
`maxLanes` belongs to the document, not to a statement, so it names none.

<!-- example: refusal -->
```json
{"statement": 0, "lane": "b2", "unsupported": "period", "name": "", "needs": 77, "limit": 64}
```

A refusal has up to six fields, and an engine sets all that apply:

- `statement` and `lane` name the statement (its index in `statements`) and its
  lane. For `lanes` both are absent, or empty in a reader that has no absent: the
  lane count belongs to no statement.
- `unsupported` is one of `operator`, `accent`, `lanes`, `period` and `pulse`.
- `name` is the operator's name for `operator`, the lane's pulse reduced and
  written `p/q` for `pulse`, and empty otherwise.
- `needs` and `limit` are set for `lanes`, the document's lane count and
  `maxLanes`, and for `period`, the period needed and `maxPeriod`; they are 0
  otherwise.

A declared pulse is compared with a lane's pulse reduced, so a declaration of
`"2/32"` matches a lane of `"1/16"`.

An engine's declaration is a JSON object:

<!-- example: capabilities -->
```json
{"capabilitiesVersion": 1, "operators": ["euclid", "fixed", "rotate"],
 "accent": true, "maxLanes": 8, "maxPeriod": 64, "pulses": ["1/16", "1/8"]}
```

`capabilitiesVersion` is the integer 1 and `operators` is required; the other keys
are optional and no key beyond these six is allowed.

- `operators` lists the §3.1 names an engine performs, `ref` included.
- `accent` defaults to true.
- `maxLanes`, `maxPeriod` and `pulses`, when absent, mean no limit.
- The check reports every missing capability, not the first. `lanes` comes
  first. Then, for each `play` in statement order, that play's refusals
  together: each operator it uses that is not listed, once, in the order first
  met reading depth-first and left to right through the pattern and then the
  accent, a `ref` counting as the operator `ref` and then read as its target;
  then that play's `accent`, then its `pulse`, then its `period`. Then the next
  `play`. So two plays that each lack an operator and `accent` are reported as
  the first play's operator and accent, then the second's, never all operators
  first.
- The period checked is the shortest one that repeats: the least common multiple
  of the reduced periods of the pattern and of the accent, never the period as
  written.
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
64 deep, counting the root, which no version 1 document approaches. A `\u`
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
an integer. `ref` holds a name: a letter followed by letters, digits, `_` and
`-`, in ASCII. An expression nests at most four levels, counting the leaf, a
`ref` being a leaf; an expression at the fifth level is the fault. Reading checks
shape only: argument values, and whether a named pattern exists, are refused when
the pattern is evaluated (§3.1), not when it is read. A `ref` whose value is not a
name is malformed at read time.

**Malformed.** A document is refused as malformed, with one problem, when any of
these holds, each a case in the test suite `Malformed`:

| Rule | Example |
|---|---|
| The text is JSON, and the root is an object | `[]` |
| No key appears twice in one object | two `"kick"` lanes |
| Integers are written as integers within 64 bits | `{"euclid": [4.0, 16]}` |
| `schemaVersion` is present, and is the integer 1 or greater | `"schemaVersion": "1"` |
| `ensemble.lanes` is present and is an object | `"ensemble": {}` |
| A lane or pattern name starts with a letter and contains only letters, digits, `_` and `-` | `"kick.low"` |
| A lane has a `pulse`, written as `"p/q"` with positive integers | `"pulse": "1/0"` |
| `stratum`, when present, is `low`, `mid` or `high` | `"stratum": "loud"` |
| `patterns`, when present, is an object of named expressions | `"patterns": []` |
| An expression is an object with exactly one operator, except `fixed`, which has `steps` beside it | `{"euclid": [4, 16], "rotate": 1}` |
| Each operator's arguments have the shape above | `{"residue": [8, 3]}` |
| An expression nests at most four levels, counting the leaf; a `ref` is a leaf | five nested `complement`s |
| `statements` is present and is an array of objects with exactly one key | `[{}]` |
| A `play` names a declared lane and has a `pattern` | `"lane": "cowbell"` |
| A lane has at most one `play` | two `play`s for `kick` |
| No other key appears anywhere | `"colour": "red"` |

Lane and pattern names exclude `.` because descriptor paths (§3.3) use it as their
separator. A name or a pulse matches its form in full, with nothing after it, not
even a newline. A pulse is `p/q`: two decimal integers, each without sign, leading zero
or fraction, each at least 1 and within 64 bits (at most 9223372036854775807), with nothing around them; it is
read reduced, so `"2/32"` is the pulse 1/16. `stratum` is `low`, `mid` or `high`.
`statements` and `ensemble.lanes` may be empty, since silence is a rhythm. A lane
is played when a `play` names it, whatever its pattern or accent yields, and it
has at most one `play`. Keys the design reserves for later versions are not
malformed; they are reported as unsupported, by name.

**Unsupported.** A reserved construct is reported by its name in the §4 table,
located at its value, and its content is not read, since a later version defines
it. A reserved key is allowed where the table places it: at the root, in
`ensemble`, in a lane, in a statement, and in an expression, where `archetype`
counts as the expression's one operator, so it stands alone. `process` with type
`transition` is reported as `transition`: the test is that `type` is the string `transition`, and a `process`
of any other type, or of any other shape, is reported as `process`. A `schemaVersion` above 1 stops reading
with the one problem `schemaVersion N`, located at `/schemaVersion`, because a reader cannot know what else a
newer version changed. A lane with no `play` is unsupported as `unconstrained
lane`, at the lane's value (§1: it accepts any performance, and choosing one needs
a search version 1 does not have); a lane that a `play` names is played even when
that `play` holds an unsupported construct, whatever the order of its values. A
document with no malformed fault is refused with every unsupported construct, in
the order they appear in the text; reading continues so that every reserved
construct is reported. Any malformed fault is reported alone, so a document
that holds both reports only the malformed one.

**Where a malformed fault is.**

- A value of the wrong type or out of range: that value.
- A key that is not allowed: that key's value, `/ensemble/lanes/kick/colour`.
- A key that is missing: the object that lacks it.
- A lane or pattern name that is not a name: that key's value, such as
  `/ensemble/lanes/kick.low`.
- Two `play` statements for one lane: the second statement, `/statements/1`.
- Nesting beyond four levels: the expression that is the fifth level.
- A repeated key: the second value.
- Text that is not JSON: no pointer; the line and column where parsing failed.

**Which fault is reported.** Reading stops at the first malformed fault, so the
order of checks decides which one, and each fault has a place. In an expression
the checks run in this order. First, the level: an expression at the fifth level
is the fault, at that expression, whatever it holds. Second, the value must be an
object, else the fault is at it. Third, the keys, in the order written: a key
that is neither an operator nor the reserved `archetype`, which counts as an
operator, is the fault at its value, and `steps` is a key only
beside `fixed`, so anywhere else it is such an unknown key. Fourth, the count of
operators, `archetype` included: other than one is the fault at the expression, and so is `fixed`
without `steps`, checked after the count. Last, the arguments in the order
written: an argument of the wrong type is the fault at that value; an array of
the wrong length is the fault at the array, checked before any of its elements,
so `{"euclid": [4.0]}` is reported at the `euclid` value and not at its first
element; an element of the wrong type is the fault at that element.

In a whole document the order is this. The text as JSON, then that the root is an
object. Then `schemaVersion`: absent is the fault at the root, and not an integer
of at least 1 is the fault at its value; it comes before any other check of the
root, so a document with no `schemaVersion` and a stray key reports the missing
version. Then a `schemaVersion` above 1 ends reading with the one unsupported
problem `schemaVersion N`; it comes after the integer check and before the root's
keys, so nothing else in a newer document is reported. Then the root's keys in the
order written, each one of `schemaVersion`, `ensemble`, `patterns` or
`statements`, or the reserved `style` or `hints`; then `ensemble` and `statements`, in that
order, must be present. Then `ensemble`, `patterns` and `statements` are read in
that order, whatever order they are written in, so a fault in `ensemble` is
reported before one in an earlier-written `statements`. Within every object
below the root, its keys in the order written come first, each of them allowed
there; then the keys it requires and lacks; then its values, in the order
written. So a lane `{"stratum": "loud", "colour": "red", "pulse": "1/16"}` is
refused at `colour`, and a lane `{"colour": "red"}` too, not for its missing
`pulse`. A `lanes` or `patterns` object checks every name before it reads any
value. In a statement the keys are checked first, each `play` or a reserved statement key,
and then the statement must have exactly one key, else the fault is at the
statement, so `play` beside `role` is refused. A statement whose one key is
reserved is reported as unsupported and is not read further. A `play` requires `lane` and
`pattern`, and allows `accent`. The `lane` value must name a declared lane, else
the fault is at that value, and a lane that already has a `play` makes this
statement the fault. A play's `lane`, `pattern` and `accent` are its values and are read in the
order written, so a `pattern` written before an undeclared `lane` reports the
pattern's fault first. Each `pattern` and `accent` is an expression read at level 1.

**Schema.** `schema/groove-spec.schema.json` checks every rule of this section
except these, which a reader checks: duplicate keys; integers written as `4.0`; a
`play` naming an undeclared lane; two `play`s for one lane; a pulse whose parts
exceed 64 bits; integers written with an exponent, `4e0` and `1e2`; an
unconstrained lane; nesting beyond 64 levels and integers beyond 64 bits inside
reserved content, which the schema accepts whole; and the JSON text rules,
including those inside a document whose `schemaVersion` is above 1: the byte
order mark, UTF-8, lone surrogates and the rest. It accepts reserved constructs with any
content, and any document whose `schemaVersion` is above 1. The declaration of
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
above 1 holds only the one problem `schemaVersion N`. Evaluation reports one refusal; the check
reports every missing capability, in §4.1's order.

A refusal has a kind. Six kinds are part of the language, not of one evaluator:

| Kind | Meaning | Fields |
| --- | --- | --- |
| `malformed` | the document is not well formed (§4.2) | `pointer` (absent when the text is not JSON), `line`, `column` |
| `unsupported` | the document uses a reserved or newer construct (§4, §4.2) | `pointer`, `construct`, `line`, `column` |
| `invalid-argument` | a pattern's operator is given arguments it does not accept (§3.1) | `pointer` |
| `unknown-name` | a `ref` names a pattern that is not declared | `pointer`, `name` |
| `circular-name` | named patterns refer to each other in a cycle | `pointer`, `name` |
| `missing-capability` | the engine lacks something the document needs (§4.1) | the six fields of §4.1; no `pointer`, since §4.1's refusal names its statement by index |

An evaluator that refuses a period beyond its own limit (§3.1) reports
`period-too-long` with the `pointer`, `needs` and `limit`. That refusal is the
evaluator's own, not a rule of the language, and no conformance case expects it.
An evaluator's own limit is outside conformance: it may report the limit wherever
it meets it, even before a language refusal later in the expression, and no case
depends on an evaluator's limit.

A refusal located by a pointer may also carry a line and a column. They are
informative: the pointer locates the refusal, and cases compare the pointer. Line
and column locate only a refusal that has no pointer.

**Where an evaluation refusal is.** Evaluation reports one refusal, the first met
in §4's order, located where its evaluation started: a statement's pattern at
`/statements/<i>/play/pattern`, its accent at `/statements/<i>/play/accent`, and a
named pattern no statement reaches at `/patterns/<name>`, even when the fault lies
in a pattern it refers to. A lane whose combined period exceeds the evaluator's
limit is located at `/statements/<i>/play`. Within that expression, which fault is
reported is §3.1's rule, and for a cycle the name reported is §3.1's too: the first
name met again while still being read (§3.1), reading depth-first and left to right from the pattern evaluated,
which is the statement's pattern or accent, or the named pattern no statement
reaches. Why: the expression where evaluation started is the one a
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
The layer structure, period, moduli and onset count agree with Besada,
Barthel-Calvet and Pagán Cánovas (2021), doi:10.3389/fpsyg.2020.611316.
**The formula was checked against that paper,** which gives Flint's transcription
of Xenakis's sieve (Flint 1993, p. 232) and lists its 27 onsets. The six terms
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

This section is about Poly, and moves to Poly's repository with the milestone that
teaches it to read specs.

Building the ontology exposes where the current engine/UI distributes one
concept across several parameters (or one parameter serves several concepts).
This table is simultaneously the compiler's mapping spec and the M-D UI
reorganization backlog. ⚠ marks a mismatch to resolve.

| Spec concept | Engine parameter(s) today | UI surface today | Notes |
| --- | --- | --- | --- |
| Pulse length | `cycle.subdivision`, `tempoMultiplier` | Lane edit | `"1/16"` is `subdivision` 16. A pulse that is not one over a whole number needs `tempoMultiplier` or is unsupported. |
| Pattern identity | `euclidean(k,n)`, `fixedPattern`, `cellSizes`, `kotekanSourceLane` | Lane edit, cell editor, timeline editor | ⚠ `kotekanSourceLane` complements the source lane's Euclidean settings even when that lane plays a `fixedPattern`, so a complement of a sieve must be compiled to its own fixed pattern until that is fixed. ⚠ Four entry modes presented as unrelated features; spec unifies as one pattern expression. `kotekanSourceLane` is a hard-coded relation living among pattern params — migrates to structure stratum (M-E). |
| Displacement | `rotation` (steps), envelope `phaseOffset` (fraction), `phraseOffset` (bars), `driftRate` (rate) | Lane edit, envelope view, phrase edit, lane edit | ⚠ One concept, four params, three units, four panels. Spec: static displacement (pattern `rotate`) vs evolving displacement (`phase-shift-lock` / drift process). UI should co-locate. |
| Density | `density` macro, per-step `probability`, Density envelope target, constraint min/max | Macro row, lane edit, envelope view, (constraints not surfaced) | ⚠ Four altitudes of one concept. Spec: density is a *descriptor* with soft target + hard bounds. Macro row becomes the target editor (M-D); probability remains mechanism, not user concept. |
| Syncopation | `syncopation` macro → `syncopationOffset` | Macro row | ⚠ Control exists, measurement doesn't (until M-A). Same word, opposite direction — the open-loop gap. Spec side is measurement-only. |
| Swing / feel | `swingAmount`, `swingMode`, `swingCellSizes`, `subdivisionProfile`, `humanizeMs`, `humanizeMode`, `timingOffsetMs`, `microTimingMs[]`, TimingLooseness envelope | Lane edit, micro-timing editor, envelope view | Mostly coherent, but spec needs one `feel` descriptor cluster; `swing` macro overlaps `swingAmount` per-lane. ⚠ macro-vs-param precedence undocumented. |
| Accent / dynamics | `baseVelocity`, `AccentMask`, `emphasisProb`, `ghostFloor`, `velocitySpread`, Velocity/AccentBias envelopes | Velocity view, lane edit, envelope view | ⚠ Binary accent mask vs continuous cycle-weight profile (M-G) — spec assumes weight profiles; mask becomes a special case. |
| Accent pattern | `accents`, `emphasisProb` | Velocity view | Every marked step is boosted. Compile with `emphasisProb` at 0, since its default of 0.5 adds a further boost to some accents at random. Poly's mask repeats with the lane's cycle, so the hits and accents need a combined period within 64 steps. |
| Phrase / pauses | `phraseLength`, `phraseGap`, `phraseOffset`, `fillPhraseShape` | Phrase edit | Clean. Spec `break` process compiles here pre-M-G. |
| Evolution | `mutationRate`, `driftRate`, FillLikelihood envelope, scene chain | Lane edit, envelope view, chain popover | ⚠ Three time-structure mechanisms (envelopes, chains, future timeline). Spec temporal stratum treats timeline as canonical; envelopes/chains become compilation targets. |
| Interlock / relations | `kotekanSourceLane` + `kotekanMode`/`kotekanOverlap` (interlock), `responseSourceLane` + `responseLeadIn` (answer), `timelineSourceLane` + `timelineStrength` (attraction to a reference lane) | Lane edit dropdown for the first | ⚠ Three separate mechanisms for parts of an eight-relation vocabulary; generalized by M-E. `answer` works on phrase gates, not onsets. |
| Structure anchor | timeline mode + macro immunity, anchor steps, backbeat protect | Timeline editor, (constraints not surfaced) | ⚠ "Anchor" exists as three unrelated features (fixed lane, protected steps, protected backbeat); spec unifies under role `anchor` + protect constraints. |
| Identity / seed | `seed`, `laneSeed`/`seedLocked`, scene A/B | Header, scene bar | Clean; spec `hints.batchSeed` is separate from patch seed by design. |

Resolution of ⚠ rows is *not* a prerequisite for M-H (the compiler can map
around them) — but each row should get an issue, and M-D should adopt the
spec-side concept names as its UI vocabulary.

---

## 9. Prior art and licensing

Survey date 2026-07-23, with licenses verified at source on that date. **Verify
again before vendoring anything.** Verdicts below assume this repository is
Apache-2.0.

**This reverses some July verdicts.** July assumed the code would live in Poly,
which is GPLv3, and so treated GPL code as reusable. GPL code cannot be copied
into an Apache-2.0 repository. TidalCycles, SuperCollider and Grids are therefore
design references here, although Poly itself may still use their code. MIT, BSD
and Apache-2.0 sources remain reusable with their notices kept.

**Headline:** nobody has formalized Toussaint's geometry-of-rhythm operations
as a coherent DSL or spec language, and no existing format combines
cycle-relative shaped envelopes + temporal process records + section timelines
in one spec. The groove spec's *combination* is novel. Each stratum, however,
has strong ancestors to borrow from — several license-compatible.

### 9.1 Pattern algebra / rhythm DSLs

| System | License | Relevance | Verdict |
| --- | --- | --- | --- |
| **TidalCycles** (Haskell; repo moved to Codeberg) | GPL-3.0 | The only serious formal combinator algebra over cyclic rhythm: patterns as pure functions of rational cycle time; `euclid`, `euclidInv` (= our complement), `rotL/rotR`, polymeter `{..}%n`, stacking; mini-notation descends from Bel's Bol Processor. McLean's "Alternate Timelines" paper formalizes the semantics. | **Primary design reference** for §3.1 semantics; do not copy code here |
| **Strudel** (JS port of Tidal, `@strudel/core`) | AGPL-3.0 | Faithful JS pattern algebra + mini-notation parser — closest existing thing to our WebUI needs. | **Design reference only**; do not vendor |
| **total-serialism** (JS) | MIT | Euclid/clave generators (explicitly Toussaint-derived), rotation, transforms. | **Reusable (MIT)** for WebUI-side utilities; API-naming reference |
| **Sonic Pi** (`spread`/`ring`) | MIT (core) | Euclid + rotation on ring buffers; ergonomics reference only. | Design reference |
| **Nestup** (nested-tuplets DSL, JS) | MIT | A small published rhythm DSL with grammar+parser; subdivision-oriented, not circle-geometry. | Grammar-ergonomics reference |
| **Bol Processor BP3** (C) | BSD-style (verify exact text) | Formal generative grammars for tabla rhythm; ancestor of Tidal mini-notation. | Design reference |
| Euclidean micro-libraries (npm/crates/PyPI) | MIT etc. | Single-function Bjorklund implementations. | Ignore — we already have `euclidean()` |
| Toussaint / Demaine et al. papers | n/a (published math) | Theorems for §3.1 laws: necklace/rotation equivalence, evenness, distances. | **Implement from the papers** (already the M-A plan) |

### 9.2 Envelope / modulation / timeline formats

| Format | License | Relevance | Verdict |
| --- | --- | --- | --- |
| **SuperCollider `Env`** | GPL-3.0 | Cleanest breakpoint-envelope abstraction found: parallel `levels` / `times` / per-segment `curve` arrays, where curve is a *numeric curvature factor* or shape name — subsumes our Ramp/Sine/Triangle/Curve/StepList enum. Deterministic client-side evaluation. | **Strongest design model for the envelope record**; design reference only here |
| **DAWproject** (Bitwig/PreSonus) | MIT, with formal XSD | `Points` automation: `Target` + `RealPoint{time, value, interpolation}` with `timeUnit: beats` — beats-domain automation points, exactly our problem minus richer shapes. `Arrangement → Lanes → Clips` + markers + tempo lanes = a section-timeline backbone. | **Reuse schema shapes (MIT)** for envelopes-in-beats and the M-G timeline |
| **OpenTimelineIO** | Apache-2.0 | Composable timeline containers (Track/Clip/Gap/Stack) and — especially — the per-record `"SCHEMA": "Name.version"` versioned-typed-JSON idiom. | **Adopt the versioned-record idiom** for spec/process records (matches our `kStateVersion` culture) |
| **Web Audio `AudioParam`** | W3C (permissive) | The litigated segment-type taxonomy (step/linear/exp/target/sampled-curve) with exact interpolation math. | Borrow the interpolation definitions for determinism |
| **Tone.js** | MIT | The only surveyed format with native musical time: `bars:beats:sixteenths` strings + note-value notation. | **Adopt time-literal conventions (MIT)** |
| SFZ / SoundFont 2 / DLS / CLAP / VST3 | CC0 / proprietary / MIT | SF2's modulator tuple (source→dest→amount→curve) and CLAP's additive non-destructive modulation semantics are good models for how envelopes combine with base values. VST3 is MIT as of 3.8. | Design references only |
| MNX / MusicXML, Ableton `.als`, MIDI 2.0/MPE, note-seq | various | Score notation, proprietary project files, wire protocols, rendered-event lists — none specify generative structure. note-seq (Apache-2.0) is a good model for the *rendered-output* golden representation, not the spec. | Ignore for the spec itself |

### 9.3 Analysis metrics and constraint systems

| System | License | Relevance | Verdict |
| --- | --- | --- | --- |
| **GrooveToolbox** (Bruford et al., ISMIR 2020; Python) | Apache-2.0 | Mono + polyphonic (Witek-weighted) LHL syncopation, density, swing ratio, microtiming, and rhythm similarity (weighted/fuzzy Hamming, structural). | **Best license+coverage source for M-A** — port to C++ directly |
| **SynPy** (Song/Pearce/Harte) | CC-BY-3.0 (code-unfriendly) | Seven syncopation models (LHL, Pressing, Keith, Sioros-Guedes, WNBD, Toussaint metric complexity + off-beatness) — the best *map* of the metric landscape. | Reimplement from the published model definitions; don't copy code |
| **rhythmtoolbox** (Gómez-Marín) | **No license** | 18+ descriptors (balance, evenness, per-band syncopation) *perceptually validated* against human similarity judgments — directly informs which descriptors deserve `targetable: yes`. | Design reference only; implement from the papers |
| **XronoMorph** (Milne) | Closed (math published) | Perfect balance + well-formedness — the strongest prior art for our balance/evenness targets. | Implement from the NIME/papers |
| **music21** | BSD-3-Clause | A `sieve` module after Ariza (2005), "The Xenakis Sieve as Object". Also meter hierarchy / `beatStrength` (L&J metric weights — the substrate LHL needs). | **Independent check for `residue`, `union`, `intersect` and `complement`** in tests; design reference for the metric-weight model |
| **Strasheela** (Anders; Oz) | GPL-2.0-only (dead platform) | *The* prior art for declaratively constraining rhythmic structure — esp. its constraint-scope mechanism ("apply rule R to all pairs of simultaneous events"), which anticipates our relation predicates. | Design reference (license-incompatible, platform dead) |
| **Cluster Engine** (Sandred; Common Lisp) | BSD-2-Clause (declared in .asd; confirm) | Multi-voice solver where each voice's rhythm is a separately constrainable sequence with cross-voice rules — structurally the closest system to our lane-relational model. | Design reference; study its rule-accessor model for §3.2 |
| **Mutable Instruments Grids** (C++ firmware) | GPL-3.0 (AVR projects) | Canonical open drum-pattern generator; its interpolated density-map data is embeddable (license-identical) — a candidate *style prior* for M-C mutation in the house/techno space. | Reusable in Poly, not here; fixed-grid model differs from our variable lanes |
| OpenMusic / OM# | GPL-3.0 | IRCAM constraint libs; Lisp visual-patching doesn't transfer. | Algorithm reference only |

### 9.4 Recommendations

1. **Build the spec language ourselves** — the survey confirms no adoptable
   existing language; the strata borrow *shapes*, not implementations:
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
   CC-licensed code. Use Gómez-Marín's perceptual-validation results to
   choose the `targetable` descriptor set.
3. **Do not vendor Strudel** (AGPL) despite it being the closest JS pattern
   algebra; treat as design reference. total-serialism (MIT) covers the
   WebUI-side utility needs.
4. **Consider embedding the Grids density maps** (GPL-3.0, so Poly only)
   in Poly as an M-C style prior for the house/techno space — the one piece of
   third-party *data* that is both useful and cleanly licensed.
5. Record all borrowings in a `THIRD_PARTY.md` with upstream commit hashes
   and license texts at vendoring time.

---

## 10. Open questions

1. **Probability.** Patterns stay binary, permanently: a pattern is a set. Chance
   enters as a law (§1) that draws events, not as a pattern that is sometimes
   true. Open: whether "occasionally drop the third hit" is a law over a pattern
   or a property of the lane.
2. **Articulation in specs** — blocked on M-F; the `ensemble.lanes.*.
   articulation` slot is reserved but unspecified.
3. **Negative relations** ("nothing on the anchor's downbeats except kick") —
   expressible as `avoid-overlap` + protect today; decide whether a dedicated
   exclusion construct earns kernel status via the corpus.
4. **Tempo/meter** — the spec deliberately does not set host tempo or
   signature (host-owned); confirm no corpus utterance needs it beyond
   cycle-length selection.
5. **Graded dynamics.** Version 1 has accented and unaccented hits only. Ghost notes
   and crescendos need more levels, and whether those are further patterns, a
   weight per pulse or a process over time is undecided.
6. **Changing a sieve's moduli.** *Psappha*'s next section moves from moduli 8 and 5
   to 7 and 6, with adjustments by hand. Version 1 writes that as a second formula.
   Whether it deserves an operator needs more examples than one.
7. **Irregular pulses.** `pulse` assumes equal steps. Poly's `subdivisionProfile`
   does not. Whether unevenness belongs to the pulse or to a later feel layer is
   undecided.
