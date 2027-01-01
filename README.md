# Groove spec

A specification language for drum rhythms. A groove spec is a JSON document that
says what a rhythm is; any engine that supports it can perform it.

- **[The guide](https://jimakennedy.github.io/groove-spec/)**: learn to write a spec, with examples you can change
  and hear. Its chapters are in [`docs/guide/`](docs/guide)
- [Vision](docs/plans/language-v1/vision.md): why this exists and what is built first
- [Language design](docs/language-design.md): what a spec can say and what it means
- [The programs](docs/command.md): check a spec, see what it plays, and turn it into MIDI
- [Your own engine](docs/guide/12-your-own-engine.md): play specs in an engine that you write, and [what lies beyond drums](docs/library.md)
- [From JavaScript and Python](docs/guide/13-from-javascript-and-python.md): the same in a web page, under Node or in a script
- [References](docs/references.md): the published works that the music theory here is taken from, and what is ours. [How to cite a work](docs/citing.md) says how to add one
- [The C++ interface](docs/reference/cpp-interface.md), [the JavaScript interface](docs/reference/javascript-interface.md), [every kind of refusal](docs/reference/refusals.md)
  and [what a declaration can say](docs/reference/declaration.md)
- [The look of the guide](docs/site-style.md): its colours, type and sizes, and what each is for

What exists:

- The C++17 library, in `include/` and `src/`: `groovespec` evaluates a spec, and
  `groovespec_json` reads its JSON text.
- The JSON schema for a document, a capability declaration and a conformance
  case, in `schema/`.
- The conformance cases, in `conformance/`: each is a document and the result any
  correct engine must give.
- A second evaluator in Python, in `python/groovespec/`, written from the design
  alone. `tools/run_conformance.py` runs every case through it.

- `groovespec`, a command that checks a spec and explains what is wrong with it, in
  `tools/groovespec/`.
- An example engine that plays a spec into a MIDI file, in `examples/midi-engine/`.

The first engine to play groove specs was [Poly](https://github.com/JimAKennedy/poly), a
polymetric drum sequencer. An engine need not play all of the language: each declares what it
can play, and refuses the rest by name.

## Writing a spec

A spec is a JSON document. You can write one by hand. Each document below is a
conformance case: both runners read this file, run every document in it, and fail
if the result is not the one shown.

### An empty spec

A spec says which lanes there are and what each one plays. The smallest spec has
no lanes and plays nothing. Its result is silence.

<!-- case: readme-1 document -->
```json
{"schemaVersion": 1, "ensemble": {"lanes": {}}, "statements": []}
```

The result is a list of lanes, and here it is empty:

<!-- case: readme-1 expect -->
```json
{"lanes": {}}
```

### A lane and its pattern

A lane is one drum of the kit, such as a kick. Each lane has a pulse, the
smallest step the lane counts in. `"1/16"` is a sixteenth note.

Every lane needs a `play` statement. A lane with none is refused: the spec does
not say what the lane does, so no engine may guess. Only in a spec made of
[passages](#arrangement) may a lane go without, and it is silent in
each passage that does not play it.

A pattern says which pulses are hits. `{"euclid": [4, 16]}` spreads four onsets as
evenly as it can over sixteen pulses. The result gives each lane's `pulse`, its
`period` (how many pulses before it repeats), its `onsets` (the pulses that sound)
and its `accented` hits.

<!-- case: readme-2 document -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {"kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]}
```

The kick hits on every fourth pulse, and nothing is accented:

<!-- case: readme-2 expect -->
```json
{"lanes": {"kick": {"pulse": "1/16", "period": 16, "onsets": [0, 4, 8, 12], "accented": []}}}
```

### An accent

An accent marks hits that are already there. It never adds one. Give `play` an
`accent` key holding a pattern; a hit is accented where the accent pattern also
has a pulse. `{"residue": [16, [0]]}` picks every pulse that leaves remainder 0
when divided by 16: pulse 0 of every sixteen.

<!-- case: readme-3 document -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {"kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]},
             "accent": {"residue": [16, [0]]}}}]}
```

Only the first kick is accented. The other three stay as they were:

<!-- case: readme-3 expect -->
```json
{"lanes": {"kick": {"pulse": "1/16", "period": 16, "onsets": [0, 4, 8, 12], "accented": [0]}}}
```

### A named pattern and a complement

Put a pattern under `patterns` to give it a name, and use it anywhere with
`{"ref": "name"}`. A pattern can also be built from others. `union` joins them,
and `complement` keeps every pulse they leave out.

Here `four` is the euclid pattern from before. `backbeat` is written out by hand:
`fixed` lists the pulses that sound, and `steps` is the length of the pattern, so
`{"fixed": [4, 12], "steps": 16}` sounds on pulses 4 and 12 of sixteen. The kick
plays `four` and the snare plays `backbeat`. The hat plays wherever neither the
kick nor the snare plays. Its accent is `{"residue": [4, [2]]}`: a residue pattern
`[m, [r, …]]` picks every pulse whose remainder after dividing by *m* is listed,
so this one picks pulses 2, 6, 10 and 14, the off-beats.

<!-- case: readme document -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "snare": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"}}},
 "patterns": {
   "four": {"euclid": [4, 16]},
   "backbeat": {"fixed": [4, 12], "steps": 16}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"ref": "four"}, "accent": {"residue": [16, [0]]}}},
   {"play": {"lane": "snare", "pattern": {"ref": "backbeat"}}},
   {"play": {"lane": "hat", "pattern": {"complement": {"union": [{"ref": "four"}, {"ref": "backbeat"}]}},
             "accent": {"residue": [4, [2]]}}}]}
```

The hat gets the twelve pulses the other two leave free, and four of them are
accented:

<!-- case: readme expect -->
```json
{"lanes": {
  "kick": {"pulse": "1/16", "period": 16, "onsets": [0, 4, 8, 12], "accented": [0]},
  "snare": {"pulse": "1/16", "period": 16, "onsets": [4, 12], "accented": []},
  "hat": {"pulse": "1/16", "period": 16, "onsets": [1, 2, 3, 5, 6, 7, 9, 10, 11, 13, 14, 15],
          "accented": [2, 6, 10, 14]}}}
```

### Major and minor accents

Some accents are stronger than others. From version 2 of the language, `accent` can
be a list of patterns, strongest first. Write `"schemaVersion": 2` to use it. A hit
takes its level from the first pattern in the list that has its pulse: level 1 for the
first pattern, level 2 for the second.

Here the hat plays every eighth note. Beat 1, pulse 0, gets the major accent, and
beat 3, pulse 8, the minor one:

<!-- case: readme-4 document -->
```json
{"schemaVersion": 2,
 "ensemble": {"lanes": {"hat": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "hat", "pattern": {"residue": [2, [0]]},
             "accent": [{"residue": [16, [0]]}, {"residue": [16, [8]]}]}}]}
```

The result lists the accented hits as before, and `levels` gives the level of each:

<!-- case: readme-4 expect -->
```json
{"lanes": {"hat": {"pulse": "1/16", "period": 16, "onsets": [0, 2, 4, 6, 8, 10, 12, 14],
                   "accented": [0, 8], "levels": [1, 2]}}}
```

### Meter

Instead of counting pulses for each accent, you can say where the strong beats are and
accent from them. `meter` gives a piece its bar. `"4/4"` stands for three levels,
strongest first: `bar` (beat 1), `half` (beats 1 and 3) and `beat` (all four). A level
can stand in `accent` wherever a pattern can, as `{"meter": "bar"}`.

<!-- case: readme-5 document -->
```json
{"schemaVersion": 2,
 "ensemble": {"lanes": {"hat": {"pulse": "1/16"}}},
 "meter": "4/4",
 "statements": [
   {"play": {"lane": "hat", "pattern": {"residue": [2, [0]]},
             "accent": [{"meter": "bar"}, {"meter": "half"}]}}]}
