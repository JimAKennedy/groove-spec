---
class: gated
---

# A piece: polymetric

**Path: Drums.** Everything here is for drums. You need nothing else to write them.

This chapter makes a whole piece, 64 bars long, the way you would make one of your own: a plan, a section at a time, listening in between. It needs what chapters 1 to 7 teach, and not the other two pieces.

## The plan

Every part has a length of its own, and none of them is that of the bar. So the parts meet, separate and meet again, and it takes them a long time to be where they were. One thing has to stay put, or nobody could tell: a clave, which
fits the bar from the first to the last.

| Section | Bars | What happens |
|---|---|---|
| `gather` | 16 | The clave, and then parts of five, three and seven pulses, one after another |
| `seven_eight` | 16 | Another meter, in which they all agree on the bar |
| `together` | 20 | All of them again, with one of eleven, and a snare where two of them meet |
| `scatter` | 12 | They leave one by one, and the clave is alone |

## Something to hold on to

This is the clave with a kick whose pattern is five pulses long:

<!-- live: a-timeline tempo 108 -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "clave": {"pulse": "1/16"},
   "kick": {"pulse": "1/16"}}},
 "patterns": {
   "timeline": {"cells": [3, 3, 4, 2, 4]},
   "five": {"cells": [3, 2]}},
 "statements": [
   {"play": {"lane": "clave", "pattern": {"ref": "timeline"},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "kick", "pattern": {"ref": "five"},
             "accent": {"residue": [5, [0]]}}}]}
```

`{"cells": [3, 2]}` has a hit, then another three pulses later, and starts again two after that. The kick's accent is on the first of the two. It marks where *its* pattern begins, and not the bar, so in bar 2 it has moved.
Five goes into sixteen three times with one over, and after five bars the kick starts on beat 1 again.

Follow the kick for a while, and then the clave. The same music leans two ways, and which one depends on what you hold on to.

## Three, five and seven

Now a hat on every third pulse, and toms in seven:

<!-- live: three-five-seven tempo 108 -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "clave": {"pulse": "1/16"},
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"},
   "toms": {"pulse": "1/16"}}},
 "patterns": {
   "timeline": {"cells": [3, 3, 4, 2, 4]},
   "five": {"cells": [3, 2]},
   "seven": {"cells": [2, 2, 3]}},
 "statements": [
   {"play": {"lane": "clave", "pattern": {"ref": "timeline"},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "kick", "pattern": {"ref": "five"},
             "accent": {"residue": [5, [0]]}}},
   {"play": {"lane": "hat", "pattern": {"residue": [3, [0]]},
             "accent": {"meter": "beat"}}},
   {"play": {"lane": "toms", "pattern": {"ref": "seven"},
             "accent": {"residue": [7, [0]]}}}]}
```

The names say how long each pattern is: `five` is the kick's, and `seven` the toms'. The hat needs three bars to come round, the kick five and the toms seven. The hat alone is accented by the meter: when it happens to fall on a beat it is
louder. So its accents tell you where the bar is, and those of the kick and the toms tell you where they are themselves.

## Gather

All of it at once is a lot to take in. Nobody can follow three new parts from the first bar, so let them come one at a time, each when the last has been understood:

<!-- live: gather tempo 108 -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "clave": {"pulse": "1/16"},
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"},
   "toms": {"pulse": "1/16"}}},
 "patterns": {
   "timeline": {"cells": [3, 3, 4, 2, 4]},
   "five": {"cells": [3, 2]},
   "seven": {"cells": [2, 2, 3]}},
 "statements": [
   {"play": {"lane": "clave", "pattern": {"ref": "timeline"},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "kick", "pattern": {"ref": "five"},
             "accent": {"residue": [5, [0]]}}},
   {"play": {"lane": "hat", "pattern": {"residue": [3, [0]]},
             "accent": {"meter": "beat"}}},
   {"play": {"lane": "toms", "pattern": {"ref": "seven"},
             "accent": {"residue": [7, [0]]}}},
   {"process": {"type": "construction", "lane": "kick",
                "span": [0, 4]}},
   {"process": {"type": "construction", "lane": "hat",
                "span": [6, 7]}},
   {"process": {"type": "construction", "lane": "toms",
                "span": [7, 13]}}]}
