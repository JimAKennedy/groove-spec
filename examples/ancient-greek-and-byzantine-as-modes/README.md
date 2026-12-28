# The same pieces as modes

The ten pieces of the [folder beside this one](../ancient-greek-and-byzantine/README.md), written another way. Each file first defines the mode as a sieve, and then
gives the melody as numbered members of that mode. The notes, lengths and rests are the same readings of the same sources.

The octave has 72 steps here, so a tone is 12. 72 is 8 × 9, so a mode can be made by crossing residue classes of 8 and 9.
Member 0 is always the home note, since each lane's `origin` is that note. Seikilos begins:

    "cycle": [0, 4, 4, 2, 3, 4, 3]

Start with 05 and 06. They have the same numbers throughout, and only the sieve differs.

## The modes

`8:{0,2} × 9:{6}` stands for the steps that leave 0 or 2 when divided by 8 and also leave 6 when divided by 9. Steps count up from the home note.

| File | Mode | Home note | Scale | Sieve | Source |
| --- | --- | --- | --- | --- | --- |
| 01 | Ionian key, Phrygian octave | A | A B C♯ D E F♯ G | 8:{0,2,4} × 9:{6}, 8:{0,6} × 9:{0}, 8:{4,6} × 9:{3} | [W] |
| 02, 03 | Lydian key, Dorian mode | A | A B♭ C D E F G | 8:{2,4,6} × 9:{6}, 8:{0,2} × 9:{0}, 8:{0,6} × 9:{3} | [M] p. 88 |
| 04 | Phrygian key | C | C D E♭ F G A♭ B♭ | 8:{0,4,6} × 9:{3}, 8:{0,2} × 9:{0}, 8:{2,4} × 9:{6} | [M] pp. 134–139 |
| 04, in part | The same with the conjunct tetrachord C D♭ D F | C | C D♭ D E♭ F G A♭ B♭ | 8:{4,6} × 9:{3,6}, 8:{0} × 9:{0,3}, 8:{2} × 9:{0,6} | [M] pp. 134–139 |
| 05 | A tone and two enharmonic tetrachords | A | A A+ B♭ D E E+ F G | 8:{0,3,6} × 9:{3}, 8:{2,4,6} × 9:{6}, 8:{0,5} × 9:{0} | [M] pp. 93–95 |
| 06 | A tone and two chromatic tetrachords | A | A B♭ B D E F F♯ G | 8:{0,6} × 9:{0,3}, 8:{4,6} × 9:{3,6}, 8:{2,4,6} × 9:{6} | [M] pp. 93–95 |
| 07, 09 | First mode | E | E F G A B C D | 8:{2,4,6} × 9:{6}, 8:{0,2} × 9:{0}, 8:{0,6} × 9:{3} | [V] pp. 814, 821 |
| 08, 10 | Second mode | F♯ | Tone, semitone, tone, tone, from A, E, B and so on | 6:{0} × 7:{0,2,4,6} | [V] pp. 819, 821 |

A plus sign is a quarter tone up. The scale of 08 and 10 comes round at the fifth and not at the octave, so its period is 42 steps.

## What is inferred, and what does not fit

- **01:** the song ends on E. A is counted as home because writers on the piece hear it as the centre.
- **04:** [M] gives C as home. The scale changes inside a line, so the passages are cut where it changes. The mode's B♭ is never sung. B natural and G♭ belong to neither scale, so each has a pattern of its own: `outside_b_natural`, 8:{2} × 9:{3}, and `outside_g_flat`, 8:{4} × 9:{0}.
- **05 and 06:** [M] leaves open whether A or E is home, since so little survives. A is used. The mode's F in 05, and F♯ in 06, do not occur in what is left.
- **07 and 09:** the book's table of the first mode goes down from E to A. The F and G above it are taken from the chant. One F is marked a little high, so for that bar the scale is a second one that differs in that note alone. This uses `then`, so these two files are version 7.
- **07 and 09, a doubt in the source:** the book also says that the second mode lies a whole tone above the first (p. 813, note 1), which would make this F an F♯. The chant is followed.

## How far the notes move

Files 05 and 07 to 10 make the same MIDI files as that folder, byte for byte.

The rest were tuned in pure fifths there and go by equal semitones here, so their notes move a little. The sources give no step sizes, so neither tuning is more faithful.

| File | Against the first version, in cents | Largest move against the home note |
| --- | --- | --- |
| 01 | −13.2 to −1.9 | 7.5 |
| 02, 03 | −7.5 to +3.8 | 9.4 |
| 04 | −9.4 to +11.3 | 11.3 |
| 06 | −9.4 to +3.8 | 9.4 |

## Why 72

Cleonides, who follows Aristoxenus, divides the tone into twelve parts and the fourth into thirty [C]. Xenakis wrote a mixed Byzantine scale
on the same steps, with moduli 8 and 9, in *Formalized Music* (1992), p. 197, as quoted in [X].

## Sources

The notes come from [J] and [V], as the README there says. The full entries, with their links, are in the [references](../../docs/references.md), which also say whether each has been checked. For the modes:

- **[M]** [Monro (1894)](../../docs/references.md#ref-monro-1894)
- **[V]** [Villoteau (1809)](../../docs/references.md#ref-villoteau-1809)
- **[W]** [Mathiesen, Solomon, Palisca and Cosgrove](../../docs/references.md#ref-seikilos-scholars), as quoted in ["Seikilos epitaph"](../../docs/references.md#ref-wikipedia-seikilos). Their books were not read for this.
- **[C]** [Cleonides](../../docs/references.md#ref-cleonides)
- **[X]** [Exarchos and Hoffmann (2023)](../../docs/references.md#ref-exarchos-hoffmann-2023). *Formalized Music* ([Xenakis, 1992](../../docs/references.md#ref-xenakis-1992)) itself was not read for this.

## Making the MIDI again

    midi-engine 01-seikilos-epitaph.json 01-seikilos-epitaph.mid --bpm 80

01 to 06 are made at 80 quarter notes a minute, and 07 to 10 at 120.
