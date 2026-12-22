---
class: gated
---

# M001 — decisions

Append-only. Every question asked while planning and executing M001, its answer,
and every choice made on the user's behalf.

## 2026-12-21 — planning M001/S01, M001/S02, M001/S03

- **Q:** Approve the three slice designs: S01 as already written, and S02 and S03
  as written for this run? — **A:** Approve all three.
- **Q:** Which JSON parser should S02 use? — **A:** Its own strict parser, with no
  dependency.
- **Q:** What does a lane with no `play` statement mean in version 1? — **A:**
  Unsupported, reported as `unconstrained lane`.
- **Q:** What is the second evaluator written in? — **A:** Python, standard library
  only.
- **Decision:** the third layer of *Psappha* is `rotate [gap, -1]`, and §5.1 of the
  language design is corrected in S03. — **Why:** Besada, Barthel-Calvet and Pagán
  Cánovas (2021) say B3 precedes B1 by one pulse, and its account of pulses 0 to 2
  agrees only with a rotation of −1.
- **Decision:** the formula in §5.1 is treated as checked against that paper. —
  **Why:** its six terms expand to exactly the paper's explicit list of 27 onsets.
  The PMC text loses the brackets, and the list settles the fourth term's grouping.
- **Decision:** S01 is planned now, and S02 and S03 at their slice boundaries. —
  **Why:** each plan names exact files and functions, and those depend on what the
  earlier slice actually landed. The designs and the answers above are what the
  later plans consume, so nothing is left to ask there.
- **Decision:** GoogleTest v1.18.0, fetched with FetchContent and pinned to its
  commit. — **Why:** it is BSD-3-Clause, it is what Poly uses, and pinning by commit
  keeps a moved tag from changing the build.
- **Decision:** the Python tools pin their packages in `tools/requirements.txt`:
  `music21==10.5.2` and `jsonschema==4.26.0`. They run in a `.venv` locally and on
  Python 3.12 in CI. — **Why:** the S01 design's trial used music21 10.5.2, and
  the system `python3` here is 3.9, which that release does not support.
- **Decision:** `stratum` takes `low`, `mid` or `high`. — **Why:** those are the only
  values the language design uses. A closed set can be widened later without
  breaking a document, and an open one cannot be narrowed.
- **Decision:** CI gains `build-and-test` on Linux, macOS and Windows, `asan` on
  Linux, and one job each for the `fixtures`, `schema` and `conformance` tokens,
  all listed in `ci-complete`'s `needs`. — **Why:** branch protection requires only
  `ci-complete`, so a job left out of its `needs` would not block a merge.
- **Decision:** `euclid` is defined as the sequence-pairing procedure Toussaint
  (2005) describes for Bjorklund's algorithm: start with *k* sequences `[1]` and
  *n* − *k* sequences `[0]`, and pair the remainder onto the leading sequences
  until at most one remainder sequence is left. `euclid [0, n]` is silence and
  is not run through the procedure, which would never end. §3.1 gains this
  definition in S01. — **Why:** it reproduces the counts §3.1 states, 490 pairs
  matching rounding down and 869 rounding up, and `x.xx.xx.` for (5, 8). The
  widely copied SNS timing code gives a different rotation on 1,366 of the 2,080
  pairs, so "Bjorklund's algorithm" alone does not fix one rhythm.

## 2026-12-21 — executing M001/S01

- **Decision:** the generated sieves in `tests/fixtures/sieves.json` have periods
  of at most 1,200; a draw above that is drawn again. The plan's Task 4 is
  repaired to say so. — **Why:** with moduli up to 12 and up to four terms,
  periods reach 27,720, and `music21` took over fifteen minutes on a handful of
  them. The `fixtures` token regenerates the file in CI on every run. Up to 1,200
  still covers combinations such as 8 × 5, 7 × 11 and 9 × 10 × 11, and periods
  beyond that are covered by the C++ limit tests rather than by `music21`.
- **Decision:** named patterns are resolved without recursion and each is evaluated
  once. Recursion follows only the nesting of one expression, which a document
  bounds at four levels and code builds by hand. — **Why:** the review of S01
  Task 5 found that shared references took exponential time and a long chain of
  names overflowed the stack, both on tables that pass every check. A document
  bounds nesting within a definition but not the number of definitions. This
  changes no interface and no rule of the language.
- **Judgment:** the teeth check in S01 Task 6 broke `rotate` by making it always
  shift by 1, not by making it ignore its argument as the plan said; the plan is
  corrected. — **Why:** rotating by nothing satisfies `rotate(rotate(P,a),b) =
  rotate(P,a+b)`, so the planned check could not fail. The check is manual and
  leaves no change in the code.
- **Decision:** a repeated remainder in `residue` is refused, as a repeated onset in
  `fixed` is. — **Why:** the S01 design refuses a repeated `fixed` onset by "the
  same reasoning as remainders": one class written twice is more likely a mistake.
  The final review of S01 found the code accepted and merged them, and the
  language design said nothing.
