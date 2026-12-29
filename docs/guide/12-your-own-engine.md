---
class: gated
---

# Your own engine

**Path: Your own engine.** This is for programmers. You need to know what a spec is, and one of C++, JavaScript and Python.

You have a program that makes sound, in C++, and it knows nothing of groove specs. At the end of this chapter it reads one, refuses what it cannot play, and plays the rest. This is for drums alone, one sound for each lane, which
is all that most engines need.

The code is from [`drums.cpp`](../../examples/midi-engine/drums.cpp), a whole engine of about 150 lines. The project's own checks build it on Linux, macOS and Windows and run it on every piece of this guide, so what you copy from here
works. For JavaScript or Python, [the next chapter](13-from-javascript-and-python.md) is shorter.

## Get the library

It needs C++17 and brings in nothing else. With CMake:

<!-- from: examples/midi-engine/CMakeLists.txt region:fetch -->
```cmake
include(FetchContent)
FetchContent_Declare(groovespec
  GIT_REPOSITORY https://github.com/JimAKennedy/groove-spec.git
  GIT_TAG v7.0.0)
FetchContent_MakeAvailable(groovespec)
```

<!-- from: examples/midi-engine/CMakeLists.txt region:link -->
```cmake
target_link_libraries(engine PUBLIC groovespec::groovespec_json)
```

Its tests and programs are not built inside your project. `groovespec::groovespec_json` reads specs. An engine that only builds patterns in code can link `groovespec::groovespec`, which has no JSON in it.

Two headers are enough:

<!-- from: examples/midi-engine/drums.cpp region:include -->
```cpp
#include <groovespec/capabilities.h>
#include <groovespec/perform.h>
```

## Say what you can play

You need not play the whole language. You declare what you can, and the library compares each spec with that. So your engine never plays a spec wrongly and says nothing.

<!-- from: examples/midi-engine/drums.cpp region:declare -->
```cpp
std::string_view declaration() {
  return R"({"capabilitiesVersion": 3,
 "operators": ["euclid", "residue", "cells", "fixed", "union", "intersect",
               "complement", "rotate", "ref"],
 "accentLevels": 3,
 "processes": ["break", "construction", "reduction", "phase-shift-lock"],
 "arrangement": true,
 "maxLanes": 16,
 "maxPeriod": 4096}
)";
}
```

