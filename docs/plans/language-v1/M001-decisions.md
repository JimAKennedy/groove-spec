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

## 2026-12-22 — planning M001/S03

- **Decision:** an evaluation refusal is located where its evaluation started:
  `/statements/<i>/play/pattern`, `/statements/<i>/play/accent`, or, for a named
  pattern no statement reaches, `/patterns/<name>`, even when the fault lies in a
  pattern it refers to; a lane whose combined period exceeds the evaluator's limit
  is located at `/statements/<i>/play`. §4.3 states it. — **Why:** that expression
  is the one a reader of the refusal edits; S01's evaluation reports what failed
  and not where, and a path through a chain of names would be one more thing two
  correct implementations could disagree on without either being wrong.
- **Decision:** `perform` evaluates each play's pattern and accent separately with
  `evaluate`, then calls `evaluateLane` only for the lane's period, then evaluates
  every name in `patternOrder`. — **Why:** it meets the S01 decision that
  `evaluateLane` keeps returning a bare `Error`; and a name a statement reaches has
  already evaluated, so the first error among the names is always one no statement
  reaches, which is §4's rule without computing reachability.
- **Decision:** `perform` reads, then evaluates, then checks capabilities. — **Why:**
  the S03 design's prose names capabilities before evaluation, but §4.1 and `check`
  refuse a document that fails to evaluate before any capability is checked; the
  design's rule governs, not the order of its sentence.
- **Decision:** `Refusal` gains `statement`, `lane`, `line`, `column` and `reason`
  beyond the design's struct. — **Why:** the design's own case table compares
  `statement` and `lane` for `missing-capability`, which its struct cannot carry,
  and a case compares `line` and `column` for text that is not JSON (next
  decision).
- **Decision:** a `malformed` refusal with no pointer compares `line` and `column`.
  — **Why:** §4.2 makes those positions rules of the language, and without them no
  case could tell a reader that reports a UTF-8 fault at its lead byte, or decodes
  before parsing, from one that follows §4.2.
- **Decision:** a case may give its document as `documentHex`, lowercase hex byte
  pairs, besides `document` and `documentText`. — **Why:** a JSON string cannot
  hold a byte that is not UTF-8, and §4.2's UTF-8 rules are rules of the language
  that a second implementation must be held to.
- **Decision:** the evaluator's own period refusal is the kind `period-too-long`,
  with `needs` and `limit`; no case expects it, and the Python evaluator declares
  no period limit, so it never reports it. — **Why:** the design has a kind for
  every other refusal and none for this one, and a limit is not a rule of the
  language; the C++ tests it in suite `Perform`.
- **Decision:** a `missing-capability` refusal has no pointer. — **Why:** §4.1's
  refusal names its statement by index, and a pointer no case compares would be
  behaviour no case holds an implementation to.
- **Decision:** a case file is strict JSON as §4.2 defines it, its `case` equals
  its file name, and it allows no key the format does not define; a `document` is
  given to the reader as JSON text with members in the order written, holds no
  number with a fraction or exponent, and never expects a malformed refusal with no
  pointer. `schema/case.schema.json` describes a case, and `tools/check_schema.py`
  validates every case, its document and its declaration. — **Why:** each runner
  turns `document` back into text, so only what survives that unchanged may be
  compared; key order decides which fault is first.
- **Decision:** both runners report the first difference only, as
  `<file>: <path>: expected <x>, got <y>`, comparing the result's form, then lane
  names, then each lane's period, onsets and accented; or each refusal's kind and
  fields in table order, then the count. — **Why:** the design asks for "the first
  field that differs", which needs one order both runners share.
- **Decision:** the README's case is two fenced `json` blocks after the markers
  `<!-- case: readme document -->` and `<!-- case: readme expect -->`, and both
  runners extract it, the C++ inside `Conformance.AllCases`. — **Why:** the Definition
  of Done says the C++ passes every case, and `readme` is a case.
- **Decision:** `tools/run_conformance.py` reads case files with Python's `json`
  module and hooks that refuse repeated keys and `NaN`; the evaluator in
  `python/groovespec/` has its own reader and never imports `json`. — **Why:** the
  harness reads trusted input it checks; the evaluator is what is under test.