- **Decision:** the language design states the rules S01's code already follows:
  `circular-name` names the first name met twice, reading depth-first and left to
  right from the pattern evaluated; when an expression has several problems, the
  one reported is the first met in that reading, with a reference read as its
  target at the point it is met; a lane's period is the lcm of the periods as
  written. — **Why:** a conformance case compares these, and a second
  implementation written from the design must be able to agree.
- **Deferred to the S02 boundary — Q:** is a document refused when a named pattern
  that no statement uses is invalid (for example `"bad": {"euclid": [5, 4]}`)? The
  S01 library checks only patterns reached from the one evaluated, which is right
  for a library; whether a document's reader checks every named pattern is a rule
  of the language. Asked before S02 is planned.
- **Decision:** `evaluateLane` keeps returning a bare `Error`, checking hits
  before accent. S03's `perform` locates an evaluation refusal by evaluating the
  hit and accent patterns separately, and the S03 plan must say so. — **Why:**
  the location is a document concept S01 does not have; adding it here would
  shape the library around S03 before S03 is planned.

## 2026-12-22 — planning M001/S02

- **Q:** is a document refused when a named pattern that no statement uses is
  invalid (for example `"bad": {"euclid": [5, 4]}`)? — **A:** refuse it. Every
  named pattern in a document is checked, used or not; problems in statements come
  first, then those in named patterns no statement reaches, in document order.
