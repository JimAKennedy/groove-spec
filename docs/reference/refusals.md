---
class: generated
---

<!-- Made by tools/make_reference.py. Change what it is made from, and run that. -->

# Refusals

A spec that cannot be played is refused, and nothing of it is played. A refusal has a `kind`, for a program, and a `reason`, for a person. This page has every kind, with a small spec that causes it. On the site you can mend each in its box.

A refusal also says where it is: a `line` and a `column` in the text, and a `pointer`, which is the same place as a path through the JSON. [The design](../language-design.md#43-performing-a-document) says exactly when each is given.

## `malformed`

The text is not JSON, or it is and has not the shape of a spec. Reading stops at the first such fault. If the text is not JSON, look just before the place that is named: often a comma or a bracket is missing there.

<!-- live: not-json refused -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"}}}
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]}
```

```console
$ groovespec check spec.json
spec.json:4:2: a comma or a closing brace is expected
```

Beside its `kind` and its `reason` it has `line` and `column`.

A misspelt name is of the same kind. A spec with one is never played without the part that you meant.

<!-- live: wrong-shape refused -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "patern": {"euclid": [4, 16]}}}]}
```

```console
$ groovespec check spec.json
spec.json:5:40: key not allowed: patern
```

Beside its `kind` and its `reason` it has `pointer`, `line` and `column`.

Where a law gives its weights by pattern, `else` says what the other steps have. It is never guessed: write `"else": 0` if they are not to be drawn.

<!-- live: a-where-without-else refused -->
```json
{"schemaVersion": 9,
 "seed": 3,
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/8",
            "pitch": {"unit": "1/12 octave", "origin": "C3", "range": [-12, 12]}}}},
 "patterns": {
   "white": {"residue": [12, [0, 2, 4, 5, 7, 9, 11]]},
   "chord": {"residue": [12, [0, 4, 7]]}},
 "statements": [
   {"play": {"lane": "bass", "pattern": {"euclid": [5, 8]}}},
   {"law": {"lane": "bass", "from": {"ref": "white"},
            "pitch": {"where": [{"weight": 6, "in": {"ref": "chord"}}]}}}]}
```

```console
$ groovespec check spec.json
spec.json:12:22: weights by pattern need where, a list, and else, the weight of every other step
```

Beside its `kind` and its `reason` it has `pointer`, `line` and `column`.

A `weight` is a whole number of 0 or more, and 0 is for what is never drawn.

<!-- live: less-than-never refused -->
```json
{"schemaVersion": 9,
 "seed": 3,
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/8",
            "pitch": {"unit": "1/12 octave", "origin": "C3", "range": [-12, 12]}}}},
 "patterns": {
   "white": {"residue": [12, [0, 2, 4, 5, 7, 9, 11]]},
   "chord": {"residue": [12, [0, 4, 7]]}},
 "statements": [
   {"play": {"lane": "bass", "pattern": {"euclid": [5, 8]}}},
   {"law": {"lane": "bass", "from": {"ref": "white"},
            "pitch": {"where": [{"weight": -1, "in": {"ref": "chord"}}], "else": 1}}}]}
```

```console
$ groovespec check spec.json
spec.json:12:44: a weight is an integer from 0 to 2147483647
```

Beside its `kind` and its `reason` it has `pointer`, `line` and `column`.

An `origin` beside a sieve is measured from the lane's own, and this lane has none. Give its `pitch` an `origin`.

<!-- live: no-note-to-count-from refused -->
```json
{"schemaVersion": 9,
 "seed": 3,
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/8",
            "pitch": {"unit": "1/12 octave", "range": [-12, 12]}}}},
 "patterns": {
   "white": {"residue": [12, [0, 2, 4, 5, 7, 9, 11]]},
   "chord": {"residue": [12, [0, 4, 7]]}},
 "statements": [
   {"play": {"lane": "bass", "pattern": {"euclid": [5, 8]}}},
   {"law": {"lane": "bass", "from": {"ref": "white"}, "origin": "D3",
            "pitch": "any"}}]}
```

```console
$ groovespec check spec.json
spec.json:11:65: lane 'bass' has no origin to count from: give its pitch one, such as "C3", if it plays notes
```

Beside its `kind` and its `reason` it has `pointer`, `line` and `column`.

This lane goes in whole tones from C, so none of its steps is a D flat. Nothing is rounded. Count from a note that the lane has, or give it a smaller unit.

<!-- live: between-two-steps refused -->
```json
{"schemaVersion": 9,
 "seed": 3,
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/8",
            "pitch": {"unit": "1/6 octave", "origin": "C3", "range": [-12, 12]}}}},
 "patterns": {
   "white": {"residue": [12, [0, 2, 4, 5, 7, 9, 11]]},
   "chord": {"residue": [12, [0, 4, 7]]}},
 "statements": [
   {"play": {"lane": "bass", "pattern": {"euclid": [5, 8]}}},
   {"law": {"lane": "bass", "from": {"ref": "white"}, "origin": "Db3",
            "pitch": "any"}}]}
```

```console
$ groovespec check spec.json
spec.json:11:65: lane 'bass' has no step on Db3: from its origin, C3, that is no whole number of its units that 64 bits hold
```

Beside its `kind` and its `reason` it has `pointer`, `line` and `column`.

