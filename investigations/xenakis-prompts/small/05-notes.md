# Notes 05

**Unclear or unsaid, and what I chose**
- "Only from its own first note upwards" is a half-infinite set. Each set repeats both ways as a periodic set, so I checked the rule by script: with no cut the union has 49 notes in C1 to G♯7, not 37. So for each set whose first note is at least its repeat distance, I wrote the set as a periodic residue, intersected with the complement of a fixed list of the positions below its first note that the periodic rule would otherwise place. Examples: 3 for (19, 22); 0, 5, 10 … 35 for (5, 40). Only these excluded positions are listed. The rule itself is still a repeat.
- The exclusion list uses period 81, a window wider than the range, so that the copies it makes fall outside C1 to G♯7.
- Range C1 to G♯7 = [0, 80]. The walk is a cycle of 37 members (0 to 36). The 38th note is member 0 again, which is the cycle's own restart.

**What the language could not say**
- A set that begins at a note and goes up only. Without the exclusion lists the spec would be wrong, so I wrote them as the nearest available form.

**What made it hard**
- The cut. Everything else is repeats.

**Checked:** 37 notes; first six 0, 5, 7, 9, 10, 14; top note 80 (script, `verify_specs.py`).
