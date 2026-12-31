// SPDX-License-Identifier: Apache-2.0
#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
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
    "  --note LANE.VOICE=N  the same for one of a lane's voices\n"
    "  --tuned LANE=N     the MIDI note a tuned drum has at step 0, on a channel of its own;\n"
    "                     or LANE.VOICE=N. A lane that plays notes needs neither\n"
    "  --separate LANE    give a drum a channel of its own, for a player that puts all of\n"
    "                     channel 10 on one instrument; or LANE.VOICE, for one of its voices\n"
    "  --separate LANE=N  the same with sound N of General MIDI, from 1 to 128\n"
    "  --seed N           draw what a law leaves to chance from N, not from the spec's seed\n"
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

// A drum of General MIDI for a lane the user has not given one, if anything says which it is.
std::optional<int> guessNote(const Track& track) {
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
  return std::nullopt;
}

// The drum of General MIDI for a voice by its name, where it has one. `lane` is the lane's own note.
std::optional<int> guessVoice(int lane, const std::string& voice) {
  static const std::map<std::pair<int, std::string>, int> kVoices = {
      {{42, "closed"}, 42}, {{42, "pedal"}, 44}, {{42, "open"}, 46}, {{45, "low"}, 45},
      {{45, "mid"}, 47},    {{45, "high"}, 50},  {{51, "bell"}, 53}, {{60, "low"}, 61},
      {{60, "high"}, 60},   {{63, "low"}, 64},   {{63, "mute"}, 62}, {{63, "open"}, 63}};
  const auto found = kVoices.find({lane, voice});
  return found == kVoices.end() ? std::nullopt : std::optional(found->second);
}

// Where a voice of a lane is played.
struct Sound {
  int number;
  int channel = 10;
  bool guessed = false;
  int program = 0;        // of General MIDI, from 0, for a channel that is not the drums'
  bool ownTrack = false;  // a voice that has a track beside its lane's
};
constexpr int kMiddleC = 60;
constexpr int kNone = -1;         // no note, for a voice that no hit takes
constexpr int kUnknownDrum = 76;  // a wood block, for a lane that nothing says the drum of

