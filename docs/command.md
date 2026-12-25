---
class: gated
---

# The programs

Status: current (2026-12-25)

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
usage: groovespec check SPEC [--engine DECLARATION]
       groovespec json  SPEC [--engine DECLARATION]
       groovespec needs SPEC
       groovespec show  SPEC [--bars A-B | --whole-notes A-B]

  check   say whether a spec is valid, or what is wrong and where
  json    print what a spec plays, or why it is refused, as JSON
  needs   print what an engine must have to play a spec, as its declaration
  show    print what sounds, bar by bar

SPEC is a file, or - for standard input.

  --engine DECLARATION   refuse what the engine that file declares cannot play
  --bars A-B             show these bars, counted from 1 through the whole piece
  --whole-notes A-B      the same for a spec with no meter, which has no bars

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
it can play the spec, and one that lacks any of it cannot. It is written in version 4 of the declaration only where it has to
be, for a spec that chooses among voices or tunes a lane.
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
- A lane that chooses among several voices has a row below it, with a letter for the voice of each hit, and a line at the end that says
  what the letters are. [The README](../README.md#voices) has an example.
  <!-- [verified: CommandShow.VoicesHaveARowBelowTheirLane] -->
- A lane that is tuned has a row of steps below it, [such as `+3`](../README.md#tuning), or a list of them where they would touch.
  <!-- [verified: CommandShow.StepsHaveARowBelowTheirLane] -->
- `--bars 8-12` shows those bars only, counted from 1 through the whole piece.
- A spec without an arrangement loops for ever, so you see 16 bars unless you ask for others.
- A spec with no meter has no bars. It is counted in whole notes, and `--whole-notes` takes the place of `--bars`.
  <!-- [verified: CommandShow.WithoutAMeterCountsWholeNotes] -->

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
options:

| Option | What it sets | Unless told |
|---|---|---|
| `--bpm N` | The tempo, in quarter notes a minute | 120 |
| `--note LANE=N` | The MIDI note of a lane. Use it once for each lane | Guessed from the lane's name, or else its `stratum` |
| `--note LANE.VOICE=N` | The same for one of a lane's voices | The first has the lane's note, and another is guessed where General MIDI has that drum, such as an `open` hat |
| `--tuned LANE=N` | The MIDI note a tuned lane has at step 0, or `LANE.VOICE=N`. Each has a channel of its own, since channel 10 cannot be tuned | Must be told |
| `--bars N` | How much to write of a spec that loops | 16 bars |
| `--whole-notes N` | The same, for a spec with no meter | 16 whole notes |
| `--live` | Plays it a block at a time, as an audio callback would. The file is the same | Off |
| `--capabilities` | Prints what this engine can play, for `groovespec check --engine` | |

A hit is as loud as its accent level: 120 for the strongest, then 104 and 88, and 72 for a hit with no accent.