```

The kick has one hit in bar 3 and both from bar 5. The hat is one hit that goes round, so it is there all at once, from bar 8. The toms take their three hits one by one, in bars 10, 12 and 14. That leaves the last three bars for all of them.

The kick does not begin with bar 3, though its first hit does come there. A pattern counts from the start of the section, whether it is heard or not. That is what keeps the parts in their places while they arrive.

## Together

This is the section that the piece is for, so write it before the one in the middle. It has one more part, a bell in eleven, and a snare that has no pattern of its own:

<!-- live: together tempo 108 -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "clave": {"pulse": "1/16"},
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"},
   "toms": {"pulse": "1/16"},
   "bell": {"pulse": "1/16"},
   "snare": {"pulse": "1/16"}}},
 "patterns": {
   "timeline": {"cells": [3, 3, 4, 2, 4]},
   "five": {"cells": [3, 2]},
   "seven": {"cells": [2, 2, 3]},
   "eleven": {"cells": [3, 3, 3, 2]}},
 "statements": [
   {"play": {"lane": "clave", "pattern": {"ref": "timeline"},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "kick", "pattern": {"ref": "five"},
             "accent": {"residue": [5, [0]]}}},
   {"play": {"lane": "hat", "pattern": {"residue": [3, [0]]},
             "accent": {"meter": "beat"}}},
   {"play": {"lane": "toms", "pattern": {"ref": "seven"},
             "accent": {"residue": [7, [0]]}}},
   {"play": {"lane": "bell", "pattern": {"ref": "eleven"},
             "accent": {"residue": [11, [0]]}}},
   {"play": {"lane": "snare",
             "pattern": {"intersect": [{"ref": "five"}, {"ref": "seven"}]},
             "accent": [{"meter": "half"}, {"meter": "beat"}]}},
   {"process": {"type": "construction", "lane": "bell",
                "span": [0, 8]}},
   {"process": {"type": "break", "lanes": ["kick", "toms", "hat"],
                "every": {"bars": 10}, "length": {"bars": 1}}}]}
```

The snare plays `intersect`: only where the kick and the toms hit at once. That happens six times in 35 pulses, unevenly, and no two bars in a row are alike. You would not have written that rhythm by hand, and yet it makes sense, since each of
its hits has two others under it.

Every tenth bar the kick, the toms and the hat stop. The snare goes on, and so for one bar you hear the meeting places without the parts that meet.

## Another meter, and a mistake

After so much that disagrees, there has to be a place where everything agrees, or it is only a muddle. So the section in the middle is in 7/8, counted 2 + 2 + 3, and the clave, the kick and the snare all follow it. The snare's
statement is there already, so copy it and give it a simpler pattern:

<!-- live: copied-snare refused tempo 108 -->
```json
{"schemaVersion": 3,
 "meter": {"groups": [2, 2, 3], "pulse": "1/8"},
 "ensemble": {"lanes": {
   "clave": {"pulse": "1/16"},
   "kick": {"pulse": "1/16"},
   "snare": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "clave", "pattern": {"cells": [4, 4, 6]},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "kick",
             "pattern": {"union": [{"residue": [14, [0]]}, {"residue": [28, [22]]}]},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "snare", "pattern": {"residue": [14, [8]]},
             "accent": [{"meter": "half"}, {"meter": "beat"}]}}]}
```

The library says `the meter has no level named 'half'`. The accents came along with the copy. In 4/4 a bar has halves. A bar of 2 + 2 + 3 has none, only `bar` and `beat`, so there is nothing for that accent to mean. Of what you copy from one meter to another, look at the
accents first.

With `beat` alone it is right, and the section can have the rest of its parts:

