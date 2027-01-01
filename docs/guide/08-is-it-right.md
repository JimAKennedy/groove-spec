---
class: gated
---

# Is it right?

**Path: Drums.** Everything here is for drums. You need nothing else to write them.

The page has checked everything you wrote until now. This chapter is about doing the same with files of your own: in a terminal, in an editor, and against the engine that is to
play them.

A spec can be wrong in three ways. It may break the rules of the language. It may be a good spec that your engine cannot play. Or it may be good, and playable, and not what you meant. There is a
tool for each.

## Get the command

You need CMake and a C++17 compiler. In a copy of the repository:

```bash
cmake -S . -B build-command -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TESTS=OFF
cmake --build build-command --config Release --parallel
```

The program is `groovespec`, in `build-command/tools/groovespec/`. The files used below are in [`examples/specs/`](../../examples/specs).

## Does it follow the rules?

<!-- runs: groovespec check toms-wrong.json -->
```console
$ groovespec check toms-wrong.json
toms-wrong.json:15:43: euclid: more hits than steps
```

Read it from the left: the file, the line, the column, and what is wrong there. Most terminals and editors turn the first part into a link. The place is that of the smallest value
the sentence is about, here the pattern that asks for too much.

One mistake is told at a time, the first. <!-- [verified: CommandCheck.SaysWhatIsWrongAndWhere] --> Put it right, and check again. This one has two:

<!-- live: two-mistakes refused -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {"kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kik", "pattern": {"euclid": [17, 16]}}}]}
```

The library says `undeclared lane: kik`. When you have mended the name, it goes on to the pattern.

A spec with nothing wrong gets one word:

<!-- runs: groovespec check toms-build.json -->
```console
$ groovespec check toms-build.json
toms-build.json: valid
```

## Let your editor help

An editor that knows the schema of the language offers you the words that fit where you are typing, and underlines those that do not. In VS Code, put this in `.vscode/settings.json`, and give your
specs names that end in `.groove.json`:

```json
{"json.schemas": [
  {"fileMatch": ["*.groove.json"],
   "url": "https://raw.githubusercontent.com/JimAKennedy/groove-spec/main/schema/groove-spec.schema.json"}]}