- **Decision:** the rule goes into the language design with the S02 plan, and the
  check runs wherever a document is evaluated (S03's `perform`), since S02's
  reader does not evaluate. — **Why:** the S02 design keeps reading separate from
  evaluation; the rule is the language's, so the design states it before any code
  depends on it.
- **Decision:** the parser is fuzzed by test suite `Mutation`, a deterministic
  in-house mutation test, not libFuzzer: 500 mutants of each document under
  `tests/documents/` from `std::mt19937_64` seeded 20261222 (bit flips, deletions,
  truncation, inserted structural bytes, copied slices), plus hostile texts, each
  read under the `unit` and `asan` tokens, asserting only that reading returns a
  document or problems. — **Why:** libFuzzer is not available with AppleClang or
  MSVC, and a fixed seed makes every run, on every platform, the same run.
- **Decision:** the parser nests arrays and objects at most 64 deep, counting the
  root, and refuses the sixty-fifth level at its bracket with its pointer, before
  descending; §4.2 states the limit as a rule. — **Why:** a document of 100,000 `[`
  must not overflow the stack, no version 1 document nests past about fourteen,
  and a limit a reader may choose would make conformance cases disagree.
- **Decision:** `check` evaluates every `play`, then every named pattern in the
  order written, and returns the first evaluation error before listing anything
  missing. — **Why:** it then agrees with the rule that every named pattern is
  checked, used or not, with statements first; a name a statement reaches has
  already been checked there.
- **Decision:** an unused named pattern whose period exceeds the evaluator's
  `Limits` is refused as `PeriodTooLong`, like a used one; an engine's
  `maxPeriod` applies only to played lanes. — **Why:** `evaluate` refuses it, and
  the evaluator's limit is a different thing from the capability an engine lacks.
- **Decision:** `Problem::pointer` is `std::optional<std::string>`, empty only for
  text that is not JSON. — **Why:** the design's `std::string` with `""` for the
  root cannot tell the root from no pointer at all, and S03's cases compare a
  pointer that is "absent for text that is not JSON".
- **Decision:** `Document` gains `patternOrder`, the names in `patterns` in the
  order written. — **Why:** `PatternTable` is a sorted map, and the rule above
  reports unused names in the order written.
- **Decision:** reading order, so "the first malformed fault" is one fault: the
  text as JSON; the root is an object; `schemaVersion`; the root's keys; then
  `ensemble`, `patterns` and `statements` whatever order they are written in.
  Within every other object: its keys in the order written, then the keys it
  lacks, then its values in the order written. Within an expression: its level,
  its keys, its count of operators, then its arguments. — **Why:** the design
  says reading stops at the first fault but not which is first, and a conformance
  case compares it. `schemaVersion` comes first because a newer one stops reading,
  and `ensemble` before `statements` because a `play` names a lane.
- **Decision:** unsupported constructs are reported sorted by their position in
  the text, each at its value; `unconstrained lane` at the lane's value.
  — **Why:** "document order" must survive a walk that reads `ensemble` before
  `statements` whatever order they are written in.
- **Decision:** the JSON text rules: strict RFC 8259 with no byte order mark;
  keys compared after escapes; a lone surrogate refused; every integer in the
  text, inside reserved constructs too, within 64 bits; a repeated key located at
  its second value; columns counted in code points, lines ending at `\n`.
  — **Why:** the parser cannot keep an integer it cannot represent, even where
  the reader does not look, and each choice is a location a conformance case
  compares.
- **Decision:** a pulse is written as two numbers in ASCII digits with no sign and
  no leading zero, `^[1-9][0-9]*/[1-9][0-9]*$`, each within 64 bits; names are
  ASCII. — **Why:** the schema and the reader must accept the same strings, and
  `01/16` or a Unicode letter would be a second spelling of something already
  writable.
- **Decision:** a `ref`'s value must be a name, as a lane or pattern name is.
  — **Why:** a reference that cannot name any pattern is a shape fault, and the
  schema can check it as the reader does.
- **Decision:** an expression or statement holding a reserved key beside another
  key is malformed by the one-key rule, which is checked after every key is
  found allowed; `archetype` counts as an operator. — **Why:** one order for
  every object, and the reserved key is still recognised before the count.
- **Decision:** `check` lists `lanes` first, then for each `play` in statement
  order: missing operators in the order first met, depth-first, pattern before
  accent, a `ref` counting as the operator `ref` and then read as its target;
  then `accent`, `pulse` and `period`. A missing pulse carries the lane's reduced
  pulse, `p/q`, in `name`. `Missing` gains `operator==`. — **Why:** the design
  fixes statement order but not order within a statement, which S03 compares;
  `ref` is a §3.1 name, so an engine declares it like any other.
- **Decision:** `readCapabilities` requires `capabilitiesVersion`, the integer 1,
  and `operators`, an array of distinct §3.1 names; `accent` defaults to true;
  `maxLanes` and `maxPeriod` are positive; any other key, or a newer version, is
  `InvalidArgument`. — **Why:** a declaration is the engine's own file, and
  `Result` has no unsupported kind; refusing what it cannot read beats ignoring it.
- **Decision:** `schema/capabilities.schema.json` describes the declaration and,
  as `$defs/refusal`, one missing capability; examples are labelled
  `capabilities` and `refusal`. — **Why:** §4.1's refusal block fits none of the
  design's labels (`document`, `statement`, `pattern`, `later`), and a block with
  no label fails the token.
- **Decision:** the schema accepts any content when `schemaVersion` is above 1.
  — **Why:** a newer document is unsupported, not malformed; a strict version 1
  schema would call its new keys malformed.
- **Decision:** test documents that the reader refuses as unsupported live in
  `tests/documents/unsupported/`, validated by the schema like `valid/`. Every
  file in `malformed/` must fail the schema, except four the schema cannot see,
  listed with reasons, which must pass it. — **Why:** `valid/` reads to a
  document; the exception list goes stale loudly rather than quietly.
- **Decision:** §4's table gains `archetype` as a reserved part of pattern
  expressions. — **Why:** §3.1 reserves it, and `Reserved.EachIsUnsupportedByName`
  reads only §4's table.
- **Decision:** GS09 closes in S02 Task 6 on the local `schema` token; the CI
  job's first green run is recorded in the slice-closing commit. — **Why:** the
  row's verification is the token, which runs the same script locally and in CI.
- **Decision:** `groovespec` lists its three sources by name, and every JSON
  source goes into `groovespec_json`. — **Why:** S01's glob of `src/*.cpp` would
  pull the JSON code into the library an engine links when it builds patterns in
  code.
- **Decision:** `Pulse` gains `operator==` and `operator!=`, comparing the reduced
  numerator and denominator, and is declared in S02 Task 2 beside `Problem`, with
  the internal `isName`, `parsePulse` and `kOperatorNames` that the reader and
  `readCapabilities` share. — **Why:** `Pulse.PerLane` and `check`'s pulse test
  compare pulses, and one parser for names, pulses and operator names keeps the
  document reader and the declaration reader from drifting apart.
- **Judgment (executing S02 Task 1):** text that is not JSON is reported as such,
  with no pointer, before any other fault; the rules on JSON values (a repeated
  key, an integer beyond 64 bits, nesting beyond 64) are checked only once the
  text is JSON. — **Why:** a text with no JSON structure has nothing for a pointer
  to name, and a conformance case must know which of two faults is reported.
- **Decision (S02 final review):** when a document is checked or performed and
  evaluation fails, one problem is reported: the first met, evaluating each
  statement's play (pattern, then accent) in statement order, then each named
  pattern no statement reaches, in the order written. `check` returns that S01
  `Error` unchanged; locating it in the document is S03's `perform`. — **Why:**
  it is S01's rule that the first problem met is the one reported, and the
  location is a document concept the S01 library does not have.
- **Decision (S02 final review):** S02's Definition of Done keeps its wording,
  "each naming its statement"; a lane count past `maxLanes` names no statement,
  because it belongs to the document, not to one statement, and §4.1 says so.
  — **Why:** a Definition of Done is the acceptance a human reviews; it is
  flagged at the review gate rather than rewritten during execution.
