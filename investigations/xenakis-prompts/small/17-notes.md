# Notes: Study 17, A scale against the notes it leaves out

**Unclear or unsaid, and what I chose**
- "Both together, and by themselves" in `against`: I read it as the two voices sounding together, each on its own line with its own draws, not coupled. Each has its own chance of 1/2 per step of its own.
- The sets start at their first note and go up only. The landmarks confirm this: 37 scale notes and 44 left out (with two-sided sets the count would be 49 and 32). I used `intersect` of a residue with a `fixed` window running from the first note to G#7 (step 80).
- C1 is step 0, and G#7 is step 80 (range 0 to 80).
- "Moved down an octave": `rotate` by -12. Its members from 69 to 80 come from the periodic extension above G#7, which the brief does not define. The walk from E2 to C5 (steps 16 to 48) does not reach them, so the result is unaffected.
- E2 to C5: C5 (step 48) is not in the scale, so the walk is every scale note from 16 to 48. That gives 15 notes in `here`, and 16 in the moved scale in `octave_lower`, matching the landmarks.
- "Last triplet eighth silent": the strings have 44 hits at pulses 0 to 43 of a 45-pulse section.
- The `against` section is 6 bars: 96 piano sixteenths and 72 triplet eighths.

**What the language could not say:** a set that starts at a first note and goes up. A periodic set is two-sided, so the one-sided set needs a finite window (`fixed`) with the top of the range as its period. The moved scale also needs that window to hold, which is why its period is the top of the range.

**What made it hard:** keeping the one-sided rule separate from the periodic one, and checking the landmarks against both readings.
