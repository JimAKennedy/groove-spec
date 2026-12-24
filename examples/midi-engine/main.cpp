// SPDX-License-Identifier: Apache-2.0
#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "engine.h"
#include "midi_file.h"

using namespace midi_engine;

namespace {

const char* const kUsage =
    "usage: midi-engine SPEC OUT.mid [options]\n"
    "       midi-engine --capabilities\n"
    "\n"
    "Plays a groove spec into a MIDI file, a track for each lane.\n"
    "\n"
    "  --bpm N            quarter notes a minute, from 4 to 1000; 120 unless told\n"
    "  --bars N           how much to play of a spec that loops; 16 unless told\n"
    "  --whole-notes N    the same, for a spec with no meter\n"
    "  --note LANE=N      the MIDI note of a lane, from 0 to 127; guessed from its name\n"
    "                     or its stratum unless told\n"
    "  --live             play it a block at a time, as an audio callback would\n"
    "  --capabilities     print what this engine can play\n"
    "\n"
    "Exit code: 0 when the file is written, 1 when the spec is refused, 2 for wrong use.\n";

int wrongUse(const std::string& message) {
  std::cerr << "midi-engine: " << message << "\n";
  return 2;
}

std::optional<std::int64_t> number(std::string_view text, std::int64_t least, std::int64_t most) {
  std::int64_t value = 0;
  const auto read = std::from_chars(text.data(), text.data() + text.size(), value);
  if (read.ec != std::errc() || read.ptr != text.data() + text.size()) return std::nullopt;
  if (value < least || value > most) return std::nullopt;
  return value;
}

// A drum of General MIDI for a lane the user has not given one.
int guessNote(const Track& track) {
  std::string name = track.name;
  std::transform(name.begin(), name.end(), name.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  // The first that is in the name, so an open hat is not taken for a closed one.
  static const std::pair<const char*, int> kDrums[] = {
      {"kick", 36},  {"bass", 36},    {"snare", 38},  {"open", 46},  {"pedal", 44},
      {"hat", 42},   {"hh", 42},      {"ride", 51},   {"crash", 49}, {"cym", 51},
      {"tom", 45},   {"clap", 39},    {"rim", 37},    {"stick", 37}, {"bell", 56},
      {"tamb", 54},  {"shaker", 70},  {"conga", 63},  {"bongo", 60}, {"clave", 75},
      {"block", 76}, {"triangle", 81}};
  for (const auto& [word, note] : kDrums)
    if (name.find(word) != std::string::npos) return note;
  if (track.stratum == "low") return 36;
  if (track.stratum == "mid") return 38;
  if (track.stratum == "high") return 42;
  return 76;
}

// The meters MIDI can write, where they change.
std::vector<TimeSignature> signaturesOf(const Song& song) {
  std::vector<TimeSignature> out;
  for (const Meter& m : song.meters) {
    const auto unit = m.meter.pulse.den;
    if (m.meter.pulse.num != 1 || (unit & (unit - 1)) != 0 || unit > 128 || m.meter.bar > 255)
      continue;
    const TimeSignature s{m.tick, static_cast<int>(m.meter.bar), static_cast<int>(unit)};
    if (out.empty() || out.back().beats != s.beats || out.back().unit != s.unit) out.push_back(s);
  }
  return out;
}

std::vector<Note> playLive(const Song& song) {
  std::vector<Note> notes;
  Player player(song);
  constexpr std::int64_t kBlock = 480;
  // One more, for a hit that rounds to the song's last tick.
  for (std::int64_t now = 0; now <= song.ticks; now += kBlock)
    player.next(kBlock, [&](const Note& note) { notes.push_back(note); });
  // A block's notes come lane by lane.
  std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) {
    return a.tick != b.tick ? a.tick < b.tick : a.track < b.track;
  });
  return notes;
}

}  // namespace

