# Conformance cases

A conformance case is a JSON file that pairs a document of the language with what
performing it gives: each lane's pulse, hits and accents, on their own or in each passage of
an arrangement, or the reasons it is refused.
An implementation conforms when it passes every case here. The cases need no
particular language to use: read a case, perform its document, compare, and
report the first difference.

The language is defined in `docs/language-design.md`. This file defines the case
format only, and what a runner must check.

## A case

A case is one file, `conformance/<name>.json`, holding one JSON object. `conformance/` has no subdirectories, and `README.md` is the only file in it that is not a case (the top-level `README.md` holds more cases, below): a runner fails on any other file, by name, and on a case name used twice. A case
file is itself strict JSON as §4.2's *JSON text* defines it: no duplicate keys,
no lone surrogates, every integer within 64 bits, and arrays and objects nested at
most 64 deep, counting the root. A runner refuses a case file that breaks this.

| Key | |
| --- | --- |
| `case` | Required. The file's name without `.json`: lowercase ASCII letters, digits and `-`. |
| `description` | Required. One sentence, for a person. |
| `document` | The document, a JSON object. |
| `documentText` | The text of the document, a string, encoded as UTF-8. |
| `documentHex` | The document's bytes as lowercase hexadecimal pairs with no spaces, for text that is not UTF-8. |
| `capabilities` | Optional. An engine's declaration in §4.1's JSON form. When present, the document is checked against it as well. |
| `expect` | Required. An object with exactly one of `lanes`, `passages` and `refused`. `meter` may stand beside `lanes`, and `arrangement` always stands beside `passages`. |
| `source` | Optional. A string naming where an expected result was checked from. |

Exactly one of `document`, `documentText` and `documentHex` is present. No other
key is allowed. `schema/case.schema.json` states all of this, and the repository
checks every case against it, so a runner need not check a case's shape again.
A runner does check what the schema cannot see, and refuses a case file that fails:

- the file is strict JSON, as above;
- `case` equals the file's name;
- a `document` holds no number with a fraction or an exponent;
- a `document` case does not expect a `malformed` refusal with no `pointer`.

**`document` is given to the reader as text** that holds the same values with every
object's members in the order written. Whitespace and the positions of values are
not part of the case. Text that breaks a JSON text rule cannot be written as a
`document`, so it is written as `documentText` or `documentHex`.

## What a case expects

**`lanes`** is for a document with `statements`. It maps every declared lane to an object with these members, of which `levels`, `voice`, `pitchUnit`, `origin`, `pitch`, `laws`, `changes`, `shifts`, `breaks`,
`then` and `sounds` may be left out:

- `pulse`: the lane's pulse as `"p/q"`, reduced (§4.3), so a lane written `"2/32"`
  is expected as `"1/16"`;
- `period`: the lane's period as written (§3.5);
- `onsets`: the hits in `[0, period)`, ascending;
- `accented`: the accented hits, ascending, a subset of `onsets`;
- `levels`: each accented hit's accent level, 1 for the strongest, in the order of
  `accented`. Left out of a case, it is 1 for every accented hit; a
  result always has it;
- `changes`: the lane's constructions and reductions (§4.3), in order, each an object with exactly
  `type`, `start` and `at`, a list as long as `onsets`, the times in whole notes as `"p/q"`,
  reduced. Left out of a case, the lane has none;
- `shifts`: the moments at which the lane's offset changes (§4.3), in order, each an object with
  exactly `at`, in whole notes as `"p/q"`, reduced, and `offset`. Left out of a case, the lane has none;
- `breaks`: the lane's breaks (§4.3), in order, each an object with exactly `every` and
  `length`, in whole notes as `"p/q"`, reduced. Left out of a case, the lane has none;
