---
class: gated
---

# Breaks

**Path: Drums.** Everything here is for drums. You need nothing else to write them.

A groove that never stops soon stops being heard. The simplest cure is to leave something out, every so often, and let it come back.

## Leave something out

A `process` is a statement that changes what a lane plays as time goes by. The first of them is the `break`:

<!-- live: hat-rests -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "hat", "pattern": {"residue": [2, [0]]}}},
   {"process": {"type": "break", "lanes": ["hat"],
                "every": {"bars": 4}, "length": {"bars": 1}}}]}
```

The hat is silent for the last bar of every four. The kick is not named in `lanes`, so it plays on. Put it in the list beside the hat, and there is a whole bar of nothing.

Processes need version 3 of the language, and they count in bars, so they need a `meter`.

## The pattern keeps its place

A break covers a lane up, and does not stop it. The pattern goes on counting underneath, and comes back where it would have been. <!-- [verified: Conformance.AllCases] The case is break-pattern-counts-on. -->
With a pattern that does not fit the bar you can see it:

<!-- live: still-counting -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "bell": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "bell", "pattern": {"residue": [5, [0]]}}},
   {"process": {"type": "break", "lanes": ["bell"],
                "every": {"bars": 2}, "length": {"bars": 1}}}]}
```

The bell plays every fifth pulse and is heard in bars 1, 3, 5 and so on. Bar 3 does not begin as bar 1 did.

## Two cycles at once

A piece can have as many breaks as you like, and a lane is silent when any one of them covers it. <!-- [verified: Conformance.AllCases] The case is break-two-overlap. -->
Two of different lengths make a pattern of their own:

<!-- live: two-cycles -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "clap": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "clap", "pattern": {"residue": [8, [4]]}}},
   {"play": {"lane": "hat", "pattern": {"residue": [4, [2]]}}},
   {"process": {"type": "break", "lanes": ["hat"],
                "every": {"bars": 3}, "length": {"bars": 1}}},
   {"process": {"type": "break", "lanes": ["kick", "clap"],
                "every": {"bars": 4}, "length": {"bars": 1}}}]}
```

The hat drops out in bars 3, 6, 9 and 12, and the drums in 4, 8 and 12. So bar 12 is empty, and that happens every twelve bars. Nobody had to write it down.

## In a passage

In a passage the bars of a break count from the start of the entry, each time it is played. <!-- [verified: Conformance.AllCases] The case is break-in-a-passage. -->
So a break in every eight bars is never heard in an entry of four: it would come in the eighth.

## When it is wrong

The silence has to be shorter than the cycle it is in:

<!-- live: all-silence refused -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {"hat": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "hat", "pattern": {"residue": [2, [0]]}}},
   {"process": {"type": "break", "lanes": ["hat"],
                "every": {"bars": 2}, "length": {"bars": 2}}}]}
```

The library says `a break is shorter than what it repeats in`. Make the cycle longer, or the break shorter.

## Try it

Leave the clave alone for the last two bars of every eight. Nothing else should change.

<!-- exercise: clave-alone -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"},
   "clave": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "hat", "pattern": {"residue": [2, [0]]}}},
   {"play": {"lane": "clave", "pattern": {"cells": [3, 3, 4, 2, 4]}}},
   {"process": {"type": "break", "lanes": ["hat"],
                "every": {"bars": 8}, "length": {"bars": 1}}}]}
```

<details>
<summary>Hint</summary>

The break is there already. It is too short, and it leaves a lane out.

</details>

<details>
<summary>Answer</summary>

<!-- answer: clave-alone -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"},
   "clave": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "hat", "pattern": {"residue": [2, [0]]}}},
   {"play": {"lane": "clave", "pattern": {"cells": [3, 3, 4, 2, 4]}}},
   {"process": {"type": "break", "lanes": ["kick", "hat"],
                "every": {"bars": 8}, "length": {"bars": 2}}}]}
```

</details>
