---
class: gated
---

# M012 — design: the later paths

**Slices:** M012/S01 to M012/S04 of `docs/plans/guide/ledger.md`

## The chapters

Two paths follow "Your own engine" in the list. No chapter is renumbered, and no address changes.

| Path, and what it says at its start | Versions up to | Chapters |
|---|---|---|
| **One drum, several sounds.** You know the drum path. This adds a choice of sound. | 4 | 14. One drum, several sounds; 15. The drums of General MIDI |
| **Chance and sieves.** This goes beyond a fixed drum rhythm. For drums alone, go back to the drum path, which links to chapter 1. | 7 | 16. Chance; 17. Repeat or redraw; 18. A scale from a sieve; 19. A piece: two fields; 20. A field that changes |

- **14** names a hat's sounds, opens it by position, takes toms in turn, and tunes a drum by a few steps.
- **15** goes from the drum map of General MIDI to lanes and voices, and then to its notes with `midi-engine --note`.
- **16** thins a hat with `keep`, keeps the beats with `in`, draws voices by weight, and says what the seed decides.
- **17** plays one passage twice with `repeat` and twice with `redraw`, in two boxes one under the other, each showing both playings. Then `loop`.
- **18** starts from a tuned drum, gives it an origin and a sieve for a scale, draws from it, and moves to other moduli in the next passage with `like`.
- **19** makes a whole piece a section at a time, as chapters 9 to 11 do.
- **20** changes a sieve within a passage with `then` and `moduli`, moves a chance over a span of bars, and gives chances by lane and section in a `grid`. It ends with the whole of `examples/pieces/gathering.json`, which
  the owner approved in M011.

Each ends with an exercise and a model answer.

## A later chapter builds on a spec the reader has met

A marker names it: `<!-- live: open-hat builds on 02-patterns-from-parts/some-name -->`. The first spec of each chapter on these paths must have one. A test takes out what the path adds,
which is `voices`, `pitch`, `lengths` and `dynamics` of a lane, the statements that choose them, laws and the seed, and compares every onset with those of the spec named.

## What the page gains

Today it ignores everything but a hit's lane, time and accent.

| | A drum spec | A lane with voices or steps | A lane with an origin |
|---|---|---|---|
| Heard | As now | The drum of each voice, by the table `midi-engine` has; a step changes the speed of the sample | A plain plucked tone made in the page, with its length and dynamic |
| Seen | As now | A letter or a number under each mark: `c` and `o` for closed and open, `+3` for a step | A mark as high as its pitch and as wide as its length |
| Said to a screen reader | As now | The voice or step of each hit | The same |
| Compared in an exercise | As now | Voices and steps too | Lengths and dynamics too |

No control is added, not even for the seed, which is changed in the text. The test that a writer of drums sees nothing new stays as it is.

## The drums of General MIDI

The owner chose the drum map of General MIDI over one maker's machine. Its 47 sounds have a note each, from 35 to 81, on channel 10, and many instruments have more than one:

| Instrument | Sounds, by note |
|---|---|
| Hat | closed 42, pedal 44, open 46 |
| Toms | low floor 41, high floor 43, low 45, low-mid 47, hi-mid 48, high 50 |
| Conga | mute high 62, open high 63, low 64 |
| Triangle | mute 80, open 81 |

Each is chosen hit by hit, so each is a voice. The chapter also says what a machine of one's own may add: an option set by a switch, where two sounds share a note, is no voice, since no spec can change it as it plays.
The source is Jeffrey Hass's *Introduction to Computer Music*, which has the whole map. It gets an entry in `docs/references.md`. No text or figure of it is copied.

## Ways not taken

| Way | Why not |
|---|---|
| One long path for everything later | Someone with a drum machine would have to pass through chance |
| A button that tries another seed | The page would have a control that drums do not need, and the text already does it |
| Voices told apart by colour | It would be the only sign of them for someone who cannot see it |
| One maker's drum machine | Its notes would serve the few who own it. Most machines and programs know the map |

## Order

S01, S02, S03, S04. S01 brings voices and steps to the page, and S03 notes, lengths and dynamics. S04 needs nothing more of it.
