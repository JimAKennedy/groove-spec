# Notes on study 17

**Unclear or unsaid.** C5 is not a note of the unmoved scale, so `here` ends on A♯4, the highest note below it. The brief does not say this, but its count of 15 notes confirms it. In `octave_lower` C5 is a note, and the walk ends there. The moved scale is cut at G♯6, the old top moved down; notes moved below C1 fall out of the range. Neither affects what is played.

**What the language could not say.** A set that begins at a note: every pattern runs without end both ways. The eight sets whose first note is not smaller than their distance are therefore cut with helper patterns, `from_22` to `from_52`. Each is the complement of the listed steps below that note, repeated after 128 steps, well outside the range.

**What made it hard.** Those cuts, and seeing which sets need them. The moved scale is `rotate` by -12 of the scale, first cut above G♯7 by `up_to_80`. The ranks of E2 and C5 in both scales had to be computed, since a walk counts members and cannot name its end notes.

**Landmarks.** All agree: 37 and 44 notes, walks of 37, 44, 15 and 16.
