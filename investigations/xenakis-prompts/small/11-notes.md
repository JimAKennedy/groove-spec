# Notes 11

**Unclear or unsaid, and what I chose**
- "Out of 526" reads as one draw per turn over 526 outcomes. The language has one kind of law per statement, and a silent turn cannot be a voice. So each gamma lane has two independent laws: `keep` (250/526 for `linos_gamma`, 435/526 for `apollo_gamma`), and then `voice` weights 109, 130, 11 and 132, 235, 68. Each sound's total odds match the brief (for example I = 109/526), but a seeded run will not match a single 526-way draw.
- The choice lanes take one sound every whole note (pulse 1/1) with `voice` weights 1, 10, 4 and 2, 1, 2. The gamma lanes have pulse 1/4.
- A loop with no end and no meter. Seed 1972 at the root. Laws at the root have no `again`.
- Names as the brief gives them. Voices are alpha, beta and gamma, and I, II and III.

**What the language could not say**
- One draw over 526 outcomes with a silent outcome. A silent outcome is not a voice, so it cannot be written as a weight.

**What made it hard**
- The two draws. The odds are right; the sequence is not the brief's.

**Checked:** linos_gamma silent 138/263, about 52 per cent, "a little more than half" holds. apollo_gamma silent 91/526, about 17 per cent or 1 in 5.8. The brief says "about one time in six", which is near but not exact.
