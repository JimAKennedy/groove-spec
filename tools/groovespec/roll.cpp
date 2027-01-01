// SPDX-License-Identifier: Apache-2.0
#include "roll.h"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <map>
#include <optional>
#include <utility>
#include <vector>

#include "json_writer.h"
#include "section.h"
#include "words.h"

namespace groovespec::command {
namespace {

constexpr std::int64_t kUnitsOfALoop = 16;
constexpr std::size_t kMaxBeats = 4096;  // in one period of a meter: more could not be told apart

// For drawing alone, so to ten figures.
std::string figure(double value) {
  char text[40];
  std::snprintf(text, sizeof text, "%.10g", value);
  return text;
}

double wholes(std::int64_t num, std::int64_t den) { return static_cast<double>(num) / static_cast<double>(den); }

struct Drawn {
  std::size_t lane;    // in the document
  double at;           // in whole notes, as `lasts` is
  double lasts;        // 0 where the lane does not say
  double place;        // semitones from middle C, or for a drum steps from its own sound
  std::int32_t voice;
  int mark;            // from 0 for ppp, or -1
  std::int32_t level;
};

// As JSON that can stand in a script element, where "</script" and "<!--" would mean something.
std::string inScript(const std::string& json) {
  std::string out;
  for (const char c : json) out += c == '<' ? std::string("\\u003c") : std::string(1, c);
  return out;
}

// The whole piece, as far as it is drawn.
class Roll {
 public:
  Roll(const Document& document, const Performance& performance) : document_(document) {
    for (std::size_t i = 0; i < document.lanes.size(); ++i) numbers_[document.lanes[i].name] = i;
    last_.resize(document.lanes.size());
    if (performance.arrangement.empty()) {
      loops_ = true;
      add(performance.lanes, performance.meter, nullptr, "");
    }
    for (const PlacedPassage& entry : performance.arrangement) {
      const auto passage = std::find_if(performance.passages.begin(), performance.passages.end(),
                                        [&](const PerformedPassage& each) { return each.name == entry.passage; });
      add(passage->lanes, passage->meter, &entry, entry.passage);
      if (!whole_) break;
    }
    // A note lasts until the next of its lane, or the end, where that is sooner (design §3.11).
    for (Drawn& note : notes_) note.lasts = std::min(note.lasts, end_ - note.at);
  }

  std::string json() const {
    std::string out = "{\"loops\": " + std::string(loops_ ? "true" : "false") + ", \"whole\": " + (whole_ ? "true" : "false") +
                      ", \"seed\": " + (document_.seed ? std::to_string(*document_.seed) : "null") +
                      ", \"end\": " + figure(end_) + ",\n\"lanes\": [";
    for (std::size_t i = 0; i < document_.lanes.size(); ++i) {
      const Lane& lane = document_.lanes[i];
      const bool notes = lane.tuning && lane.tuning->origin;
      out += std::string(i ? ", " : "") + "{\"name\": " + quoted(lane.name) + ", \"notes\": " + (notes ? "true" : "false") + ", \"voices\": [";
      for (std::size_t v = 0; v < lane.voices.size(); ++v) out += (v ? ", " : "") + quoted(lane.voices[v]);
      out += "]}";
    }
    out += "],\n\"sections\": [" + sections_ + "],\n\"hits\": [";
    for (std::size_t i = 0; i < notes_.size(); ++i) {
      const Drawn& n = notes_[i];
      out += std::string(i ? "," : "") + (i % 8 == 0 ? "\n[" : "[") + std::to_string(n.lane) + "," + figure(n.at) + "," + figure(n.lasts) + "," +
             figure(n.place) + "," + std::to_string(n.voice) + "," + std::to_string(n.mark) + "," + std::to_string(n.level) + "]";
    }
    return out + "]}";
  }