int main(int argc, char** argv) {
  const std::vector<std::string> arguments(argv + 1, argv + argc);
  std::vector<std::string> files;
  std::map<std::string, int> chosen;
  std::optional<Length> length;
  std::int64_t bpm = 120;
  bool live = false;
  for (std::size_t i = 0; i < arguments.size(); ++i) {
    const std::string& a = arguments[i];
    const std::string value = i + 1 < arguments.size() ? arguments[i + 1] : "";
    if (a == "--capabilities") {
      std::cout << declaration();
      return 0;
    } else if (a == "--help") {
      std::cout << kUsage;
      return 0;
    } else if (a == "--live") {
      live = true;
      continue;
    } else if (a == "--bpm") {
      const auto n = number(value, 4, 1000);
      if (!n) return wrongUse("--bpm needs a number from 4 to 1000");
      bpm = *n;
    } else if (a == "--bars" || a == "--whole-notes") {
      const auto n = number(value, 1, 65536);
      if (!n) return wrongUse(a + " needs a number from 1 to 65536");
      length = Length{*n, a == "--bars" ? Length::In::Bars : Length::In::WholeNotes};
    } else if (a == "--note") {
      const std::size_t equals = value.find('=');
      const auto n = equals == std::string::npos ? std::nullopt
                                                 : number(value.substr(equals + 1), 0, 127);
      if (!n) return wrongUse("--note needs a lane and a number from 0 to 127, such as kick=36");
      chosen[value.substr(0, equals)] = static_cast<int>(*n);
    } else if (a.rfind("--", 0) == 0) {
      return wrongUse("there is no option " + a);
    } else {
      files.push_back(a);
      continue;
    }
    ++i;  // the option's value
  }
  if (arguments.empty()) {
    std::cerr << kUsage;
    return 2;
  }
  if (files.size() < 2) return wrongUse("needs a spec and a file to write");
  if (files.size() > 2) return wrongUse("too many files: '" + files[2] + "'");

  std::ifstream in(files[0], std::ios::binary);
  if (!in) return wrongUse("cannot read '" + files[0] + "'");
  const std::string json{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};

  const auto refuse = [&](const Refused& refused) {
    for (const std::string& reason : refused.reasons)
      std::cerr << (refused.wrongUse ? "midi-engine: " : files[0] + ": ") << reason << "\n";
    return refused.wrongUse ? 2 : 1;
  };
  const auto loaded = load(json, length);
  if (const auto* refused = std::get_if<Refused>(&loaded)) return refuse(*refused);
  const Song& song = std::get<Song>(loaded);

  std::vector<int> numbers;
  for (const Track& track : song.tracks) {
    const auto given = chosen.find(track.name);
    numbers.push_back(given != chosen.end() ? given->second : guessNote(track));
    if (given != chosen.end()) chosen.erase(given);
  }
  if (!chosen.empty()) return wrongUse("no lane is played that is named '" + chosen.begin()->first + "'");

  std::vector<Note> notes;
  if (live) {
    notes = playLive(song);
  } else {
    auto played = playAhead(song);
    if (const auto* refused = std::get_if<Refused>(&played)) return refuse(*refused);
    notes = std::get<std::vector<Note>>(std::move(played));
  }

  MidiSong midi;
  midi.microsecondsPerQuarter = static_cast<int>(std::lround(60e6 / static_cast<double>(bpm)));
  midi.ticks = song.ticks;
  midi.signatures = signaturesOf(song);
  for (const Track& track : song.tracks) midi.tracks.push_back(MidiTrack{track.name, {}});
  constexpr std::int64_t kSounds = kTicksPerWhole / 32;  // a drum rings as long as it likes
  for (const Note& note : notes)
    midi.tracks[note.track].notes.push_back(
        MidiNote{note.tick, note.tick + kSounds, numbers[note.track], note.velocity});

  std::ofstream out(files[1], std::ios::binary);
  out << midiFile(midi);
  if (!out.flush()) return wrongUse("cannot write '" + files[1] + "'");
  for (std::size_t i = 0; i < numbers.size(); ++i)
    std::cout << song.tracks[i].name << " = " << numbers[i] << "\n";
  std::cout << "wrote " << files[1] << ": " << notes.size() << " notes\n";
  return 0;
}