- `voice`: the voice of each hit (§3.8, §4.3), by name, a list as long as `onsets`. Left out of a case, the lane gives none;
- `pitchUnit` and `pitch`: the unit of the lane's steps (§3.9, §4.3), as `"p/q"` of an octave, reduced, and the step of each hit, a list as long as `onsets`. Left out of a case, the lane gives none. Where a law draws the steps the unit is there and no `pitch`;
- `origin`: the note that step 0 is, as §4.3 gives it: `C#3` and never `Db3`. It is there exactly when the lane has one, and the unit with it. Left out of a case, the lane gives none;
- `length` and `dynamic`: how long each hit lasts, in whole notes as `"p/q"`, reduced, and the mark of each (§3.11, §4.3), each a list as long as `onsets`. Left out of a case, the lane gives none, as where a law draws them;
- `laws`: the lane's laws (§3.10, §4.3), in order, each an object with exactly one of `keep`, as `"p/q"`, reduced, with `to`, written likewise, and `span`, two times in whole notes as `"p/q"`, reduced, where the chance moves, and `voice`, `pitch`, `length` and `dynamic`, the weights above 0 as in the document, and with `key`, 16 hexadecimal digits, and `in`, a list of hits, `loop`, a number of the lane's pulses, and `again`, `repeat` or `redraw`, each only where the law has one. Left out of a case, the lane has none;
- `then`: what the lane changes to (§3.5, §4.3), in order, each an object with exactly `at`, when, in whole notes as `"p/q"`, reduced, and `lane`, the whole lane as it is from then on, with the members of this list but for `then` and `sounds`. Left out of a case, the lane does not change;
- `sounds`: an object with exactly `from`, `to` and `pulses`, and `playing`, `levels`, `voice`, `pitch`, `length` and `dynamic` if the case asks for them, or a list, not empty, of such objects, each asked in turn: the pulses that sound (§4.3)
  from pulse `from` up to and not including `to`, ascending, the accent level of each, 0 for a hit that is not accented, and the voice, the step, the length and the dynamic of each. Pulses count from where the lane's do, on past
  its period. `playing` is which playing of its passage is asked about (§3.10), 0 where it is left out. It is not a part of a result: a runner asks the implementation about each
  pulse in turn. Left out of a case, nothing is asked. In a passage it takes no account
  of where an entry ends.

**`meter`**, beside `lanes`, is there exactly when the document has a meter (§3.6), an
object with exactly:

- `pulse`: the meter's pulse as `"p/q"`, reduced;
- `bar`: the length of its bar, in its own pulses;
- `weights`: the metric weight of each pulse from 0 to the end of the meter's period.

**`passages`** is for a document with an arrangement (§3.7). It maps every passage of the
document to an object with `lanes`, as above for each lane the passage plays and no
other, and with `meter`, as above, exactly when a meter is in force in the passage.

**`arrangement`** stands beside it: a list of objects, one for each entry in order, with
exactly:

- `passage`: the name of the entry's passage;
- `start` and `length`: in whole notes as `"p/q"`, reduced, so the first start is
  `"0/1"`;
- `playing`: how many entries before it name the same passage (§4.3), only where a lane that `passages` gives for it, or one of its own `laws`, has `redraw`;
- `laws`: the law that a grid gives each lane in this entry (§3.10, §4.3), by lane, each as in the `laws` of a lane. Left out of a case, there are none;
- `sounds`: for some of the lanes that the passage plays, by name, what is asked, as in the `sounds` of a lane, with the entry's own `playing` where a window has none, and with the law that `laws` gives the lane. It is not a part of a result. It takes no account of where the entry ends.

The order of the lanes, of the passages, and the lanes' strata, which a performance also gives (§4.3), are
not part of a case: neither changes the rhythm.

**`refused`** is the list of refusals, in order. Each is an object with `kind` and
exactly the fields its kind carries in a case. §4.3 gives each kind's meaning and
where it is located.

| Kind | Fields in a case |
| --- | --- |
| `malformed` | `pointer`; or, for text that is not JSON, `line` and `column` and no `pointer` |
| `unsupported` | `pointer`, `construct` |
| `invalid-argument` | `pointer` |
| `unknown-name` | `pointer`, `name` |
| `circular-name` | `pointer`, `name` |
| `passage-length` | `pointer`, `name`, `lane` |
| `missing-capability` | `passage`, `statement`, `lane`, `unsupported`, `name`, `needs`, `limit`; for `lanes`, `arrangement`, `passages`, `entries` and `grid`, and for the `law` and the `moving-keep` that a grid needs, no `passage`, `statement` or `lane`; for `process` of type `break`, no `lane`; `passage` only with an arrangement |

`period-too-long` and `too-much-work` are not kinds of the language, so no case
expects them.

## The same document at version 9

A document of version 1 to 8 that performs means the same at version 9 (§4). So a runner performs
each case that expects `lanes` or `passages` twice when its `schemaVersion` is below 9: as written, and
with it raised to 9. Both must give what the case expects.

A refused document of version 3 to 8 is refused in the same way at version 9, unless it uses what a later version
adds, so those cases are run twice too. A case where version 9 allows what version 3 to 8 refuses has a name
that ends in `-in-version-3`, `-in-version-4`, `-in-version-5`, `-in-version-6`, `-in-version-7` or `-in-version-8`, and is run once.

