# Notes on writing Nachorripsis from the brief

The figures for seed 1957 below come from `make_spec.py`, which applies the draw rules of section 3.10 of the
language document. No validator was run, so that the spec is accepted by a reader is not tested.

## How the brief became the spec

- One passage, `field`, played by one entry with `length` 13/2 and `times` 28.
- Seven lanes with a pulse of 1/32. Each plays every pulse, and a grid cell keeps a hit with a chance.
- Chance = sounds per bar / 32, written over 64 so that the halves in the table stay whole: 3.5 becomes 7/64.
- Pitch is `"any"` over a range in semitones from the voice's lowest note. Lengths are weighted 2 : 2 : 1.
- `"again": "redraw"` everywhere, and seed 1957.

## Where the brief was silent or ambiguous

1. **Does a note ring into a silent section?** Sections 8 and 24 are "complete silence", but nothing says whether a
   note begun before one stops at its edge. In the language it does not. With this seed the brass and
   arco ring 3/32 of a whole note into section 8 and the oboe 1/32, and the flute rings 3/32 into section 24.
   I left this. No note begins in either section.
2. **The result depends on names the brief does not give.** Draws are made from the seed, the passage name and the
   lane name. So "seed 1957 makes the result the same each time" holds for this file only: another writer who
   calls the lane `flutes` gets other notes. I chose `field`, `flute`, `oboe`, `glissando`, `percussion`,
   `pizzicato`, `brass` and `arco`.
3. **Tempo.** None is given. The language has no tempo either, so the engine chooses.
4. **"Average sounds per bar"** could be a target to hit or an expected value. The yes/no draw per 1/32 note points to
   the expected value, so I used that. The table implies 3874 notes and this seed gives 3788. Section 12 gives 39
   where 42.25 is expected, and section 1 gives 27 where 22.75 is.
5. **Do sounds per bar count notes begun, or notes heard in full?** I took notes begun. About half the notes of the
   mixed-length voices are cut short by the next one, so heard lengths are shorter than 40/40/20 suggests.
6. **"Mixed" lengths for percussion.** I gave it the same three lengths and weights as the other voices, though a
   length may mean little for an unpitched sound.
7. **"Glissando strings (plain notes here)".** I read this as no slide at all, and said so in the lane's comment.
8. **What the percussion sound is** is not said. The lane names no instrument beyond "one unpitched sound".
9. **Range ends** are taken as included, and note names as sounding pitch with C4 as middle C.
10. **No dynamics.** I left `dynamics` out rather than choose an even mark, so loudness is the engine's.

## What the language could not say

- **Cut every note at a section's edge.** A length is a value and not "until the end of the section", and a law for
  lengths cannot be limited to certain pulses. A workaround would be a separate passage before each silence, which
  would change the draws there and the notes.
- **A slide between pitches**, had the brief wanted one. The brief avoids this with "plain notes here".
- **Tempo**, and what an instrument sounds like. Instrument names are only lane names and comments.
- **Section numbers or names.** With `times`, sections are only positions in the grid's rows, so the brief's remarks
  on form ("climax", "opens sparsely") can only go in a comment.

## What made the work harder

- **A dash is a trap.** The grid has `null`, which looks like the dash but would leave the lane as its passage has it:
  here, a note on every 1/32. Silence has to be `0/64`.
- **The unit has to be converted.** The table is in sounds per bar and the language wants a chance per pulse. The brief
  never states the division by 32.
- **The table is turned round.** It has a row per section and the grid a row per voice, so 196 cells must be
  transposed. That is easy to get wrong by hand, and is why I used a script.
- **"More than half the table is silence"** counts cells (107 of 196), not time. Only 2 of 28 sections are silent.
- **The "Total" column and "What you hear"** add nothing to the spec. They were useful as checks: all 28 totals add
  up, sections 1, 12, 14 and 21 do have one voice, and section 25 is the densest and has the oboe's highest value.
- **6.5 bars** needs version 8's `length`, since `bars` takes whole numbers only.
