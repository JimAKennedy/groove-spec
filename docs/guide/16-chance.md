---
class: gated
---

# Chance

**Path: Chance and sieves.** This goes beyond a fixed drum rhythm. For drums alone, go back to [chapter 1](01-a-first-rhythm.md).

A drummer does not play every bar alike. Some small hits come and go, and the groove stays. Here a spec learns to do that, and still to sound the same each time you play it.

## Leave some out

This is the hat of [chapter 3](03-accents-and-meter.md), which plays every pulse and leans on the third of each four. One statement and one number are new:

<!-- live: thinned builds on 03-accents-and-meter/leaning-hat -->
```json
{"schemaVersion": 5,
 "seed": 7,
 "ensemble": {"lanes": {"hat": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "hat",
             "pattern": {"residue": [1, [0]]},
             "accent": {"residue": [4, [2]]}}},
   {"law": {"lane": "hat", "keep": "1/2"}}]}
```

A **law** says what a lane does by chance. `"keep": "1/2"` keeps each hit one time in two, as if a coin were thrown for it. Press Later as long as you like: the hat never comes round to where it began.

Change it to `"9/10"`, and a hit goes missing now and then. Change it to `"1/10"`, and little is left. The hits that are there with a small chance are still there with a greater one, which only adds
more. <!-- [verified: Laws.AGreaterChanceOnlyAddsHits] -->

`play` still says where hits **may** fall. A law chooses among them, and never puts one anywhere else.

## The seed

Play it, stop, and play it again. It is the same rhythm. Chance here is not a surprise each time: everything is worked out from the `seed`, so the same spec has the same hits today, tomorrow and in every engine.
<!-- [verified: Laws.GeneratorIsDeterministic] -->

Change the 7 to an 8, and you have another hat, thinned as much and in other places. Try a few, and keep the one you like. That is how to work with chance: you still choose, but by listening.

Leave the seed out, and the spec does not say what to play:

<!-- live: no-seed refused -->
```json
{"schemaVersion": 5,
 "ensemble": {"lanes": {"hat": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "hat", "pattern": {"residue": [1, [0]]}}},
   {"law": {"lane": "hat", "keep": "1/2"}}]}
```

The answer is `a law draws from the document's seed: add "seed", an integer, beside schemaVersion`.

## Keep what matters

A groove falls apart when its strong hits go missing. Say with `in` which hits the law is about, and all the others always sound:

<!-- live: ghosts -->
```json
{"schemaVersion": 5,
 "seed": 7,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "snare": {"pulse": "1/16"}}},
 "patterns": {"backbeat": {"residue": [8, [4]]}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"cells": [6, 4, 6]}}},
   {"play": {"lane": "snare", "pattern": {"residue": [1, [0]]},
             "accent": {"ref": "backbeat"}}},
   {"law": {"lane": "snare", "keep": "1/5",
            "in": {"complement": {"ref": "backbeat"}}}}]}
```

The snare may play on every pulse. On the backbeat it always does, with an accent. Everywhere else it plays about once in five, softly, and those small hits between the big ones are often called **ghost notes**.

The name `backbeat` does two jobs. It says where the accents are, and its `complement` says which hits are left to chance.

## Choose a sound by chance

A law can also draw which voice a hit has, if the lane has [several](14-one-drum-several-sounds.md). It gives each voice a **weight**:

<!-- live: weighted -->
```json
{"schemaVersion": 5,
 "seed": 7,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/16", "voices": ["closed", "open"]}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "hat", "pattern": {"residue": [2, [0]]}}},
   {"law": {"lane": "hat", "voice": {"closed": 5, "open": 1}}}]}
```

The hat is closed five times as often as it is open. Only the proportion counts, so 10 and 2 would play the same. <!-- [verified: Conformance.AllCases] The case is law-voice-weights-not-reduced. -->

No hit is lost here, because this law is about the sound and not about whether there is one. A lane may have both laws, and then they do not disturb each other: draw the voices, and the hits that are kept stay the
same. <!-- [verified: Laws.DrawingAVoiceChangesNoHit] --> Steps can be drawn in the same way, with `pitch` in place of `voice` and a weight for each step.

## Try it

The conga is thinned everywhere, so that sometimes even the first beat of the bar is missing. Make its hits on the beats certain, and leave all the others as they are, at one in two.

<!-- exercise: sure-of-the-beat -->
```json
{"schemaVersion": 5,
 "seed": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "conga": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "conga", "pattern": {"residue": [1, [0]]},
             "accent": {"meter": "beat"}}},
   {"law": {"lane": "conga", "keep": "1/2"}}]}
```

<details>
<summary>Hint</summary>

`in` names the hits that are left to chance, and not those that are safe. The beats are every fourth pulse.

</details>

<details>
<summary>Answer</summary>

<!-- answer: sure-of-the-beat -->
```json
{"schemaVersion": 5,
 "seed": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "conga": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "conga", "pattern": {"residue": [1, [0]]},
             "accent": {"meter": "beat"}}},
   {"law": {"lane": "conga", "keep": "1/2",
            "in": {"residue": [4, [1, 2, 3]]}}}]}
```

The other hits are the very ones that you had before. Each pulse has its own draw, and making some of them certain changes none of the rest.

</details>
