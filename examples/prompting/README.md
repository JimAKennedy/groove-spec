# From an English brief to a spec

Can a language model write a groove-spec for a piece that is not simple, from a description in English? This is one try at it, made on
2026-12-30, with what it taught about the description.

The [study of *Achorripsis*](../xenakis-studies/README.md) was described in English, and two models that had not seen it wrote it as a spec again. The piece was
called *Nachorripsis* for them, and its composer was not named. Each had the brief, the language design and the schema. Neither had a validator.

| File | What it is |
| --- | --- |
| [brief.md](brief.md) | The brief, as both models had it, with its mistakes |
| [nachorripsis-large.json](nachorripsis-large.json), [notes-large.md](notes-large.md) | The spec and the notes of the large model, Claude Opus |
| [nachorripsis-small.json](nachorripsis-small.json), [notes-small.md](notes-small.md) | The same of the small one, Claude Haiku |
| [template.md](template.md) | A better brief to fill in, from what was learned |

The specs are as the models wrote them. In the small model's notes the paths of its folder were taken out, and the brief has a comment that a check of this repository needs. The densities
in the brief and in both specs are those of the study, which has them from [Gibson (2023)](../../docs/references.md#ref-gibson-2023).

Fifteen more pieces were tried after this one, in [`investigations/xenakis-prompts/`](../../investigations/xenakis-prompts/README.md).

## What came of it

| | The study | Large | Small |
| --- | --- | --- | --- |
| Accepted by `groovespec` as written | yes | yes | yes |
| Cells of the table that agree, of 196 | | 196 | 196 |
| Notes | 3,788 | 3,788, the same ones | 3,856 |
| The 28 sections | one entry, `times` | one entry, `times` | 28 entries |
| Meter | 4/4 | 4/4 | left out |

- **The small model's notes are others because its names are.** Draws are made from the seed and the names of the passage and the lane. With the study's names in its spec, all 3,788 notes are the same.
- **The meter was its one slip.** The brief says 4/4. Without it the notes are the same, but a MIDI file has no bars to show.
- **Both wrote a script** that turned the table into the grid.

## What the brief got wrong

- **“Complete silence”.** No note starts in sections 8 and 24, but notes from before ring on into them for a moment. The language has no way to end a note with its section.
- **It never said how a density becomes a chance.** Sounds a bar are divided by the 32 steps in one. Both models worked that out.
- **It did not explain the dash.** In a grid `null` leaves a lane as it is, which here is a note at every step. Both models wrote a chance of 0.
- **It said that the seed makes the result the same.** That needs the same names too.

## How much this shows

- **It is translation and not composing.** The brief was written from a finished spec, so it says more than a person's first request would.
- **It is one run of each model**, on a piece that is mostly a table.
- **The language design is long.** A model that runs on a small machine may not have room for it.
- **Not all of it was hidden.** The language design had this piece's arrangement in an example, and its numbers were changed for the test. The example's passage was still called `field`, as in the study, and the large model took that
  name. Its notes would otherwise have been others too.