An `origin` says from which note a sieve is counted, and this law has no sieve. Leave it out, or write the `from` that it is for.

<!-- live: nothing-to-count refused -->
```json
{"schemaVersion": 9,
 "seed": 3,
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/8",
            "pitch": {"unit": "1/12 octave", "origin": "C3", "range": [-12, 12]}}}},
 "patterns": {
   "white": {"residue": [12, [0, 2, 4, 5, 7, 9, 11]]},
   "chord": {"residue": [12, [0, 4, 7]]}},
 "statements": [
   {"play": {"lane": "bass", "pattern": {"euclid": [5, 8]}}},
   {"law": {"lane": "bass", "origin": "D3",
            "pitch": "any"}}]}
```

```console
$ groovespec check spec.json
spec.json:11:39: an origin says from which note a sieve is counted, and there is none here: steps are counted from the lane's own origin
```

Beside its `kind` and its `reason` it has `pointer`, `line` and `column`.

## `unsupported`

The language has kept a word for later, or the spec is of a newer version than the library knows. It is no mistake, and it is not played as if the word were not there. Every such word in the spec is listed.

<!-- live: a-reserved-word refused -->
```json
{"schemaVersion": 3,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"process": {"type": "transition"}}]}
```

```console
$ groovespec check spec.json
spec.json:6:16: reserved for a later version: transition
```

Beside its `kind` and its `reason` it has `pointer`, `construct`, `line` and `column`.

## `unknown-name`

A `ref` names a pattern that is not under `patterns`. Look at how both are spelt.

<!-- live: no-such-pattern refused -->
```json
{"schemaVersion": 1,
 "patterns": {"four": {"euclid": [4, 16]}},
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"ref": "fuor"}}}]}
```

```console
$ groovespec check spec.json
spec.json:6:41: no pattern is named "fuor"
```

Beside its `kind` and its `reason` it has `pointer`, `name`, `line` and `column`.

## `circular-name`

A name leads back to itself, by however many others, so there is no rhythm at the end of it. Write one of them out.

<!-- live: round-and-round refused -->
```json
{"schemaVersion": 1,
 "patterns": {
   "a": {"complement": {"ref": "b"}},
   "b": {"rotate": [{"ref": "a"}, 1]}},
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"ref": "a"}}}]}
```

```console
$ groovespec check spec.json
spec.json:8:41: the pattern "a" refers to itself
```

Beside its `kind` and its `reason` it has `pointer`, `name`, `line` and `column`.

## `invalid-argument`

A pattern has numbers that it cannot have. The sentence says which rule they break.

<!-- live: too-many-hits refused -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [5, 4]}}}]}
```

```console
$ groovespec check spec.json
spec.json:5:41: euclid: more hits than steps
```

Beside its `kind` and its `reason` it has `pointer`, `line` and `column`.

## `passage-length`

An entry of the arrangement ends in the middle of a pulse of some lane. Make the entry longer, or give the lane a pulse that fits.

<!-- live: half-a-pulse refused -->
```json
{"schemaVersion": 2,
 "meter": "3/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/2"}}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "kick", "pattern": {"cells": [1]}}}]}},
 "arrangement": [{"passage": "A", "bars": 1}]}
```

```console
$ groovespec check spec.json
spec.json:8:18: the passage 'A' lasts 3/4 of a whole note, which is not a whole number of pulses of lane 'kick'
```

Beside its `kind` and its `reason` it has `pointer`, `lane`, `name`, `line` and `column`.

## `period-too-long`

This is a limit of the library and no rule of the language. Patterns of several lengths are put together, and it takes too long until all of them start at once again. Use lengths that have a factor in common, or put each pattern in a lane of its own: lanes may differ as they like.

<!-- live: never-comes-round refused -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"union": [
     {"residue": [251, [0]]},
     {"residue": [256, [0]]},
     {"residue": [255, [0]]}]}}}]}
```

```console
$ groovespec check spec.json
spec.json:5:41: period 16385280 is longer than the limit 65536
```

Beside its `kind` and its `reason` it has `pointer`, `needs`, `limit`, `line` and `column`.

## `too-much-work`

This is another limit of the library. The spec is short, and what it asks for is not. The limit is there so that a spec from a stranger cannot hold a program for long. An engine sets its own, in `Limits`.

<!-- live: too-much-to-work-out refused -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"process": {"type": "phase-shift-lock", "lane": "kick",
                "span": [0, 20000000], "offset": 20000000}}]}
```

```console
$ groovespec check spec.json
spec.json:7:16: evaluating this takes more work than the limit of 16777216 pulses
```

Beside its `kind` and its `reason` it has `pointer`, `limit`, `line` and `column`.

## `missing-capability`

The spec is right, and the engine that it was checked against cannot play it. Every such thing is listed at once. [What a declaration can say](declaration.md) has an example of each.

<!-- live: more-than-the-engine-has -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"cells": [3, 2]}}}]}
```

In its box it plays, since no engine is named there. This is the declaration of one that has no `cells`:

```json
{"capabilitiesVersion": 1, "operators": ["euclid"]}
```

```console
$ groovespec check spec.json --engine engine.json
spec.json:5:4: lane 'kick' uses the operator 'cells', which this engine does not support
```

Beside its `kind` and its `reason` it has `statement`, `lane`, `unsupported`, `name`, `needs`, `limit`, `line` and `column`.
