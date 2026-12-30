# Notes 13

**Unclear or unsaid, and what I chose**
- "One long bar of 40 quarter notes" conflicts with an 82-step section: the bar is 40 steps and the section is two of them, with 2 steps over. I wrote the meter as bars of 40 quarter notes, giving bar lines at 0, 40 and 80. No accents are written, so the meter changes nothing that is heard.
- "Rule 2 counted from 0 again" is two passages, `rule1` (40 pulses) and `rule2` (42 pulses), each with its own pulse 0. Both sit in the one arrangement, so this is one section of 82 steps.
- b1 is the complement of b2 within each passage. b3 is `rotate` by −1 of that complement, which is "one step earlier".
- At the passage boundaries, b3 at the last step of `rule1` would need b1 at the next passage's first step, and the periodic wrap gives the same answer as the true boundary: step 0 of both rules is a b2 hit, so b1 is silent there and b3 is silent at each passage end. I checked this by hand and by script.
- The drums have no voices.

**What the language could not say**
- A rule that changes after a count, other than by a passage. Passages do it here.

**What made it hard**
- Reading the counts. The rules are plain residue intersections, and the passages handle the restart.

**Checked:** b2 has 27 hits in the first bar and 54 in all; b1 28; b3 28; b1 and b2 never sound together and one always does (script, `verify_specs.py`).
