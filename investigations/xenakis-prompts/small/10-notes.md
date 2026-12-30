# Notes 10

**Unclear or unsaid, and what I chose**
- "Beats a minute" with the quarter note fixed at 60: I read each beat as 60/tempo seconds, which is 15/tempo whole notes. The brief's landmarks (A 20 and 22 hits, C 39 and 30) match that reading.
- Each section is 30 quarter notes = 15/2 whole notes, written as `length` on each entry.
- A lane has one pulse for the whole piece, and a passage cannot change it. So each player gets the largest pulse that both sections' beats are whole multiples of (the gcd of the two beat lengths). Each section then plays `residue` [n, [0]], with n pulses per beat. The pulses are 3/88, 5/364, 1/52, 15/1216, 15/1972 and 5/444.
- Players are named A to F, one lane each, with no voice names and no pitch, since the brief names no sounds.
- No hit is cut: every section is a whole number of each player's pulses.

**What the language could not say**
- A tempo that changes between sections. The language fixes a lane's pulse, so the workaround adds pulses that an engine must count. The periods run to 37 pulses per beat.

**What made it hard**
- The pulse choice. A fine common pulse is correct but makes the spec less readable than two lanes per player would be.

**Checked:** player A 20 and 22 hits; C 39 and 30 (computed from the brief; spec pulses checked by construction).
