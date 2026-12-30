# Studies from published numbers of Iannis Xenakis

These are studies of numbers behind Xenakis's music and not his pieces. Each file takes one published layer, such as a scale, a grid of densities, a set of odds
or a formula for a rhythm, and writes it exactly. Most of them only walk up a scale. No score was used, and no passage of a piece is here.

Start with 02, which holds the plan of a whole piece, and 26, where a scale plays against the notes it leaves out.

The file numbers are those of a longer study, so some are missing. That study is not in this repository.

## What each file holds

<!-- reference-ok: the years are those of Xenakis's pieces, as the works under Sources give them -->
| File | From the source | Drawn by chance or written here | Source |
| --- | --- | --- | --- |
| 02 Achorripsis (1956–57) | Seven kinds of sound in 28 sections of about 6.5 bars, and how many sounds a bar each of the 196 cells has | Every note, drawn by chance. The glissandi are plain notes | [G], [G2] p. 2 |
| 03 Nomos Alpha (1966) | Two sieves, on 11 and 13 | The walk up each, and that a step is a quarter tone | [B] 5.12–5.14, after Xenakis |
| 05 Ata (1987) | The scale as 16 classes, each with where it starts | The walk | [E1] table II |
| 06 Jonchaies (1977) | A scale of eight notes in every 17 semitones, from A2 | Six lines, drawn by chance, and their speeds | [EJ], [E2] p. 72 |
| 07 Mists (1980) | A scale of 30 steps over 90 semitones, from B♭0 | The clouds, drawn by chance, and the amounts the scale is moved | [B] 6.3, [E2] pp. 144–146, 255 |
| 10 Persephassa (1969) | Six tempi at once, in bars 222 and 250 | Everything else: these are steady beats | [SS] notes 16 and 19 |
| 11 Linaïa-Agon (1972) | The best odds for two of its games | The moves, drawn by chance, and the notes that stand for them | [SL], “Choice of combats” and combat γ |
| 12 Horos (1986) | Rule 4200410 of a cellular automaton, from one cell | The rows are places in the scale and not notes | [SO] figures 1 and 2 |
| 13 Psappha (1975) | Two formulas for rhythm, on 8 and 5 and then on 7 and 6 | The drums' notes, and that the outer drums keep to the pattern of the middle one after pulse 40 | [P] p. 9, [H] pp. 14–19, both after Flint |
| 16 Aïs (1980) | A scale of 37 notes on 2 and 43, from A0 | Two lines, drawn by chance | [E2] pp. 150, 270 |
| 17 Akea (1986) | The scale, from C1. It is the one in 05 | Two lines, drawn by chance: one from the scale and one from the notes it leaves out | [E1] table II, [E2] pp. 104, 184, 187 |
| 18 Waarg (1988) | A scale from 18 classes, from D♯1 | The walk | [E2] pp. 171, 315 |
| 19 Palimpsest (1979) | The scale of 06 a semitone lower, and two variants that the piece does not use | The walks | [E2] pp. 143–144, 254 |
| 26 Échange (1989) | A scale of 43 notes from D♯1. The notes it leaves out are the ones the source prints | Two lines, drawn by chance: one from each | [E2] pp. 321–322 |
| 27 Épicycle (1989), Tetora (1990) | The first piece's scale, and the two that the second took from it | The walks | [E2] pp. 323–325 |
| 29 Shaar (1982) | Two scales that cut each fifth into the same steps, in an order that changes from one fifth to the next | The walks | [E2] pp. 163–165, 300–302 |

A walk goes up a scale from its lowest note, one note a sixteenth. The pieces do not do this.
Its `length` is written in the note it walks in, so `"37/16"` is a walk of 37 notes. No file measures a section by an instrument.
In 17 the strings walk in triplet eighths, and one more of these is silent, so that the next part starts on a bar line. That rest is written here and is not in a source.

## Where the numbers come from

