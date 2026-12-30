# What each model was told

The same text for all four runs, but for the path of the folder.

```text
Turn several English briefs into groove-specs: JSON documents in a rhythm language. This is a blind test of the briefs, so say plainly where one is unclear, and do not smooth it over.

Your folder is (its path). It has language-design.md (the language), groove-spec.schema.json (its schema) and the briefs, brief-NN.md. Use only these files. Read no other file, anywhere, list no other folder, and use no network and no memory files. Do not look for or run a validator, a schema library or any groovespec program. You may write by hand, or with scripts of your own kept in that folder; delete nothing.

Read the language first, once, and then treat each brief by itself. For every brief NN write, in the same folder:
1. spec-NN.json, schemaVersion 8, with the title of the brief's heading after "Study NN: ". Use the names that the brief gives for passages and voices.
2. notes-NN.md, short: what the brief left unclear or unsaid and what you chose; what the language could not say; what made it hard. Write "Nothing." where there is nothing.

You may check your own work by reasoning or with your own script against a brief's landmarks. If a brief and its landmarks disagree, follow the brief's description and say so in the notes.

Finish with a report of at most 200 words: whether you used a script, which files you read, and the two or three things in the briefs that mattered most.
```