```

Type `{"process": {"type": ` in a list of statements, ask for suggestions, and the processes are listed. Some of them, such as `transition`, are names the language has set aside for later. They are
refused as unsupported until then.

The schema knows how a spec is written, and not what it means. Your editor will find nothing wrong with `toms-wrong.json`. So use both: the editor while you write, and `check` when you have
written.

## Can your engine play it?

An engine says what it can play in a file, its declaration. This is one for a small engine:

<!-- file: examples/specs/small-engine.json -->
```json
{"capabilitiesVersion": 3,
 "operators": ["euclid", "rotate"],
 "accentLevels": 1,
 "arrangement": true,
 "maxEntries": 64}
```

Give it to `check`, and a good spec may be refused after all. This time you are told everything that is missing, so that you can choose what to change: <!-- [verified: CommandCheck.MissingCapabilitiesHavePlaces] -->

<!-- runs: groovespec check toms-build.json --engine small-engine.json -->
```console
$ groovespec check toms-build.json --engine small-engine.json
toms-build.json:11:6: in passage 'A', lane 'kick' uses the operator 'ref', which this engine does not support
toms-build.json:14:6: in passage 'B', lane 'kick' uses the operator 'ref', which this engine does not support
toms-build.json:16:6: in passage 'B', statement 3 is a process of type 'construction', which this engine does not support
```

`needs` asks the other way round. It writes the least that an engine must have for this spec: <!-- [verified: CommandNeeds.IsEnoughAndNoMoreThanEnough] -->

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

## Is it what you meant?

No tool can know that, but `show` prints what will sound, so that you can look. Here are the bars around the place where the toms come in:

<!-- runs: groovespec show toms-build.json --bars 8-12 -->
```console
$ groovespec show toms-build.json --bars 8-12
entry 1, A, bar 8 of 8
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

It is the grid of these pages as text. Bars that repeat are written once, so a long piece reads as the places where it changes.

`page` lays the whole piece out as a web page, with its lanes and the order of its passages. Put it in a file, and open that in a browser or send it to someone: <!-- [verified: CommandPage.StandsAlone] -->

```bash
groovespec page toms-build.json > toms-build.html
```

`roll` draws every hit of the piece instead: time and its bars run along the top, and notes or drums up the side. You can zoom in, go from section to section, and hide lanes. <!-- [verified: CommandRoll.DrawsWhatIsHeard] -->

```bash
groovespec roll toms-build.json > toms-roll.html
```

And you can listen. The example engine writes a MIDI file, with a track for each lane, to drop into a DAW:

<!-- runs: midi-engine toms-build.json toms-build.mid --bpm 96 -->
```console
$ midi-engine toms-build.json toms-build.mid --bpm 96
ride = 51
kick = 36
toms = 45
wrote toms-build.mid: 153 notes
```

[The programs](../command.md) says how to build it, and has every option.

### If the bars do not line up in your DAW

The file also holds the tempo, the time signatures, and a marker where each entry of the arrangement starts. A DAW may leave some of that out when it brings a file into a project that is already open, and keep the project's own tempo and bars.
The notes and the markers are then still in the right places, but the bar lines are not: a passage of six and a half bars seems to end in the middle of one.

- **Open the file as a new project,** where your DAW can. Then there is no other tempo or time signature to keep.
- **Or look for a setting about importing MIDI files.** In Cubase it is *Ignore Master Track Events on Merge*, in the preferences under MIDI, MIDI File. Turn it off and import the file again. The project then takes its tempo and bars from the file, so take care with a project that has music in it.

To see whether it worked, look at the tempo, which here is 96, and at whether each marker is on a bar line.

## In a program

`json` prints the result for another program to read, or why there is none:

<!-- runs: groovespec json toms-wrong.json -->
```console
$ groovespec json toms-wrong.json
{"refused": [{"kind": "invalid-argument", "pointer": "/passages/B/statements/2/play/pattern", "line": 15, "column": 43, "reason": "euclid: more hits than steps"}]}
```

The exit code of each command is 0 for a good spec, 1 for a refused one, and 2 when the command itself was used wrongly. <!-- [verified: Command.WrongUse] --> So a script, or the checks of
your own repository, can stop on a spec that is wrong.

## Try it

Nothing here breaks a rule, and yet it is not what was meant. The plan was:

- the clap on beats 2 and 4
- the toms coming in over the first four bars, and whole when bar 5 begins
- the hat silent in every fourth bar

Look at the grid, find what is not so, and mend it. There are three mistakes.

<!-- exercise: not-what-was-meant -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "clap": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"},
   "toms": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "clap", "pattern": {"residue": [8, [2]]}}},
   {"play": {"lane": "hat", "pattern": {"residue": [4, [2]]}}},
   {"play": {"lane": "toms", "pattern": {"euclid": [5, 16]}}},
   {"process": {"type": "break", "lanes": ["hat"],
                "every": {"bars": 3}, "length": {"bars": 1}}},
   {"process": {"type": "construction", "lane": "toms", "span": [1, 5]}}]}
```

<details>
<summary>Hint</summary>

Beat 2 is pulse 4. A break is the last part of its cycle. A span counts the bars that have passed, so it starts from 0.

</details>

<details>
<summary>Answer</summary>

<!-- answer: not-what-was-meant -->
```json
{"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "clap": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"},
   "toms": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}},
   {"play": {"lane": "clap", "pattern": {"residue": [8, [4]]}}},
   {"play": {"lane": "hat", "pattern": {"residue": [4, [2]]}}},
   {"play": {"lane": "toms", "pattern": {"euclid": [5, 16]}}},
   {"process": {"type": "break", "lanes": ["hat"],
                "every": {"bars": 4}, "length": {"bars": 1}}},
   {"process": {"type": "construction", "lane": "toms", "span": [0, 4]}}]}
```

</details>
