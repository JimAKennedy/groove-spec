// SPDX-License-Identifier: Apache-2.0
//
// Writing a standard MIDI file. Nothing here knows about groove specs.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace midi_engine {

struct MidiNote {
  std::int64_t start, end;  // in ticks
  int number, velocity;
  int channel = 10;  // from 1 to 16; 10 is for drums
  int bend = 0;      // how far from `number` it sounds, in parts of a semitone, `kBends` to each
};
constexpr int kBends = 4096;  // as many as a pitch wheel tells apart when it bends by 2 semitones at most

struct MidiTrack {
  std::string name;
  std::vector<MidiNote> notes;  // by start
  struct Program {
    int channel, number;
  };
  // The sound each channel starts with, from 0 to 127. These are the channels whose notes may bend.
  std::vector<Program> programs = {};
};

struct TimeSignature {
  std::int64_t tick;
  int beats, unit;  // 4 and 4 for 4/4; `unit` is a power of 2
};

struct Marker {
  std::int64_t tick;
  std::string text;
};

struct MidiSong {
  int ticksPerQuarter = 960;
  int microsecondsPerQuarter = 500000;
  std::int64_t ticks = 0;  // how long it lasts, below 2^28
  std::vector<TimeSignature> signatures;
  std::vector<Marker> markers;
  std::vector<MidiTrack> tracks;
};

// The bytes of the file: a track for the tempo, the time signatures and the markers, and
// then one for each of `tracks`.
std::string midiFile(const MidiSong& song);

}  // namespace midi_engine
