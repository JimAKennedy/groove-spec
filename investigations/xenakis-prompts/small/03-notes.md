# Notes 03

**Unclear or unsaid, and what I chose**
- The top of the range, "A♯12", is 284 quarter tones above C1. The origin is C1 (step 0), so the range is [0, 284]. Steps are numbers, since the language names notes only at the origin.
- "Goes once up its own scale ... note by note" is a walk, and the language has no construct for "the first n notes of a scale". I wrote it as a cycle of member numbers 0 to 47 (first section) and 0 to 55 (second), with each section's scale as `from`. The walk is positions in the scale, not notes.
- The rules were read as applying to every whole number. Only the range matters for playing, so negative values do not arise.

**What the language could not say**
- An ascending run through a scale. The 48- and 56-item cycles are the nearest thing.

**What made it hard**
- Nothing much. The scales are plain residue and complement rules, which the language states directly.

**Checked:** landmarks 139 and 141 (script, `verify_specs.py`); first notes both C1.