- **Xenakis's own books, as others quote them:** 03. 02 is the matrix of the piece as [G] transcribes it.
- **His sketches, as others read them:** 05 to 07, 13, 16 to 19, 26, 27 and 29. [E2] p. 19 lists the pieces whose sketches its author read, and has the sketch for 07 from
  [Squibbs](../../docs/references.md#ref-squibbs). Page 171 has the formula of 18 from a sketch. [E2] does not say for each number whether it stands in a sketch as printed.
- **Figures in or about a score that are not notes:** the tempi of 10, the odds of 11, which stand beside the tables of a score, and the rule of 12, which the score and his computer printouts both name.

## What does not add up in the sources

- **18:** the text counts 37 notes, but its formula and its printed scale both have the same 36.
- **19:** the third scale repeats after 16 semitones, where the text says an octave and a tritone, which is 18.
- **16:** the text calls F♯5 point 54. By its own formula and its printed scale it is 57.
- **13:** [P] and [H] print the second formula differently. [P] has three hits fewer in 42 pulses. The file follows [H], since the score, as [H] prints it on p. 19, has all three.
- **10:** note 19 gives player F a tempo of 36 in bar 250, and the file has that. Note 21 gives the same six tempi for bars 296 and 297, but with 56 for F.
- **11:** [SL] prints two tables for combat γ. The file has the first. In the second, a later version, the numbers for Linos have changed places and the percentages beside them have not.
- **02:** [G] gives percussion 4.5 sounds a bar in the tenth section, and [G2] gives 4. The file follows [G].
- **03:** [B] says that Xenakis divided the octave into 18 unequal parts. [Ariza (2004)](../../docs/references.md#ref-ariza-2004) says that his diagram of these sieves is marked “1/4 tone”. The file has quarter tones.
- **27:** the text calls point 28 of the first scale E4. In print it is E3.

In 16, 18, 19 and 27 the file has what the formula and the printed scale have, and the slip is in the text of [E2].

## What the language could not do

- **02:** glissandi. The row that has them plays plain notes.
- **05 and 17:** a residue class runs both ways without end, so each class that starts partway up is cut by a second pattern.
- **11:** a player's move cannot answer the other's, so each move is drawn by itself.
- **12:** the rule was run outside the file, which holds its result as lists. Of 21 columns the middle 15 are here, each a lane of its own.
- **29:** no operator reorders steps, so the orders are written out.

## Sources

The full entries, with their links, are in the [references](../../docs/references.md), which also say whether each has been checked.

- **[B]** [Besada (2022)](../../docs/references.md#ref-besada-2022), paragraphs 5.12 to 6.3 and note 24
- **[E1]** [Exarchos (2007), the paper](../../docs/references.md#ref-exarchos-2007-smc)
- **[E2]** [Exarchos (2007), the thesis](../../docs/references.md#ref-exarchos-2007-thesis)
- **[EJ]** [Exarchos and Jones (2011)](../../docs/references.md#ref-exarchos-jones-2011)
- **[G]** [Gibson (2023)](../../docs/references.md#ref-gibson-2023)
- **[G2]** [Gibson (2022)](../../docs/references.md#ref-gibson-2022)
- **[H]** [Haynes (2009)](../../docs/references.md#ref-haynes-2009)
- **[P]** [Besada, Barthel-Calvet and Pagán Cánovas (2021)](../../docs/references.md#ref-besada-2021)
- **[SL]** [Sluchin (2005)](../../docs/references.md#ref-sluchin-2005)
- **[SO]** [Solomos (2005)](../../docs/references.md#ref-solomos-2005)
- **[SS]** [Santana and Santana (2005)](../../docs/references.md#ref-santana-2005)

Xenakis's *Formalized Music* ([1992](../../docs/references.md#ref-xenakis-1992)) and Flint's study ([1993](../../docs/references.md#ref-flint-1993)) were not read for this. His scores are in copyright, and so are the writings above. [E2] is under a Creative Commons
licence that allows neither commercial use nor altered copies. Only numbers and short facts were taken from any of them, with no figure and no text.

## Making the MIDI again

    midi-engine 03-nomos-alpha-two-sieves.json 03-nomos-alpha-two-sieves.mid --bpm 90

All of the files in `examples/`, each with its own options:

    python3 examples/midi-engine/test/check_files.py build-examples/midi-engine --write

| Quarter notes a minute | Files |
| --- | --- |
| 60 | 10, 11, 12 |
| 80 | 05, 18 |
| 84 | 06, 17 |
| 90 | 03, 16, 19, 26 |
| 96 | 07 |
| 104 | 02 |
| 110 | 27, 29 |
| 152 | 13 |

Lanes without a pitch are given notes, and files without an arrangement a length:

- **02:** `--note percussion=76`
- **05:** `--whole-notes 3`
- **10:** `--note` for each lane: 36, 41, 45, 48, 61 and 76 for the players A to F, the same at both tempi
- **11:** `--whole-notes 32`, and `--note` for each voice: 36 upwards, four apart from lane to lane and one from voice to voice
- **12:** `--whole-notes 2`, and `--note` for each voice: 39 to 53, one a column, the same for all the voices of a lane
- **13:** `--note b1=60 --note b2=63 --note b3=64`
