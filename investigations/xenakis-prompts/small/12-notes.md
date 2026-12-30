# Notes 12

**Unclear or unsaid, and what I chose**
- The score is a table, so each column's hits are lists of rows, one per sound (45 named `fixed` patterns, 15 columns by 3 sounds). I built each lane's pattern as the union of its three sounds, and its `voice` as `where` over the same three sounds. The `else` that `voice` requires is "strings", but it is never reached.
- Voices are in the brief's order: strings, brass, winds.
- The brief's rule that the score reads the same both ways is checked as a column reversal (column 11 is the middle). The table is symmetric.
- No meter, a loop of 16 sixteenths, and no pitch on any column.

**What the language could not say**
- A chord's sound as a rule. The score has no pattern to state, so the table's positions are the content.

**What made it hard**
- Nothing except the size. The brief's table was copied straight from its file by script, not retyped.

**Checked:** 102 notes; 43 brass, 26 winds, 33 strings; the first row has one brass note in column 11 (script, `verify_specs.py`, which compares the spec's lists with the brief's table).
