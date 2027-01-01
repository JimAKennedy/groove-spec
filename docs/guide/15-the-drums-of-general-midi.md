---
class: gated
---

# The drums of General MIDI

**Path: One drum, several sounds.** You know the drum path. This adds a choice of sound.

General MIDI is an agreement about which note plays which drum. Most drum machines, samplers and programs can follow it, so it is a good place to learn how the sounds of a real kit become lanes and voices.
What this page says of the map is from [Hass (2026)](../references.md#ref-hass-2026), in the chapter on MIDI.

## From a list of notes to lanes

The map gives 47 sounds a note each, from 35 to 81, all on channel 10. A list like that is flat: it does not say which sounds belong together. That is the first thing to work out. Here are some that do:

| Lane | Its sounds, with their notes |
|---|---|
| Hat | closed 42, pedal 44, open 46 |
| Toms | low floor 41, high floor 43, low 45, low-mid 47, hi-mid 48, high 50 |
| Congas | mute high 62, open high 63, low 64 |
| Triangle | mute 80, open 81 |

Ask of any two sounds: **would I want one part to move between them?** For the closed and the open hat, yes, so they are two voices of one lane. For the hat and the triangle, no, so they are two lanes.

Start with the hat. This is the kick and hat of [chapter 3](03-accents-and-meter.md#say-where-the-beats-are), with the three sounds of the map:

<!-- live: three-hats builds on 03-accents-and-meter/four-four -->
```json
{"schemaVersion": 4,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/8", "voices": ["closed", "pedal", "open"]}}},
 "meter": "4/4",
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]},
             "accent": {"meter": "bar"}}},
   {"play": {"lane": "hat", "pattern": {"residue": [1, [0]]},
             "accent": [{"meter": "half"}, {"meter": "beat"}]}},
   {"voice": {"lane": "hat",
              "where": [{"use": "open", "in": {"residue": [8, [3]]}},
                        {"use": "pedal", "in": {"residue": [8, [4]]}}],
              "else": "closed"}}]}
```

It opens after beat 2, and the pedal shuts it on beat 3. The hat counts in eighth notes here, so there are eight pulses in a bar.

An accent and a voice are two choices. The pedal on beat 3 keeps the accent that beat 3 had. <!-- [verified: Conformance.AllCases] The case is voice-accent-levels. -->

## More of the kit

Here are all four lanes of the table, with the kick:

<!-- live: general-midi piece general-midi -->
```json
{"schemaVersion": 4,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "hat": {"pulse": "1/8", "voices": ["closed", "pedal", "open"]},
   "toms": {"pulse": "1/16", "voices": ["floor", "low", "mid", "high"]},
   "conga": {"pulse": "1/16", "voices": ["low", "mute", "open"]},
   "triangle": {"pulse": "1/16", "voices": ["open", "mute"]}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}, "accent": {"meter": "bar"}}},
   {"play": {"lane": "hat", "pattern": {"residue": [1, [0]]}}},
   {"voice": {"lane": "hat",
              "where": [{"use": "open", "in": {"residue": [8, [3]]}},
                        {"use": "pedal", "in": {"residue": [8, [4]]}}],
              "else": "closed"}},
   {"play": {"lane": "toms", "pattern": {"fixed": [10, 12, 13, 14], "steps": 16}}},
   {"voice": {"lane": "toms", "cycle": ["high", "mid", "low", "floor"]}},
   {"play": {"lane": "conga", "pattern": {"fixed": [0, 3, 4, 6, 7], "steps": 8}}},
   {"voice": {"lane": "conga", "cycle": ["mute", "mute", "open", "low", "low"]}},
   {"play": {"lane": "triangle", "pattern": {"residue": [4, [0, 2, 3]]}}},
   {"voice": {"lane": "triangle",
              "where": [{"use": "open", "in": {"residue": [4, [2]]}}],
              "else": "mute"}}]}
```

- **The toms** come down in turn at the end of each bar. Four hits and four turns fit, so every bar is the same.
- **The congas** have a pattern of half a bar, with a turn for each of its five hits.
- **The triangle** is muted but for the third pulse of each beat, where it rings.

You need not use every sound that a kit has. The lane of toms names four of the six.

Mute a few lanes and listen to one at a time. Then swap two names in a `cycle`: the rhythm stays, and the tune changes.

## From voices to notes

Nowhere does the spec say 42 or 46. A note belongs to the machine and not to the rhythm, so it is the program that plays the spec which has to know it. `midi-engine`, the example engine of this project, writes
a MIDI file. Save the spec above as `general-midi.json` and try:

<!-- runs: midi-engine general-midi.json general-midi.mid --bars 4 -->
```console
$ midi-engine general-midi.json general-midi.mid --bars 4
midi-engine: voice 'low' of lane 'toms' would have note 45, which 'floor' has: use --note toms.floor=N or --note toms.low=N
midi-engine: there is no drum to guess for voice 'mute' of lane 'triangle': use --note triangle.mute=N
```

It guesses what it can from the names. Two it cannot:

- **`floor` is not a name it knows,** so it falls back on the plain tom, which `low` has already. Two voices on one note would sound the same, and that is refused.
- **`mute` it knows for a conga,** and not for a triangle.

So say which notes they are, with the numbers from the table:

<!-- runs: midi-engine general-midi.json general-midi.mid --bars 4 --note toms.floor=41 --note triangle.mute=80 -->
```console
$ midi-engine general-midi.json general-midi.mid --bars 4 --note toms.floor=41 --note triangle.mute=80
kick = 36
hat.closed = 42
hat.pedal = 44
hat.open = 46
toms.floor = 41
toms.low = 45
toms.mid = 47
toms.high = 50
conga.low = 64
conga.mute = 62
conga.open = 63
triangle.open = 81
triangle.mute = 80
wrote general-midi.mid: 152 notes
```

If your machine has another map, give its note for each voice in the same way. The spec does not change.

## An instrument of its own

The kit is on one channel, and some DAWs put all that is on a channel on one instrument. Then the congas are part of the kit, though they have a track. To give them an instrument that you choose, take their lane off
channel 10 by adding `--separate conga`. The program says where they are now:

```text
conga.low = 64, on channel 1 with sound 118
```

The notes are the same, and sound 118 of General MIDI is a tom, since it has congas only in the kit. Put a real conga on that track. [The page of the programs](../command.md#a-drum-with-more-than-one-sound) has the rest.

## What is not a voice

A voice is something that can be different from one hit to the next. Look for that in the manual of your own machine, because an option there can be one of two kinds:

- **Two sounds with a note each** are two voices. The next hit can have the other.
- **Two sounds behind a switch, or a knob, with one note between them,** are not. The machine plays whichever is set, and no note can ask for the other. Name the lane after the sound that you set, and leave the choice out of the spec.

A drum that can be tuned while it plays is a third kind, and has `pitch`, as in [the chapter before](14-one-drum-several-sounds.md#tune-a-drum).

## Try it

The triangle rings on every hit. Give it two voices, `open` and `mute`, in that order. Let it ring on the first beat of each bar only, and be muted everywhere else.

<!-- exercise: ring-once -->
```json
{"schemaVersion": 4,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "triangle": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "triangle", "pattern": {"residue": [4, [0, 2, 3]]}}}]}
```

<details>
<summary>Hint</summary>

It takes two changes: the lane lists its voices, and a `voice` statement chooses. A level of the meter can stand in `in`, where a pattern can.

</details>

<details>
<summary>Answer</summary>

<!-- answer: ring-once -->
```json
{"schemaVersion": 4,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "triangle": {"pulse": "1/16", "voices": ["open", "mute"]}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "triangle", "pattern": {"residue": [4, [0, 2, 3]]}}},
   {"voice": {"lane": "triangle",
              "where": [{"use": "open", "in": {"meter": "bar"}}],
              "else": "mute"}}]}
```

`{"residue": [16, [0]]}` in place of the level sounds the same.

</details>
