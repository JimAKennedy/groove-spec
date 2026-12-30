# Notes 07

**Unclear or unsaid, and what I chose**
- The range B♭0 to C♯8 is 0 to 87 semitones. The scale ends at 87 (C♯8), so the range and the scale agree.
- The 30 steps are one `cells` pattern with period 90, so the step list itself is the rule. "Moved up 12" and "moved up 5" are `rotate` of the scale by 12 and 5.
- "A moved scale fills the range from bottom to top too": a periodic scale moved by 12 has 29 members inside the range, and moved by 5 has 30. That is what its own rule gives, not a choice of mine.
- The chance of 5 in 8 is `keep` 5/8 on each cloud passage. "Any note of the scale within the range, all equally likely" is a pitch law with `"any"` over the scale's members in range.
- No section returns, so `redraw` is written on every law as the brief's wording implies, but it is not exercised.

**What the language could not say**
- Nothing essential. The clouds are two independent laws, one per kind, which is how the language allows it.

**What made it hard**
- The sum of 90 and the moves. Both came out as plain rules.

**Checked:** 30 notes ending at 87; scale members in range 30, moved 12 gives 29, moved 5 gives 30; about 90 expected from the clouds (script, `verify_specs.py`).
