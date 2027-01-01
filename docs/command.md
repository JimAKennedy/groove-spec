---
class: gated
---

# The programs

Status: current (2027-01-01)

`groovespec` checks a spec, says what is wrong with it, and shows what it plays. `midi-engine` turns one into a
MIDI file, to hear it in a DAW. Everything these programs print below was printed by them: a build fails when
this page and the programs differ.

The specs used here are in [`examples/specs/`](../examples/specs).

## Building them

You need CMake 3.16 and a C++17 compiler. This builds both, from the root of the repository:

```bash
cmake -S examples/midi-engine -B build-examples -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TOOLS=ON
cmake --build build-examples --config Release --parallel
```

`midi-engine` is then in `build-examples/`, and `groovespec` in
`build-examples/_deps/groovespec-build/tools/groovespec/`. With Visual Studio each is in a `Release` folder there.

## `groovespec`

<!-- runs: groovespec --help -->
```console
$ groovespec --help
usage: groovespec check SPEC [--engine DECLARATION] [--seed N]
       groovespec json  SPEC [--engine DECLARATION] [--seed N]
       groovespec needs SPEC
       groovespec page  SPEC [--seed N]
       groovespec roll  SPEC [--seed N]
       groovespec show  SPEC [--bars A-B | --whole-notes A-B] [--seed N]

  check   say whether a spec is valid, or what is wrong and where
  json    print what a spec plays, or why it is refused, as JSON
  needs   print what an engine must have to play a spec, as its declaration
  page    print a web page that lays a spec out, to read, print or send
  roll    print a web page that draws every note by time and pitch, to move about in
  show    print what sounds, bar by bar

SPEC is a file, or - for standard input.

  --engine DECLARATION   refuse what the engine that file declares cannot play
  --bars A-B             show these bars, counted from 1 through the whole piece
  --whole-notes A-B      the same for a spec with no meter, which has no bars
  --seed N               draw what a law leaves to chance from N, not from the spec's seed

Exit code: 0 for a valid spec, 1 for a refused one, 2 for wrong use.
```

A spec that is valid:

<!-- runs: groovespec check toms-build.json -->
```console
$ groovespec check toms-build.json
toms-build.json: valid
```

### `check`: is it right?

`check` gives each thing wrong as file, line, column and a sentence, which most editors turn into a link. Here a
lane was asked for more hits than it has steps:

<!-- runs: groovespec check toms-wrong.json -->
```console
$ groovespec check toms-wrong.json
toms-wrong.json:15:43: euclid: more hits than steps
```

A mistake in how the spec is written stops the reading, so only the first is told. Fix it and check again.
<!-- [verified: CommandCheck.SaysWhatIsWrongAndWhere] -->

**Against an engine.** A valid spec may still ask for more than an engine can play. With `--engine` and the file in
which an engine declares what it plays, `check` tells you all that is missing, at the statement that needs it:
<!-- [verified: CommandCheck.MissingCapabilitiesHavePlaces] -->

<!-- file: examples/specs/small-engine.json -->
```json
{"capabilitiesVersion": 3,
 "operators": ["euclid", "rotate"],
 "accentLevels": 1,
 "arrangement": true,
 "maxEntries": 64}
```

<!-- runs: groovespec check toms-build.json --engine small-engine.json -->
```console
$ groovespec check toms-build.json --engine small-engine.json
toms-build.json:11:6: in passage 'A', lane 'kick' uses the operator 'ref', which this engine does not support
toms-build.json:14:6: in passage 'B', lane 'kick' uses the operator 'ref', which this engine does not support
toms-build.json:16:6: in passage 'B', statement 3 is a process of type 'construction', which this engine does not support
```

### `needs`: what must an engine have?

`needs` turns the question round. It writes the least declaration that is enough for a spec: an engine that has all of
it can play the spec, and one that lacks any of it cannot.
<!-- [verified: CommandNeeds.IsEnoughAndNoMoreThanEnough] -->

<!-- runs: groovespec needs toms-build.json -->
```console
$ groovespec needs toms-build.json
{"capabilitiesVersion": 3,
 "operators": ["euclid", "ref"],
 "accent": true,
 "accentLevels": 1,
 "processes": ["construction"],
 "maxLanes": 3,
 "maxPeriod": 16,
 "pulses": ["1/8", "1/16"],
 "arrangement": true,
 "maxPassages": 2,
 "maxEntries": 2}
```

### `show`: what does it play?

