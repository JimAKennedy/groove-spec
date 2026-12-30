# Fifteen briefs, and what two models made of them

The first try at [getting a spec from an English brief](../../examples/prompting/README.md) had one piece. This has the other fifteen of the
[Xenakis studies](../../examples/xenakis-studies/README.md), made on 2026-12-30. Each study was described in English with the template that the first try ended with, and two models, Claude Opus and Claude Haiku, wrote it as
a spec again. The numbers in the briefs are those of the studies, whose page has their sources.

These specs are records and not examples. They are kept as the models wrote them, right or wrong, and no check of this repository plays them.

| Folder | What is in it |
|---|---|
| [`briefs/`](briefs) | The fifteen briefs, as the models had them, with their mistakes |
| [`large/`](large) | The specs of Claude Opus, and its notes on each |
| [`small/`](small) | The same of Claude Haiku |
| [`task.md`](task.md) | What each model was told to do |
| [`score.py`](score.py) | What makes the table below |

## What came of it

`groovespec` accepts all thirty, though no model had a validator. All thirty play the notes of their study: each at its time, with its pitch, sound and length, and the same draws where there is chance.

| Study | Large | Small | Bytes: study, large, small |
|---|---|---|---|
| 03-nomos-alpha-two-sieves | the same notes | the same notes | 1,905, 3,737, 5,591 |
| 05-ata-from-its-classes | the same notes | the same notes | 5,998, 4,079, 5,364 |
| 06-jonchaies-scale | the same notes | the same notes | 3,418, 4,933, 6,868 |
| 07-mists-scale-turned | the same notes | the same notes | 2,031, 3,075, 4,169 |
| 10-persephassa-six-tempi | the same notes | the same notes | 1,840, 3,133, 3,498 |
| 11-linaia-agon-odds | the same notes | the same notes | 1,429, 1,901, 2,299 |
| 12-horos-automaton | the same notes | the same notes | 5,674, 9,072, 18,367 |
| 13-psappha-one-lane | the same notes | the same notes, 2 sections for 1, another meter | 2,094, 3,059, 6,277 |
| 16-ais-scale | the same notes | the same notes | 2,173, 2,540, 4,166 |
| 17-akea-scale-and-rest | the same notes | the same notes | 9,273, 6,758, 26,382 |
| 18-waarg-sketch-scale | the same notes | the same notes, never ends | 1,328, 1,323, 3,705 |
| 19-palimpsest-three-scales | the same notes | the same notes | 1,531, 1,442, 2,547 |
| 26-echange-scale-and-rest | the same notes | the same notes | 3,453, 3,693, 7,591 |
| 27-epicycle-and-tetora | the same notes | the same notes | 2,893, 3,166, 10,830 |
| 29-shaar-fifths-in-every-order | the same notes | the same notes | 2,380, 2,290, 3,911 |

Two of the small model's differ in form, and both times against what the brief says.

- **18 never ends.** The brief has one section of 36 sixteenths. The spec has no arrangement, so the walk begins again.
- **13 has two sections.** The brief asks for one, in which the rule changes. It also writes the bar of 40 in another way.

In the first try the small model left out the meter. So where it slips it has the notes right, and loses the frame around them.

## What this says about writing a brief

- **Give the rule and a landmark.** “The scale has 37 notes, and the highest is G♯7” let a model see for itself whether it had read the rule right. The small model found by it that the sets of 05, uncut, give 49 notes.
- **A landmark finds mistakes in the brief too.** Two of ours were found that way, or by the like.
- **Say what is easily missed, and say why.** “Only from its own first note upwards”, “counted from 0 again” and “otherwise silent” each decide a study.
- **Use the units a musician would.** Tempi in beats a minute, odds out of 526 and steps in semitones were all turned into what the language wants. Nobody had to be told how.
- **Give names where there is chance.** The draws depend on them. Every brief with chance names its passages and voices, and every draw came out the same.
- **Ask for the frame by name.** Sections, their ends and the meter are what the small model lost.
- **Ask for short specs, if that matters.** The small model's are longer than the study in all but one, and up to nearly four times as long, since it writes lists where a rule or a reference would do.

## Mistakes in the briefs

They are left as they were. None of them changed a note.

| Brief | What it says | What is right | Who saw it |
|---|---|---|---|
| 03 | The range goes up to A♯12 | A♯12 counts the 142 quarter tones as semitones. They end on B6 | Large |
| 10 | A last beat may be cut off | None is | Large |
| 29 | The last note of `gamma` is 75 semitones up | 77 | Both |

The small model also held that 26 contradicts itself, since 40 notes are left out in the voices' range and not 39. The brief says “up to B7 and no higher”, which makes it 39. The spec is right all the same.

## What it says about the studies

- **10 needs only six lanes.** The study says that a player needs a lane for each tempo. Both models gave each player one lane, with a pulse so fine that both tempi are whole numbers of it. The hits are the same. The price is a pulse such as 15/1972.
- **What the language was found to lack:** a set that starts at a note and has nothing below it (05, 17), silence as one of the outcomes of a draw (11), and a lane that changes its tempo (10). Each has a way round it, which the models found.

## How much this shows

- **It is translation and not composing.** The briefs were written from finished specs, by a model that knew the language. A person's first request would leave much more open.
- **Most of these are short and exact.** Eleven of the fifteen have a walk up a scale in them, and few have a form of any size. None has a melody, harmony or voices that answer each other.
- **It is one run of each**, and each model did the briefs in two batches of seven or eight. A later brief could gain from an earlier one.
- **The models had the whole language design**, without its passages on two of these pieces, and could run scripts of their own. They wrote and checked most of the specs with scripts. A model that runs on a small machine may have neither.
- **The scoring was wrong at first.** It did not look at pitch. It was mended, tried on a spec with one wrong note, and run again on everything.
