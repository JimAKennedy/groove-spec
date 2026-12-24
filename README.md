# Groove spec

A specification language for drum rhythms. A groove spec is a JSON document that
says what a rhythm is; any engine that supports it can perform it.

- [Vision](docs/plans/language-v1/vision.md): why this exists and what is built first
- [Language design](docs/language-design.md): what a spec can say and what it means

What exists:

- The C++17 library, in `include/` and `src/`: `groovespec` evaluates a spec, and
  `groovespec_json` reads its JSON text.
- The JSON schema for a document, a capability declaration and a conformance
  case, in `schema/`.
- The conformance cases, in `conformance/`: each is a document and the result any
  correct engine must give.
- A second evaluator in Python, in `python/groovespec/`, written from the design
  alone. `tools/run_conformance.py` runs every case through it.

The first engine will be [Poly](https://github.com/JimAKennedy/poly), a polymetric
drum sequencer.

## Writing a spec

A spec is a JSON document. You can write one by hand. Each document below is a
conformance case: both runners read this file, run every document in it, and fail
if the result is not the one shown.

### An empty spec

A spec says which lanes there are and what each one plays. The smallest spec has
no lanes and plays nothing. Its result is silence.

<!-- case: readme-1 document -->
```json
{"schemaVersion": 1, "ensemble": {"lanes": {}}, "statements": []}
```

The result is a list of lanes, and here it is empty:

<!-- case: readme-1 expect -->
```json
{"lanes": {}}
```

### A lane and its pattern

A lane is one voice of the kit, such as a kick. Each lane has a pulse, the
smallest step the lane counts in. `"1/16"` is a sixteenth note.

Every lane needs a `play` statement. A lane with none is refused as
unconstrained: the spec does not say what the lane does, so no engine may guess.

A pattern says which pulses are hits. `{"euclid": [4, 16]}` spreads four onsets as
evenly as it can over sixteen pulses. The result gives each lane's `pulse`, its
`period` (how many pulses before it repeats), its `onsets` (the pulses that sound)
and its `accented` hits.

<!-- case: readme-2 document -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {"kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]}
```

The kick hits on every fourth pulse, and nothing is accented:

<!-- case: readme-2 expect -->
```json
{"lanes": {"kick": {"pulse": "1/16", "period": 16, "onsets": [0, 4, 8, 12], "accented": []}}}
```

### An accent

An accent marks hits that are already there. It never adds one. Give `play` an
`accent` key holding a pattern; a hit is accented where the accent pattern also
has a pulse. `{"residue": [16, [0]]}` picks every pulse that leaves remainder 0
when divided by 16: pulse 0 of every sixteen.

<!-- case: readme-3 document -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {"kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]},
             "accent": {"residue": [16, [0]]}}}]}
```

Only the first kick is accented. The other three stay as they were:

<!-- case: readme-3 expect -->
```json
{"lanes": {"kick": {"pulse": "1/16", "period": 16, "onsets": [0, 4, 8, 12], "accented": [0]}}}
```

### A named pattern and a complement

Put a pattern under `patterns` to give it a name, and use it anywhere with
`{"ref": "name"}`. A pattern can also be built from others. `union` joins them,
and `complement` keeps every pulse they leave out.

Here `four` is the euclid pattern from before. `backbeat` is written out by hand:
`fixed` lists the pulses that sound, and `steps` is the length of the pattern, so
`{"fixed": [4, 12], "steps": 16}` sounds on pulses 4 and 12 of sixteen. The kick
plays `four` and the snare plays `backbeat`. The hat plays wherever neither the
kick nor the snare plays. Its accent is `{"residue": [4, [2]]}`: a residue pattern
`[m, [r, …]]` picks every pulse whose remainder after dividing by *m* is listed,
so this one picks pulses 2, 6, 10 and 14, the off-beats.

<!-- case: readme document -->
```json
{"schemaVersion": 1,
 "ensemble": {"lanes": {
   "kick": {"pulse": "1/16"},
   "snare": {"pulse": "1/16"},
   "hat": {"pulse": "1/16"}}},
 "patterns": {
   "four": {"euclid": [4, 16]},
   "backbeat": {"fixed": [4, 12], "steps": 16}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"ref": "four"}, "accent": {"residue": [16, [0]]}}},
   {"play": {"lane": "snare", "pattern": {"ref": "backbeat"}}},
   {"play": {"lane": "hat", "pattern": {"complement": {"union": [{"ref": "four"}, {"ref": "backbeat"}]}},
             "accent": {"residue": [4, [2]]}}}]}
```

The hat gets the twelve pulses the other two leave free, and four of them are
accented:

<!-- case: readme expect -->
```json
{"lanes": {
  "kick": {"pulse": "1/16", "period": 16, "onsets": [0, 4, 8, 12], "accented": [0]},
  "snare": {"pulse": "1/16", "period": 16, "onsets": [4, 12], "accented": []},
  "hat": {"pulse": "1/16", "period": 16, "onsets": [1, 2, 3, 5, 6, 7, 9, 10, 11, 13, 14, 15],
          "accented": [2, 6, 10, 14]}}}
```

### Major and minor accents

Some accents are stronger than others. From version 2 of the language, `accent` can
be a list of patterns, strongest first. Write `"schemaVersion": 2` to use it. A hit
takes its level from the first pattern in the list that has its pulse: level 1 for the
first pattern, level 2 for the second.

Here the hat plays every eighth note. Beat 1, pulse 0, gets the major accent, and
beat 3, pulse 8, the minor one:

<!-- case: readme-4 document -->
```json
{"schemaVersion": 2,
 "ensemble": {"lanes": {"hat": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "hat", "pattern": {"residue": [2, [0]]},
             "accent": [{"residue": [16, [0]]}, {"residue": [16, [8]]}]}}]}
```

The result lists the accented hits as before, and `levels` gives the level of each:

<!-- case: readme-4 expect -->
```json
{"lanes": {"hat": {"pulse": "1/16", "period": 16, "onsets": [0, 2, 4, 6, 8, 10, 12, 14],
                   "accented": [0, 8], "levels": [1, 2]}}}
```

### Checking a spec

To check a spec of your own, save it as `my-spec.json`. From the root of this
repository, run the Python evaluator on it. It needs Python 3.10 or later and
nothing installed.

```bash
python3 -c "import sys, json; sys.path.insert(0, 'python'); from groovespec import perform; print(json.dumps(perform(open(sys.argv[1], 'rb').read()), indent=2))" my-spec.json
```

It prints each lane's hits, or the reasons your spec is refused.

To run every conformance case, which includes the cases in this README:

```bash
python3 tools/run_conformance.py
```

The C++ library runs the same cases:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

If you are writing an engine, [conformance/README.md](conformance/README.md)
defines the case format and what your engine must agree on.

## Contributing code from elsewhere

This repository is Apache-2.0. Do not copy in code from GPL or AGPL projects,
including TidalCycles, Strudel and SuperCollider. Section 9 of the language design
lists what may be reused and what is for reference only.

## License

Apache-2.0. See [LICENSE](LICENSE).
