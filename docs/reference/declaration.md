---
class: generated
---

<!-- Made by tools/make_reference.py. Change what it is made from, and run that. -->

# What a declaration can say

An engine declares what it can play, and the library refuses the rest for it. [Your own engine](../guide/12-your-own-engine.md#say-what-you-can-play) shows how. Here is each member, with a spec that needs it and what is said to an engine that lacks it. [The design](../language-design.md#41-capabilities) has the exact rules.

`groovespec needs spec.json` prints the declaration that a spec asks for.

| Member | From version | Left out |
|---|---|---|
| `capabilitiesVersion` | 1 | The declaration is refused. |
| `operators` | 1 | The declaration is refused. An empty list is allowed. |
| `accent` | 1 | You do play accents. |
| `accentLevels` | 2 | You tell one level. |
| `arrangement` | 2 | You play no arrangement, and only what loops. |
| `processes` | 3 | You play no process. |
| `maxLanes` | 1 | There is no limit. |
| `maxPeriod` | 1 | There is no limit. |
| `pulses` | 1 | A lane may have any. |
| `maxPassages` | 3 | There is no limit. |
| `maxEntries` | 3 | There is no limit. |
| `maxVoices` | 4 | You play one voice, the ordinary one. |
| `pitch` | 4 | You tune nothing. |
| `pitch.units` | 4 | In versions 4 and 5 `pitch` is refused. From version 6, you can tune by any. |
| `pitch.range` | 4 | In versions 4 and 5 `pitch` is refused. From version 6, there is no limit. |
| `pitch.notes` | 6 | You play no lane that has an `origin`. |
| `laws` | 5 | You play nothing by chance. |
| `lengths` | 6 | You play no lane that lists `lengths`. |
| `dynamics` | 6 | You play no lane that lists `dynamics`. |
| `maxChanges` | 7 | You play no lane that changes. |
| `movingKeep` | 7 | You play only a chance that stays. |
| `grid` | 7 | You play no grid. |

## `capabilitiesVersion`

From version 1. Which version of a declaration this is, a whole number from 1 to 7. Each version adds members, and an engine of any version can be asked about a spec of any.

## `operators`

From version 1. The patterns that you play, by their names in a spec, `ref` among them. `moduli` needs version 7. What counts is what a pattern is made of, also under a name.

```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"cells": [3, 2]}}}]}
```

An engine that says this cannot play it:

```json
{"capabilitiesVersion": 1, "operators": ["euclid"]}
```

```console
$ groovespec check spec.json --engine engine.json
spec.json:5:4: lane 'kick' uses the operator 'cells', which this engine does not support
```

With `"operators": ["euclid", "cells"]` it can.

## `accent`

From version 1. Whether you play accented hits differently.

```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}, "accent": {"fixed": [0], "steps": 16}}}]}
```

An engine that says this cannot play it:

```json
{"capabilitiesVersion": 1, "operators": ["euclid", "fixed"], "accent": false}
```

```console
$ groovespec check spec.json --engine engine.json
spec.json:5:4: lane 'kick' has accents, which this engine does not support
```

With `"accent": true` it can.

## `accentLevels`

From version 2. How many levels of accent you tell apart, not counting a hit with none.

```json
{"schemaVersion": 2,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]},
             "accent": [{"meter": "bar"}, {"meter": "beat"}]}}]}
```

An engine that says this cannot play it:

```json
{"capabilitiesVersion": 2, "operators": ["euclid", "fixed"]}
```

```console
$ groovespec check spec.json --engine engine.json
spec.json:6:4: lane 'kick' has 2 accent levels; this engine's limit is 1
```

With `"accentLevels": 2` it can.

## `arrangement`

From version 2. Whether you play a spec that has an `arrangement`, from its first entry to its last.

```json
{"schemaVersion": 2,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"}}},
 "passages": {
   "A": {"statements": [{"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]}},
 "arrangement": [{"passage": "A", "bars": 1}]}
```

An engine that says this cannot play it:

```json
{"capabilitiesVersion": 2, "operators": ["euclid", "fixed"]}
```

```console
$ groovespec check spec.json --engine engine.json
spec.json:7:17: the document has an arrangement, which this engine does not support
```

With `"arrangement": true` it can.

## `processes`

From version 3. The processes that you play: `break`, `construction`, `reduction` and `phase-shift-lock`.

```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"process": {"type": "break", "lanes": ["kick"],
                "every": {"bars": 4}, "length": {"bars": 1}}}]}
```

An engine that says this cannot play it:

```json
{"capabilitiesVersion": 3, "operators": ["euclid", "fixed"]}
```

```console
$ groovespec check spec.json --engine engine.json
spec.json:7:4: statement 1 is a process of type 'break', which this engine does not support
```

With `"processes": ["break"]` it can.

## `maxLanes`

From version 1. The most lanes that a spec may have, whether or not each plays in every passage.

```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "hat", "pattern": {"euclid": [8, 16]}}}]}
```

An engine that says this cannot play it:

```json
{"capabilitiesVersion": 1, "operators": ["euclid", "fixed"], "maxLanes": 1}
```

```console
$ groovespec check spec.json --engine engine.json
spec.json:2:24: the document has 2 lanes; this engine's limit is 1
```

With `"maxLanes": 2` it can.

## `maxPeriod`

From version 1. The most pulses after which a lane must come round, hits and accents together. It is the shortest such period that counts, and not the one written.

```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [2, 7]}, "accent": {"euclid": [3, 11]}}}]}
```

An engine that says this cannot play it:

```json
{"capabilitiesVersion": 1, "operators": ["euclid", "fixed"], "maxPeriod": 64}
```

```console
$ groovespec check spec.json --engine engine.json
spec.json:5:4: lane 'kick' needs a period of 77 pulses; this engine's limit is 64
```

With `"maxPeriod": 77` it can.

## `pulses`

From version 1. The pulses that a lane may have.

```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/12"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 12]}}}]}
```

An engine that says this cannot play it:

```json
{"capabilitiesVersion": 1, "operators": ["euclid", "fixed"], "pulses": ["1/16"]}
```

```console
$ groovespec check spec.json --engine engine.json
spec.json:5:4: lane 'kick' has a pulse of 1/12, which this engine does not support
```

With `"pulses": ["1/16", "1/12"]` it can.

## `maxPassages`

From version 3. The most passages that a spec may have, those that no entry names included.

```json
{"schemaVersion": 2,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"}}},
 "passages": {
   "A": {"statements": [{"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]},
   "B": {"statements": [{"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]}},
 "arrangement": [{"passage": "A", "bars": 1},
                 {"passage": "B", "bars": 1}]}
```

An engine that says this cannot play it:

```json
{"capabilitiesVersion": 3, "operators": ["euclid", "fixed"], "arrangement": true, "maxPassages": 1}
```

```console
$ groovespec check spec.json --engine engine.json
spec.json:5:14: the document has 2 passages; this engine's limit is 1
```

With `"maxPassages": 2` it can.

## `maxEntries`

From version 3. The most entries that an arrangement may have.

```json
{"schemaVersion": 2,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"}}},
 "passages": {
   "A": {"statements": [{"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]},
   "B": {"statements": [{"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]}},
 "arrangement": [{"passage": "A", "bars": 1},
                 {"passage": "B", "bars": 1},
                 {"passage": "A", "bars": 1}]}
```

An engine that says this cannot play it:

```json
{"capabilitiesVersion": 3, "operators": ["euclid", "fixed"], "arrangement": true, "maxEntries": 2}
```

```console
$ groovespec check spec.json --engine engine.json
spec.json:8:17: the document's arrangement has 3 entries; this engine's limit is 2
```

With `"maxEntries": 3` it can.

## `maxVoices`

From version 4. The most voices of one lane that you play.

```json
{"schemaVersion": 4,
 "ensemble": {"lanes": {
   "hat": {"pulse": "1/16", "voices": ["closed", "open"]}}},
 "statements": [
   {"play": {"lane": "hat", "pattern": {"euclid": [4, 16]}}},
   {"voice": {"lane": "hat", "cycle": ["closed", "open"]}}]}
```

An engine that says this cannot play it:

```json
{"capabilitiesVersion": 4, "operators": ["euclid", "fixed"]}
```

```console
$ groovespec check spec.json --engine engine.json
spec.json:6:4: lane 'hat' chooses among 2 voices; this engine's limit is 1
```

With `"maxVoices": 2` it can.

## `pitch`

From version 4. That you can tune a lane, with the three members below. In versions 4 and 5 it must have `units` and `range`, and no `notes`.

```json
{"schemaVersion": 4,
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/16", "pitch": {"unit": "1/12 octave", "range": [-5, 5]}}}},
 "statements": [
   {"play": {"lane": "bass", "pattern": {"euclid": [4, 16]}}},
   {"pitch": {"lane": "bass", "cycle": [0, 0, 3]}}]}
```

An engine that says this cannot play it:

```json
{"capabilitiesVersion": 4, "operators": ["euclid", "fixed"]}
```

```console
$ groovespec check spec.json --engine engine.json
spec.json:6:4: lane 'bass' is tuned, which this engine does not support
```

With `"pitch": {"units": ["1/12 octave"], "range": [-12, 12]}` it can.

## `pitch.units`

From version 4. The steps that you can tune by, each a part of an octave.

```json
{"schemaVersion": 4,
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/16", "pitch": {"unit": "1/12 octave", "range": [-5, 5]}}}},
 "statements": [
   {"play": {"lane": "bass", "pattern": {"euclid": [4, 16]}}},
   {"pitch": {"lane": "bass", "cycle": [0, 0, 3]}}]}
```

An engine that says this cannot play it:

```json
{"capabilitiesVersion": 4, "operators": ["euclid", "fixed"], "pitch": {"units": ["1/24 octave"], "range": [-12, 12]}}
```

```console
$ groovespec check spec.json --engine engine.json
spec.json:6:4: lane 'bass' is tuned in steps of 1/12 octave, which this engine does not support
```

With `"pitch": {"units": ["1/12 octave"], "range": [-12, 12]}` it can.

## `pitch.range`

From version 4. The lowest and the highest step that you can tune a drum to, counted from its own sound.

```json
{"schemaVersion": 4,
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/16", "pitch": {"unit": "1/12 octave", "range": [-5, 5]}}}},
 "statements": [
   {"play": {"lane": "bass", "pattern": {"euclid": [4, 16]}}},
   {"pitch": {"lane": "bass", "cycle": [0, 0, 3]}}]}
```

An engine that says this cannot play it:

```json
{"capabilitiesVersion": 4, "operators": ["euclid", "fixed"], "pitch": {"units": ["1/12 octave"], "range": [-3, 12]}}
```

```console
$ groovespec check spec.json --engine engine.json
spec.json:6:4: lane 'bass' is tuned as far as step -5; this engine's limit is -3
```

With `"pitch": {"units": ["1/12 octave"], "range": [-12, 12]}` it can.

## `pitch.notes`

From version 6. The lowest and the highest note that you can play, for a lane that has an `origin`.

```json
{"schemaVersion": 6,
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/16", "pitch": {"unit": "1/12 octave", "origin": "C3", "range": [0, 12]}}}},
 "statements": [
   {"play": {"lane": "bass", "pattern": {"euclid": [4, 16]}}},
   {"pitch": {"lane": "bass", "cycle": [0, 0, 3]}}]}
```

An engine that says this cannot play it:

```json
{"capabilitiesVersion": 6, "operators": ["euclid", "fixed"], "pitch": {}}
```

```console
$ groovespec check spec.json --engine engine.json
spec.json:5:4: lane 'bass' plays notes, counted from an origin, which this engine does not support
```

With `"pitch": {"notes": ["C1", "C6"]}` it can.

## `laws`

From version 5. The kinds of chance that you play: `keep`, `voice` and `pitch`, and from version 6 `length` and `dynamic`.

```json
{"schemaVersion": 5,
 "seed": 7,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"law": {"lane": "kick", "keep": "1/2"}}]}
```

An engine that says this cannot play it:

```json
{"capabilitiesVersion": 5, "operators": ["euclid", "fixed"]}
```

```console
$ groovespec check spec.json --engine engine.json
spec.json:7:4: lane 'kick' has a law of the kind 'keep', which this engine does not support
```

With `"laws": ["keep"]` it can.

## `lengths`

From version 6. Whether you play a note for as long as it says.

```json
{"schemaVersion": 6,
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/16", "lengths": ["1/8", "1/4"]}}},
 "statements": [
   {"play": {"lane": "bass", "pattern": {"euclid": [4, 16]}}}]}
```

An engine that says this cannot play it:

```json
{"capabilitiesVersion": 6, "operators": ["euclid", "fixed"]}
```

```console
$ groovespec check spec.json --engine engine.json
spec.json:5:4: lane 'bass' says how long its notes last, which this engine does not support
```

With `"lengths": true` it can.

## `dynamics`

From version 6. Whether you play a note as loud as it says.

```json
{"schemaVersion": 6,
 "ensemble": {"lanes": {
   "bass": {"pulse": "1/16", "dynamics": ["mf", "ff"]}}},
 "statements": [
   {"play": {"lane": "bass", "pattern": {"euclid": [4, 16]}}}]}
```

An engine that says this cannot play it:

```json
{"capabilitiesVersion": 6, "operators": ["euclid", "fixed"]}
```

```console
$ groovespec check spec.json --engine engine.json
spec.json:5:4: lane 'bass' says how loud its notes are, which this engine does not support
```

With `"dynamics": true` it can.

## `maxChanges`

From version 7. How many times one lane may change its pattern or its scale within a passage.

```json
{"schemaVersion": 7,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]},
             "then": [{"at": 5, "pattern": {"euclid": [5, 16]}}]}}]}
```

An engine that says this cannot play it:

```json
{"capabilitiesVersion": 7, "operators": ["euclid", "fixed"]}
```

```console
$ groovespec check spec.json --engine engine.json
spec.json:6:4: lane 'kick' changes once as it plays; this engine's limit is 0
```

With `"maxChanges": 1` it can.

## `movingKeep`

From version 7. Whether you play a `keep` that moves from one chance to another.

```json
{"schemaVersion": 7,
 "seed": 7,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"law": {"lane": "kick", "keep": "1/4", "to": "1/1", "span": [0, 8]}}]}
```

An engine that says this cannot play it:

```json
{"capabilitiesVersion": 7, "operators": ["euclid", "fixed"], "laws": ["keep"]}
```

```console
$ groovespec check spec.json --engine engine.json
spec.json:8:4: lane 'kick' has a law whose chance moves, which this engine does not support
```

With `"movingKeep": true` it can.

## `grid`

From version 7. Whether you play a `grid`, which gives lanes a chance in each entry of an arrangement.

```json
{"schemaVersion": 7,
 "seed": 7,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"}}},
 "passages": {
   "A": {"statements": [{"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]}},
 "arrangement": [{"passage": "A", "bars": 1},
                 {"passage": "A", "bars": 1}],
 "grid": {"again": "redraw", "keep": {"kick": ["1/2", "1/4"]}}}
```

An engine that says this cannot play it:

```json
{"capabilitiesVersion": 7, "operators": ["euclid", "fixed"], "arrangement": true, "laws": ["keep"]}
```

```console
$ groovespec check spec.json --engine engine.json
spec.json:8:17: the document has a grid of chances, which this engine does not support
```

With `"grid": true` it can.