`show` prints a block for each bar and a row for each lane. Bars that repeat are written once, with how many times
they play, so a long piece reads as the places where it changes:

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

- Lanes line up in time. The ride counts in eighths and the kick in sixteenths, so the ride has gaps.
- `--bars 8-12` shows those bars only, counted from 1 through the whole piece.
- A spec without an arrangement loops for ever, so you see 16 bars unless you ask for others.
- A spec with no meter has no bars. It is counted in whole notes, and `--whole-notes` takes the place of `--bars`.
  <!-- [verified: CommandShow.WithoutAMeterCountsWholeNotes] -->

### `page`: how is it laid out?

`page` prints a web page that lays a spec out: its parts, its arrangement, its densities and its rules. Put it in a file and open that in a browser:

```bash
groovespec page density.json > density.html
```

- The file needs nothing else. It runs no script and fetches nothing, so you can send it to someone who has none of these tools. <!-- [verified: CommandPage.StandsAlone] -->
- **Parts** has a row for each lane, with its pulse and whatever else the spec says of it.
- **Arrangement** has the entries in order. An entry with `times` is as many entries, here and wherever a program counts them. Their bars are counted through the whole piece, as `--bars` of `show` counts them. <!-- [verified: CommandPage.TheArrangementIsInOrder] -->
- **Density** is there where the spec has a `grid`. Each cell has its chance in figures, with `none` for `"0/1"` and `all` for `"1/1"`. The shading is as high as the chance, and slopes where it moves. <!-- [verified: CommandPage.TheDensityTableIsTheGrid] -->
  A table with more entries than a sheet of paper has room for is printed in pieces, one under another, each with the names of the lanes. <!-- [verified: CommandPage.ADensityTableTooWideForPaperIsPrintedInPieces] -->
- **Passages** has each lane's rules in words, such as "5 in 16, spread evenly". A spec without passages has them under "What it plays". <!-- [verified: CommandPage.EveryRuleHasItsWords] -->
  Beside them its hits are drawn, eight bars to a row. A solid mark sounds. A hollow one is in the lane's pattern and silent there, through a chance, a break, or a lane that fills in or thins out. <!-- [verified: CommandPage.TheHitsAreThoseThatAreHeard] -->
- Each playing of a passage that sounds different is drawn once, under the numbers of the entries that sound so. <!-- [verified: CommandPage.PlayingsThatSoundAlikeAreDrawnOnce] -->
- It is light or dark as the reader's system is, and black and grey on white in print. [The look of the guide](site-style.md) has its colours.
- A page draws up to 65,536 pulses. Past that it names the bars it leaves out, and `show --bars` prints those. <!-- [verified: CommandPage.ALongPieceIsDrawnAsFarAsAPageHolds] -->
- **Named patterns** has the rule behind each name.
- The title of the spec heads the page. Without one, the name of the file does.

### `roll`: where is every note?

`roll` prints a web page that draws the whole piece as a piano roll, with time along the top, in bars, and notes up the side:

```bash
groovespec roll density.json > density-roll.html
```

- **It is one file that fetches nothing,** like that of `page`. It does run a script of its own, which draws the notes and moves about in them. <!-- [verified: CommandRoll.StandsAlone] -->
- **Every hit that sounds is there,** as chance, processes and the grid leave it. `--seed N` draws another. <!-- [verified: CommandRoll.DrawsWhatIsHeard] -->
- **A row is a semitone** for lanes that play notes, and a note between two semitones stands between their rows. Drums have rows of their own under the notes, one for each sound of each lane.
- **A note is as long as it sounds:** for its length, or until the next one of its lane. One of a lane that says nothing of lengths is a short mark.
- **Colour is the lane, and strength is the loudness.** An accented hit has an outline. There are eight colours, so a ninth lane and those after it are grey.
- **To move about,** choose a section, press its name over the bars, or press or drag on the small picture of the whole piece. Scroll as anywhere, and hold Ctrl or Command as you do to zoom.
  With the notes in focus, `+` and `-` zoom, `[` and `]` go to the section before and after, and `0` shows the whole.
- **To see one part,** press `only` beside its lane, or give each lane a staff of its own.
- Point at a note for its name, bar, beat, loudness and length. A table under the notes counts the hits of each lane in each section.
- A spec without an arrangement loops for ever, so you see 16 bars, or 16 whole notes where it has no meter. <!-- [verified: CommandRoll.ALoopHasSixteenBars] -->
- A roll looks through about half a million pulses, silent ones included, and says so where the piece goes on. <!-- [verified: CommandRoll.ALongPieceIsDrawnAsFarAsARollHolds] -->

