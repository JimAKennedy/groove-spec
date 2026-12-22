---
class: gated
---

# M001/S02 — design: a document is read or refused

**Slice:** `M001/S02` in `docs/plans/language-v1/ledger.md`
**Classification:** architectural. It adds the second library target, the schema
and the capability declaration, which are interfaces Poly and other engines build
on.
**Review:** approved 2026-12-21. See `M001-decisions.md`.

`docs/language-design.md` says what a document means. This document says how one
is read, what makes it malformed, and how an engine says what it cannot perform.
Cases the language design leaves open are settled here, and the language design
gains each rule in the same commit as the code.

## Shape

A second static library, `groovespec_json`, depends on `groovespec` and contains
the only JSON code in the project. An engine that builds patterns in code links
`groovespec` alone.

```
include/groovespec/
  document.h       a read document, and reading
  capabilities.h   an engine's declaration, and the check against it
src/               json.cpp (parser), read.cpp, capabilities.cpp
schema/            groove-spec.schema.json
tests/documents/   valid/ and malformed/ example documents
tools/             check_schema.py
```

### The JSON parser

A small strict parser written for this project, in `src/json.cpp`, with no
dependency. A general library would have to be configured around three things
the reader needs, and some do not offer them at all:

- **Duplicate keys are malformed.** JSON allows them and leaves the meaning open.
  Most libraries keep the last one silently, which is a construct skipped.
- **Integers are exact.** `4`, never `4.0` or `4e0`. An integer outside 64 bits is
  malformed, not rounded.
- **Every value knows its line and column**, so a refusal can point at it.

The parser is internal. It is not in any public header. It is tested directly,
and fuzzed in the `asan` token's build with a corpus of the documents under
`tests/documents/`.

## Interface

```cpp
namespace groovespec {

struct Pulse { std::int64_t num, den; };        // reduced; "2/32" reads as 1/16

struct Lane {
    std::string name;
    Pulse pulse;
    std::optional<std::string> stratum;
};

struct Play {
    std::size_t statement;                     // index in "statements"
    std::string lane;
    Pattern pattern;
    std::optional<Pattern> accent;
};

struct Document {
    std::vector<Lane> lanes;                   // in the order written
    PatternTable patterns;
    std::vector<Play> plays;                   // in the order written
};

struct Problem {
    enum class Kind { Malformed, Unsupported };
    Kind kind;
    std::string pointer;                       // RFC 6901 JSON Pointer; "" for the root
    std::size_t line = 0, column = 0;          // 1-based; 0 when unknown
    std::string construct;                     // Unsupported: the reserved name
    std::string reason;                        // for a person; not compared by tests
};

// A document, or every reason it cannot be read.
std::variant<Document, std::vector<Problem>> read(std::string_view json);
}
```

**Malformed stops; unsupported collects.** Reading stops at the first malformed
fault, because what follows a broken structure cannot be read reliably, and the
result holds that one problem. A document with no malformed fault but with
reserved constructs is refused with every one of them, in document order, so an
author sees the whole of what an engine would have to support.

**Reading does not evaluate.** Argument values such as `euclid [5, 4]`, and
references to names that do not exist, are refused by `evaluate` from S01, so
there is one place that decides what an operator accepts. Reading checks shape.

## Where a fault is

A conformance case compares locations between implementations, so where a fault
is has to be defined, not left to each reader:

- A value of the wrong type or out of range: that value.
- A key that is not allowed: that key's value, `/ensemble/lanes/kick/colour`.
- A key that is missing: the object that lacks it.
- Two `play` statements for one lane: the second.
- Nesting beyond four levels: the expression that is the fifth level.
- Text that is not JSON: no pointer; the line and column where parsing failed.

## Malformed

Each rule is one case in the test suite `Malformed`.

| Rule | Example |
|---|---|
| The text is JSON, and the root is an object | `[]` |
| No key appears twice in one object | two `"kick"` lanes |
| Integers are written as integers within 64 bits | `{"euclid": [4.0, 16]}` |
| `schemaVersion` is present, and is the integer 1 or greater | `"schemaVersion": "1"` |
| `ensemble.lanes` is present and is an object | |
| A lane or pattern name starts with a letter and contains only letters, digits, `_` and `-` | `"kick.low"` |
| A lane has a `pulse`, written as `"p/q"` with positive integers | `"pulse": "1/0"` |
| `stratum`, when present, is `low`, `mid` or `high` | `"stratum": "loud"` |
| `patterns`, when present, is an object of named expressions | |
| An expression is an object with exactly one operator, except `fixed`, which has `steps` beside it | `{"euclid": [4, 16], "rotate": 1}` |
| Each operator's arguments have the shape §3.1 gives | `{"residue": [8, 3]}` |
| An expression nests at most four levels, counting the leaf; a `ref` is a leaf | five nested `complement`s |
| `statements` is present and is an array of objects with exactly one key | |
| A `play` names a declared lane and has a `pattern` | `"lane": "cowbell"` |
| A lane has at most one `play` | two `play`s for `kick` |
| No other key appears anywhere | `"colour": "red"` |

