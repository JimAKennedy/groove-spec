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
