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
};

struct MidiTrack {
  std::string name;
  std::vector<MidiNote> notes;  // by start
};

struct TimeSignature {
  std::int64_t tick;
  int beats, unit;  // 4 and 4 for 4/4; `unit` is a power of 2
};

struct MidiSong {
  int ticksPerQuarter = 960;
  int microsecondsPerQuarter = 500000;
  std::int64_t ticks = 0;  // how long it lasts, below 2^28
  std::vector<TimeSignature> signatures;
  std::vector<MidiTrack> tracks;
};

// The bytes of the file: a track for the tempo and the time signatures, and then one for each
// of `tracks`, all on channel 10, which is for drums.
std::string midiFile(const MidiSong& song);

}  // namespace midi_engine
