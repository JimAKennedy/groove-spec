// SPDX-License-Identifier: Apache-2.0
#include "midi_file.h"

#include <algorithm>

namespace midi_engine {
namespace {

std::string bytes(std::int64_t value, int count) {
  std::string out;
  for (int i = count - 1; i >= 0; --i) out += static_cast<char>(value >> (8 * i) & 0xFF);
  return out;
}

// Seven bits to a byte, with the top one set on all but the last.
std::string variable(std::int64_t value) {
  std::string out(1, static_cast<char>(value & 0x7F));
  while ((value >>= 7) != 0) out.insert(out.begin(), static_cast<char>((value & 0x7F) | 0x80));
  return out;
}

struct Event {
  std::int64_t tick;
  std::string data;
};

Event meta(std::int64_t tick, int type, const std::string& data) {
  return Event{tick, bytes(0xFF, 1) + bytes(type, 1) +
                         variable(static_cast<std::int64_t>(data.size())) + data};
}

// The events in order, each after the wait since the one before, and then the end.
std::string track(std::vector<Event> events, std::int64_t end) {
  std::stable_sort(events.begin(), events.end(),
                   [](const Event& a, const Event& b) { return a.tick < b.tick; });
  if (!events.empty()) end = std::max(end, events.back().tick);
  events.push_back(meta(end, 0x2F, ""));
  std::string body;
  std::int64_t now = 0;
  for (const Event& e : events) {
    body += variable(e.tick - now) + e.data;
    now = e.tick;
  }
  return "MTrk" + bytes(static_cast<std::int64_t>(body.size()), 4) + body;
}

}  // namespace

std::string midiFile(const MidiSong& song) {
  std::vector<Event> tempo{meta(0, 0x51, bytes(song.microsecondsPerQuarter, 3))};
  for (const TimeSignature& s : song.signatures) {
    int power = 0;
    while (1 << power < s.unit) ++power;
    // The last two: a click every quarter note, and 8 thirty-seconds to a quarter.
    tempo.push_back(
        meta(s.tick, 0x58, bytes(s.beats, 1) + bytes(power, 1) + bytes(24, 1) + bytes(8, 1)));
  }
  std::string out = "MThd" + bytes(6, 4) + bytes(1, 2) +
                    bytes(static_cast<std::int64_t>(song.tracks.size()) + 1, 2) +
                    bytes(song.ticksPerQuarter, 2);
  tempo.insert(tempo.begin(), meta(0, 0x03, "groove spec"));
  out += track(std::move(tempo), song.ticks);
  for (const MidiTrack& t : song.tracks) {
    std::vector<Event> events{meta(0, 0x03, t.name)};
    for (const MidiTrack::Program& p : t.programs)
      events.push_back(Event{0, bytes(0xC0 + p.channel - 1, 1) + bytes(p.number, 1)});
    const auto note = [&](int status, std::int64_t tick, const MidiNote& n, int velocity) {
      events.push_back(Event{tick, bytes(status + n.channel - 1, 1) + bytes(n.number, 1) + bytes(velocity, 1)});
    };
    // Where one note ends as the next starts, it ends first.
    for (std::size_t i = 0; i < t.notes.size(); ++i) {
      const MidiNote& n = t.notes[i];
      std::int64_t end = n.end;
      if (i + 1 < t.notes.size()) end = std::min(end, t.notes[i + 1].start);
      note(0x90, n.start, n, n.velocity);
      note(0x80, end, n, 0);
    }
    out += track(std::move(events), song.ticks);
  }
  return out;
}

}  // namespace midi_engine
