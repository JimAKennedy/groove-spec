// SPDX-License-Identifier: Apache-2.0
//
// An engine that plays groove specs, small enough to read in one sitting. It says what it
// can play, refuses the rest, and plays in the two ways an engine can: ahead, listing every
// hit before it is due, and live, asking what sounds now from an audio callback.
//
// It counts time in MIDI ticks. An engine that makes sound would count samples.
#pragma once

#include <groovespec/perform.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace midi_engine {

constexpr std::int64_t kTicksPerWhole = 3840;  // 960 to a quarter note

// What this engine can play, as design §4.1 writes it.
std::string_view declaration();

// One hit. `track` is an index into Song::tracks.
struct Note {
  std::int64_t tick;
  std::size_t track;
  int velocity;
  std::int32_t voice;  // an index into Track::voices, and 0 for a lane without any
  std::int64_t step;   // each Track::unit of an octave, and 0 for a lane without one
  // How long it lasts, unless the track's next note sounds sooner, which ends it. 0 for a drum whose lane
  // does not say, which sounds as long as it likes.
  std::int64_t ticks;
};

// A lane for as long as one entry of the piece plays it, with its times in whole numbers:
// pulse p is at (start + p * step) / parts of a whole note.
struct Line {
  const groovespec::PerformedLane* lane;
  std::size_t track;
  std::int64_t start, step, parts;
  std::int64_t pulses;  // how many it lasts
  std::int64_t playing;  // how many entries before this one play the same passage
  const groovespec::PerformedLaw* law;  // that a grid gives the lane in this entry, or null

  std::int64_t tickOf(std::int64_t pulse) const;
};

struct Track {
  std::string name;
  std::optional<std::string> stratum;
  std::vector<std::string> voices;  // those it chooses among; empty when it chooses none
  std::optional<groovespec::Pulse> unit = {};     // how far apart its steps are, if it has any
  std::optional<std::int32_t> origin = {};        // the note at step 0, in semitones from middle C, if it plays notes
};

// From when a file's bars have how many beats, and of what: 4 and 4 for 4/4.
struct Signature {
  std::int64_t tick;
  int beats, unit;  // `unit` is a power of 2
};

// An entry of the arrangement, and where it starts.
struct Section {
  std::int64_t tick;
  std::string passage;
  std::size_t playing, of;  // which playing of its passage it is, from 1, and of how many
};

// An entry whose last bar is longer than what is left of it, since MIDI has no time signature for that.
struct Rest {
  std::size_t entry;  // counted from 1
  std::string passage;
  int beats, unit;          // that last bar
  groovespec::Time lasts;   // how long nothing plays, before the next entry starts
};

// A spec, read and laid out in time. Nothing in it changes while it plays.
struct Song {
  groovespec::Performance performance;  // `lines` points into it
  std::vector<Track> tracks;            // a lane each
  std::vector<Line> lines;
  std::vector<Signature> signatures;    // of the meters MIDI can write, where they change
  std::vector<Section> sections;        // none where it loops
  std::vector<Rest> rests;
  std::int64_t ticks = 0;               // how long it lasts
  std::int64_t silence = 0;             // and the rest after that, which fills its last bar

  Song() = default;
  Song(Song&&) = default;  // moving keeps what `lines` points at where it is
  Song& operator=(Song&&) = default;
  Song(const Song&) = delete;
};

// How much to play of a piece that loops for ever, and so has no length of its own.
struct Length {
  std::int64_t count = 16;
  enum class In { Either, Bars, WholeNotes } in = In::Either;  // either: bars if it has them
};

struct Refused {
  struct Reason {
    std::string text;
    std::string place = "";  // in the spec, as "line:column", or empty where it has none
  };
  bool wrongUse = false;  // whether it is `length` that is wrong, and not the spec
  std::vector<Reason> reasons;
};

// `seed`, if there is one, takes the place of the spec's own.
std::variant<Song, Refused> load(std::string_view json, const std::optional<Length>& length,
                                  std::optional<std::int64_t> seed = {});

// Every note of the song, in order.
std::variant<std::vector<Note>, Refused> playAhead(const Song& song);

// Plays a song a block at a time, as an audio callback is asked to.
class Player {
public:
  explicit Player(const Song& song);  // allocates; `song` must outlive it

  // Calls `play(note)` for each note of the next `ticks` ticks. It does not allocate, lock or
  // throw, unless `play` does. The notes of a block are in order within a lane.
  template <class Play>
  void next(std::int64_t ticks, Play play);

private:
  struct Playing {
    const Line* line;
    std::int64_t pulse;  // the next one
  };
  std::vector<Playing> playing_;
  std::int64_t now_ = 0;
};

// A hit of the library's as this engine's: a `Sounding` or a `TimedHit` of `line`'s lane.
template <class Hit>
Note noteOf(std::int64_t tick, const Line& line, const Hit& hit);

// How hard to hit. An accent level of 1 is the strongest, and 0 is no accent.
int velocityOf(std::int32_t level, std::optional<groovespec::Dynamic> dynamic);

// How long a note lasts, from its length, if the lane has any.
std::int64_t ticksOf(const groovespec::PerformedLane& lane, std::optional<groovespec::Pulse> length);

template <class Hit>
Note noteOf(std::int64_t tick, const Line& line, const Hit& hit) {
  return Note{tick, line.track, velocityOf(hit.level, hit.dynamic), hit.voice, hit.step, ticksOf(*line.lane, hit.length)};
}

template <class Play>
void Player::next(std::int64_t ticks, Play play) {
  const std::int64_t end = now_ + ticks;
  for (Playing& p : playing_) {
    // Each pulse that falls in this block sounds, or does not.
    for (; p.pulse < p.line->pulses; ++p.pulse) {
      const std::int64_t tick = p.line->tickOf(p.pulse);
      if (tick >= end) break;
      // region:hit
      if (const auto hit = groovespec::hitAt(*p.line->lane, p.pulse, p.line->playing, p.line->law))
        play(noteOf(tick, *p.line, *hit));
      // endregion:hit
    }
  }
  now_ = end;
}

}  // namespace midi_engine