- **Decision:** `run_conformance.py` fails when some refusal kind other than
  `period-too-long`, some §3.1 operator in a case expecting `lanes`, or some
  reserved construct, `unconstrained lane` or `schemaVersion N`, is in no case.
  — **Why:** the design asks for at least one case per operator, refusal kind and
  reserved name, and a check keeps that from eroding silently.
- **Decision:** the Python evaluator is written by an agent dispatched fresh, told
  not to open `src/`, `include/`, `tests/` or the other tools, and the task's
  review checks it is not a port. — **Why:** sharing no code means sharing no
  reading of the code either; an agent that has the C++ in context would carry its
  choices across.
- **Decision:** `tests/documents/valid/psappha.json` takes the rotation `-1` in the
  same commit as §5.1. — **Why:** it is §5.1's example verbatim, and S02 kept it so.
- **Decision:** `vision.md` keeps "one pulse later" and its note that the formula
  is unchecked. — **Why:** it is in `cannot_drift` as dated input to assessment;
  §5.1 and case `psappha` are the record of what was checked.
- **Decision:** the CI job `conformance` runs on Python 3.12 after
  `pip install -r tools/requirements.txt`, though the evaluator needs only the
  standard library; `run_conformance.py` refuses Python older than 3.10. — **Why:**
  the S03 planning brief settles the install; 3.10 is the design's floor.
- **Judgment:** the 27 onsets of the sieve are not written in this file, though
  the S03 planning brief said they were. The plan gives them as expanded by hand
  from §5.1's six terms (27 onsets, 22 among them) and has Task 5 check them
  against the paper's list before the case is written. — **Why:** the design
  records the paper's list as agreeing with the formula on 2026-12-21; the case's
  onsets must be the paper's, not an evaluator's, so the executor checks them at
  the source.
- **Record:** the *Psappha* sieve's 27 onsets in a 40-pulse cycle, as the paper
  lists them (Besada, Barthel-Calvet & Pagán Cánovas 2021, after Flint 1993,
  p. 232), checked on 2026-12-21 against §5.1's formula: 0, 1, 3, 4, 6, 8, 10,
  11, 12, 13, 14, 16, 17, 19, 20, 22, 23, 25, 27, 28, 29, 31, 33, 35, 36, 37, 38.
  — **Why:** the S03 plan's case expands the formula by hand and must be
  compared with the publication's list, not with an evaluator.
- **Decision (S03 pre-flight, amends the line above on the same subject):** `Refusal` departs from the design's struct: `pointer` is
  `std::optional<std::string>`, absent for text that is not JSON and for
  `missing-capability`; it gains `statement` (`std::optional<std::size_t>`),
  `lane`, `line`, `column` and `reason`; and its `kind` includes the evaluator's
  own `period-too-long`. — **Why:** the design's own case table compares
  `statement` and `lane` for `missing-capability`, which its struct cannot carry;
  a case compares an absent pointer, which `""` cannot express, as S02's
  `Problem::pointer` already decided; and a case compares `line` and `column` for
  text that is not JSON (next decision).
- **Decision (S03 pre-flight, amends the line above on the same subject):** the evaluator's own period refusal is the kind `period-too-long`,
  with `needs` and `limit`. It is not one of the language's six kinds, §4.3 says
  so below its table, and the case schema does not admit it; no case expects it, and the Python evaluator declares
  no period limit, so it never reports it. — **Why:** the design has a kind for
  every other refusal and none for this one, and a limit is not a rule of the
  language; the C++ tests it in suite `Perform`.
- **Decision (S03 pre-flight, amends the line above on the same subject):** every complete document the README shows is a case (`readme-1`,
  `readme-2`, `readme-3` and the final `readme`), each two fenced `json` blocks
  after the markers `<!-- case: <name> document -->` and
  `<!-- case: <name> expect -->`, every marker and fence in column 0, a trailing
  `\r` removed from each line; both runners extract them, the C++ inside
  `Conformance.AllCases`. `.gitattributes` keeps `*.md`, `*.json` and `*.py` at
  LF. — **Why:** the Definition of Done says the C++ passes every case; a README
  document that is not a case drifts unseen, and the S03 plan's first draft had
  one, a lane with no `play`, that a reader refuses; Windows CI checks out with
  CRLF unless told otherwise.