```

This is the hat from the last example: a major accent on beat 1 and a minor one on
beat 3. The result also gives the meter: its own pulse, a quarter note; the length of
its bar, four of them; and each beat's weight, the number of levels it belongs to. Beat
1 weighs most, then beat 3, then beats 2 and 4.

<!-- case: readme-5 expect -->
```json
{"lanes": {"hat": {"pulse": "1/16", "period": 16, "onsets": [0, 2, 4, 6, 8, 10, 12, 14],
                   "accented": [0, 8], "levels": [1, 2]}},
 "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}}
```

A meter never accents anything by itself. A lane that does not name a level plays as if
there were no meter.

`"3/4"` and `"6/8"` can be written the same way, with the levels `bar` and `beat`. For
any other meter, list how its beats are grouped. This is 7/8 counted 2+2+3, with an
accent at the start of each group:

<!-- case: readme-6 document -->
```json
{"schemaVersion": 2,
 "ensemble": {"lanes": {"bell": {"pulse": "1/8"}}},
 "meter": {"groups": [2, 2, 3], "pulse": "1/8"},
 "statements": [
   {"play": {"lane": "bell", "pattern": {"residue": [1, [0]]},
             "accent": {"meter": "beat"}}}]}
```

<!-- case: readme-6 expect -->
```json
{"lanes": {"bell": {"pulse": "1/8", "period": 7, "onsets": [0, 1, 2, 3, 4, 5, 6],
                    "accented": [0, 2, 4]}},
 "meter": {"pulse": "1/8", "bar": 7, "weights": [2, 0, 1, 0, 1, 0, 0]}}
```

You can also write the levels yourself, each a name and a pattern. Section 3.6 of the
[language design](docs/language-design.md) shows how.

### Arrangement

So far each spec has been a loop, with no end. To write a piece with parts, give each
part a name under `passages`, move its `statements` there, and list what to play, and
for how long, in `arrangement`. One passage is enough to start:

<!-- case: readme-7 document -->
```json
{"schemaVersion": 2,
 "ensemble": {"lanes": {"kick": {"pulse": "1/16"}}},
 "meter": "4/4",
 "passages": {
   "A": {"statements": [{"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]}},
 "arrangement": [{"passage": "A", "bars": 8}]}
```

This is the kick for eight bars, and then it is over. The result gives each passage
once, as the loop it plays, and then where each entry starts and how long it lasts, in
whole notes:

<!-- case: readme-7 expect -->
```json
{"passages": {
   "A": {"lanes": {"kick": {"pulse": "1/16", "period": 16, "onsets": [0, 4, 8, 12], "accented": []}},
         "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}}},
 "arrangement": [{"passage": "A", "start": "0/1", "length": "8/1"}]}
```

Here is a second passage, and an arrangement that plays A for 8 bars, B for 12 and A
again for 4:

<!-- case: readme-8 document -->
```json
{"schemaVersion": 2,
 "ensemble": {"lanes": {"kick": {"pulse": "1/16"}, "hat": {"pulse": "1/16"}}},
 "meter": "4/4",
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
     {"play": {"lane": "hat", "pattern": {"residue": [2, [0]]},
               "accent": [{"meter": "bar"}, {"meter": "half"}]}}]},
   "B": {"statements": [
     {"play": {"lane": "hat", "pattern": {"residue": [4, [2]]}}}]}},
 "arrangement": [
   {"passage": "A", "bars": 8},
   {"passage": "B", "bars": 12},
   {"passage": "A", "bars": 4}]}
```

<!-- case: readme-8 expect -->
```json
{"passages": {
   "A": {"lanes": {"kick": {"pulse": "1/16", "period": 16, "onsets": [0, 4, 8, 12], "accented": []},
                   "hat": {"pulse": "1/16", "period": 16, "onsets": [0, 2, 4, 6, 8, 10, 12, 14],
                           "accented": [0, 8], "levels": [1, 2]}},
         "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}},
   "B": {"lanes": {"hat": {"pulse": "1/16", "period": 4, "onsets": [2], "accented": []}},
         "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}}},
 "arrangement": [{"passage": "A", "start": "0/1", "length": "8/1"},
                 {"passage": "B", "start": "8/1", "length": "12/1"},
                 {"passage": "A", "start": "20/1", "length": "4/1"}]}
```

In sixteenths, the three entries start at pulses 0, 128 and 320.

- B does not name the kick, so the kick is silent in it.
- Each entry counts from its own start, so A begins again from its first pulse the
  second time.
- A passage may have a `meter` of its own, which replaces the document's in it.
- An entry must last a whole number of pulses of every lane its passage plays. If it
  does not, the spec is refused, and the refusal names the passage and the lane.

A part need not be a whole number of bars, and it may play several times in a row. From version 8 an entry
can give its `length` in whole notes, and say how many `times` it plays:

<!-- case: readme-25 document -->
```json
{"schemaVersion": 8,
 "ensemble": {"lanes": {"kick": {"pulse": "1/16"}, "toms": {"pulse": "1/16"}}},
 "meter": "4/4",
 "passages": {
   "A": {"statements": [{"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]},
   "fill": {"statements": [{"play": {"lane": "toms", "pattern": {"cells": [3, 3, 2]}}}]}},
 "arrangement": [{"passage": "A", "length": "13/2"}, {"passage": "fill", "length": "1/2", "times": 2}]}
```

Here that is six and a half bars of the kick, and then half a bar of the toms, twice. `times` is short for writing the entry out so many times, and the
result has each playing for itself:

<!-- case: readme-25 expect -->
```json
{"passages": {
   "A": {"lanes": {"kick": {"pulse": "1/16", "period": 16, "onsets": [0, 4, 8, 12], "accented": []}},
         "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}},
   "fill": {"lanes": {"toms": {"pulse": "1/16", "period": 8, "onsets": [0, 3, 6], "accented": []}},
            "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}}},
 "arrangement": [{"passage": "A", "start": "0/1", "length": "13/2"},
                 {"passage": "fill", "start": "13/2", "length": "1/2"},
                 {"passage": "fill", "start": "7/1", "length": "1/2"}]}
```

- A length is always a fraction, so six whole notes are `"6/1"`. It needs no meter.
- Where a length is a lane's own, such as once through its pattern, count its pulses: `{"passage": "A", "pulses": 40, "of": "kick"}`.

### Break

A break is a stretch where some lanes stop. It is the first *process*: a statement that
changes what a lane plays as time goes by. Processes came with version 3, so write
`"schemaVersion": 3`. Here the toms leave out the last bar of every eight, and the kick
plays on:

<!-- case: readme-9 document -->
```json
{"schemaVersion": 3,
 "ensemble": {"lanes": {"kick": {"pulse": "1/16"}, "toms": {"pulse": "1/16"}}},
 "meter": "4/4",
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "toms", "pattern": {"residue": [4, [2]]}}},
   {"process": {"type": "break", "lanes": ["toms"],
                "every": {"bars": 8}, "length": {"bars": 1}}}]}
```

The result gives each lane's loop as before. Beside the toms' loop it says when the loop
is silent, in whole notes: the last `length` of every `every`.

<!-- case: readme-9 expect -->
```json
{"lanes": {"kick": {"pulse": "1/16", "period": 16, "onsets": [0, 4, 8, 12], "accented": []},
           "toms": {"pulse": "1/16", "period": 4, "onsets": [2], "accented": [],
                    "breaks": [{"every": "8/1", "length": "1/1"}],
                    "sounds": {"from": 104, "to": 136, "pulses": [106, 110, 130, 134]}}},
 "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}}
```

`sounds` is not part of the result. It is a check these examples make: of the pulses from
104 up to 136, the toms are heard at only these four. The eighth bar is pulses 112 to 127.

- A break counts bars, so it needs a meter.
- The pattern keeps its place through the silence, and comes back where it would have
  been.
- In a passage the bars count from the start of the entry, each time it plays. A break in
  every eight bars is not heard in an entry of four.

### Build

A lane can gain its hits one after another. The process is a `construction`, and its
`span` says at which bars it starts and ends. Here four hits arrive over eight bars:

<!-- case: readme-10 document -->
```json
{"schemaVersion": 3,
 "ensemble": {"lanes": {"toms": {"pulse": "1/16"}}},
 "meter": "4/4",
 "statements": [
   {"play": {"lane": "toms", "pattern": {"euclid": [4, 16]}}},
   {"process": {"type": "construction", "lane": "toms", "span": [0, 8]}}]}
```

The result gives the whole pattern, and beside it the time at which each hit arrives, in
whole notes. The first comes after two bars, and the last when the span ends:

<!-- case: readme-10 expect -->
```json
{"lanes": {"toms": {"pulse": "1/16", "period": 16, "onsets": [0, 4, 8, 12], "accented": [],
                    "changes": [{"type": "construction", "start": "0/1",
                                 "at": ["2/1", "4/1", "6/1", "8/1"]}],
                    "sounds": {"from": 0, "to": 144,
                               "pulses": [32, 48,
                                          64, 68, 80, 84,
                                          96, 100, 104, 112, 116, 120,
                                          128, 132, 136, 140]}}},
 "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}}
```

- The hits arrive in the order they are played, earliest first, spread evenly over the span.
- Before its span the lane is silent, and after it the lane plays its whole pattern.
- To hear the whole pattern in the last bar of a passage, end the span a bar before the passage does.
- A `reduction` is the same backwards: the lane starts whole and loses its last hit first,
  until it is silent. A lane may have several of either, if their spans do not overlap.

### Shift

A lane can move against another that plays the same pattern. The process is a
`phase-shift-lock`: over its `span` the lane moves to an `offset`, a number of its own
pulses, and it stays there. Here the second cymbal ends up one pulse late after four bars:

<!-- case: readme-11 document -->
```json
{"schemaVersion": 3,
 "ensemble": {"lanes": {"cym_a": {"pulse": "1/16"}, "cym_b": {"pulse": "1/16"}}},
 "meter": "4/4",
 "statements": [
   {"play": {"lane": "cym_a", "pattern": {"euclid": [3, 8]}}},
   {"play": {"lane": "cym_b", "pattern": {"euclid": [3, 8]}}},
   {"process": {"type": "phase-shift-lock", "lane": "cym_b", "span": [0, 4], "offset": 1}}]}
```

The result gives both patterns as written, and beside the second the moment it moves:

<!-- case: readme-11 expect -->
```json
{"lanes": {"cym_a": {"pulse": "1/16", "period": 8, "onsets": [0, 3, 6], "accented": [],
                     "sounds": {"from": 48, "to": 80,
                                "pulses": [48, 51, 54, 56, 59, 62,
                                           64, 67, 70, 72, 75, 78]}},
           "cym_b": {"pulse": "1/16", "period": 8, "onsets": [0, 3, 6], "accented": [],
                     "shifts": [{"at": "4/1", "offset": 1}],
                     "sounds": {"from": 48, "to": 80,
                                "pulses": [48, 51, 54, 56, 59, 62,
                                           65, 68, 71, 73, 76, 79]}}},
 "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}}
```

- The lane moves in whole pulses, at the start of a bar. An `offset` of 4 over the same four
  bars would move it by one pulse after each.
- A negative `offset` is earlier, and a later shift to 0 brings the lane back.
- Accents move with their hits.

### A title and comments

JSON has no comments of its own. From version 4 a spec may have a `title`, and a `comment` at its
root, in a lane and in a passage. They are for whoever reads it, and change nothing that it plays:

<!-- case: readme-12 document -->
```json
{"schemaVersion": 4,
 "title": "Four on the floor",
 "comment": "The kick alone, to start from.",
 "ensemble": {"lanes": {"kick": {"pulse": "1/16", "comment": "a short one"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]}
```

<!-- case: readme-12 expect -->
```json
{"lanes": {"kick": {"pulse": "1/16", "period": 16, "onsets": [0, 4, 8, 12], "accented": []}}}
```

Any spec that plays goes on playing the same when you raise its `schemaVersion`, to 9 at most.

### Voices

Everything above is for drums with one sound each, and most specs need no more. This section and the
next add to it, from `"schemaVersion": 4`.

A drum can have more than one sound. Name them in the lane's `voices`, its ordinary one first, and
add a `voice` statement to say which each hit takes. Here the hat opens on the last eighth of the
bar, and every third hit of the toms is the high one:

<!-- case: readme-13 document -->
```json
{"schemaVersion": 4,
 "ensemble": {"lanes": {"hat":  {"pulse": "1/16", "voices": ["closed", "open"]},
                       "toms": {"pulse": "1/16", "voices": ["low", "high"]}}},
 "meter": "4/4",
 "statements": [
   {"play": {"lane": "hat", "pattern": {"euclid": [8, 16]}}},
   {"voice": {"lane": "hat",
              "where": [{"use": "open", "in": {"residue": [16, [14]]}}], "else": "closed"}},
   {"play": {"lane": "toms", "pattern": {"euclid": [5, 16]}}},
   {"voice": {"lane": "toms", "cycle": ["low", "low", "high"]}}]}
```

Saved as `voices.json`, `groovespec show` puts the voices below the hits:

<!-- runs: groovespec show voices.json --bars 1-3 -->
```console
$ groovespec show voices.json --bars 1-3
bar 1
  hat   x.x.x.x.x.x.x.x.
        c c c c c c c o
  toms  x..x..x..x..x...
        l  l  h  l  l
bar 2
  hat   x.x.x.x.x.x.x.x.
        c c c c c c c o
  toms  x..x..x..x..x...
        h  l  l  h  l
bar 3
  hat   x.x.x.x.x.x.x.x.
        c c c c c c c o
  toms  x..x..x..x..x...
        l  h  l  l  h

x hit, . silent
hat: c closed, o open
toms: l low, h high
```

The result has a `voice` for each hit:

<!-- case: readme-13 expect -->
```json
{"lanes": {"hat":  {"pulse": "1/16", "period": 16,
                    "onsets": [0, 2, 4, 6, 8, 10, 12, 14], "accented": [],
                    "voice": ["closed", "closed", "closed", "closed", "closed",
                              "closed", "closed", "open"]},
           "toms": {"pulse": "1/16", "period": 48,
                    "onsets": [0, 3, 6, 9, 12, 16, 19, 22, 25, 28, 32, 35, 38, 41, 44], "accented": [],
                    "voice": ["low", "low", "high", "low", "low", "high", "low", "low",
                              "high", "low", "low", "high", "low", "low", "high"]}},
 "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}}
```

- `where` works as accents do. Its items are tried in order, and `in` may also name a level of the
  meter. A hit in none of them takes the voice after `else`.
- `cycle` gives the voices in turn, and goes on counting from one repeat of the pattern to the next.
  So these toms play the same thing again only after three bars.
- A hit that a break silences, or that a build has not brought in yet, still takes its turn, and a shift carries each voice with its hit.
- A lane with `voices` and no `voice` statement plays the first throughout, as it would without
  them.

### Tuning

Some drums are tuned: toms, congas, a set of rototoms. Say in the lane's `pitch` how
fine its steps are and how far they go, and add a `pitch` statement to give each hit a step:

<!-- case: readme-14 document -->
```json
{"schemaVersion": 4,
 "ensemble": {"lanes": {"bass": {"pulse": "1/16",
                                 "pitch": {"unit": "1/12 octave", "range": [-5, 5]}}}},
 "meter": "4/4",
 "statements": [
   {"play": {"lane": "bass", "pattern": {"euclid": [3, 16]}}},
   {"pitch": {"lane": "bass", "cycle": [0, 0, 3, 0, -2]}}]}
```

Saved as `tuned.json`:

<!-- runs: groovespec show tuned.json --bars 1-2 -->
```console
$ groovespec show tuned.json --bars 1-2
bar 1
  bass  x....x....x.....
        0    0    +3
bar 2
  bass  x....x....x.....
        0    -2   0

x hit, . silent
bass: steps of 1/12 octave
```

The result has the unit, and a step for each hit:

<!-- case: readme-14 expect -->
```json
{"lanes": {"bass": {"pulse": "1/16", "period": 80,
                    "onsets": [0, 5, 10, 16, 21, 26, 32, 37, 42, 48, 53, 58, 64, 69, 74],
                    "accented": [],
                    "pitchUnit": "1/12",
                    "pitch": [0, 0, 3, 0, -2, 0, 0, 3, 0, -2, 0, 0, 3, 0, -2]}},
 "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}}
```

- `"1/12 octave"` is a semitone, and `"1/24 octave"` half of one.
- Step 0 is the drum's own sound, whatever that is, and 3 is three units above it. The spec names no
  note: the engine knows what its drum sounds like. For a lane that plays notes, see [Notes and scales](#notes-and-scales).
- `cycle`, or `where` and `else`, work as they do for a voice. Steps may go up to the ends of
  `range`, which holds 0.
- A lane can have both `voices` and `pitch`, and each is chosen on its own.
- An engine says in its declaration which units it can step by, and how far.

### Chance

A drummer does not play the same bar over and over. Take a snare that plays every sixteenth note, with its accents on beats 2 and 4:

<!-- case: readme-15 document -->
```json
{"schemaVersion": 5,
 "ensemble": {"lanes": {"snare": {"pulse": "1/16"}}},
 "meter": "4/4",
 "statements": [
   {"play": {"lane": "snare", "pattern": {"euclid": [16, 16]}, "accent": {"residue": [8, [4]]}}}]}
```

<!-- case: readme-15 expect -->
```json
{"lanes": {"snare": {"pulse": "1/16", "period": 16,
    "onsets": [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15],
    "accented": [4, 12]}},
 "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}}
```

From version 5 you can leave some of its hits out by chance. Give the spec a `seed`, a whole number of 0 or more, and add a `law`:

<!-- case: readme-16 document -->
```json
{"schemaVersion": 5,
 "seed": 7,
 "ensemble": {"lanes": {"snare": {"pulse": "1/16"}}},
 "meter": "4/4",
 "statements": [
   {"play": {"lane": "snare", "pattern": {"euclid": [16, 16]}, "accent": {"residue": [8, [4]]}}},
   {"law": {"lane": "snare", "keep": "1/4", "in": {"complement": {"residue": [8, [4]]}}}}]}
```

`keep` is how likely a hit is to sound, here one time in four. `in` says which hits that is about, here all but the accents, so beats 2 and 4 are
always there. It takes any pattern, or a level of the meter, as an accent does. A law only leaves hits out and never adds one. Saved as `ghosts.json`:

<!-- runs: groovespec show ghosts.json --bars 1-4 -->
```console
$ groovespec show ghosts.json --bars 1-4
bar 1
  snare  ....Xxx...xxX.xx
bar 2
  snare  ....X.......X...
bar 3
  snare  x...X.xx...xXx..
bar 4
  snare  .x..X...x...X...

X strongest accent, x hit, . silent
```

The hits are different in every bar, and yet the spec plays the same every time and in every engine, because they are worked out from the seed.
Another seed gives another performance. The result has every hit, with the law beside them, and an engine works out
from these which are kept. So `sounds` below is not in the result, but what any engine must find for the first two bars:

<!-- case: readme-16 expect -->
```json
{"lanes": {"snare": {"pulse": "1/16", "period": 16,
    "onsets": [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15],
    "accented": [4, 12],
    "laws": [{"keep": "1/4", "in": [0, 1, 2, 3, 5, 6, 7, 8, 9, 10, 11, 13, 14, 15], "key": "62cf1f80de286a44"}],
    "sounds": {"from": 0, "to": 32, "pulses": [4, 5, 6, 10, 11, 12, 14, 15, 20, 28]}}},
 "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}}
```

When a passage plays more than once, a law in it must say what happens the next time: `"again": "repeat"` plays the same again, and `"again": "redraw"` draws
anew. There is no default, since people expect either. This passage plays twice, and repeats. (Its hits are not those
above, though the seed is the same: the names of the passage and of the lane have a part in the draw.)

<!-- case: readme-17 document -->
```json
{"schemaVersion": 5,
 "seed": 7,
 "ensemble": {"lanes": {"snare": {"pulse": "1/16"}}},
 "meter": "4/4",
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "snare", "pattern": {"euclid": [16, 16]}, "accent": {"residue": [8, [4]]}}},
     {"law": {"lane": "snare", "keep": "1/4", "in": {"complement": {"residue": [8, [4]]}},
              "again": "repeat"}}]}},
 "arrangement": [{"passage": "A", "bars": 2}, {"passage": "A", "bars": 2}]}
```

<!-- runs: groovespec show repeat.json -->
```console
$ groovespec show repeat.json
entry 1, A, bar 1 of 2
  snare  ...xX....x.xX...
entry 1, A, bar 2 of 2
  snare  ....X.......X.x.
entry 2, A, bar 1 of 2
  snare  ...xX....x.xX...
entry 2, A, bar 2 of 2
  snare  ....X.......X.x.

X strongest accent, x hit, . silent
```

The first bar is the same in both playings, of which `sounds` counts the first as 0:

<!-- case: readme-17 expect -->
```json
{"passages": {"A": {"lanes": {"snare": {"pulse": "1/16", "period": 16,
    "onsets": [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15],
    "accented": [4, 12],
    "laws": [{"keep": "1/4", "in": [0, 1, 2, 3, 5, 6, 7, 8, 9, 10, 11, 13, 14, 15],
              "again": "repeat", "key": "103f556358574b75"}],
    "sounds": [{"from": 0, "to": 16, "pulses": [3, 4, 9, 11, 12]},
               {"playing": 1, "from": 0, "to": 16, "pulses": [3, 4, 9, 11, 12]}]}},
    "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}}},
 "arrangement": [{"passage": "A", "start": "0/1", "length": "2/1"},
                 {"passage": "A", "start": "2/1", "length": "2/1"}]}
```

With the one word changed, the first playing is the same, and the second is drawn anew:

<!-- case: readme-18 document -->
```json
{"schemaVersion": 5,
 "seed": 7,
 "ensemble": {"lanes": {"snare": {"pulse": "1/16"}}},
 "meter": "4/4",
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "snare", "pattern": {"euclid": [16, 16]}, "accent": {"residue": [8, [4]]}}},
     {"law": {"lane": "snare", "keep": "1/4", "in": {"complement": {"residue": [8, [4]]}},
              "again": "redraw"}}]}},
 "arrangement": [{"passage": "A", "bars": 2}, {"passage": "A", "bars": 2}]}
```

<!-- runs: groovespec show redraw.json -->
```console
$ groovespec show redraw.json
entry 1, A, bar 1 of 2
  snare  ...xX....x.xX...
entry 1, A, bar 2 of 2
  snare  ....X.......X.x.
entry 2, A, bar 1 of 2
  snare  ....Xx.x...xXx..
entry 2, A, bar 2 of 2
  snare  ...xX...xx..Xxx.

X strongest accent, x hit, . silent
```

Here the result also says how many times the passage has played before, in `playing`:

<!-- case: readme-18 expect -->
```json
{"passages": {"A": {"lanes": {"snare": {"pulse": "1/16", "period": 16,
    "onsets": [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15],
    "accented": [4, 12],
    "laws": [{"keep": "1/4", "in": [0, 1, 2, 3, 5, 6, 7, 8, 9, 10, 11, 13, 14, 15],
              "again": "redraw", "key": "103f556358574b75"}],
    "sounds": [{"from": 0, "to": 16, "pulses": [3, 4, 9, 11, 12]},
               {"playing": 1, "from": 0, "to": 16, "pulses": [4, 5, 7, 11, 12, 13]}]}},
    "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}}},
 "arrangement": [{"passage": "A", "start": "0/1", "length": "2/1", "playing": 0},
                 {"passage": "A", "start": "2/1", "length": "2/1", "playing": 1}]}
```

- A law can draw a **voice** for each hit instead, by weight: `{"law": {"lane": "hat", "voice": {"closed": 5, "open": 1}}}` opens the hat about once in six
  hits. `"pitch": {"0": 5, "3": 1}` does the same for the steps of a tuned lane. A lane can have one law of each kind, and each has its own `again`.
- `"loop": {"bars": 2}` in a law draws two bars and plays them round, until the passage ends or for ever. With `"again": "redraw"` beside it, each playing of the
  passage gets two bars of its own.
- With `"redraw"`, the first time is what `"repeat"` would give. Playing other passages in between changes nothing.
- An engine says in its declaration which kinds of law it performs.

[Section 3.10 of the language design](docs/language-design.md) has every rule, and how a draw is made.

### Notes and scales

A lane can play notes. From version 6 its `pitch` can have an `origin`, the note that step 0 is, with `C4` for middle C. A pattern can then be the scale:

<!-- case: readme-19 document -->
```json
{"schemaVersion": 6,
 "ensemble": {"lanes": {"cello": {"pulse": "1/8",
                                  "pitch": {"unit": "1/12 octave", "origin": "C3", "range": [-12, 12]}}}},
 "meter": "4/4",
 "patterns": {"major": {"residue": [12, [0, 2, 4, 5, 7, 9, 11]]}},
 "statements": [
   {"play": {"lane": "cello", "pattern": {"euclid": [5, 8]}}},
   {"pitch": {"lane": "cello", "from": {"ref": "major"}, "cycle": [0, 2, 4, 7, -1]}}]}
```

The pattern `major` is counted in steps here, and not in time. `from` makes it the scale, and the numbers in `cycle` then count its notes: 0 is the lowest at the origin or
above it, 1 the next one up, and -1 the next one down. Saved as `scale.json`:

<!-- runs: groovespec show scale.json --bars 1-2 -->
```console
$ groovespec show scale.json --bars 1-2
bars 1-2 (2 times)
  cello  x.xx.xx.
         (0, +4, +7, +12, -1)

x hit, . silent
cello: steps of 1/12 octave from C3
```

The result gives steps, so it is the same however the scale is written:

<!-- case: readme-19 expect -->
```json
{"lanes": {"cello": {"pulse": "1/8", "period": 8,
    "onsets": [0, 2, 3, 5, 6],
    "accented": [],
    "pitchUnit": "1/12", "origin": "C3",
    "pitch": [0, 4, 7, 12, -1]}},
 "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}}
```

Any pattern will do, in units of any size, and the scale need not come round at the octave. Here are two sieves in quarter tones. The laws draw from
every note of their scale, which is what `"pitch": "any"` means:

<!-- case: readme-20 document -->
```json
{"schemaVersion": 6,
 "seed": 7,
 "ensemble": {"lanes": {"cello": {"pulse": "1/8",
                                  "pitch": {"unit": "1/24 octave", "origin": "C3", "range": [-24, 24]}}}},
 "meter": "4/4",
 "patterns": {
   "field_a": {"union": [{"residue": [8, [3, 4]]}, {"residue": [5, [1]]}]},
   "field_b": {"union": [{"residue": [11, [0, 3, 4]]}, {"residue": [13, [1, 6]]}]}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "cello", "pattern": {"euclid": [5, 8]}}},
     {"law": {"lane": "cello", "pitch": "any", "from": {"ref": "field_a"}, "again": "repeat"}}]},
   "B": {"statements": [
     {"play": {"lane": "cello", "pattern": {"euclid": [5, 8]}}},
     {"law": {"lane": "cello", "pitch": "any", "from": {"ref": "field_b"}, "again": "repeat", "like": "A"}}]}},
 "arrangement": [{"passage": "A", "bars": 2}, {"passage": "B", "bars": 2}]}
```

Each passage says all that it plays, though a named pattern need be written only once. `like` makes the second draw as the first does. So one line is heard in two scales, and keeps its shape as the scale changes under it:

<!-- runs: groovespec show two-scales.json -->
```console
$ groovespec show two-scales.json
entry 1, A, bar 1 of 2
  cello  x.xx.xx.
         (-14, +21, -21, +1, -13)
entry 1, A, bar 2 of 2
  cello  x.xx.xx.
         (+1, -20, +16, -13, -24)
entry 2, B, bar 1 of 2
  cello  x.xx.xx.
         (-18, +22, -20, +1, -11)
entry 2, B, bar 2 of 2
  cello  x.xx.xx.
         (+1, -20, +14, -11, -22)

x hit, . silent
cello: steps of 1/24 octave from C3
```

<!-- case: readme-20 expect -->
```json
{"passages": {
   "A": {"lanes": {"cello": {"pulse": "1/8", "period": 8,
    "onsets": [0, 2, 3, 5, 6],
    "accented": [],
    "pitchUnit": "1/24", "origin": "C3",
    "laws": [{"pitch": {"-24": 1, "-21": 1, "-20": 1, "-19": 1, "-14": 1, "-13": 1, "-12": 1, "-9": 1, "-5": 1, "-4": 1,
                        "1": 1, "3": 1, "4": 1, "6": 1, "11": 1, "12": 1, "16": 1, "19": 1, "20": 1, "21": 1},
              "again": "repeat", "key": "ef9ba279e50d025e"}],
    "sounds": {"from": 0, "to": 16, "pulses": [0, 2, 3, 5, 6, 8, 10, 11, 13, 14], "pitch": [-14, 21, -21, 1, -13, 1, -20, 16, -13, -24]}}},
    "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}},
   "B": {"lanes": {"cello": {"pulse": "1/8", "period": 8,
    "onsets": [0, 2, 3, 5, 6],
    "accented": [],
    "pitchUnit": "1/24", "origin": "C3",
    "laws": [{"pitch": {"-22": 1, "-20": 1, "-19": 1, "-18": 1, "-12": 1, "-11": 1, "-8": 1, "-7": 1, "0": 1,
                        "1": 1, "3": 1, "4": 1, "6": 1, "11": 1, "14": 1, "15": 1, "19": 1, "22": 1},
              "again": "repeat", "key": "ef9ba279e50d025e"}],
    "sounds": {"from": 0, "to": 16, "pulses": [0, 2, 3, 5, 6, 8, 10, 11, 13, 14], "pitch": [-18, 22, -20, 1, -11, 1, -20, 14, -11, -22]}}},
    "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}}},
 "arrangement": [{"passage": "A", "start": "0/1", "length": "2/1"},
                 {"passage": "B", "start": "2/1", "length": "2/1"}]}
```

- A melody that is written and not drawn moves between scales too: give both passages the same `cycle`, each with a `from` of its own.
- `unit` is any fraction of an octave, written as `"1/12 octave"` or `"1/31 octave"`.
- `Bb2` and `F#5` are origins too. Which octave it is goes by the letter, and `Cb4` is `B3`.
- Without a `from`, numbers are steps from the origin, as for a tuned drum. A tuned drum can have a scale as well.
- A number of a note that the scale does not have within the `range` is refused, and so is a scale that has none there.
- A law can give weights to the notes of a scale: `"pitch": {"0": 3, "1": 1}` plays the lowest at the origin or above it three times as often as the next.
- An engine says in its declaration the lowest and the highest note it plays.

[Section 3.9 of the language design](docs/language-design.md) has every rule.

### Chords

`"any"` has no favourites. From version 9 a law for `pitch` can give its weights by pattern, so a tune can lean on a chord:

<!-- case: readme-26 document -->
```json
{"schemaVersion": 9,
 "seed": 4,
 "ensemble": {"lanes": {"flute": {"pulse": "1/8",
                                  "pitch": {"unit": "1/12 octave", "origin": "C5", "range": [-5, 7]}}}},
 "meter": "4/4",
 "patterns": {
   "white": {"residue": [12, [0, 2, 4, 5, 7, 9, 11]]},
   "major_triad": {"residue": [12, [0, 4, 7]]}},
 "statements": [
   {"play": {"lane": "flute", "pattern": {"euclid": [5, 8]}}},
   {"law": {"lane": "flute", "from": {"ref": "white"},
            "pitch": {"where": [{"weight": 6, "in": {"ref": "major_triad"}}], "else": 1}}}]}
```

A note of `major_triad` is six times as likely as another note of the scale. `where` may have several items, and the first that has a step gives it its weight. `else` is for the steps that none has. Neither adds a note that is not in the scale. Saved as `leaning.json`:

<!-- runs: groovespec show leaning.json --bars 1-2 -->
```console
$ groovespec show leaning.json --bars 1-2
groovespec: cannot read 'leaning.json'
```

The result has the weight of each step, worked out:

<!-- case: readme-26 expect -->
```json
{"lanes": {"flute": {"pulse": "1/8", "period": 8,
    "onsets": [0, 2, 3, 5, 6], "accented": [],
    "pitchUnit": "1/12", "origin": "C5",
    "laws": [{"pitch": {"-5": 6, "-3": 1, "-1": 1, "0": 6, "2": 1, "4": 6, "5": 1, "7": 6},
              "key": "a1a5c9df8a004639"}]}},
 "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}}
```

### Sieves that lanes share

A sieve is counted from the lane's own origin, so lanes that start on different notes would each need one of their own. From version 9 an `origin` beside a sieve names the note to count it from, and one sieve will do. Here both lanes lean on D minor:

<!-- case: readme-27 document -->
```json
{"schemaVersion": 9,
 "seed": 4,
 "ensemble": {"lanes": {
   "flute": {"pulse": "1/8", "pitch": {"unit": "1/12 octave", "origin": "D5", "range": [-5, 7]}},
   "cello": {"pulse": "1/8", "pitch": {"unit": "1/12 octave", "origin": "E2", "range": [-4, 8]}}}},
 "meter": "4/4",
 "patterns": {
   "white": {"residue": [12, [0, 2, 4, 5, 7, 9, 11]]},
   "minor_triad": {"residue": [12, [0, 3, 7]]}},
 "statements": [
   {"play": {"lane": "flute", "pattern": {"euclid": [5, 8]}}},
   {"play": {"lane": "cello", "pattern": {"euclid": [3, 8]}}},
   {"law": {"lane": "flute", "from": {"ref": "white"}, "origin": "C4",
            "pitch": {"where": [{"weight": 6, "in": {"ref": "minor_triad"}, "origin": "D4"}], "else": 1}}},
   {"law": {"lane": "cello", "from": {"ref": "white"}, "origin": "C4",
            "pitch": {"where": [{"weight": 6, "in": {"ref": "minor_triad"}, "origin": "D4"}], "else": 1}}}]}
```

The `origin` of a law holds for its `from`, and for each item that has none of its own. Saved as `shared.json`:

<!-- runs: groovespec show shared.json --bars 1-2 -->
```console
$ groovespec show shared.json --bars 1-2
groovespec: cannot read 'shared.json'
```

<!-- case: readme-27 expect -->
```json
{"lanes": {"flute": {"pulse": "1/8", "period": 8,
    "onsets": [0, 2, 3, 5, 6], "accented": [],
    "pitchUnit": "1/12", "origin": "D5",
    "laws": [{"pitch": {"-5": 6, "-3": 1, "-2": 1, "0": 6, "2": 1, "3": 6, "5": 1, "7": 6},
              "key": "a1a5c9df8a004639"}]},
  "cello": {"pulse": "1/8", "period": 8,
    "onsets": [0, 3, 6], "accented": [],
    "pitchUnit": "1/12", "origin": "E2",
    "laws": [{"pitch": {"-4": 1, "-2": 6, "0": 1, "1": 6, "3": 1, "5": 6, "7": 1, "8": 1},
              "key": "2ef5be8212141e16"}]}},
 "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}}
```

- An `origin` stands beside `from` in a `pitch` statement or a law, beside `from` in an item of their `then`, and beside `in` in an item of `where`.
- The lane needs an origin too, and a whole number of its units between the two. Nothing is rounded: a lane in whole tones from C has no step on a D flat to count from, and is refused.
- `examples/pieces/two-chords.json` is a piece made in this way.

### Lanes that change

A passage need not play one scale, or one rhythm, from beginning to end. From version 7 a statement can have a `then`, a list of what it changes to and when. The operator
`moduli` makes something new to change to: it gives a pattern again, with some of its moduli made others. This is one written line, whose scale turns twice:

<!-- case: readme-22 document -->
```json
{"schemaVersion": 7,
 "ensemble": {"lanes": {"cello": {"pulse": "1/8",
                                  "pitch": {"unit": "1/24 octave", "origin": "C3", "range": [-24, 24]}}}},
 "meter": "4/4",
 "patterns": {"field": {"union": [{"residue": [8, [3, 4]]}, {"residue": [5, [1]]}]}},
 "statements": [
   {"play": {"lane": "cello", "pattern": {"euclid": [5, 8]}}},
   {"pitch": {"lane": "cello", "cycle": [0, 3, 5, 2, -2], "from": {"ref": "field"},
              "then": [{"at": 2, "from": {"moduli": [{"ref": "field"}, {"8": 7}]}},
                       {"at": 4, "from": {"moduli": [{"ref": "field"}, {"8": 7, "5": 4}]}}]}}]}
```

`{"moduli": [{"ref": "field"}, {"8": 7}]}` is `field` with 7 in place of each 8, and its 5 as it was. `at` counts whole bars from the start of the passage, so `"at": 2` is
from the third bar on. Saved as `turning.json`:

<!-- runs: groovespec show turning.json --bars 1-6 -->
```console
$ groovespec show turning.json --bars 1-6
bars 1-2 (2 times)
  cello  x.xx.xx.
         (+1, +6, +12, +4, -5)
bars 3-4 (2 times)
  cello  x.xx.xx.
         (+1, +6, +11, +4, -4)
bars 5-6 (2 times)
  cello  x.xx.xx.
         (+1, +5, +10, +4, -4)

x hit, . silent
cello: steps of 1/24 octave from C3
```

The result gives the lane as it starts, and then the whole of it as it is after each change, with the time in whole notes:

<!-- case: readme-22 expect -->
```json
{"lanes": {"cello": {"pulse": "1/8", "period": 8,
    "onsets": [0, 2, 3, 5, 6],
    "accented": [],
    "pitchUnit": "1/24", "origin": "C3",
    "pitch": [1, 6, 12, 4, -5],
    "then": [
      {"at": "2/1", "lane": {"pulse": "1/8", "period": 8, "onsets": [0, 2, 3, 5, 6], "accented": [],
                             "pitchUnit": "1/24", "origin": "C3", "pitch": [1, 6, 11, 4, -4]}},
      {"at": "4/1", "lane": {"pulse": "1/8", "period": 8, "onsets": [0, 2, 3, 5, 6], "accented": [],
                             "pitchUnit": "1/24", "origin": "C3", "pitch": [1, 5, 10, 4, -4]}}]}},
 "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}}
```

- A rhythm changes in the same way, with a `pattern` in each item: `{"play": {"lane": "hat", "pattern": {"ref": "sieve"}, "then": [{"at": 4, "pattern": {"moduli": [{"ref": "sieve"}, {"8": 7}]}}]}}`. An
  item can have any pattern, not only a `moduli`.
- A law for `pitch` can have a `then` too. Its draws stay as they were, so the line keeps its shape as the scale turns under it.
- Pulses go on being counted from the start of the passage. After a change the lane is what it would have been with the new pattern from the start.
- Each modulus is changed from what was written, so `{"8": 5, "5": 8}` exchanges the two.
- A remainder that the new modulus has no room for wraps: 7 of 8 becomes 0 of 7. With `"drop"` as a third argument, `{"moduli": [{"ref": "field"}, {"8": 7}, "drop"]}`, it is left out instead.
- A `then` needs a meter, since it counts bars. An `at` past the end of an entry never comes in that entry, and that is no fault.
- An engine says in its declaration how many times one lane may change.

Sections [3.1 and 3.5 of the language design](docs/language-design.md) have every rule.

### Densities

A `law` with `keep` thins a lane out by chance ([above](#chance)), and how much of it is left is the lane's density. From version 7 that can move. Give the law a `to`, the chance it arrives at, and
a `span`, the bars it takes from the start to the end of the move:

<!-- case: readme-23 document -->
```json
{"schemaVersion": 7,
 "seed": 7,
 "ensemble": {"lanes": {"rim": {"pulse": "1/16"}}},
 "meter": "4/4",
 "statements": [
   {"play": {"lane": "rim", "pattern": {"euclid": [16, 16]}}},
   {"law": {"lane": "rim", "keep": "1/16", "to": "1/1", "span": [0, 6]}}]}
```

The rim starts at one hit in sixteen and is full after six bars. Saved as `filling.json`:

<!-- runs: groovespec show filling.json --bars 1-7 -->
```console
$ groovespec show filling.json --bars 1-7
bar 1
  rim  ...x........x...
bar 2
  rim  ....x..xx.x.x.x.
bar 3
  rim  .xx.x......x.xx.
bar 4
  rim  .xxx..xxxxx.xx.x
bar 5
  rim  xxxxx.xx.xxx.xx.
bar 6
  rim  x.xxxxxxxxxxxxxx
bar 7
  rim  xxxxxxxxxxxxxxxx

x hit, . silent
```

The chance moves a little with every pulse, in a straight line. Before the span it is `keep`, and after it `to`. In a passage the bars count from the start of each entry, and an entry shorter than the span ends on the way. The result has both, with the times of the span in whole notes:

<!-- case: readme-23 expect -->
```json
{"lanes": {"rim": {"pulse": "1/16", "period": 16,
    "onsets": [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15],
    "accented": [],
    "laws": [{"keep": "1/16", "to": "1/1", "span": ["0/1", "6/1"], "key": "bf86cd341b68c407"}],
    "sounds": [{"from": 0, "to": 16, "pulses": [3, 12]},
               {"from": 96, "to": 112, "pulses": [96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111]}]}},
 "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}}
```

You can also write a whole piece as densities, with a row for each lane and a cell for each section. A spec with an `arrangement` can have a `grid` at its root, and its sections are the entries of the
arrangement, in order:

<!-- case: readme-24 document -->
```json
{"schemaVersion": 7,
 "seed": 24,
 "ensemble": {"lanes": {"block": {"pulse": "1/8"}, "rim": {"pulse": "1/16"}}},
 "meter": "4/4",
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "block", "pattern": {"euclid": [5, 8]}}},
     {"play": {"lane": "rim", "pattern": {"euclid": [16, 16]}}}]}},
 "arrangement": [{"passage": "A", "bars": 2}, {"passage": "A", "bars": 2}, {"passage": "A", "bars": 2}],
 "grid": {"again": "redraw", "keep": {
   "block": [null,   "1/2",           "1/4"],
   "rim":   ["1/16", ["1/16", "1/1"], "1/2"]}}}
```

- A chance alone, such as `"1/4"`, holds for the whole section. It may be anything from `"0/1"`, no hits, to `"1/1"`, all of them.
- Two in a list, such as `["1/16", "1/1"]`, move from the first to the second over the section, however long it is.
- `null` leaves the lane as its passage has it. If the passage draws nothing for it, it is the same every time, whatever `again` says.

Saved as `density.json`:

<!-- runs: groovespec show density.json -->
```console
$ groovespec show density.json
entry 1, A, bar 1 of 2
  block  x . x x . x x .
  rim    ................
entry 1, A, bar 2 of 2
  block  x . x x . x x .
  rim    ...........x....
entry 2, A, bar 1 of 2
  block  . . . . . x x .
  rim    ..x.........x..x
entry 2, A, bar 2 of 2
  block  . . x . . x x .
  rim    x..xxxxxxxxxxxxx
entry 3, A, bar 1 of 2
  block  . . x . . . . .
  rim    xxx.x.x.x...xx.x
entry 3, A, bar 2 of 2
  block  . . . . . . x .
  rim    .x...x...x.x..x.

x hit, . silent
grid, entry 1, A: rim 1/16
grid, entry 2, A: block 1/2, rim 1/16 to 1/1
grid, entry 3, A: block 1/4, rim 1/2
```

The result gives each entry its own `laws`, and the lanes of the passage as they are without the grid. In `sounds` here is what an engine must find for the rim in the second entry:

<!-- case: readme-24 expect -->
```json
{"passages": {"A": {"lanes": {
     "block": {"pulse": "1/8", "period": 8, "onsets": [0, 2, 3, 5, 6], "accented": []},
     "rim": {"pulse": "1/16", "period": 16, "onsets": [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15], "accented": []}},
   "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}}},
 "arrangement": [
   {"passage": "A", "start": "0/1", "length": "2/1", "playing": 0,
    "laws": {"rim": {"keep": "1/16", "again": "redraw", "key": "c4ce333bc3f28c95"}}},
   {"passage": "A", "start": "2/1", "length": "2/1", "playing": 1,
    "laws": {"block": {"keep": "1/2", "again": "redraw", "key": "cdde4dbe0f6b6a6e"},
             "rim": {"keep": "1/16", "to": "1/1", "span": ["0/1", "2/1"], "again": "redraw", "key": "c4ce333bc3f28c95"}},
    "sounds": {"rim": {"from": 0, "to": 32, "pulses": [2, 12, 15, 16, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31]}}},
   {"passage": "A", "start": "4/1", "length": "2/1", "playing": 2,
    "laws": {"block": {"keep": "1/4", "again": "redraw", "key": "cdde4dbe0f6b6a6e"},
             "rim": {"keep": "1/2", "again": "redraw", "key": "c4ce333bc3f28c95"}}}]}
```

- Each cell is a law. The second entry sounds as if its passage held `{"law": {"lane": "rim", "keep": "1/16", "to": "1/1", "span": [0, 2], "again": "redraw"}}`.
- `again` is said once, for every cell. With `"repeat"`, two entries of one passage with the same cell play the same hits.
- A grid never adds a hit. Write each lane as full as it ever gets, and let the grid thin it. A hit left out still takes its turn in a `cycle`, so those that are left keep their notes.
- Every row has a cell for each section. An entry with `times` is as many sections, so a row beside `{"passage": "A", "length": "13/2", "times": 28}` has 28 cells. A lane you leave out plays as its passages have it.
- A lane has either a cell or a `keep` law of its own in a passage, not both. So if a passage has such a law, the lane's cell is `null` in every entry of that passage. Laws for its voices or its notes, and everything else, go on as they are.
- The entries can name different passages, so each section can have its own rhythms and scales as well as its own densities.
- A `span` needs a meter, and a grid does not. Both need a `seed`.
- An engine says in its declaration whether it performs chances that move, and whether it performs a grid.

[Section 3.10 of the language design](docs/language-design.md) has every rule.

### Length and loudness

A lane can say how long each of its notes lasts, and how loud it is. A melody mostly needs both, and a drum can have either. From version 6 the lane lists the `lengths` and the
`dynamics` it uses, and a `length` or a `dynamic` statement says which each hit takes, just as `voice` does:

<!-- case: readme-21 document -->
```json
{"schemaVersion": 6,
 "ensemble": {"lanes": {"cello": {"pulse": "1/8",
                                  "pitch": {"unit": "1/12 octave", "origin": "C3", "range": [0, 12]},
                                  "lengths": ["1/8", "1/16", "1/2"],
                                  "dynamics": ["mf", "pp", "ff"]}}},
 "meter": "4/4",
 "statements": [
   {"play": {"lane": "cello", "pattern": {"euclid": [3, 8]}, "accent": {"meter": "bar"}}},
   {"pitch": {"lane": "cello", "cycle": [0, 7, 3, 12]}},
   {"length": {"lane": "cello", "where": [{"use": "1/2", "in": {"residue": [8, [6]]}}], "else": "1/8"}},
   {"dynamic": {"lane": "cello", "cycle": ["pp", "mf", "ff"]}}]}
```

A length is a fraction of a whole note, which is itself `"1/1"`. The dynamics are the eight marks from `ppp` to `fff`. Saved as `line.json`:

<!-- runs: groovespec show line.json --bars 1-3 -->
```console
$ groovespec show line.json --bars 1-3
bar 1
  cello  X..x..x.
         0  +7 +3
         (1/8, 1/8, 1/2)
         pp mf ff
bar 2
  cello  X..x..x.
         (+12, 0, +7)
         (1/8, 1/8, 1/2)
         pp mf ff
bar 3
  cello  X..x..x.
         (+3, +12, 0)
         (1/8, 1/8, 1/2)
         pp mf ff

X strongest accent, x hit, . silent
cello: steps of 1/12 octave from C3
cello: lengths in whole notes
```

The rows below the lane are its steps, its lengths and its dynamics. Where one would run into the next, the row is a list, in the order of the hits.

- The first in each list is what a hit has where no statement chooses.
- A lane is one line. A note stops when the lane's next one sounds, however long it was to last, and that may be in the next passage. The end of the piece stops the last. `show` prints
  the length that is written. Two notes at once are two lanes.
- An accent is a stress upon a dynamic: a `pp` hit with an accent is louder than one without. How loud each mark is, and whether an accented `pp` is louder than a plain `mf`, the engine decides.
- A law can draw either: `{"law": {"lane": "cello", "length": {"1/8": 3, "1/2": 1}}}`.
- A lane that lists neither plays as it always did. An engine that cannot play lengths or dynamics refuses a lane that has them, and says which it lacks.

The result gives a length and a dynamic for every hit:

<!-- case: readme-21 expect -->
```json
{"lanes": {"cello": {"pulse": "1/8", "period": 32,
    "onsets": [0, 3, 6, 8, 11, 14, 16, 19, 22, 24, 27, 30],
    "accented": [0, 8, 16, 24],
    "pitchUnit": "1/12", "origin": "C3",
    "pitch": [0, 7, 3, 12, 0, 7, 3, 12, 0, 7, 3, 12],
    "length": ["1/8", "1/8", "1/2", "1/8", "1/8", "1/2", "1/8", "1/8", "1/2", "1/8", "1/8", "1/2"],
    "dynamic": ["pp", "mf", "ff", "pp", "mf", "ff", "pp", "mf", "ff", "pp", "mf", "ff"]}},
 "meter": {"pulse": "1/4", "bar": 4, "weights": [3, 1, 2, 1]}}
```

[Section 3.11 of the language design](docs/language-design.md) has every rule.

### Checking a spec

The `groovespec` command checks a spec of your own. It needs CMake and a C++17 compiler to
build, and nothing else:

```bash
cmake -S . -B build-command -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TESTS=OFF
cmake --build build-command --config Release --parallel
```

The program is then in `build-command/tools/groovespec/`. When a spec is wrong, it says what is
wrong and where:

<!-- runs: groovespec check toms-wrong.json -->
```console
$ groovespec check toms-wrong.json
toms-wrong.json:15:43: euclid: more hits than steps
```

When it is right, `show` prints what it plays. Here `X` is an accent, `x` a hit and `.` silence:

<!-- runs: groovespec show toms-build.json -->
```console
$ groovespec show toms-build.json
entry 1, A, bars 1-8 of 8 (8 times)
  ride  X x X x X x X x
  kick  x...x...x...x...
entry 2, B, bar 1 of 4
  ride  X x X x X x X x
  kick  x...x...x...x...
  toms  ................
entry 2, B, bar 2 of 4
  ride  X x X x X x X x
  kick  x...x...x...x...
  toms  x...............
entry 2, B, bar 3 of 4
  ride  X x X x X x X x
  kick  x...x...x...x...
  toms  x..x..x.........
entry 2, B, bar 4 of 4
  ride  X x X x X x X x
  kick  x...x...x...x...
  toms  x..x..x..x..x...

X strongest accent, x hit, . silent
```

To see how a whole piece is laid out, or to send it to someone, write it as a web page and open that in a browser:

```bash
groovespec page toms-build.json > toms-build.html
```

To see every note of it by time and pitch, as a piano roll to zoom and move about in, write `roll` in place of `page`.

[The programs](docs/command.md) covers the rest: what an engine needs to play a spec, checking
one against an engine, and hearing it as MIDI. With no compiler, the Python evaluator in
`python/groovespec/` performs a spec too; [chapter 13 of the guide](docs/guide/13-from-javascript-and-python.md) says how.

To serve the guide from a copy of the repository, you need Emscripten, Node and Chrome:

```bash
python3 tools/check_guide.py --serve
```

To run every conformance case, which includes the cases in this README:

```bash
python3 tools/run_conformance.py
```

The C++ library runs the same cases:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

If you are writing an engine, [conformance/README.md](conformance/README.md)
defines the case format and what your engine must agree on.

## Contributing code from elsewhere

This repository is Apache-2.0. Do not copy in code from GPL or AGPL projects,
including TidalCycles, Strudel and SuperCollider. Section 9 of the language design
lists what may be reused and what is for reference only.

## License

Apache-2.0. See [LICENSE](LICENSE).