This is the file that `groovespec check --engine` took in [chapter 8](08-is-it-right.md#can-your-engine-play-it), written into the program. Give it to your users as a file too, and they can check a spec without your engine.

- Leave out `maxLanes`, `maxPeriod`, `maxPassages`, `maxEntries` or `pulses` where you have no limit.
- Anything else that you leave out, you lack, or have one of: no processes, no arrangement, one accent level. The exception is `accent`: say `false` if you have none.
- It says nothing of tuning or chance, so a spec that needs them is refused.

[What a declaration can say](../reference/declaration.md) has each member, with a spec that needs it.

Start small. An engine that declares `euclid` and nothing more is an honest one, and each thing you add is a line here.

## Read a spec, or refuse it

`perform` does all of it. It reads the text, works out every lane, and checks it against your declaration. You get a `Performance`, or a list of `Refusal`s, and never an exception:

<!-- from: examples/midi-engine/drums.cpp region:read -->
```cpp
// The declaration is the engine's own, so it always reads.
const auto engine = std::get<groovespec::Capabilities>(groovespec::readCapabilities(declaration()));

const auto result = groovespec::perform(json, engine);
if (const auto* refusals = std::get_if<std::vector<groovespec::Refusal>>(&result)) {
  for (const groovespec::Refusal& r : *refusals) {
    std::cout << name << ":";
    // What this engine lacks has no place in the text; what is wrong with the spec has.
    if (r.line != 0) std::cout << r.line << ":" << r.column << ":";
    std::cout << " " << r.reason << "\n";
  }
  return 1;
}
const auto& piece = std::get<groovespec::Performance>(result);
```

This is what the program prints for three specs: a good one, one with a mistake, and one that is good and asks for more than drums.

<!-- runs: drums toms-build.json toms-wrong.json tuned.json -->
```console
$ drums toms-build.json toms-wrong.json tuned.json
toms-build.json: 153 hits
toms-wrong.json:15:43: euclid: more hits than steps
tuned.json: lane 'bass' is tuned, which this engine does not support
```

- `reason` is a sentence to show a person. `kind`, `pointer` and the rest are for your program. [Refusals](../reference/refusals.md) has every kind.
- What is wrong with the spec comes first, one mistake at a time. <!-- [verified: Perform.EvaluationBeforeCapabilities] --> If nothing is, everything that your engine lacks is listed at once. <!-- [verified: Perform.MissingCapabilities] -->
- A small text can ask for a great deal of work. `Limits`, the last argument but one of `perform`, bounds it, and its defaults are safe for specs from strangers. <!-- [verified: Perform.HostileChainIsRefusedByDefault] -->

## What you get

A `Performance` is one of two things:

- **A groove that loops for ever.** `lanes` has every lane, and `arrangement` is empty.
- **A piece with a length.** `arrangement` lists its entries as `PlacedPassage`s, each with the name of a passage, a start and a length. `passages` has the lanes that each one plays.

A `PerformedLane` has a `name`, to match with your sounds, and a `pulse`, the length of one step as a fraction of a whole note. It also has its hits over one period. **Do not play those directly.** Breaks, builds and
shifts are kept beside them, so ask the functions below, which take them into account.

This goes through both kinds, with a `play` of your own:

<!-- from: examples/midi-engine/drums.cpp region:piece -->
```cpp
// A groove that loops has only `lanes`. This plays 64 pulses of each, from the start.
for (const groovespec::PerformedLane& lane : piece.lanes) {
  const groovespec::Time length{64 * lane.pulse.num, lane.pulse.den};
  play(lane, groovespec::PlacedPassage{"", {0, 1}, length});
}
// A piece has entries, each of which plays the lanes of one passage.
for (const groovespec::PlacedPassage& entry : piece.arrangement)
  for (const groovespec::PerformedPassage& passage : piece.passages)
    if (passage.name == entry.passage)
      for (const groovespec::PerformedLane& lane : passage.lanes) play(lane, entry);
```

A lane's pulses count from 0 again at the start of every entry, as [chapter 4](04-passages.md#every-entry-starts-afresh) says.

## Keep time as fractions

A `Time` is a fraction of a whole note. Keep it one for as long as you can, and turn it into samples last:

<!-- from: examples/midi-engine/drums.cpp region:samples -->
```cpp
// At 48000 samples a second and 120 quarter notes a minute.
constexpr std::int64_t kSamplesPerWhole = 96000;

std::int64_t sampleOf(groovespec::Time time) { return time.num * kSamplesPerWhole / time.den; }
```

If you round each step and add up what you rounded, two lanes that should meet drift apart by a sample now and then, and after some minutes you hear it.

## Play ahead

`hitsOf` lists every hit of a lane in one entry, in order, each with its time from the start of the piece and its accent level. Use it to fill a sequence, draw a grid or write a file.

<!-- from: examples/midi-engine/drums.cpp region:ahead -->
```cpp
groovespec::Result<std::vector<Hit>> playAhead(const groovespec::PerformedLane& lane,
                                               const groovespec::PlacedPassage& entry) {
  const auto hits = groovespec::hitsOf(entry, lane);
  if (const auto* error = std::get_if<groovespec::Error>(&hits)) return *error;
  std::vector<Hit> out;
  for (const groovespec::TimedHit& hit : std::get<std::vector<groovespec::TimedHit>>(hits))
    out.push_back({sampleOf(hit.at), hit.level});
  return out;
}
```

It gives an `Error` for more hits than `Limits` allows, and for an entry that does not last a whole number of the lane's pulses. `perform` never gives you one of those, so you see it only for an entry of your own making.

## Play live

An audio callback asks another question: does this pulse of this lane sound, and how strongly? `heard` answers it:

<!-- from: examples/midi-engine/drums.cpp region:live -->
```cpp
// One lane, playing one entry.
struct Playing {
  const groovespec::PerformedLane* lane;
  groovespec::Time start;  // when the entry starts
  std::int64_t end;        // the sample at which it ends
  std::int64_t pulse = 0;  // the next one, counted from the entry's start
};

// Plays what falls before sample `until`, from inside the audio callback.
template <class Play>
void playLive(Playing& p, std::int64_t until, Play play) {
  for (;; ++p.pulse) {
    // The start and the pulses before this one, added as fractions and rounded once.
    const auto [num, den] = p.lane->pulse;
    const std::int64_t sample =
        sampleOf({p.start.num * den + p.pulse * num * p.start.den, p.start.den * den});
    if (sample >= until || sample >= p.end) return;
    if (const auto level = groovespec::heard(*p.lane, p.pulse)) play(sample, *level);
  }
}
```

Call it with the last sample of each block. It plays what falls before that, and remembers where it was. A groove that loops has no `end`.

`heard` gives nothing for a pulse that is silent. For one that sounds it gives the accent level: 1 for the strongest, 2 and up for weaker ones, and 0 for a hit with no accent. So it is not a loudness, and you choose
those. The example engine that writes MIDI plays levels 1, 2, 3 and 0 at velocities of 120, 104, 88 and 72.

Both ways give the same hits, and `drums` compares them for every spec it is given: that is what its count of hits above stands for.

If your engine is a step sequencer with a fixed number of steps, use `reduce`. It gives a lane over the shortest period after which it repeats. <!-- [verified: Process.ReduceKeepsWhatIsHeard] -->

## What is safe in an audio callback

A callback must not wait, and memory that is allocated there may make it wait. So the library is in two halves:

| Call | In a callback | Why |
|---|---|---|
| `heard`, `hitAt`, `sounds` | Yes | They allocate nothing and take no lock. Their time grows with the number of breaks, and hardly with the number of hits |
| `lawOf` | Yes, but call it once, when an entry starts | It allocates nothing, and looks through the lanes that a `grid` names |
| `perform`, `readCapabilities` | No | They read text and build a performance |
| `hitsOf`, `reduce` | No | They build a list |

So perform the spec on another thread, and hand the finished `Performance` to the callback. Nothing in it changes while it plays. A new version of the spec is a new `Performance`: swap the two at a pulse of your choice, and let the old one go outside the callback.

A test plays the three pieces of this guide through the loop above, and counts the memory allocated while it does. There must be none.

## Is it right?

Compare your engine with the others. [`conformance/`](../../conformance/README.md) has specs beside the result that any correct engine must give. If your engine uses this library, they show that you use it rightly. If it does not, they
are how you know that it agrees.

## Try it

Build the example, and take a line away:

```bash
cmake -S examples/midi-engine -B build-engine
cmake --build build-engine --config Release --parallel
```

`build-engine/drums examples/pieces/phasing.json` says how many hits it played. Now delete `"phase-shift-lock"` from the declaration in `drums.cpp`, build again, and run it again. The piece is refused, with a sentence for each statement
that needs what your engine no longer has.

From here, [Using the library](../library.md) adds what lies beyond drums: several sounds in a lane, tuning, notes, lanes that change, and chance. Each is a line in the declaration and a little more in the loop. [The C++ interface](../reference/cpp-interface.md) has every type and function.