- **Decision (S03 pre-flight, amends the line above on the same subject):** the Python evaluator is written by an agent dispatched fresh that
  may read only `docs/language-design.md`, the S03 plan's *The case format*,
  `schema/*.json` and `conformance/`; not the C++ under `src/`, `include/` or
  `tests/`, nor any S01 or S02 design or plan, the rest of the S03 plan, this
  file, the evidence files, nor the history (`git log -p`, `git show`, `git
  diff`) or a search over the tree. It chooses its own structure, and the task's
  review checks it is not a port. — **Why:** sharing no code means sharing no
  reading of the code either; an agent that has the C++ in context would carry its
  choices across.
- **Decision (S03 pre-flight):** §4.1 states the order of the missing list
  exactly: `lanes` first; then, for each `play` in statement order, that play's
  missing operators (first met, depth-first, pattern before accent, a `ref` and
  then its target, each once), then its `accent`, `pulse` and `period`, before
  the next play. S03 Task 1 writes it, and case
  `missing-capability-grouped-per-play` pins it. — **Why:** §4.1's wording could
  be read as every play's operators first; `check` and the S02 decision group per
  play, and a second implementation must not have to guess.
- **Decision (S03 pre-flight):** a runner compares every field a case gives; of
  `pointer`, `construct`, `name`, `statement` and `lane`, a field the case leaves
  out must be absent or `""` in the result; any other field left out is not
  compared. `Conformance.AllCases` asserts it ran as many cases as there are files
  in `conformance/` plus the README's cases, and more than none. — **Why:** "absent"
  is otherwise undefined for a C++ field that is a plain string, and the check
  must be able to fail; a runner that skips a file must not pass.
- **Decision (S03 pre-flight):** the shape of a case is checked only by the
  `schema` token, against `schema/case.schema.json`; the runners check only what
  the schema cannot see: strict JSON, `case` equal to the file name, no float in a
  `document`, no pointerless `malformed` expected of a `document`. — **Why:** one
  validator for shape, rather than three that can disagree.
- **Decision (S03 pre-flight):** the conformance README says no case needs more
  than 4,096 pulses at any step, and drops the claim that an implementation must
  evaluate at least that much to conform. — **Why:** no case holds an
  implementation to it.
- **Decision (S03 pre-flight):** S03 Task 3 adds cases where Python's standard
  library is lenient and §4.2 is not: a pulse with `+`, a space, `_`, a non-ASCII
  digit or a part beyond 64 bits; a name starting with a digit or `_`, or holding
  a non-ASCII letter or digit; a non-ASCII `ref`; `schemaVersion` 0, `true` or
  `1.0`; `true`, `null` or `false` where an integer is required; an integer
  written `+1` or `01`. — **Why:** those are where a second evaluator is most
  likely to disagree with the first without either noticing.
- **Decision (S03 Task 3):** §3.1 states when a name is met in a cycle: a name is
  met each time a `ref` to it is read, and an unused named pattern's own name is
  not met at the start, so the unused cycle `p → q → p` reports `q` and the same
  cycle read from a statement's `ref` to `p` reports `p`. — **Why:** the circular-name
  rule was ambiguous for an unused pattern, and a second evaluator written from the
  design alone would have to guess.
- **Decision (S03 Task 3):** §4.2 states that "64 bits" means a signed integer, from
  -9223372036854775808 to 9223372036854775807, and a pulse part at most
  9223372036854775807. — **Why:** `9223372036854775808` fits an unsigned 64-bit
  integer, so "fits in 64 bits" alone did not decide the cases that refuse it.
- **Decision (S03 Task 3):** the conformance comparison treats a string field the
  case gives, even as `""`, as one the result must equal; only a field the case
  leaves out may be empty in the result. — **Why:** `missing-capability` cases give
  `"name": ""` and the C++ runner treated an empty result as absent, so it could not
  match them.
