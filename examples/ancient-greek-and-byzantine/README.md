# Ancient Greek and Byzantine pieces

Real pieces from published notation, each as a version 6 spec and the MIDI file that `midi-engine` made from it.
Files 01 to 08 hold only what the printed source gives: a note that is lost, unread or supplied by an editor is a rest.
Files 09 and 10 add one thing the source tells in words and does not write in its notes, a held note.

Start with 01. It is a complete song, and the gravestone it was cut in marks which notes are long.

## The pieces

| File | Piece | Evidence | Source |
| --- | --- | --- | --- |
| 01 | Seikilos epitaph, complete | Gravestone from Tralles, 1st or 2nd century AD | [J] pp. 38–39 |
| 02 | Hymn to the Muse, with the call to Calliope and Apollo | Manuscripts in Venice and Naples | [J] pp. 44–47 |
| 03 | Mesomedes, Hymn to the Sun, verses 7–25 | The same manuscripts; composer 2nd century AD, [J] p. 48 | [J] pp. 48–55 |
| 04 | First Delphic Hymn to Apollo, feet 7–52 | Stone at Delphi, cut between 125 and 105 BC, [J] p. 9 | [J] pp. 12–15 |
| 05 | Euripides, *Orestes* fragment, in quarter tones | Papyrus in Vienna, 3rd century BC, [O] | [J] pp. 4–7, [M] pp. 92–93 |
| 06 | The same fragment, in half steps | The same papyrus | [J] pp. 4–7 |
| 07 | Greek church chant, first mode | Taught by a singer in Cairo about 1800, [V] pp. 789–790 | [V] p. 827 |
| 08 | Greek church chant, second mode | The same singer | [V] p. 828 |
| 09 | 07 over a held E | Held note told in words | [V] p. 827, pp. 787 and 819–821 |
| 10 | 08 over a held F sharp | Held note told in words | [V] p. 828, pp. 787 and 819–821 |

## Sources

The full entries, with their links, are in the [references](../../docs/references.md), which also say whether each has been checked.

[J], [V] and [M] were printed between 1809 and 1899, and are out of copyright.

- **[J]** [Jan (1899)](../../docs/references.md#ref-jan-1899).
- **[V]** [Villoteau (1809)](../../docs/references.md#ref-villoteau-1809).
- **[M]** [Monro (1894)](../../docs/references.md#ref-monro-1894). Used to check 01 (pp. 89, 133 and 145) and for the scales of the *Orestes* fragment.
- **[O]** ["Orestes Papyrus"](../../docs/references.md#ref-wikipedia-orestes), for its date.

For 01, the letters on the stone were also compared with the Packard Humanities Institute's [Greek inscriptions](../../docs/references.md#ref-phi-seikilos).

## What was chosen here

The sources don't give these, so they are plain choices:

- **Tempo:** 80 quarter notes a minute for 01 to 06, and 120 for 07 to 10. A spec holds no tempo, so it is given to `midi-engine` with `--bpm`.
- **Tuning:** pure fifths for 01 to 04 and 06, as steps of 1/53 octave, which are within half a cent. Steps of 1/24 octave for 05 and for the chants.
- **Sound:** the lanes are named `voice`, so `midi-engine` gives them a choir.

The octave is the edition's. Lengths in 01 are marked on the stone. In 02 to 06 they are the editor's, from the metre of the verse, and in 07 and 08 they are printed.

## Readings to know about

- **01:** the last line is one short beat longer than the others, as Jan prints it. The dots over some letters are left out, since [their meaning is disputed](../../docs/references.md#ref-wikipedia-seikilos).
- **02:** the second note of verse 3 is played. Jan prints it small, as if supplied, but both manuscripts have a letter for it.
- **03:** [J] gives the hymn to Mesomedes. [M] p. 87 gives this one and 02 to "a certain Dionysius".
- **04:** one note in foot 11 and one in foot 18 lack their flag in print, and take the one beat that fits the foot. The letters decide feet 39 and 44, where Jan's staff leaves out a sign or he doubts the stone. A note in foot 7 that only one early reader thought he saw is a rest.
- **05 and 06:** the signs allow both scales, and scholars disagree ([M] pp. 92–93). Two instrument signs are left out, since they have no length.
- **07:** a small cross marks the first F as a little high, but less than a sharp ([V] p. 822, note 2). It is a quarter tone up here, which is this folder's size for it.
- **07 and 08:** these are the plain versions, which the book prints beside the ornamented ones.
- **09 and 10:** the book tells of a service where one singer sang and the other held the mode's home note throughout. It doesn't write that note under these chants.
- **All:** pause signs are not played, since no source says how long they last.

## Making the MIDI again

    midi-engine 01-seikilos-epitaph.json 01-seikilos-epitaph.mid --bpm 80
