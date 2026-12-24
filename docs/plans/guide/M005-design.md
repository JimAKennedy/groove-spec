---
class: gated
---

# M005 — design: the command and the example engine

**Slices:** `M005/S01`, `M005/S02` and `M005/S03` in `docs/plans/guide/ledger.md`
**Classification:** architectural. Two new programs, on a library that has had none.
**Review:** approved 2026-12-24, with the count of repeats added. See `M005-decisions.md`.

One design for three slices, since S02 and S03 stand on what S01 makes. `vision.md` says what the
programs are for; this says what they look like. S04 needs no design of its own, and S05's question
is one for the ear.

## The command

It lives in `tools/groovespec/` and is built when this repository is the top project
(`GROOVESPEC_BUILD_TOOLS`). All of it but `main.cpp` is a small internal library, so that the tests can call it
and the JavaScript interface of M006 can reuse its JSON writer. It uses the library's public headers, and the
library's internal JSON parser for one thing: finding the line of a refusal that has no position.

```
groovespec check SPEC [--engine DECLARATION]
groovespec json  SPEC [--engine DECLARATION]
groovespec needs SPEC
groovespec show  SPEC [--bars A-B | --whole-notes A-B]
```

`SPEC` is a file, or `-` for standard input.

| Exit | When | Where the text goes |
|---|---|---|
| 0 | The spec is valid, and the engine, if named, can play it | standard output |
| 1 | It is refused | `check` and `json`: standard output, since the refusal is what was asked for. `needs` and `show`: standard error |
| 2 | Wrong use: an unknown option, a file that cannot be read, a declaration that is itself wrong, or a range there is nothing in | standard error |

**A refusal** is one line, in the form editors turn into a link:

```
my.json:4:41: euclid: more hits than steps
```

**A missing capability has no position in the language,** so the command finds one:

| Missing | Placed at |
|---|---|
| Anything a statement needs | that statement |
| `lanes` | `ensemble.lanes` |
| `passages` | `passages` |
| `arrangement`, `entries` | `arrangement` |

**`json`** writes what the Python evaluator returns, and adds `line`, `column` and `reason` to a refusal.
`tools/compare_command.py` runs both over every conformance case, and the `conformance` token runs it
after the Python cases, building the command first.

**`needs`** asks the library, and does not count for itself. It starts from a declaration that allows
nothing, checks the spec against it, adds what is reported missing, and repeats until nothing is.
So it can ask for no more than the spec needs, and cannot disagree with `check`.

## The grid

From a mock-up run on a real spec, of a ride in eighths over a kick in sixteenths, with toms that build
over three bars:

```
entry 1, A, bars 1-2 of 2 (2 times)
  ride  X x X x X x X x
  kick  X...x...x...x...
entry 2, B, bar 1 of 4
  ride  X x X x X x X x
  kick  X...x...x...x...
  toms  ................
entry 2, B, bar 2 of 4
  ride  X x X x X x X x
  kick  X...x...x...x...
  toms  x...............
entry 2, B, bar 3 of 4
  ride  X x X x X x X x
  kick  X...x...x...x...
  toms  x..x..x.........
entry 2, B, bar 4 of 4
  ride  X x X x X x X x
  kick  X...x...x...x...
  toms  x..x..x..x..x...
```

- `X` is the strongest accent, `2`, `3` and on the weaker ones, `x` a hit with none, `.` a pulse that is silent. A
  legend names those that appear.
- **Lanes line up in time.** A lane with a longer pulse has gaps between its characters. Where lining up would take
  more than 128 columns, as with some pulses that share little, each lane is written without gaps and
  the heading says that the columns do not line up.
- **Bars that are the same are written once,** as `bars 1-8 of 16 (8 times)`, so that they can be counted. A long piece reads as the places where it changes.
- Without an arrangement the default is bars 1 to 16, since the piece loops for ever. With one it is all of it.
- An entry with no meter is counted in whole notes, and says so. `--bars` is refused for a spec with no
  meter anywhere, and names `--whole-notes`.
- More than a million pulses are not worked out: the command says so and asks for a range.

## The example engine

`examples/midi-engine/`, a CMake project of its own:

| File | What it shows |
|---|---|
| `engine.h`, `engine.cpp` | The declaration; reading and refusing; playing ahead with `hitsOf`; playing live with `heard` |
| `midi_file.h`, `midi_file.cpp` | Writing the file. Nothing about groove specs |
| `main.cpp` | The options |
| `test/` | A program that plays each case both ways and counts allocations, and a Python script that reads the MIDI back |

```
midi-engine SPEC OUT.mid [--bpm 120] [--bars 16 | --whole-notes 16] [--note LANE=NUMBER]... [--live]
midi-engine --capabilities
```

- **The file:** one track for each lane, named after it, all on channel 10, so a DAW shows and mutes them
  apart. 960 ticks to a quarter note, the tempo, and the time signature where MIDI can write the meter.
- **Notes:** from the lane's name where it has a word such as kick, snare, hat, ride or tom in it; else from its
  stratum: 36, 38 and 42; else 76, a wood block. The program prints which it chose.
- **Velocity:** 120, 104 and 88 for accent levels 1 to 3, and 72 for a hit with none.
- **It declares** every operator and process, arrangements, 3 accent levels, 16 lanes, a period of 4,096, 64 passages and
  1,024 entries. `--capabilities` prints that, so `groovespec check --engine` can use it. A piece too long for a MIDI
  file is refused in the engine's own words, since a declaration cannot limit length.
- **Live** is a player that is handed blocks of time, as an audio callback is, and asks `heard` about each pulse in
  them. `--live` writes the file that way. The two files must be the same, byte for byte.
- **The times are checked against the Python evaluator,** which shares no code with the library.

## Alternatives set aside

| | Why not |
|---|---|
| The command adds positions to the library's own refusals | It changes what §4.3 says a refusal holds, for the sake of one program |
| `needs` counts lanes, periods and levels itself | Two places would decide what a capability is |
| The grid as one long row for each lane | 64 bars do not fit, and what changes is hard to find |
| One MIDI track for the kit | A DAW could not mute one lane |