Lane and pattern names exclude `.` because descriptor paths (§3.3) use it as their
separator, and a name that cannot appear in one would be a trap later.

`statements` may be empty, and `ensemble.lanes` may be empty. Silence is a rhythm.

## Unsupported

A construct the language design reserves is reported by its name. Test
`Reserved.EachIsUnsupportedByName` reads the list from the design's table in §4,
so a name added there is tested without editing the test.

| Construct | Where | Reported as |
|---|---|---|
| `schemaVersion` above 1 | root | `schemaVersion 2` |
| `role`, `relation`, `process`, `section`, `require`, `prefer`, `lock`, `law` | a statement's key | that key |
| `process` with `type` `transition` | a statement | `transition` |
| `template` | `ensemble` | `ensemble.template` |
| `articulation` | a lane | `lanes.*.articulation` |
| `style`, `hints` | root | that key |
| `archetype` | an expression | `archetype` |

A version 1 reader does not look inside a reserved construct, because its content
is defined by a version that does not exist yet.

**A newer `schemaVersion` stops reading.** The document is refused with that one
problem, because a reader cannot know what else a newer version changed.

**A lane with no `play` statement is unsupported, as `unconstrained lane`.** In
the language's semantics (§1) such a lane accepts any performance. Choosing one
needs a search, which version 1 does not have. Calling the lane silent would be
an approximation the language forbids, and calling it malformed would make a
later version's spec malformed in this one.

## Schema

`schema/groove-spec.schema.json`, JSON Schema 2020-12, written by hand from the
language design. Nothing exists yet to generate it from.

- **It does not recurse.** Principle 3 bounds nesting because structured-output
  schemas do not support recursion, so the schema defines `pattern1` (leaves)
  through `pattern4`, each level's combinators taking the level below. The depth
  limit is then enforced by the schema, not only described by it.
- **Reserved constructs are accepted with any content.** A schema validator
  rejecting them would call them malformed, which principle 11 forbids. The
  schema says they exist; the reader says they are unsupported.
- **It cannot check everything.** Duplicate keys, a `play` naming an undeclared
  lane, and two `play`s for one lane are beyond JSON Schema. The reader checks
  them.

The `schema` token runs `tools/check_schema.py`, with the `jsonschema` package
pinned in `tools/requirements.txt`. It validates every example in the language
design and every document under `tests/documents/valid/`. S03 adds the
conformance cases to it.

**Each JSON block in the language design is labelled.** An HTML comment before
the block, `<!-- example: document -->`, `statement` or `pattern`, says what it is
validated as. `<!-- example: later -->` marks one that uses constructs from a later
version, such as §5.2's, which omits `pulse`. A block with no label fails the
token, so an example cannot escape the check by being added.

## Capabilities

```cpp
struct Capabilities {
    std::set<std::string> operators;            // the §3.1 names it performs
    bool accent = true;
    std::optional<std::size_t> maxLanes;
    std::optional<std::int64_t> maxPeriod;      // pulses per cycle
    std::optional<std::vector<Pulse>> pulses;   // absent: any
};

struct Missing {
    std::optional<std::size_t> statement;       // absent for the lane count
    std::string lane;                           // absent for the lane count
    std::string unsupported;                    // "operator", "accent", "lanes", "period", "pulse"
    std::string name;                           // the operator, when it is one
    std::int64_t needs = 0, limit = 0;          // "lanes" and "period"
};

Result<std::vector<Missing>> check(const Document&, const Capabilities&, Limits = {});
Result<Capabilities> readCapabilities(std::string_view json);
```

The JSON form is the one §4.1 shows a refusal in:

```json
{"capabilitiesVersion": 1, "operators": ["euclid", "fixed", "rotate"],
 "accent": true, "maxLanes": 8, "maxPeriod": 64, "pulses": ["1/16", "1/8"]}
```

```json
{"statement": 0, "lane": "b2", "unsupported": "period", "needs": 77, "limit": 64}
```

- **Every missing capability is reported**, not the first, in statement order.
  An operator a statement uses more than once is reported once for it.
- **The period checked is the shortest one that repeats.** It is the least common
  multiple of the hit pattern's and the accent pattern's reduced periods, because
  an engine's cycle has to hold both. A spec is never refused for how its period
  was written, since specs that differ only in that are the same rhythm.
- **References are followed.** An operator inside a named pattern counts against
  each statement that uses it.
- **A document that fails to evaluate is not a capability problem.** `check`
  returns evaluation errors from S01 unchanged, before checking anything else.

Poly's declaration, 8 lanes and 64 pulses, is written in Poly's repository. The
test `Capabilities.RefusesSeventySevenPulses` uses a declaration of its own with
the same numbers.

## Not in this slice

Evaluating a whole document to its lanes' hits, which is what a conformance case
compares against (S03). Laws, transitions and every other reserved construct,
beyond refusing them by name.