## Size

No case needs more than 4,096 pulses at any step of evaluation. The period of a `from` may be longer, since no step needs it (§3.9), and no lane has a range of more than 4,096 steps
where a law or a `from` looks through it. An
implementation's own period limit is tested in its own tests, not by a case.

## Comparing

A runner compares in this order and reports the first difference only, as

```
<file>: <path>: expected <value>, got <value>
```

with `<value>` written as compact JSON.

1. Whether the result is `lanes`, `passages` or `refused`: path `/expect`. The values are
   `"lanes"`, `"passages"` or `"refused"`, and for a result of `refused` its first refusal.
2. For `lanes`: the lane names, sorted, at path `/expect/lanes`; then each lane in
   name order, its `pulse`, `period`, `onsets`, `accented`, `levels`, `voice`, `pitchUnit`, `origin`, `pitch`, `length`, `dynamic`, `laws`, `changes`, `shifts`, `breaks`, `then` and `sounds`, at path
   `/expect/lanes/<lane>/<field>`, the values of `sounds` being the two lists of pulses, or where those agree the two of levels, then of voices, of steps, of lengths and of dynamics; of `then`, for each index `i` below both lengths, its `at` and then its `lane` as here, at paths that start `/expect/lanes/<lane>/then/<i>/`, and then the count; then `meter`, at path `/expect/meter`, written
   `absent` where there is none, and its `pulse`, `bar` and `weights`, each at path
   `/expect/meter/<field>`.
3. For `passages`: a result that has `meter` beside them differs, at path
   `/expect/meter`; then the passage names, sorted, at path `/expect/passages`; then each
   passage in name order, its `lanes` and `meter` as in step 2, at paths that start
   `/expect/passages/<name>/` in place of `/expect/`; then for each index `i` below both
   lengths of `arrangement`, its `passage`, `start`, `length`, `playing` and `laws`, either of the last two written `absent` where there is none, and then its `sounds`, lane by lane in name order, compared as a lane's are, at path
   `/expect/arrangement/<i>/<field>`; then the count, at path `/expect/arrangement`, with
   the two counts as the values.
4. For `refused`: for each index `i` below both lengths, `kind`, then the case's
   fields in the table's order, at path `/expect/refused/<i>/<field>`. Every field
   the case gives must be equal. A field the case leaves out must be absent in the
   result; its path is that field's and the expected value is written `absent`.
   For `pointer`, absent means no pointer at all, so a refusal at the root, whose
   pointer is `""`, is written with `"pointer": ""`. Of `construct`, `name`, `passage`, `statement` and `lane`, a field the case leaves out must be absent from the
   result or empty where the result's field is a string. Any other field the case leaves out
   (`line`, `column`, `needs`, `limit`, `unsupported`) is not compared. Then the
   count, at path `/expect/refused`, with the two counts as the values.

A refusal's explanation for a person (`reason`) is never compared, nor are `line`
and `column` where the case gives a `pointer`.

## The README's cases

Every complete document the top-level `README.md` shows is a case, so that the
README cannot disagree with the language. They are not files. A runner reads the
README as lines split at `\n`, each with one trailing `\r` removed.

A case `<name>` is two markers, each a line that is exactly
`<!-- case: <name> document -->` or `<!-- case: <name> expect -->`, starting in
column 0. `<name>` is `readme`, or `readme-` followed by digits. After each marker
come blank lines only, then a line that is exactly ` ```json `, then the block's
content, which ends before the next line that is exactly ` ``` `. The `document`
block is the case's `document`, the `expect` block its `expect`.

A runner builds `{"case": "<name>", "description": "The README's document <name>",
"document": …, "expect": …}` for each name and runs it like any other, reported as
`README.md#<name>`. The run fails when a name has no `document` marker or no
`expect` marker, or has either twice; when a marker is not followed by a `json`
block; or when no case is named `readme`. `readme` is the README's
first whole groove; `readme-1`, `readme-2` and so on are the other documents, in the
order shown. The schema check
builds the same cases, through the same extraction in `tools/readme_cases.py`,
and checks each against `schema/case.schema.json`.

## Running the cases

In this repository the C++ library runs every case:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build --parallel
ctest --test-dir build -R Conformance --output-on-failure
```

A second evaluator, in Python and written from the language design alone, runs
every case too. It needs Python 3.10 or later and nothing installed:

```bash
python3 tools/run_conformance.py
```

`tools/check_schema.py` checks the shape of every case, the README's included, with the project's `.venv`
active.