- **Decision (S03 Task 3 fix round 1, amends the line above):** §3.1 defines a cycle as a
  name met again while it is still being read, that is, a `ref` to a name on the path of
  refs from the pattern evaluated; a name read twice off the path is no cycle, so
  `union [ref a, ref a, ref c]` with `c` referring to `c` reports `c`. §4.3 uses the same
  words. — **Why:** "a name is met each time a `ref` to it is read" read literally
  would report `a`, which is on no cycle.

## 2026-12-22 — S03 Task 4, design gaps found by the second evaluator

- **Decision:** §4.2 judges a surrogate's pairing only once the escape after it is
  complete, so `"\ud800\uZZZZ"` is a syntax fault at the first `Z`, not an unpaired
  surrogate. — **Why:** the design did not say whether a bad hex digit or an unpaired
  surrogate came first, and the two evaluators read it differently.
- **Decision:** §4.2 reports a high surrogate that ends the text, as in `["\ud800`, as
  a text that ends too soon, one past the last character. — **Why:** nothing follows
  the surrogate to pair it, so the text, not the surrogate, is what is wrong.
- **Decision:** §4.2 reports a byte of 0x80 or more outside a string as a syntax
  fault at that byte, its sequence not decoded, so `[1,` `E2 28` `]` is faulted at the
  `E2`. — **Why:** such a byte cannot continue a JSON text, and decoding it first
  would let the bytes after it move the fault.
- **Decision:** no new rule for integers beyond 64 bits: §4.2 already makes them
  malformed at their first character, with their pointer, and cases now pin it at
  5,000 digits, inside a reserved construct and in a pulse's denominator. — **Why:**
  an evaluator that parsed integers into a fixed-width type or a quadratic-time
  routine would pass the 20-digit cases and fail these.
- **Decision:** §3.1 states that the language bounds no chain of refs and that a
  named pattern has one value however often it is referred to, so a document is
  refused only for §4.3's reasons; two cases pin a 2,000-name chain and a 64-level
  doubling chain. — **Why:** a recursive evaluator without memoisation overflows the
  stack on the first and takes 2^64 steps on the second, and the design left both
  unspecified.
- **Decision:** the case format's comparison says a field the case leaves out must
  be absent in the result, and for `pointer` absent means no pointer at all, so a
  root refusal's `""` must be written; `construct`, `name`, `statement` and `lane`
  keep "absent or empty". — **Why:** the wording "absent or empty" let a runner
  accept a missing `pointer` for a root refusal, which weakened the cases.
- **Decision (fix round 2):** §4.2 says a `\` after a high surrogate that begins no
  escape is a syntax fault at the character after it (`["\ud800\x"]` at the `x`),
  while a complete simple escape such as `\n` leaves the surrogate unpaired, faulted at
  its backslash. — **Why:** the rule that pairing is judged once the next escape is
  complete did not say what an invalid escape does, and the two evaluators differed.
- **Decision (S03 Task 5 fix round 1, amends the line above on the same subject):**
  §5.1 and the `source` of case `psappha` name the paper's layers, not "the third
  layer" and "the first": the paper's lower layer (its B3) "replicates the beat
  pattern of the upper one, but preceding it by one pulse", the upper one being its
  B1. — **Why:** the paper never says "third" or "first"; `b1` and `b3` are this
  document's lane names for the paper's B1 and B3.

## 2026-12-22 — S03 final review

- **Decision:** §4.3 says a refusal located by a pointer may also carry a line and
  a column, that they are informative, and that cases compare the pointer; line and
  column locate only a refusal that has no pointer. — **Why:** the two evaluators
  already differed in whether a pointer-located refusal carries a line, and the
  case format never compares one, so the design says so rather than leave it open.
- **Decision:** §4.3 says an evaluator's own limit, such as `period-too-long`, is
  outside conformance: it may be reported wherever the evaluator meets it, even
  before a language refusal later in the expression, and no case depends on it. —
  **Why:** an evaluator that checks a limit while it reads can meet it before a
  refusal the language puts first, and the design did not say that this is allowed.