### `json`: the result, for a program

`json` prints the hits of every lane as JSON, in the form the Python evaluator returns, or the refusals. It takes
`--engine` too. [The language design](language-design.md) defines each member in its section 4.3.

<!-- runs: groovespec json toms-wrong.json -->
```console
$ groovespec json toms-wrong.json
{"refused": [{"kind": "invalid-argument", "pointer": "/passages/B/statements/2/play/pattern", "line": 15, "column": 43, "reason": "euclid: more hits than steps"}]}
```

### In a script

The exit code is 0 for a valid spec, 1 for a refused one, and 2 when the program was used wrongly or could not read a
file. So this stops a commit that would add a broken spec:
<!-- [verified: Command.WrongUse] -->

```bash
groovespec check grooves/verse.json || exit 1
```

## `midi-engine`

An engine small enough to read, in [`examples/midi-engine/`](../examples/midi-engine). It writes a MIDI file with a
track for each lane on channel 10, so that a DAW plays them as drums and can mute one alone.

<!-- runs: midi-engine toms-build.json toms-build.mid --bpm 96 -->
```console
$ midi-engine toms-build.json toms-build.mid --bpm 96
ride = 51
kick = 36
toms = 45
wrote toms-build.mid: 153 notes
```

It prints the MIDI note it gave each lane. A spec says nothing of tempo or of which drum a lane is, so those are
options.

It guesses a lane's note from its name: `kick`, `open_hat` and `ride` are drums it knows. For another name it goes by the lane's
`stratum`, which says how high the drum sounds beside the others, `"low"`, `"mid"` or `"high"`, and takes a kick, a snare or a hat for it:

```json
{"boom": {"pulse": "1/16", "stratum": "low"}}
```

Where neither says, it plays a wood block and tells you so. It also tells you when two lanes have the same note, since you could
not tell them apart. Give one another note with `--note`:

| Option | What it sets | Unless told |
|---|---|---|
| `--bpm N` | The tempo, in quarter notes a minute | 120 |
| `--note LANE=N` | The MIDI note of a lane. Use it once for each lane | Guessed, as above |
| `--bars N` | How much to write of a spec that loops | 16 bars |
| `--whole-notes N` | The same, for a spec with no meter | 16 whole notes |
| `--live` | Plays it a block at a time, as an audio callback would. The file is the same | Off |
| `--capabilities` | Prints what this engine can play, for `groovespec check --engine` | |

The file has a marker at the start of each entry of an arrangement, such as `field 3 of 28`, the third time that `field` plays. Its bars are those of the spec's meters, so each entry starts on a bar line in a DAW. Where an entry ends within a bar, its last bar is only as long as what is left: after six bars of 4/4 and a half, a bar of 2/4.
MIDI can write a bar only in halves, quarters, eighths and so on. Where what is left is no such length, as 2/3 of a whole note is not, the engine takes the shortest bar that holds it, down to 64ths, and leaves a rest at its end. Everything after the rest is that much later, and
it says so: `entry 2, 'rest', ends with a bar of 43/64 and a rest of 1/192 of a whole note`.

If the bar lines miss the markers, your DAW may have left the file's time signatures out. [The guide says what to do](guide/08-is-it-right.md#if-the-bars-do-not-line-up-in-your-daw).

