# Ancient Greek and Byzantine pieces

Real pieces from published notation, each as a version 6 spec and the MIDI file that `midi-engine` made from it.
Files 01 to 08 hold only what the printed source gives: a note that is lost, unread or supplied by an editor is a rest.
Files 09 and 10 add one thing the source tells in words and does not write in its notes, a held note.

Start with 01. It is a complete song, and the gravestone it was cut in marks which notes are long.

## The pieces

| File | Piece | Evidence | Source |
| --- | --- | --- | --- |
| 01 | Seikilos epitaph, complete | Gravestone from Tralles, 1st or 2nd century AD | [J] pp. 38–39 |
| 02 | Hymn to the Muse, with the call to Calliope and Apollo | Medieval manuscripts in Venice and Naples | [J] pp. 44–47 |
| 03 | Mesomedes, Hymn to the Sun, verses 7–25 | The same manuscripts; composer 2nd century AD | [J] pp. 48–55 |
| 04 | First Delphic Hymn to Apollo, feet 7–52 | Stone at Delphi, 2nd century BC | [J] pp. 12–15 |
| 05 | Euripides, *Orestes* fragment, in quarter tones | Papyrus in Vienna, about 200 BC | [J] pp. 4–7, [M] pp. 91–92 |
| 06 | The same fragment, in half steps | The same papyrus | [J] pp. 4–7 |
| 07 | Greek church chant, first mode | Taught by a singer in Cairo about 1800 | [V] p. 827 |
| 08 | Greek church chant, second mode | The same singer | [V] p. 828 |
| 09 | 07 over a held E | Held note told in words | [V] p. 827, pp. 787 and 819–821 |
| 10 | 08 over a held F sharp | Held note told in words | [V] p. 828, pp. 787 and 819–821 |

## Sources

All of these are in the public domain.

- **[J]** Karl von Jan, *Musici scriptores graeci: Supplementum, melodiarum reliquiae*, Leipzig: Teubner, 1899.
  Jan died in 1899. <https://archive.org/details/musiciscriptores02jank>
- **[V]** Guillaume-André Villoteau, "De l'état actuel de l'art musical en Égypte", in *Description de l'Égypte*,
  État moderne, vol. 1, Paris: Imprimerie impériale, 1809. Villoteau died in 1839.
  <https://archive.org/details/DescriptiondelE2Fran>
- **[M]** D. B. Monro, *The Modes of Ancient Greek Music*, Oxford: Clarendon Press, 1894. Used to check 01 and for the
  scales of the *Orestes* fragment. <https://www.gutenberg.org/files/40288/40288-h/40288-h.htm>

For 01, the letters on the stone were also compared with the Packard Humanities Institute's
[Greek inscriptions](https://inscriptions.packhum.org/text/263000).

## What was chosen here

The sources don't give these, so they are plain choices:

- **Tempo:** 80 quarter notes a minute for 01 to 06, and 120 for 07 to 10. A spec holds no tempo, so it is given to `midi-engine` with `--bpm`.
- **Tuning:** pure fifths for 01 to 04 and 06, as steps of 1/53 octave, which are within half a cent. Steps of 1/24 octave for 05 and for the chants.
- **Sound:** the lanes are named `voice`, so `midi-engine` gives them a choir.

The octave is the edition's. Lengths in 01 are marked on the stone. In 02 to 06 they are the editor's, from the metre of the verse, and in 07 and 08 they are printed.

## Readings to know about

- **01:** the last line is one short beat longer than the others, as Jan prints it. The dots over some letters are left out, since their meaning is disputed.
- **02:** the second note of verse 3 is played. Jan prints it small, as if supplied, but both manuscripts have a letter for it.
- **04:** one note in foot 11 and one in foot 18 lack their flag in print, and take the one beat that fits the foot. The letters decide feet 39 and 44, where Jan's staff leaves out a sign or he doubts the stone. A note in foot 7 that only one early reader thought he saw is a rest.
- **05 and 06:** the signs allow both scales, and scholars disagree. Two instrument signs are left out, since they have no length.
- **07:** a small cross marks the first F as a little high. It is a quarter tone up here, which is this folder's size for it.
- **07 and 08:** these are the plain versions, which the book prints beside the ornamented ones.
- **09 and 10:** the book tells of a service where one singer sang and the other held the mode's home note throughout. It doesn't write that note under these chants.
- **All:** pause signs are not played, since no source says how long they last.

## Making the MIDI again

    midi-engine 01-seikilos-epitaph.json 01-seikilos-epitaph.mid --bpm 80
