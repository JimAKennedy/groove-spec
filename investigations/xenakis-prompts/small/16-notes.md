# Notes: Study 16, A scale in two halves

**Unclear or unsaid, and what I chose**
- "Voices" `low` and `high`: a lane is one line, and the two sound together in section two, so I made them two lanes, each with its own pitch. Both use origin A0 (step 0) and range 0 to 86 (A0 to B7).
- The scale is one residue class mod 86: an even n is in it when n mod 43 is in the even list, an odd n when n mod 43 is in the odd list. Checked: 37 notes in 0 to 86.
- "Each has a note with a chance of 1 in 2" is a `keep` law of 1/2 on each lane, with a `pitch` law drawing uniformly from members 4 to 17 (`low`) and 20 to 33 (`high`). Members are counted from 0, so these are the 5th to 18th and 21st to 34th notes.
- Section two is 4 bars of 4/4 = 64 sixteenths (the landmark of about 32 per voice agrees). `redraw` is set, but the section plays once, so it does not come into play.

**What the language could not say:** nothing material.

**What made it hard:** turning the two parity rules into one modulus (86) without losing the even/odd split.
