# A template for a brief

Fill in what is in brackets, and give it to a model with the [language design](../../docs/language-design.md) and the
[schema](../../schema/groove-spec.schema.json). What each line is there for is in the [README](README.md).

```text
Write a groove-spec, schemaVersion 8. Build any large table with a script.
FORM:       [sections; length of each; meter, stated even if nothing accents it]
            [write alike sections once, with times]
VOICES:     [identifier; range, inclusive, C4 = middle C; note lengths; time step]
PASSAGES:   [identifiers]
RHYTHM:     [per voice: pattern, cycle, or independent chance per step]
PITCH:      [scale or free; order: walk, cycle, random]
CHANGE:     [table: voice x section, average notes STARTED per bar]
            chance = value / steps per bar; "–" = chance 0, never null
RANDOMNESS: [seed; redraw or repeat when a passage returns]
EDGES:      [may notes ring into the next section?]
LANDMARKS:  [where no note starts, solos, climax: used to check the result]
ABSENT:     [e.g. no key, accents, dynamics]
FREE:       [what you may choose; list every choice]
```
