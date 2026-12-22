---
class: gated
---

# M001/S01 — design: patterns become hits

**Slice:** `M001/S01` in `docs/plans/language-v1/ledger.md`
**Classification:** architectural. It creates the library's public interface, which
the other slices and Poly will build on.
**Review:** awaiting approval. The task plan is written after it.

`docs/language-design.md` says what each construct means. This document says how
the library is shaped, and settles cases the language design leaves open.

## Shape

One static library, `groovespec`, in C++17 with no dependencies. Reading JSON is
S02's job and goes in a second target, so an engine that builds patterns in code
never links a JSON parser.

```
include/groovespec/
  pattern.h      the expression, as a value
  onsets.h       a period and its onsets, and equality
  evaluate.h     expression to onsets, limits and errors
src/             evaluate.cpp, onsets.cpp
tests/           GoogleTest, with fixtures/euclid.json and fixtures/sieves.json
tools/           make_fixtures.py
```

It is a compiled library rather than header-only like `drumcore`. Evaluation is
recursive and allocates, so nothing about it benefits from inlining, and consumers
should not recompile it in every file that includes it.

**It must not run on an audio thread.** Evaluation allocates memory. An engine
evaluates when a document is loaded and plays from the result. The header says so.

## Interface

```cpp
namespace groovespec {

class Pattern;                                   // immutable; cheap to copy
using PatternTable = std::map<std::string, Pattern>;

struct Onsets {                                  // sorted, each in [0, period)
    std::int64_t period;
    std::vector<std::int64_t> pulses;
};
bool sameRhythm(const Onsets&, const Onsets&);

struct Hits {                                    // what one lane plays
    Onsets onsets;
    std::vector<bool> accented;                  // one per onset
};

struct Limits { std::int64_t maxPeriod = 65536; };

struct Error {
    enum class Kind { InvalidArgument, UnknownName, CircularName, PeriodTooLong };
    Kind kind;
    std::string message;
    std::string name;                            // UnknownName, CircularName
    std::int64_t needs = 0, limit = 0;           // PeriodTooLong
};

template <class T> using Result = std::variant<T, Error>;

Result<Onsets> evaluate(const Pattern&, const PatternTable& = {}, Limits = {});
Result<Hits> evaluateLane(const Pattern& hits, const std::optional<Pattern>& accent,
                          const PatternTable& = {}, Limits = {});
}
```

`Pattern` is built with one factory per operator, such as `Pattern::euclid(5, 16)`
and `Pattern::intersect({a, b})`. Factories do not validate. `evaluate` does, so
there is one place that decides what is legal and one way to report it.

Errors are returned, never thrown, because audio plugins commonly build with
exceptions kept away from host boundaries.

## Cases the language design leaves open

Each becomes part of the language, so the language design gains the rule in the
same commit as the code.

| Case | Decision | Why |
|---|---|---|
| `residue [8, [9]]` | Refused. Remainders run from 0 to *m* − 1 | 9 and 1 would be the same class written two ways, and 9 is more likely a mistake |
| `euclid [0, 16]` | Legal, and silent | Silence is a rhythm, and generated specs will need it |
| `euclid [5, 4]` | Refused | More hits than steps has no meaning |
| An empty list in `residue`, `cells`, `union` or `intersect` | Refused | An empty intersection would have to mean "every pulse", which nobody would guess |
| An onset repeated in `fixed`, or at or past `steps` | Refused | Same reasoning as remainders |
| An empty `fixed` list | Legal, and silent | It is how a person writes a rest bar |
| Zero or negative periods and cell sizes | Refused | |
| `rotate` by more than a period, or negative | Legal | The language design already defines it |

## Equality without enormous periods

Comparing two patterns over their combined period can be expensive when the periods
share no factors. Instead each is reduced to its shortest repeating period, and two
patterns are the same when the reduced forms match. `euclid [2,4]` and
`residue [2,[0]]` both reduce to period 2 with an onset at 0. All silent patterns
reduce to period 1 with no onsets.

The period a person wrote is still returned from `evaluate`. Reduction is only for
comparison.

## Limits

`maxPeriod` applies to every step of the evaluation, not only to the final result,
so a combination cannot allocate a huge intermediate. Periods are checked before
memory is allocated and before the multiplication that could overflow.

65,536 is generous for rhythm: 4,096 bars of sixteenths. It belongs to this
evaluator and is not a rule of the language. Poly's 64 is a separate and smaller
limit, declared by Poly and checked in S02.

## How it is proved

- **Euclidean table.** `make_fixtures.py` writes all 2,080 patterns with
  1 ≤ *k* ≤ *n* ≤ 64 from its own implementation of the published algorithm.
- **Sieves.** It also writes 500 random expressions and the onsets `music21`
  computes for them. `music21` raises an error when a sieve has fewer than two onsets
  among the pulses given to its constructor, which default to the first 100. The
  script passes the full list for the larger of 100 pulses and three periods, then
  reads one period.
- **Laws.** Each law in the language design is tested over patterns generated from
  a fixed seed, so a failure can be reproduced.
- **Fixtures cannot drift.** The `fixtures` token regenerates both files and
  compares. `music21` is pinned, and is needed only for this token, not to build
  or test the library.

**A trial run on 2026-12-21** compared 1,500 random sieves between `music21` 10.5.2
and a throwaway evaluator, using that range. All 1,500 agreed.

The Bjorklund code is written from the published algorithm and not copied from
Poly, whose version is under the GPL.

## Not in this slice

JSON, the nesting limit of four levels (a rule about documents, so S02), pulse
lengths, and lanes.