<!-- live: seven-eight tempo 108 -->
```json
{"schemaVersion": 3,
 "meter": {"groups": [2, 2, 3], "pulse": "1/8"},
 "ensemble": {"lanes": {
   "clave": {"pulse": "1/16"},
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"},
   "bell": {"pulse": "1/16"},
   "snare": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "clave", "pattern": {"cells": [4, 4, 6]},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "kick",
             "pattern": {"union": [{"residue": [14, [0]]}, {"residue": [28, [22]]}]},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "snare", "pattern": {"residue": [14, [8]]},
             "accent": {"meter": "beat"}}},
   {"play": {"lane": "hat", "pattern": {"euclid": [3, 4]},
             "accent": {"meter": "beat"}}},
   {"play": {"lane": "bell", "pattern": {"cells": [3, 3, 4]},
             "accent": {"residue": [10, [0]]}}},
   {"process": {"type": "construction", "lane": "bell",
                "span": [4, 7]}},
   {"process": {"type": "break", "lanes": ["kick", "snare"],
                "every": {"bars": 8}, "length": {"bars": 1}}}]}
```

- The bar is seven eighths, and the lanes count in sixteenths, so a bar is 14 of their pulses. That is why the numbers are 14 and 28.
- The kick plays on beat 1, and in every second bar also with the snare, on beat 3.
- The hat has three hits in four pulses and comes round after two bars. The bell, from bar 6 on, is ten pulses long and needs five. So a little of the disagreement goes on, high up, over drums that have settled.
- Every eighth bar the kick and the snare stop, and leave the clave, the hat and the bell.

## The whole piece

`scatter` is what is left. The toms lose their hits first, then the hat goes, then the kick, and from bar 10 of the section the clave has only itself:

<!-- live: polymetric tempo 108 piece polymetric -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "clave": {"pulse": "1/16", "stratum": "high"},
   "kick": {"pulse": "1/16", "stratum": "low"},
   "hat": {"pulse": "1/16", "stratum": "high"},
   "toms": {"pulse": "1/16", "stratum": "low"},
   "bell": {"pulse": "1/16", "stratum": "high"},
   "snare": {"pulse": "1/16", "stratum": "mid"}}},
 "patterns": {
   "timeline": {"cells": [3, 3, 4, 2, 4]},
   "five": {"cells": [3, 2]},
   "seven": {"cells": [2, 2, 3]},
   "eleven": {"cells": [3, 3, 3, 2]}},
 "passages": {
   "gather": {"statements": [
     {"play": {"lane": "clave", "pattern": {"ref": "timeline"}, "accent": {"meter": "bar"}}},
     {"play": {"lane": "kick", "pattern": {"ref": "five"}, "accent": {"residue": [5, [0]]}}},
     {"play": {"lane": "hat", "pattern": {"residue": [3, [0]]}, "accent": {"meter": "beat"}}},
     {"play": {"lane": "toms", "pattern": {"ref": "seven"}, "accent": {"residue": [7, [0]]}}},
     {"process": {"type": "construction", "lane": "kick", "span": [0, 4]}},
     {"process": {"type": "construction", "lane": "hat", "span": [6, 7]}},
     {"process": {"type": "construction", "lane": "toms", "span": [7, 13]}}]},
   "seven_eight": {
     "meter": {"groups": [2, 2, 3], "pulse": "1/8"},
     "statements": [
       {"play": {"lane": "clave", "pattern": {"cells": [4, 4, 6]}, "accent": {"meter": "bar"}}},
       {"play": {"lane": "kick", "pattern": {"union": [{"residue": [14, [0]]}, {"residue": [28, [22]]}]},
                 "accent": {"meter": "bar"}}},
       {"play": {"lane": "snare", "pattern": {"residue": [14, [8]]}, "accent": {"meter": "beat"}}},
       {"play": {"lane": "hat", "pattern": {"euclid": [3, 4]}, "accent": {"meter": "beat"}}},
       {"play": {"lane": "bell", "pattern": {"cells": [3, 3, 4]}, "accent": {"residue": [10, [0]]}}},
       {"process": {"type": "construction", "lane": "bell", "span": [4, 7]}},
       {"process": {"type": "break", "lanes": ["kick", "snare"], "every": {"bars": 8},
                    "length": {"bars": 1}}}]},
   "together": {"statements": [
     {"play": {"lane": "clave", "pattern": {"ref": "timeline"}, "accent": {"meter": "bar"}}},
     {"play": {"lane": "kick", "pattern": {"ref": "five"}, "accent": {"residue": [5, [0]]}}},
     {"play": {"lane": "hat", "pattern": {"residue": [3, [0]]}, "accent": {"meter": "beat"}}},
     {"play": {"lane": "toms", "pattern": {"ref": "seven"}, "accent": {"residue": [7, [0]]}}},
     {"play": {"lane": "bell", "pattern": {"ref": "eleven"}, "accent": {"residue": [11, [0]]}}},
     {"play": {"lane": "snare", "pattern": {"intersect": [{"ref": "five"}, {"ref": "seven"}]},
               "accent": [{"meter": "half"}, {"meter": "beat"}]}},
     {"process": {"type": "construction", "lane": "bell", "span": [0, 8]}},
     {"process": {"type": "break", "lanes": ["kick", "toms", "hat"], "every": {"bars": 10},
                  "length": {"bars": 1}}}]},
   "scatter": {"statements": [
     {"play": {"lane": "clave", "pattern": {"ref": "timeline"}, "accent": {"meter": "bar"}}},
     {"play": {"lane": "kick", "pattern": {"ref": "five"}, "accent": {"residue": [5, [0]]}}},
     {"play": {"lane": "hat", "pattern": {"residue": [3, [0]]}, "accent": {"meter": "beat"}}},
     {"play": {"lane": "toms", "pattern": {"ref": "seven"}, "accent": {"residue": [7, [0]]}}},
     {"process": {"type": "reduction", "lane": "toms", "span": [0, 5]}},
     {"process": {"type": "reduction", "lane": "hat", "span": [6, 7]}},
     {"process": {"type": "reduction", "lane": "kick", "span": [6, 10]}}]}},
 "arrangement": [
   {"passage": "gather", "bars": 16},
   {"passage": "seven_eight", "bars": 16},
   {"passage": "together", "bars": 20},
   {"passage": "scatter", "bars": 12}]}