// The sound of General MIDI for a lane that plays notes, from its name; a piano for any other.
int guessProgram(std::string name) {
  std::transform(name.begin(), name.end(), name.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  static const std::pair<const char*, int> kSounds[] = {
      {"violin", 40}, {"viola", 41},   {"cello", 42},   {"bass", 32}, {"guitar", 24}, {"flute", 73},
      {"clarinet", 71}, {"marimba", 12}, {"vibra", 11}, {"bell", 14}, {"string", 48}, {"voice", 52}};
  for (const auto& [word, program] : kSounds)
    if (name.find(word) != std::string::npos) return program;
  return 0;
}

// The same for a drum that has a channel of its own, from the names of its voice and its lane.
constexpr int kSynthDrum = 118;  // for a player that has no other sound
int guessDrumProgram(std::string name) {
  std::transform(name.begin(), name.end(), name.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  static const std::pair<const char*, int> kSounds[] = {
      {"block", 115}, {"clave", 115}, {"stick", 115}, {"rim", 115}, {"conga", 117},
      {"bongo", 117}, {"tom", 117},   {"kick", 116},  {"bell", 113}, {"timpani", 47}};
  for (const auto& [word, program] : kSounds)
    if (name.find(word) != std::string::npos) return program;
  return kSynthDrum;
}

// Where a step lies, in parts of a semitone from MIDI's note 0: from `number`, by the lane's unit. The library has seen
// to it that a lane of notes keeps within MIDI's, and so does `main` for a drum.
std::int64_t bendsOf(const Track& track, int number, std::int64_t step) {
  const double octaves = track.unit ? static_cast<double>(step) * static_cast<double>(track.unit->num) / static_cast<double>(track.unit->den) : 0;
  constexpr double kMost = 1000;  // octaves, far beyond any note
  return std::int64_t{number} * kBends + std::llround(std::clamp(octaves, -kMost, kMost) * 12 * kBends);
}

struct Options {
  std::map<std::string, int> note, tuned;  // by "lane" or "lane.voice"
  std::map<std::string, std::optional<int>> separate;  // likewise, the program from 0 where one is given
};

// The sound of each voice of each track, in the order of Track::voices, with one for a lane that
// has none; or everything that is wrong with the options. `used` are the voices that some hit takes.
std::variant<std::vector<std::vector<Sound>>, std::vector<std::string>> soundsOf(
    const Song& song, const std::vector<std::vector<bool>>& used, Options options) {
  std::vector<std::vector<Sound>> out;
  std::vector<std::string> wrong;
  int channel = 0;
  const auto nextChannel = [&channel] {
    if (++channel == 10) ++channel;
    return channel <= 16;
  };
  const std::vector<std::string> tooMany{"MIDI has channels for 15 sounds that are tuned, play notes or are separate, and this has more"};
  for (std::size_t t = 0; t < song.tracks.size(); ++t) {
    const Track& track = song.tracks[t];
    const bool tuned = track.unit.has_value();
    const std::string option = tuned ? "--tuned" : "--note";
    auto& given = tuned ? options.tuned : options.note;
    auto& other = tuned ? options.note : options.tuned;
    const auto take = [&](const std::string& name) -> std::optional<int> {
      const auto found = given.find(name);
      if (found == given.end()) return std::nullopt;
      const int number = found->second;
      given.erase(found);
      return number;
    };
    const std::optional<int> ofLane = take(track.name);
    const int guessed = guessNote(track).value_or(kUnknownDrum);
    std::vector<Sound>& sounds = out.emplace_back();
    if (track.origin) {
      sounds.assign(used[t].size(), Sound{kMiddleC + *track.origin});
      std::size_t told = (ofLane ? 1 : 0) + other.erase(track.name);
      for (const std::string& voice : track.voices)
        told += given.erase(track.name + "." + voice) + other.erase(track.name + "." + voice);
      if (told != 0)
        wrong.push_back("lane '" + track.name + "' plays notes, which the spec names: it takes no --tuned and no --note");
    }
    for (std::size_t v = 0; !track.origin && v < used[t].size(); ++v) {
      const std::string name = track.voices.empty() ? track.name : track.name + "." + track.voices[v];
      if (other.erase(name) + other.erase(track.name)) {
        wrong.push_back("lane '" + track.name + "' is " + (tuned ? "" : "not ") + "tuned: use " +
                        option + " " + name + "=N");
        sounds.push_back(Sound{kNone});
        continue;
      }
      std::optional<int> number = track.voices.empty() ? ofLane : take(name);
      if (!number && v == 0) number = ofLane;
      const bool isGiven = number.has_value();
      bool told = false;  // whether what is wrong with it is told already
      if (!number && !tuned) {
        if (!track.voices.empty()) number = guessVoice(guessed, track.voices[v]);
        if (!number && v == 0) number = guessed;
        // Two voices on one note would sound alike.
        for (std::size_t earlier = 0; earlier < v && number; ++earlier)
          if (sounds[earlier].number == *number) {
            if (used[t][v])
              wrong.push_back("voice '" + track.voices[v] + "' of lane '" + track.name + "' would have note " +
                              std::to_string(*number) + ", which '" + track.voices[earlier] +
                              "' has: use --note " + track.name + "." + track.voices[earlier] + "=N or --note " + name + "=N");
            told = true;
            number.reset();
            break;
          }
      }
      if (!number && used[t][v] && !told)
        wrong.push_back((tuned ? "lane '" + track.name + "' is tuned, and its pitch has no origin, so it needs the note of its step 0"
                                     : "there is no drum to guess for voice '" + track.voices[v] +
                                           "' of lane '" + track.name + "'") +
                        ": use " + option + " " + name + "=N");
      sounds.push_back(Sound{number.value_or(kNone), 10, !isGiven});
    }
    // A channel for each, since a pitch wheel bends all that its channel plays.
    for (std::size_t v = 0; tuned && v < sounds.size(); ++v) {
      if (!used[t][v]) continue;
      if (!nextChannel()) return tooMany;
      sounds[v].channel = channel;
      sounds[v].program = track.origin ? guessProgram(track.name) : kSynthDrum;
    }
  }
  // After all of those, so that they have the channels they have without it.
  for (std::size_t t = 0; t < song.tracks.size(); ++t) {
    const Track& track = song.tracks[t];
    auto lane = options.separate.extract(track.name);
    bool told = !lane.empty();
    std::optional<int> ofLane;  // the channel of the voices that have none of their own
    for (std::size_t v = 0; v < out[t].size(); ++v) {
      const std::string name = track.voices.empty() ? track.name : track.name + "." + track.voices[v];
      auto voice = options.separate.extract(name);
      told = told || !voice.empty();
      if (track.unit || !used[t][v] || (lane.empty() && voice.empty())) continue;
      Sound& sound = out[t][v];
      if (voice.empty() && ofLane) {
        sound.channel = *ofLane;
      } else {
        if (!nextChannel()) return tooMany;
        sound.channel = channel;
        if (voice.empty()) ofLane = channel;
      }
      sound.ownTrack = !voice.empty() && !track.voices.empty();
      sound.program = (voice.empty() ? lane : voice).mapped().value_or(guessDrumProgram(voice.empty() ? track.name : name));
    }
    if (told && track.unit)
      wrong.push_back("lane '" + track.name + "' has a channel of its own already: --separate is for drums that are not tuned");
  }
  for (const auto* left : {&options.note, &options.tuned})
    for (const auto& [name, note] : *left) wrong.push_back("nothing is played that is named '" + name + "'");
  for (const auto& [name, program] : options.separate) wrong.push_back("nothing is played that is named '" + name + "'");
  if (!wrong.empty()) return wrong;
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
  Options options;
  std::optional<Length> length;
  std::optional<std::int64_t> seed;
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
    } else if (a == "--seed") {
      constexpr std::int64_t kGreatest = 9007199254740991;  // that a spec can have
      seed = number(value, 0, kGreatest);
      if (!seed) return wrongUse("--seed needs a number from 0 to " + std::to_string(kGreatest));
    } else if (a == "--bars" || a == "--whole-notes") {
      const auto n = number(value, 1, 65536);
      if (!n) return wrongUse(a + " needs a number from 1 to 65536");
      length = Length{*n, a == "--bars" ? Length::In::Bars : Length::In::WholeNotes};
    } else if (a == "--note" || a == "--tuned") {
      const std::size_t equals = value.find('=');
      const auto n = equals == std::string::npos ? std::nullopt
                                                 : number(value.substr(equals + 1), 0, 127);
      if (!n) return wrongUse(a + " needs a lane and a number from 0 to 127, such as kick=36");
      (a == "--note" ? options.note : options.tuned)[value.substr(0, equals)] = static_cast<int>(*n);
    } else if (a == "--separate") {
      const std::size_t equals = value.find('=');
      std::optional<int> program;
      if (equals != std::string::npos) {
        const auto n = number(value.substr(equals + 1), 1, 128);
        if (!n) return wrongUse("--separate takes a sound from 1 to 128, such as woodblock=116");
        program = static_cast<int>(*n) - 1;
      }
      if (value.empty() || equals == 0) return wrongUse("--separate needs a lane, such as woodblock");
      options.separate[value.substr(0, equals)] = program;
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
    for (const Refused::Reason& reason : refused.reasons)
      std::cerr << (refused.wrongUse ? "midi-engine" : files[0]) << ":"
                << (reason.place.empty() ? "" : reason.place + ":") << " " << reason.text << "\n";
    return refused.wrongUse ? 2 : 1;
  };
  const auto loaded = load(json, length, seed);
  if (const auto* refused = std::get_if<Refused>(&loaded)) return refuse(*refused);
  const Song& song = std::get<Song>(loaded);

  std::vector<Note> notes;
  if (live) {
    notes = playLive(song);
  } else {
    auto played = playAhead(song);
    if (const auto* refused = std::get_if<Refused>(&played)) return refuse(*refused);
    notes = std::get<std::vector<Note>>(std::move(played));
  }

  std::vector<std::vector<bool>> used;
  for (const Track& track : song.tracks)
    used.emplace_back(std::max<std::size_t>(track.voices.size(), 1), track.voices.empty());
  for (const Note& note : notes) used[note.track][static_cast<std::size_t>(note.voice)] = true;
  const auto found = soundsOf(song, used, std::move(options));
  if (const auto* wrong = std::get_if<std::vector<std::string>>(&found)) {
    for (const std::string& each : *wrong) wrongUse(each);
    return 2;
  }
  const auto& sounds = std::get<std::vector<std::vector<Sound>>>(found);

  MidiSong midi;
  midi.microsecondsPerQuarter = static_cast<int>(std::lround(60e6 / static_cast<double>(bpm)));
  midi.ticks = song.ticks + song.silence;
  for (const Signature& s : song.signatures) midi.signatures.push_back(TimeSignature{s.tick, s.beats, s.unit});
  for (const Section& s : song.sections)
    midi.markers.push_back(Marker{s.tick, s.passage + " " + std::to_string(s.playing) + " of " + std::to_string(s.of)});
  std::vector<std::vector<std::size_t>> trackOf;  // where the notes of each voice go
  for (std::size_t t = 0; t < sounds.size(); ++t) {
    std::vector<std::size_t>& places = trackOf.emplace_back(sounds[t].size());
    const auto add = [&](const std::string& name, bool own) {
      midi.tracks.push_back(MidiTrack{name, {}});
      std::set<int> channels{10};
      for (std::size_t v = 0; v < sounds[t].size(); ++v) {
        const Sound& sound = sounds[t][v];
        if (sound.ownTrack != own || (own && name != song.tracks[t].name + "." + song.tracks[t].voices[v])) continue;
        places[v] = midi.tracks.size() - 1;
        if (channels.insert(sound.channel).second) midi.tracks.back().programs.push_back({sound.channel, sound.program});
      }
    };
    bool left = false, any = false;  // whether a voice that is heard stays in the lane's track, and whether one does not
    for (std::size_t v = 0; v < sounds[t].size(); ++v) {
      left = left || (used[t][v] && !sounds[t][v].ownTrack);
      any = any || sounds[t][v].ownTrack;
    }
    if (left || !any) add(song.tracks[t].name, false);
    for (std::size_t v = 0; v < sounds[t].size(); ++v)
      if (sounds[t][v].ownTrack) add(song.tracks[t].name + "." + song.tracks[t].voices[v], true);
  }
  constexpr std::int64_t kSounds = kTicksPerWhole / 32;  // a drum rings as long as it likes
  for (const Note& note : notes) {
    const Sound& sound = sounds[note.track][static_cast<std::size_t>(note.voice)];
    const std::int64_t place = bendsOf(song.tracks[note.track], sound.number, note.step);
    const std::int64_t number = (place + kBends / 2 + 1000 * kBends * 12) / kBends - 1000 * 12;  // the nearest note
    const int bend = static_cast<int>(place - number * kBends);
    if (number < 0 || number > 127)
      return wrongUse("step " + std::to_string(note.step) + " of lane '" + song.tracks[note.track].name +
                      "' is beyond the notes of MIDI, which go from 0 to 127: give --tuned another note");
    midi.tracks[trackOf[note.track][static_cast<std::size_t>(note.voice)]].notes.push_back(
        MidiNote{note.tick, note.ticks == 0 ? note.tick + kSounds : std::max(note.tick, std::min(note.tick + note.ticks, song.ticks)),
                 static_cast<int>(number), note.velocity, sound.channel, bend});
  }

  std::ofstream out(files[1], std::ios::binary);
  out << midiFile(midi);
  if (!out.flush()) return wrongUse("cannot write '" + files[1] + "'");
  std::map<int, std::vector<std::string>> lanesOf;  // by note, those on the drum channel
  std::set<int> guessed;                            // the notes that some lane was not given
  for (std::size_t t = 0; t < sounds.size(); ++t) {
    const Track& track = song.tracks[t];
    for (std::size_t v = 0; v < sounds[t].size(); ++v) {
      if (!used[t][v]) continue;
      std::cout << track.name << (track.voices.empty() ? "" : "." + track.voices[v]) << " = "
                << (track.origin ? groovespec::noteName(*track.origin) : std::to_string(sounds[t][v].number));
      const Sound& sound = sounds[t][v];
      if (track.unit) std::cout << " at step 0, on channel " << sound.channel;
      if (!track.unit && sound.channel != 10) std::cout << ", on channel " << sound.channel << " with sound " << sound.program + 1;
      if (sound.guessed && track.voices.empty() && !guessNote(track))
        std::cout << " (neither its name nor a stratum says which drum it is)";
      std::cout << "\n";
      if (sound.channel != 10) continue;
      std::vector<std::string>& lanes = lanesOf[sound.number];
      if (lanes.empty() || lanes.back() != track.name) lanes.push_back(track.name);
      if (sound.guessed) guessed.insert(sound.number);
    }
  }
  for (const auto& [note, lanes] : lanesOf) {
    if (lanes.size() < 2 || !guessed.count(note)) continue;
    std::cout << "note " << note << " plays " << lanes[0];
    for (std::size_t i = 1; i < lanes.size(); ++i)
      std::cout << (i + 1 < lanes.size() ? ", " : " and ") << lanes[i];
    std::cout << ": use --note to tell them apart\n";
  }
  for (const Rest& r : song.rests)
    std::cout << "entry " << r.entry << ", '" << r.passage << "', ends with a bar of " << r.beats << "/" << r.unit
              << " and a rest of " << r.lasts.num << "/" << r.lasts.den
              << " of a whole note, since MIDI has no bar as long as what is left\n";
  std::cout << "wrote " << files[1] << ": " << notes.size() << " notes\n";
  return 0;
}