A hit is as loud as its accent level: 120 for the strongest, then 104 and 88, and 72 for a hit with no accent. A lane with `dynamics` is as loud as [its marks say](#a-drum-with-more-than-one-sound).

## A drum with more than one sound

Everything above is for drums with one sound each. A spec can also give a lane several voices, such as a hat that opens, or
tune it. [The README](../README.md#voices) shows how to write that, and `examples/specs/` has the two specs used here.

`show` puts a row under a lane that chooses, with a letter for the voice of each hit, and says below what the letters are:
<!-- [verified: CommandShow.VoicesHaveARowBelowTheirLane] -->

<!-- runs: groovespec show voices.json --bars 1-1 -->
```console
$ groovespec show voices.json --bars 1-1
bar 1
  hat   x.x.x.x.x.x.x.x.
        c c c c c c c o
  toms  x..x..x..x..x...
        l  l  h  l  l

x hit, . silent
hat: c closed, o open
toms: l low, h high
```

Under a tuned lane it puts the steps, from the drum's own sound at 0, or a list of them where they would touch:
<!-- [verified: CommandShow.StepsHaveARowBelowTheirLane] -->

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

A lane that plays notes has its steps in the same way, and the last lines say which note they are counted from:
<!-- [verified: CommandShow.NotesSayWhatTheyAreCountedFrom] -->

<!-- runs: groovespec show scale.json --bars 1-1 -->
```console
$ groovespec show scale.json --bars 1-1
bar 1
  cello  x.xx.xx.
         (0, +4, +7, +12, -1)

x hit, . silent
cello: steps of 1/12 octave from C3
```

A lane that changes as it plays is drawn as it is in each bar: <!-- [verified: CommandShow.ALaneIsDrawnAsItIsInEachBar] -->

<!-- runs: groovespec show turning.json --bars 2-3 -->
```console
$ groovespec show turning.json --bars 2-3
bar 2
  cello  x.xx.xx.
         (+1, +6, +12, +4, -5)
bar 3
  cello  x.xx.xx.
         (+1, +6, +11, +4, -4)

x hit, . silent
cello: steps of 1/24 octave from C3
```

`needs` counts the changes of the lane that has the most, in `"maxChanges"`. For any lane that plays notes it asks for the lowest and the highest note the lane could be given, in `"notes"`. The `range` is about drums that are tuned, and the cello of `scale.json` needs none: <!-- [verified: CommandNeeds.AsksForTheNotesOfALaneThatPlaysThem] -->

<!-- runs: groovespec needs scale.json -->
```console
$ groovespec needs scale.json
{"capabilitiesVersion": 6,
 "operators": ["euclid", "ref", "residue"],
 "accent": false,
 "processes": [],
 "pitch": {"units": ["1/12 octave"], "range": [0, 0], "notes": ["C2", "C4"]},
 "maxLanes": 1,
 "maxPeriod": 8,
 "pulses": ["1/8"],
 "arrangement": false}
```

A lane that says how long its notes last, or how loud they are, has a row for each: <!-- [verified: CommandShow.LengthsAndDynamicsHaveRowsOfTheirOwn] -->

<!-- runs: groovespec show line.json --bars 1-1 -->
```console
$ groovespec show line.json --bars 1-1
bar 1
  cello  X..x..x.
         0  +7 +3
         (1/8, 1/8, 1/2)
         pp mf ff

X strongest accent, x hit, . silent
cello: steps of 1/12 octave from C3
cello: lengths in whole notes
```

For voices or a tuned drum `needs` asks for an engine that has them:

<!-- runs: groovespec needs voices.json -->
```console
$ groovespec needs voices.json
{"capabilitiesVersion": 4,
 "operators": ["euclid", "residue"],
 "accent": false,
 "processes": [],
 "maxVoices": 2,
 "maxLanes": 2,
 "maxPeriod": 48,
 "pulses": ["1/16"],
 "arrangement": false}
```

`midi-engine` writes a note for each voice. It guesses the note from the voice's name where General MIDI has that drum, such as
an `open` hat or a `low` tom. The first in the lane's list, if its name is no such drum, has the note the lane would have without
voices. For any other, or where two voices would have the same note, it tells you the option to use:

<!-- runs: midi-engine voices.json voices.mid --bars 4 -->
```console
$ midi-engine voices.json voices.mid --bars 4
hat.closed = 42
hat.open = 46
toms.low = 45
toms.high = 50
wrote voices.mid: 52 notes
```

Every drum is on channel 10, and some DAWs put all of one channel on one instrument, whatever tracks it comes from. `--separate` gives a lane
a channel of its own, so that it can have its own instrument, or one voice of a lane, which then has a track of its own too:

<!-- runs: midi-engine voices.json voices.mid --bars 4 --separate toms --separate hat.open=120 -->
```console
$ midi-engine voices.json voices.mid --bars 4 --separate toms --separate hat.open=120
hat.closed = 42
hat.open = 46, on channel 1 with sound 120
toms.low = 45, on channel 2 with sound 118
toms.high = 50, on channel 2 with sound 118
wrote voices.mid: 52 notes
```

The notes stay as they were. The sound is one of General MIDI's 128, as its list numbers them, and is guessed from the name unless you give it. Only channel 10 has the drum kit, so for a real
conga, say, put the instrument you want on that track.

A tuned lane has a channel of its own, since channel 10 cannot be tuned. Only you know which note its own sound is:

<!-- runs: midi-engine tuned.json tuned.mid -->
```console
$ midi-engine tuned.json tuned.mid
midi-engine: lane 'bass' is tuned, and its pitch has no origin, so it needs the note of its step 0: use --tuned bass=N
```

<!-- runs: midi-engine tuned.json tuned.mid --tuned bass=36 -->
```console
$ midi-engine tuned.json tuned.mid --tuned bass=36
bass = 36 at step 0, on channel 1
wrote tuned.mid: 48 notes
```

In a DAW, put the instrument you want on that track. Step 0 plays the note you gave, and where steps are semitones each step up is the next key.

A lane that plays notes needs no option, since the spec says which notes they are. It too has a channel of its own, with the sound of General MIDI that its name suggests, or a
piano:

<!-- runs: midi-engine line.json line.mid --bars 4 -->
```console
$ midi-engine line.json line.mid --bars 4
cello = C3 at step 0, on channel 1
wrote line.mid: 12 notes
```

- **A pitch between two keys** is the nearest key with the pitch wheel turned, over the 2 semitones that synthesizers start with. A quarter tone is exact, and any other
  pitch is within a fortieth of a cent. If yours sounds out of tune, set the bend range of its instrument to 2 semitones.
- **What the wheel cannot do.** It turns the whole channel, so a note still fading away when the next one starts is bent along with it. A sound with a short release
  hides this. A tuned drum rings on, so there you may hear it.
- **Lengths** are those of the spec, each cut short where the lane's next note starts, or the piece ends. A lane of notes that gives none holds each for one of its pulses.
- **Dynamics** go from velocity 16 for `ppp` to 112 for `fff`, and an accent adds up to 15.
- MIDI has 16 channels and drums take one, so tuned drums, lanes of notes and what is separate can be 15 together. A tuned lane that has several voices takes one for each.

`examples/pieces/two-fields.json` has all of this: a cello in quarter tones over a drum, whose line moves from one scale to another.
`examples/pieces/gathering.json` is written as densities: four lanes over four sections, with sieves whose moduli change on the way.
`examples/pieces/two-chords.json` leans on one chord and then on another: a flute and a cello take both from the same sieves, each counted from the chord's own note. `--bpm 84` makes the file beside it.

| Option | What it sets | Unless told |
|---|---|---|
| `--note LANE.VOICE=N` | The MIDI note of one of a lane's voices | Guessed, or refused |
| `--tuned LANE=N` | The MIDI note of a tuned drum's step 0, or of one voice of it with `LANE.VOICE=N` | Refused |
| `--separate LANE` or `--separate LANE=N` | A channel of its own for a drum that is not tuned, or for one voice of it with `LANE.VOICE`, and its sound, from 1 to 128. Use it once for each | On channel 10, with the other drums |

## Hits left to chance

A spec can keep each hit of a lane by chance, with a `law`. This one keeps about half of a hat's hits between the beats:

<!-- file: examples/specs/chance.json -->
```json
{"schemaVersion": 5,
 "comment": "A hat that leaves out some of its hits between the beats, by chance",
 "seed": 7,
 "meter": "4/4",
 "ensemble": {"lanes": {"hat": {"pulse": "1/16"}, "kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "hat", "pattern": {"euclid": [16, 16]}}},
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"law": {"lane": "hat", "keep": "1/2", "in": {"residue": [4, [1, 2, 3]]}}}]}
```

The draws come from the spec's `seed`, so it plays the same every time and in every engine. `show` prints what is kept:
<!-- [verified: CommandShow.AgreesWithHeardOverEveryCase] -->

<!-- runs: groovespec show chance.json --bars 1-2 -->
```console
$ groovespec show chance.json --bars 1-2
bar 1
  hat   xxx.x.x.x..xxx..
  kick  x...x...x...x...
bar 2
  hat   x..xx...xxxxx..x
  kick  x...x...x...x...

x hit, . silent
```

To look for a draw you like, give another seed with `--seed`. `json`, `check` and `midi-engine` take it too. Then write the number into the spec as its
`seed`, and it plays that for good: <!-- [verified: CommandSeed.PlaysAsTheDocumentWithThatSeed] -->

<!-- runs: groovespec show chance.json --bars 1-2 --seed 8 -->
```console
$ groovespec show chance.json --bars 1-2 --seed 8
bar 1
  hat   xx.xx.xxx...xxxx
  kick  x...x...x...x...
bar 2
  hat   x...x.xxx..xx.x.
  kick  x...x...x...x...

x hit, . silent
```

A spec that has a law must have a `seed` of its own, whatever you give with `--seed`.
<!-- [verified: CommandSeed.DoesNotStandInForTheDocuments] -->

`json` gives every hit as if there were no law, and the law beside them, because what is drawn may never repeat. To list what is kept, use `show`, or write a MIDI file:

<!-- runs: midi-engine chance.json chance.mid --bars 4 --seed 8 -->
```console
$ midi-engine chance.json chance.mid --bars 4 --seed 8
hat = 42
kick = 36
wrote chance.mid: 57 notes
```

Where a `grid` gives the lanes a chance in each section ([the README](../README.md#densities) shows how), `show` lists the grid's chances last, for the entries it shows. A law of a passage's own is not among them: <!-- [verified: CommandShow.AGridIsToldByEntry] -->

<!-- runs: groovespec show density.json --bars 3-4 -->
```console
$ groovespec show density.json --bars 3-4
entry 2, A, bar 1 of 2
  block  . . . . . x x .
  rim    ..x.........x..x
entry 2, A, bar 2 of 2
  block  . . x . . x x .
  rim    x..xxxxxxxxxxxxx

x hit, . silent
grid, entry 2, A: block 1/2, rim 1/16 to 1/1
```

`json` has them in the `laws` of each entry. `needs` asks for `"grid"`, and for `"movingKeep"` where a chance moves: <!-- [verified: CommandNeeds.IsEnoughAndNoMoreThanEnough] -->

<!-- runs: groovespec needs density.json -->
```console
$ groovespec needs density.json
{"capabilitiesVersion": 7,
 "operators": ["euclid"],
 "accent": false,
 "processes": [],
 "laws": ["keep"],
 "movingKeep": true,
 "grid": true,
 "maxLanes": 2,
 "maxPeriod": 8,
 "pulses": ["1/8", "1/16"],
 "arrangement": true,
 "maxPassages": 1,
 "maxEntries": 3}
```

A law can also draw which voice, or which step, each hit takes, by weight. Here the hat is closed five times in eight, and the bass drum is seldom far from its own sound:

<!-- file: examples/specs/drawn.json -->
```json
{"schemaVersion": 5,
 "comment": "A hat that opens now and then, and a bass drum that seldom leaves its own sound",
 "seed": 7,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "hat":  {"pulse": "1/16", "voices": ["closed", "pedal", "open"]},
   "bass": {"pulse": "1/16", "pitch": {"unit": "1/12 octave", "range": [-3, 3]}}}},
 "statements": [
   {"play": {"lane": "hat", "pattern": {"euclid": [16, 16]}}},
   {"law": {"lane": "hat", "voice": {"closed": 5, "pedal": 1, "open": 2}}},
   {"play": {"lane": "bass", "pattern": {"euclid": [5, 16]}}},
   {"law": {"lane": "bass", "pitch": {"0": 5, "3": 1, "-2": 1}}}]}
```

`show` has a row for each, as it has when a statement chooses them:

<!-- runs: groovespec show drawn.json --bars 1-2 -->
```console
$ groovespec show drawn.json --bars 1-2
bar 1
  hat   xxxxxxxxxxxxxxxx
        ccpppccccocccccc
  bass  x..x..x..x..x...
        +3 +3 0  0  0
bar 2
  hat   xxxxxxxxxxxxxxxx
        cccooopcpcoccccc
  bass  x..x..x..x..x...
        0  0  -2 +3 0

x hit, . silent
hat: c closed, p pedal, o open
bass: steps of 1/12 octave
```

<!-- runs: midi-engine drawn.json drawn.mid --tuned bass=36 -->
```console
$ midi-engine drawn.json drawn.mid --tuned bass=36
hat.closed = 42
hat.pedal = 44
hat.open = 46
bass = 36 at step 0, on channel 1
wrote drawn.mid: 336 notes
```

In a passage a law also says what happens when the passage plays again. This one draws the snare's quiet hits anew:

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

With `"again": "repeat"` in its place, the second entry would be as the first. A piece in [`examples/pieces/`](../examples/pieces) uses all of this: `by-chance.json`
has a groove that comes back four times, never quite the same. To hear it, tune its bass: <!-- [verified: Conformance.TheReadmeRepeatsAndRedraws] -->

```bash
build-examples/midi-engine examples/pieces/by-chance.json by-chance.mid --tuned bass=36 --bpm 112
```

`needs` asks for an engine with the kinds of law the spec has, such as `"laws": ["pitch", "voice"]`. [Section 3.10 of the language design](language-design.md) has the rules and how a hit is drawn.
