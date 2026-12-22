---
class: gated
---

# M001/S03 — design: anyone can check an implementation

**Slice:** `M001/S03` in `docs/plans/language-v1/ledger.md`
**Classification:** architectural. The case format is a contract every future
implementation is held to, and a second evaluator is a second codebase.
**Review:** approved 2026-12-21. See `M001-decisions.md`.

The language is only standalone if an engine can be built from the documents and
the cases without reading this repository's C++. This slice makes that testable:
cases in plain JSON, a second evaluator in Python that shares nothing with the
first, and both held to every case.

## Shape

```
conformance/          one case per file, <name>.json
  README.md           the case format, for implementers
python/groovespec/    the second evaluator: stdlib only, no C++
tools/run_conformance.py
include/groovespec/perform.h, src/perform.cpp
tests/conformance_test.cpp
```

### Evaluating a document

S02 reads a document and S01 evaluates a pattern. Something has to join them,
since a case compares whole documents:

```cpp
struct Performance {
    std::map<std::string, Hits> lanes;          // every declared lane
};
struct Refusal {                                 // read, evaluation or capability
    std::string kind;
    std::string pointer;
    std::string construct, name, unsupported;
    std::int64_t needs = 0, limit = 0;
};
std::variant<Performance, std::vector<Refusal>> perform(
    std::string_view json, const std::optional<Capabilities>& = {}, Limits = {});
}
```

It reads, then checks capabilities when they are given, then evaluates each
`play`. An evaluation error names the statement it came from: its pointer is
`/statements/<i>/play/pattern` or `.../accent`.

## A case

```json
{
  "case": "accent-on-rest",
  "description": "An accent on a rest adds nothing",
  "document": { "schemaVersion": 1, "...": "..." },
  "expect": {
    "lanes": {
      "hat": {"period": 16, "onsets": [0, 4, 8, 12], "accented": [4]}
    }
  }
}
```

- **`document`** is the document as JSON. A case about text that is not JSON uses
  **`documentText`**, a string, instead.
- **`capabilities`**, optional, is a declaration in S02's JSON form. When present,
  it is checked.
- **`expect`** is either `lanes` or `refused`, never both.
- **`lanes`** gives every declared lane: the period `evaluate` returns, which is the
  period as written and not the reduced one, the onsets in `[0, period)`, and the
  accented onsets.
- **`refused`** is the list of refusals, in order. Each has a `kind` and the fields
  that kind carries. `reason` text is never compared.
- **`source`**, optional, names where an expected result was checked from, when it
  was not computed only by implementations under test.

### Refusal kinds

These names are part of the language, not of one evaluator.

| Kind | Fields compared |
|---|---|
| `malformed` | `pointer`, absent for text that is not JSON |
| `unsupported` | `pointer`, `construct` |
| `invalid-argument` | `pointer` |
| `unknown-name` | `pointer`, `name` |
| `circular-name` | `pointer`, `name` |
| `missing-capability` | `statement`, `lane`, `unsupported`, `name`, `needs`, `limit`, as S02 defines |

**No case depends on an evaluator's own period limit.** That limit is not a rule
of the language, so no case exceeds 4,096 pulses at any step, and an
implementation must evaluate at least that much to claim conformance. Refusing a
period beyond its own limit is tested in each implementation's own tests.

## The second evaluator

Python 3.10 or later, standard library only, in `python/groovespec/`. It is
written from the language design and the case format, not from the C++: the C++
is not to be read while writing it. It needs no build, so `run_conformance.py`
imports it from the tree.

Python's `json` module accepts duplicate keys and reads `4.0` as a number, so the
reader parses with hooks that refuse both. It reports locations as JSON Pointers
from its own walk of the document.

It is tested by the cases, not by tests of its own. Its purpose is to disagree
with the C++ where the language design is ambiguous, and every disagreement found
writing it is settled in the language design and becomes a case.

**The `conformance` token** runs `tools/run_conformance.py`, which runs the Python
evaluator over every case, then extracts the README's case and runs that too. The
C++ runs the same files in test `Conformance.AllCases`, under the `unit` and
`asan` tokens. Each reports a failing case by its file name and the first field
that differs.

## Psappha

`conformance/psappha.json`, with `source` naming Besada, Barthel-Calvet and Pagán
Cánovas, "Gearing Time Toward Musical Creativity: Conceptual Integration and
Material Anchoring in Xenakis' *Psappha*", *Frontiers in Psychology* 11:611316
(2021), doi:10.3389/fpsyg.2020.611316. The paper gives Flint's transcription of
Xenakis's formula (Flint 1993, p. 232) and the explicit list of 27 onsets, with
22 restored.

Checked on 2026-12-21 from the paper's PMC text:

- **The formula agrees.** The six terms in §5.1 expand to exactly the paper's list.
  The PMC text loses the brackets, and the paper's list settles how the fourth
  term groups: `(8₅ ∪ 8₆) ∩ (5₂ ∪ 5₃ ∪ 5₄)`.
- **The third layer is one pulse earlier, not later.** The paper says B3
  "replicates the beat pattern of the upper one, but preceding it by one pulse",
  and its account of pulses 0 to 2 agrees only with that. §5.1 writes
  `rotate [gap, 1]`, which is a delay. The case uses `rotate [gap, -1]`, and §5.1
  is corrected in the same commit.

The case's expected onsets for the sieve are the paper's list, written by hand,
not output from either evaluator.

## README

The README takes a reader from an empty file to a spec with accents: what a lane
and a pulse are, one pattern, a `play`, an accent, then a named pattern and a
complement. Its final document is case `readme`. The document and its expected
result are two JSON blocks marked `<!-- case: readme document -->` and
`<!-- case: readme expect -->`, so the example cannot drift from the evaluators.

## Cases this slice writes

At least one per operator and per refusal kind, the laws of §3.1 over fixed
examples, an accent on a rest, an accent whose period differs, each reserved name,
a lane with no `play`, a missing capability, *Psappha*, and the README's. The
S01 and S02 tests stay where they are; cases are what a second implementation
needs, not a copy of every unit test.

## Not in this slice

Poly reading a spec, which is in Poly's ledger. A JavaScript evaluator. Generated
cases: every case is written to be read.
