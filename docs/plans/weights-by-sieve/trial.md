---
class: gated
---

# The trial of the forms

Status: fixed before the first run (2026-12-31)

It asks whether a model that writes a spec from an English brief makes fewer mistakes with the forms that
[the vision](vision.md) proposes than with those of version 8. This page was committed before the first run.

## What is done

- **The brief** has a piece of four sections for three instruments of 24 semitones each. Each section has a scale of seven notes and some notes of it that are more likely than the rest: three times a triad, and once three notes with two different weights. One instrument
  starts on C. The others start on E and on A, so that their sieves have to be turned, or counted from a named note.
- **The rules** are a short text on patterns, steps and laws. The *long* text has the forms of version 8. The *short* one has those and the two proposed: `where` with `else`, and `origin`. Nothing else differs, and neither says that there is another.
- **The answer** is the patterns and the twelve laws, as JSON.
- **The models** are Claude Opus 5.6 and Claude Haiku 5.5, as `claude-opus-5-6` and `claude-haiku-5-5`.
- **Five runs** of each model with each text, which is twenty runs and 240 laws. Each is a new conversation with no tools, no memory and no instructions but one neutral sentence. So no model can write a script or try its answer.
- **Every run counts.** None is asked for again because of what it says. Only a call that fails without giving an answer, as when a service is not there, is made again, and the evidence says so.

## How it is scored

`tools/score_trial.py` works out the weight that each law gives to each step and compares it with the brief. A law is right when every step has its weight, or all have them in the same proportion. Any other is counted once, by the
first of these that fits: missing, or in an answer that cannot be read; refused by the rules; turned, when moving all its notes by one interval would make it right; wrong notes; wrong weights.

- **The main figure** is how many of the 60 laws of each form and model are right.
- **Beside it** are how many whole answers are right, the count of each fault, and the laws that are right for each instrument. The instrument on C needs no turning in either form, so it shows the weights by themselves.

## What it can show

Five runs show a large difference and not a small one. The laws of one answer are not independent, since a model tends to make one slip in all of them, so the result is given run by run and no test of significance is made. It says
nothing of models that can run code, of other models, or of people.

## What is private

The brief, the texts, the key and the answers are the owner's and are not published. These are the SHA-256 sums of what was fixed, so that a change made later would show:

| File | SHA-256 |
|---|---|
| The message with the long text | `fc0003beb21285ae6c9573c20515e8dd3dce2e7fe8bb9a862d32c773d2625bad` |
| The message with the short text | `bccdc5765e1555190f1f9118d50545edf09652d6632a2858af649a05594deec0` |
| The one sentence | `defe3d9e996191d41e30460cb7ae64be9f8ba6fde502c3c3910d9474f04483e2` |
| The key | `0235cc7d6cc9928de89586de51fe9b9d35828a686eecb51c96ebb0f6fe5797a8` |
