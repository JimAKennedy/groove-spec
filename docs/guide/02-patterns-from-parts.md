---
class: gated
---

# Patterns from parts

**Path: Drums.** Everything here is for drums. You need nothing else to write them.

`euclid` spreads hits evenly. Much of what drummers play is not even, so this chapter has the other ways to say where the hits go, and
how to make one pattern out of others.

## Every so many pulses

A snare on beats 2 and 4 is the commonest thing it does. In sixteenth notes those are pulses 4 and 12, and then 20 and 28, and so on: every
eighth pulse, starting from 4.

<!-- live: backbeat -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "snare": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "snare", "pattern": {"residue": [8, [4]]}}}]}
```

`{"residue": [8, [4]]}` is every pulse that leaves 4 when it is divided by 8. <!-- [verified: Evaluate.Residue] --> The second part is a list, so
`{"residue": [8, [4, 7]]}` adds a hit just before each beat that the kick has to itself. Try it.

## Written out by hand

When a rhythm follows no rule, list it. `fixed` has the pulses that sound, and `steps` says how long the pattern is before it comes round:

<!-- live: son-clave -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {"clave": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "clave",
             "pattern": {"fixed": [0, 3, 6, 10, 12], "steps": 16}}}]}
```

This is the son clave, known around the world from Cuba. [Toussaint (2002)](../references.md#ref-toussaint-2002), p. 157, adds that it is common in many
African rhythms, and probably came to Cuba from Africa with the people who were enslaved. You can also give the gaps between the hits, and not where they fall:
`{"cells": [3, 3, 4, 2, 4]}` is the same rhythm. <!-- [verified: Evaluate.Cells] --> Put it in the box in place of `fixed` and `steps`, and nothing on
the grid moves.

## Turned round

`rotate` takes a pattern and a number, and plays the pattern that many pulses later. <!-- [verified: Evaluate.Rotate] --> What goes past the end
comes in again at the start. Turned by half its length, the clave has its two hits first and its three after:

<!-- live: clave-turned -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "clave": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "clave", "pattern":
     {"rotate": [{"cells": [3, 3, 4, 2, 4]}, 8]}}}]}
```

A negative number is earlier. Try 1 and -1 to hear how much a single pulse changes.

## One pattern from others

Three words join patterns or turn them inside out:

| Pattern | Sounds where |
|---|---|
| `{"union": [P, Q]}` | either does |
| `{"intersect": [P, Q]}` | both do |
| `{"complement": P}` | P does not |

With them a part can be described by the others. Here the hat plays wherever the kick and the clave leave room:

<!-- live: in-the-gaps -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "clave": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"}}},
 "patterns": {
   "four": {"euclid": [4, 16]},
   "clave": {"cells": [3, 3, 4, 2, 4]}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"ref": "four"}}},
   {"play": {"lane": "clave", "pattern": {"ref": "clave"}}},
   {"play": {"lane": "hat", "pattern":
     {"complement": {"union": [{"ref": "four"}, {"ref": "clave"}]}}}}]}
```

`patterns` gives a pattern a name, and `{"ref": "four"}` uses it. <!-- [verified: Ref.Resolves] --> The name is worth having for more than
saving typing. Change `four` to `{"euclid": [3, 16]}`: the kick changes, and the hat moves out of its way by itself.

Patterns can stand inside patterns, up to four deep, counting the innermost. <!-- [verified: Expression.FourLevelsCountingTheLeaf] --> A name counts as one, however
much is behind it, <!-- [verified: Expression.RefIsALeaf] --> so nothing is out of reach.

## Different lengths

Patterns that are joined need not be equally long. A pattern of 3 and one of 4 come round together after 12, and a lane may take as long as that to repeat:

<!-- live: three-against-four -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {"block": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "block", "pattern":
     {"union": [{"residue": [3, [0]]}, {"residue": [4, [0]]}]}}}]}
```

On the grid the first three whole notes all differ, and the fourth is the first again. Lengths that share no factor are a cheap way to a long pattern: 5 and 7 take 35 pulses.

## When it is wrong

A name that was never given is refused where it is used:

<!-- live: no-such-name refused -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {"kick": {"pulse": "1/16"}}},
 "patterns": {"four": {"euclid": [4, 16]}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"ref": "for"}}}]}
```

The library says `no pattern is named "for"`. Put the missing letter in.

## Try it

**One.** The hat plays with the kick. Make it play halfway between the kicks.

<!-- exercise: off-the-beat -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"}}},
 "patterns": {"four": {"euclid": [4, 16]}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"ref": "four"}}},
   {"play": {"lane": "hat", "pattern": {"ref": "four"}}}]}
```

<details>
<summary>Hint</summary>

The kicks are four pulses apart, so the hat has to be two pulses later. `rotate` takes any pattern, and a `ref` is one.

</details>

<details>
<summary>Answer</summary>

<!-- answer: off-the-beat -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"}}},
 "patterns": {"four": {"euclid": [4, 16]}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"ref": "four"}}},
   {"play": {"lane": "hat", "pattern": {"rotate": [{"ref": "four"}, 2]}}}]}
```

`{"residue": [4, [2]]}` is as good.

</details>

**Two.** The conga should play only where the clave and the kick play together.

<!-- exercise: together -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "clave": {"pulse": "1/16"},
   "conga": {"pulse": "1/16"}}},
 "patterns": {
   "four": {"euclid": [4, 16]},
   "clave": {"cells": [3, 3, 4, 2, 4]}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"ref": "four"}}},
   {"play": {"lane": "clave", "pattern": {"ref": "clave"}}},
   {"play": {"lane": "conga", "pattern": {"ref": "clave"}}}]}
```

<details>
<summary>Hint</summary>

One of the three words in the table means "where both do".

</details>

<details>
<summary>Answer</summary>

<!-- answer: together -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "clave": {"pulse": "1/16"},
   "conga": {"pulse": "1/16"}}},
 "patterns": {
   "four": {"euclid": [4, 16]},
   "clave": {"cells": [3, 3, 4, 2, 4]}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"ref": "four"}}},
   {"play": {"lane": "clave", "pattern": {"ref": "clave"}}},
   {"play": {"lane": "conga", "pattern":
     {"intersect": [{"ref": "four"}, {"ref": "clave"}]}}}]}
```

It leaves pulses 0 and 12: the first beat and the last.

</details>