```

The passage in 7/8 has its own `meter`, and the others use the one outside. It lasts about two and a quarter minutes. Play it from the start once. Then go to bar 16, and listen to the step into the other meter: every part starts again from its first pulse there, all on the same beat.

One word is new. A lane may say its `stratum`, which is `"low"`, `"mid"` or `"high"`. It changes no hit. It helps an engine that has no drum of that name to choose one.

It is [`examples/pieces/polymetric.json`](../../examples/pieces/polymetric.json), if you would like it as a file.

## Try it

The clap plays everything that the kick does. Let it play only where the kick and the hat hit at the same time.

<!-- exercise: where-they-meet tempo 108 -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"},
   "clap": {"pulse": "1/16"}}},
 "patterns": {
   "five": {"cells": [3, 2]},
   "three": {"residue": [3, [0]]}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"ref": "five"},
             "accent": {"residue": [5, [0]]}}},
   {"play": {"lane": "hat", "pattern": {"ref": "three"}}},
   {"play": {"lane": "clap", "pattern": {"ref": "five"}}}]}
```

<details>
<summary>Hint</summary>

Both patterns have a name already. `intersect` takes a list of patterns, and `ref` plays one by its name.

</details>

<details>
<summary>Answer</summary>

<!-- answer: where-they-meet tempo 108 -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"},
   "clap": {"pulse": "1/16"}}},
 "patterns": {
   "five": {"cells": [3, 2]},
   "three": {"residue": [3, [0]]}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"ref": "five"},
             "accent": {"residue": [5, [0]]}}},
   {"play": {"lane": "hat", "pattern": {"ref": "three"}}},
   {"play": {"lane": "clap",
             "pattern": {"intersect": [{"ref": "five"}, {"ref": "three"}]}}}]}
```

They meet twice in fifteen pulses, first together at the start and then three pulses later. It is close to a bar and is not one, so the clap comes a sixteenth earlier each time.

</details>
