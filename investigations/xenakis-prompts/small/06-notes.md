# Notes 06

**Unclear or unsaid, and what I chose**
- "A bar" is one whole note in 4/4. Eight notes a bar is eighth-note pulses, so `one` has pulse 1/8, `two` 1/10 and so on up to `six` at 1/18.
- "Every note is a half note long, but a line's next note cuts it off": I wrote `lengths` ["1/2"] on each line. That length is never reached, since each line's next note comes sooner, so each note lasts until the next. The `scale` lane's note length is not stated, so none is written.
- "Eight neighbouring notes ... proportions 1, 2, 4, 6, 4, 2, 1, 1": a pitch law on each line with those weights, keyed by scale member numbers 0 to 7. Each next line starts three members higher, so `two` has keys 3 to 10, and so on up to `six` at 15 to 22. Keys are members of the scale, so this needs no other construct.
- The scale goes up 24 notes and restarts: a `pitch` cycle of member numbers 0 to 23. Its 32 hits give 24 and then 8.
- The scale's steps are the cells 1, 3, 1, 2, 4, 1, 4, 1, which repeat every 17 semitones.
- "If the section came back it would have the same draws": `again` is "repeat" on every law.

**What the language could not say**
- Nothing that is not said. Two points are stated, not computed: that a note is cut by its successor, and that the walk is a list of member numbers.

**What made it hard**
- Telling a length that never sounds from a length that does. The note-cut rule is the language's, not mine.

**Checked:** 32 notes in `scale`; 48, 60, 72, 84, 96, 108 in `six`; scale members in range 0 to 63 (script).