 private:
  void add(const std::vector<PerformedLane>& lanes, const std::optional<EvaluatedMeter>& meter, const PlacedPassage* entry,
           const std::string& name) {
    const double start = entry ? wholes(entry->start.num, entry->start.den) : 0;
    const auto section = sectionOf(lanes, meter, entry);
    if (!section) {  // its times are beyond 64 bits
      whole_ = false;
      return;
    }
    const std::int64_t all = entry ? section->units : kUnitsOfALoop;
    std::int64_t units = std::min(all, left_ / section->pulsesInUnit);
    for (const Row& row : section->rows) {
      const PerformedLane& lane = *row.lane;
      const std::size_t number = numbers_.at(lane.name);
      const auto end = row.firstIn(units);
      if (!end) {
        whole_ = false;
        return;
      }
      for (std::int64_t pulse = 0; pulse < *end; ++pulse) {
        const auto hit = hitAt(lane, pulse, entry ? entry->playing : 0, row.law);
        if (!hit) continue;
        Drawn note{number, start + static_cast<double>(pulse) * wholes(lane.pulse.num, lane.pulse.den), 0,
                   static_cast<double>(hit->step), hit->voice, hit->dynamic ? static_cast<int>(*hit->dynamic) : -1, hit->level};
        if (hit->length) note.lasts = wholes(hit->length->num, hit->length->den);
        if (lane.origin) note.place = *lane.origin + static_cast<double>(hit->step) * 12 * wholes(lane.unit->num, lane.unit->den);
        if (auto& before = last_[number]) notes_[*before].lasts = std::min(notes_[*before].lasts, note.at - notes_[*before].at);
        last_[number] = notes_.size();
        notes_.push_back(note);
      }
    }
    left_ -= units * section->pulsesInUnit;
    if (units < all) whole_ = false;

    const double unit = meter ? static_cast<double>(meter->bar) * wholes(meter->pulse.num, meter->pulse.den) : 1;
    const double until = start + static_cast<double>(units) * unit;
    const double length = entry ? wholes(entry->length.num, entry->length.den) : until;
    end_ = std::min(until, start + length);
    if (units == 0) {
      end_ = start;
      return;
    }
    sections_ += std::string(sections_.empty() ? "" : ",") + "\n{\"name\": " + quoted(name) + ", \"at\": " + figure(start) + ", \"until\": " + figure(end_) +
                 ", \"units\": " + std::to_string(units) + ", \"unit\": " + figure(unit) + ", \"bars\": " + (meter ? "true" : "false");
    if (meter && meter->weights.size() <= kMaxBeats) {
      sections_ += ", \"pulse\": " + figure(wholes(meter->pulse.num, meter->pulse.den)) + ", \"weights\": [";
      for (std::size_t i = 0; i < meter->weights.size(); ++i) sections_ += (i ? "," : "") + std::to_string(meter->weights[i]);
      sections_ += "]";
    }
    sections_ += "}";
  }

  const Document& document_;
  std::map<std::string, std::size_t> numbers_;       // of the lanes
  std::vector<std::optional<std::size_t>> last_;     // of each lane, in notes_
  std::vector<Drawn> notes_;
  std::string sections_;
  std::int64_t left_ = kMaxRolled;
  double end_ = 0;
  bool loops_ = false, whole_ = true;
};

}  // namespace

std::string roll(const Document& document, const Performance& performance, const std::string& name) {
  const std::string title = escaped(document.title && !document.title->empty() ? *document.title : name);
  return std::string("<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\">\n"
                     "<meta http-equiv=\"Content-Security-Policy\" content=\"default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'\">\n"
                     "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n<title>") +
         title + "</title>\n<style>\n" + kRollStyle + "</style>\n</head>\n<body>\n<main>\n<header>\n<h1>" + title +
         "</h1>\n<p id=\"facts\"></p>\n</header>\n"
         "<noscript><p>This page draws with a script, and scripts are switched off here.</p></noscript>\n"
         "<div id=\"tools\" hidden>\n"
         "<div class=\"set\"><button id=\"before\" type=\"button\" aria-label=\"Previous section\">&lt;</button>"
         "<select id=\"sections\" aria-label=\"Go to a section\"></select>"
         "<button id=\"after\" type=\"button\" aria-label=\"Next section\">&gt;</button></div>\n"
         "<div class=\"set\"><span>Time</span><button id=\"shorter\" type=\"button\" aria-label=\"Zoom out in time\">-</button>"
         "<button id=\"longer\" type=\"button\" aria-label=\"Zoom in on time\">+</button></div>\n"
         "<div class=\"set\"><span>Notes</span><button id=\"lower\" type=\"button\" aria-label=\"Make the rows lower\">-</button>"
         "<button id=\"higher\" type=\"button\" aria-label=\"Make the rows higher\">+</button></div>\n"
         "<div class=\"set\"><button id=\"fit\" type=\"button\">Fit all</button>"
         "<label><input id=\"apart\" type=\"checkbox\"> A staff for each lane</label></div>\n"
         "</div>\n<div id=\"lanes\" role=\"group\" aria-label=\"Lanes\"></div>\n"
         "<canvas id=\"map\" role=\"img\" aria-label=\"The whole piece, small. Press or drag to go to a place in it.\"></canvas>\n"
         "<div id=\"view\" tabindex=\"0\" role=\"region\" aria-label=\"Notes by time. The table below has them counted.\"><div id=\"space\"><canvas id=\"roll\"></canvas></div></div>\n"
         "<div id=\"tip\" hidden></div>\n"
         "<details><summary>The sections as a table</summary><div id=\"table\"></div></details>\n</main>\n"
         "<script type=\"application/json\" id=\"piece\">\n" +
         inScript(Roll(document, performance).json()) + "\n</script>\n<script>\n" + kRollScript[0] + kRollScript[1] + "</script>\n</body>\n</html>\n";
}

}  // namespace groovespec::command
