// SPDX-License-Identifier: Apache-2.0
#include "hits.h"

#include <algorithm>
#include <map>
#include <numeric>
#include <utility>

#include "section.h"
#include "times.h"
#include "words.h"

namespace groovespec::command {
namespace {

constexpr std::int64_t kUnitsInRow = 8;
constexpr std::int64_t kUnitsOfALoop = 16;

// A hit of a lane's pattern: one that sounds, or one that is silent here with what it would have been.
struct Mark {
  std::int64_t pulse;
  bool sounds;
  Sounding hit;
};

// One way that a part sounds, and the entries that sound so.
struct Playing {
  Section section;
  std::vector<std::size_t> entries;                                  // their numbers, ascending
  std::vector<std::pair<std::size_t, std::string>> shorter;          // of those, the ones that end sooner, and when
  std::int64_t units = 0;                                            // that are drawn, from the first on
  std::vector<std::vector<Mark>> lanes;
};

// The lane as if nothing silenced any of its hits.
PerformedLane unsilenced(PerformedLane lane) {
  lane.breaks.clear();
  lane.changes.clear();
  lane.laws.erase(std::remove_if(lane.laws.begin(), lane.laws.end(), [](const PerformedLaw& law) { return law.kind == Law::Kind::Keep; }), lane.laws.end());
  for (ChangedLane& each : lane.then) each.lane = unsilenced(std::move(each.lane));
  return lane;
}

bool redraws(const PerformedLane& lane) {
  return std::any_of(lane.laws.begin(), lane.laws.end(), [](const PerformedLaw& law) { return law.again == Law::Again::Redraw; }) ||
         std::any_of(lane.then.begin(), lane.then.end(), [](const ChangedLane& each) { return redraws(each.lane); });
}

std::string textOf(const PerformedLaw& law) {
  std::string out = std::to_string(law.keep.num) + "/" + std::to_string(law.keep.den) + " " + keyText(law.key);
  if (const auto& m = law.moving) {
    for (const std::int64_t n : {m->to.num, m->to.den, m->step, m->start, m->length}) out += " " + std::to_string(n);
  }
  return out;
}

// What an entry's hits hang on beyond its passage. Two entries of a passage with the same sound the same for as long as both last.
std::string causesOf(const Part& part, const PlacedPassage& entry) {
  bool drawnAnew = std::any_of(part.lanes.begin(), part.lanes.end(), redraws);
  std::string out;
  for (const GivenLaw& each : entry.laws) {
    out += each.lane + " " + textOf(each.law) + "\n";
    drawnAnew = drawnAnew || each.law.again == Law::Again::Redraw;
  }
  return drawnAnew ? out + std::to_string(entry.playing) : out;
}

std::string textOf(const Mark& mark) {
  std::string out = std::to_string(mark.pulse) + (mark.sounds ? "+" : "-");
  out += std::to_string(mark.hit.level) + "," + std::to_string(mark.hit.voice) + "," + std::to_string(mark.hit.step);
  if (mark.hit.length) out += "," + toString(*mark.hit.length);
  if (mark.hit.dynamic) out += "," + toString(*mark.hit.dynamic);
  return out + " ";
}

std::vector<std::int64_t> endsOf(const Section& s) {
  std::vector<std::int64_t> out;
  for (const Row& row : s.rows) out.push_back(row.end);
  return out;
}

// All that is heard of a playing before those pulses of its lanes.
std::string soundOf(const Playing& p, const std::vector<std::int64_t>& ends) {
  std::string out;
  for (std::size_t i = 0; i < p.lanes.size(); ++i) {
    for (const Mark& mark : p.lanes[i]) {
      if (mark.pulse >= ends[i]) break;
      out += textOf(mark);
    }
    out += "\n";
  }
  return out;
}

// What a unit counts for against `left`: its pulses, or more where so few of them would still be much of a page.
std::int64_t costOf(const Section& s) { return std::max<std::int64_t>(s.pulsesInUnit, 8 * static_cast<std::int64_t>(s.rows.size() + 1)); }

// Fills in as many units as `left` has room for. False where 64 bits do not hold the pulses.
bool listen(Playing& p, const std::vector<PerformedLane>& whole, std::int64_t& left) {
  const std::int64_t cost = costOf(p.section);
  p.units = std::min(p.units, left / cost);
  left -= p.units * cost;
  for (std::size_t i = 0; i < whole.size(); ++i) {
    const Row& row = p.section.rows[i];
    const auto end = row.firstIn(p.units);
    if (!end) return false;
    auto& marks = p.lanes.emplace_back();
    for (std::int64_t pulse = 0; pulse < *end; ++pulse) {
      if (const auto hit = hitAt(*row.lane, pulse, p.section.playing, row.law)) marks.push_back(Mark{pulse, true, *hit});
      else if (const auto written = hitAt(whole[i], pulse, p.section.playing)) marks.push_back(Mark{pulse, false, *written});
    }
  }
  return true;
}

// After how many units, up to 16, a part that nothing ends comes round; empty when that is later, or never.
std::optional<std::int64_t> roundOf(const Part& part, const Section& s) {
  std::int64_t units = 1;
  for (std::size_t i = 0; i < part.lanes.size(); ++i) {
    const PerformedLane& lane = part.lanes[i];
    if (!lane.changes.empty() || !lane.shifts.empty() || !lane.then.empty() || !lane.laws.empty()) return std::nullopt;
    std::vector<std::optional<Time>> lengths = {ratio(Time{lane.hits.onsets.period, 1}, s.rows[i].perUnit)};
    // A break is as long as so many pulses, which are so much of a unit.
    for (const Break& each : lane.breaks) {
      const auto pulses = ratio(each.every, Time{lane.pulse.num, lane.pulse.den});
      lengths.push_back(pulses ? ratio(*pulses, s.rows[i].perUnit) : std::nullopt);
    }
    for (const auto& length : lengths) {
      if (!length || length->num > kUnitsOfALoop) return std::nullopt;
      units = std::lcm(units, length->num);
      if (units > kUnitsOfALoop) return std::nullopt;
    }
  }
  return units;
}

// "1, 3 to 6 and 9"
std::string numbered(const std::vector<std::size_t>& numbers) {
  std::vector<std::string> runs;
  for (std::size_t i = 0; i < numbers.size();) {
    std::size_t j = i;
    while (j + 1 < numbers.size() && numbers[j + 1] == numbers[j] + 1) ++j;
    if (j == i + 1) j = i;  // two are said one by one
    runs.push_back(std::to_string(numbers[i]) + (j == i ? "" : " to " + std::to_string(numbers[j])));
    i = j + 1;
  }
  std::string out;
  for (std::size_t i = 0; i < runs.size(); ++i) out += (i == 0 ? "" : i + 1 == runs.size() ? " and " : ", ") + runs[i];
  return out;
}

std::string entriesOf(const std::vector<std::size_t>& numbers) { return (numbers.size() == 1 ? "Entry " : "Entries ") + numbered(numbers); }

std::string unitsOf(const Section& s, std::int64_t n) { return std::to_string(n) + (s.bars ? " bar" : " whole note") + (n == 1 ? "" : "s"); }

// "bars 3 to 8", from 0
std::string spanOf(const Section& s, std::int64_t from, std::int64_t to) {
  const std::string unit = s.bars ? "bar" : "whole note";
  return to - from == 1 ? unit + " " + std::to_string(to) : unit + "s " + std::to_string(from + 1) + " to " + std::to_string(to);
}

// Where the marks of a lane stand, in whole numbers. The browser stretches them to the width of the page.
class Scale {
 public:
  explicit Scale(const Row& row) : perUnit_(row.perUnit), exact_(row.perUnit.num <= 100000) {
    unit_ = exact_ ? perUnit_.num * 10 : 1000000;
  }
  std::int64_t unit() const { return unit_; }
  // Where `n` pulses are over, from the start of unit `from`.
  std::int64_t at(std::int64_t n, std::int64_t from) const {
    if (exact_) return n * perUnit_.den * 10 - from * unit_;
    const long double units = static_cast<long double>(n) * static_cast<long double>(perUnit_.den) / static_cast<long double>(perUnit_.num);
    return static_cast<std::int64_t>((units - static_cast<long double>(from)) * static_cast<long double>(unit_));
  }
  // How wide so many tenths of a pulse are, and never more than `most`.
  std::int64_t wide(std::int64_t tenths, std::int64_t most) const {
    const long double of = static_cast<long double>(tenths) / 10 * static_cast<long double>(perUnit_.den) / static_cast<long double>(perUnit_.num) * static_cast<long double>(unit_);
    return std::max<std::int64_t>(1, of >= static_cast<long double>(most) ? most : static_cast<std::int64_t>(of + 0.001L));
  }

 private:
  Time perUnit_;
  bool exact_;
  std::int64_t unit_;
};

// How loud a hit is to look, from 14 to 100.
std::int64_t strengthOf(const Sounding& hit) {
  const std::int64_t loudness = hit.dynamic ? 14 + 8 * static_cast<std::int64_t>(*hit.dynamic) : 50;
  return loudness + (hit.level == 0 ? 0 : hit.level == 1 ? 30 : hit.level == 2 ? 20 : 10);
}

// The steps between which a lane is drawn, over all that is drawn of its part.
struct Reach {
  std::int64_t low = 0, high = 0;
  bool any = false;
};

struct Box {
  std::int64_t x, y, width, height;
};

std::string pathOf(const char* kind, const std::vector<Box>& boxes) {
  if (boxes.empty()) return "";
  std::string d;
  for (const Box& b : boxes)
    d += "M" + std::to_string(b.x) + " " + std::to_string(b.y) + "h" + std::to_string(b.width) + "v" + std::to_string(b.height) + "h-" + std::to_string(b.width) + "z";
  return std::string("<path class=\"") + kind + "\" d=\"" + d + "\"/>";
}

// The marks of one lane over `units` units from `from` on, in a drawing `across` units wide.
std::string drawingOf(const Playing& p, std::size_t lane, const Reach& reach, const std::optional<EvaluatedMeter>& meter, std::int64_t from, std::int64_t units, std::int64_t across) {
  const Row& row = p.section.rows[lane];
  const std::vector<Mark>& marks = p.lanes[lane];
  const Scale scale(row);
  const std::int64_t width = across * scale.unit();
  const std::int64_t first = row.firstIn(from).value_or(0), last = row.firstIn(from + units).value_or(0);
  const bool pitched = row.lane->unit.has_value();
  // With pitch: a hundred to a step, and room at the ends for half the thickest mark.
  const long double reached = static_cast<long double>(reach.high) - static_cast<long double>(reach.low);
  const bool near = reached <= 10000;
  const std::int64_t steps = near ? (reach.high - reach.low) * 100 : 1000000, thickest = std::max<std::int64_t>(100, steps / 8);
  const std::int64_t rows = std::max<std::int64_t>(1, static_cast<std::int64_t>(row.lane->voices.size()));
  const std::int64_t height = pitched ? steps + thickest : rows * 110;
  std::vector<Box> on, off;
  auto mark = std::lower_bound(marks.begin(), marks.end(), first, [](const Mark& m, std::int64_t pulse) { return m.pulse < pulse; });
  for (; mark != marks.end() && mark->pulse < last; ++mark) {
    const std::int64_t x = scale.at(mark->pulse, from), strength = strengthOf(mark->hit);
    Box box{x, 0, 0, 0};
    if (pitched) {
      std::int64_t tenths = 7;
      if (mark->hit.length) {
        // As long as the note, which the next that sounds cuts short, less a gap to tell them apart. A silent one gives
        // way to any that follows, since its length is not heard.
        const auto pulses = ratio(Time{mark->hit.length->num, mark->hit.length->den}, Time{row.lane->pulse.num, row.lane->pulse.den});
        const std::int64_t most = (last - mark->pulse) * 10;
        tenths = pulses && pulses->num / pulses->den < last - mark->pulse ? pulses->num * 10 / pulses->den : most;
        const auto next = std::find_if(mark + 1, marks.end(), [&](const Mark& m) { return m.sounds || !mark->sounds; });
        if (next != marks.end() && next->pulse < last) tenths = std::min(tenths, (next->pulse - mark->pulse) * 10);
        tenths = std::max<std::int64_t>(1, tenths - 1);
      }
      const std::int64_t below = near ? (reach.high - mark->hit.step) * 100
                                      : static_cast<std::int64_t>((static_cast<long double>(reach.high) - static_cast<long double>(mark->hit.step)) / reached * static_cast<long double>(steps));
      box.height = thickest * strength / 100;
      box.y = below + (thickest - box.height) / 2;
      box.width = scale.wide(tenths, width - x);
    } else {
      box.height = strength;
      box.y = (row.lane->voices.empty() ? 1 : mark->hit.voice + 1) * 110 - strength;
      box.width = scale.wide(7, width - x);
    }
    (mark->sounds ? on : off).push_back(box);
  }
  std::string bars, beats;
  const std::string down = "V" + std::to_string(height);
  for (std::int64_t u = 0; u <= across; ++u) bars += "M" + std::to_string(u * scale.unit()) + " 0" + down;
  if (meter && meter->bar <= 16)
    for (std::int64_t u = 0; u < units; ++u)
      for (std::int64_t b = 1; b < meter->bar; ++b)
        if (weightAt(*meter, meter->pulse, b) > 0) beats += "M" + std::to_string(u * scale.unit() + b * scale.unit() / meter->bar) + " 0" + down;
  std::string floors;
  if (!pitched)
    for (std::int64_t r = 1; r <= rows; ++r) floors += "M0 " + std::to_string(r * 110) + "H" + std::to_string(width);
  const std::string told = escaped(row.lane->name) + ", " + spanOf(p.section, from, from + units) + ": " + std::to_string(on.size()) + (on.size() == 1 ? " hit sounds" : " hits sound") +
                           (off.empty() ? "" : ", " + std::to_string(off.size()) + (off.size() == 1 ? " is left out" : " are left out"));
  return "<svg role=\"img\" aria-label=\"" + told + "\" height=\"" + std::to_string(pitched ? 96 : 30 * rows) + "\" viewBox=\"0 0 " + std::to_string(width) + " " + std::to_string(height) +
         "\" preserveAspectRatio=\"none\">" + (beats.empty() ? "" : "<path class=\"beat\" d=\"" + beats + "\"/>") + "<path class=\"bar\" d=\"" + bars + floors + "\"/>" + pathOf("off", off) + pathOf("on", on) + "</svg>";
}

std::string block(const std::string& classes, const std::string& left, const std::string& right) {
  return "<div class=\"" + classes + "\">" + left + "<div class=\"drawing\">" + right + "</div></div>\n";
}

std::string rulesOf(const Part::Beside& lane) { return "<div class=\"rules\">" + lane.name + lane.rules + "</div>"; }

// What to know of a lane's drawing: which height is which.
std::string scaleOf(const PerformedLane& lane, const Reach& reach) {
  if (lane.unit && reach.any) {
    if (reach.low == reach.high) return "<p class=\"note\">Shown at step " + std::to_string(reach.low) + ".</p>";
    return "<p class=\"note\">Shown from step " + std::to_string(reach.low) + ", the lowest here, to step " + std::to_string(reach.high) + ".</p>";
  }
  if (lane.unit || lane.voices.size() < 2) return "";
  std::string names;
  for (const std::string& voice : lane.voices) names += (names.empty() ? "" : ", ") + escaped(voice);
  return "<p class=\"note\">A line for each sound, from the top: " + names + ".</p>";
}

}  // namespace

std::string keyToHits() {
  const auto sample = [](const char* kind) {
    return std::string("<svg class=\"sample\" viewBox=\"0 0 10 20\" aria-hidden=\"true\"><path class=\"") + kind + "\" d=\"M2 2h6v16h-6z\"/></svg>";
  };
  return "<ul class=\"key\">\n<li>" + sample("on") + " A hit that sounds. A taller one is louder, or has an accent.</li>\n<li>" + sample("off") +
         " A hit of the lane&#39;s pattern that is silent here: a chance left it out, or a break, or the lane is filling in or thinning out. It still takes its turn.</li>\n"
         "<li>In a lane with pitch, a higher mark is a higher note. It is as long as the note, which ends where the next one sounds, and thicker where it is louder.</li>\n"
         "<li>The rules of a lane are beside its first drawing. They count its pulses from 0, from the start of the passage: count 4 is the fifth. In a scale they count steps, up from step 0. Bars are counted from 1, from there too.</li>\n"
         "<li>A name in <i>italics</i> is one of the named patterns, at the end of the page.</li>\n</ul>\n";
}

std::string playingsOf(const Part& part, std::int64_t& left) {
  std::vector<PerformedLane> whole;
  for (const PerformedLane& lane : part.lanes) whole.push_back(unsilenced(lane));

  // The entries that must sound the same are one from the start, and as long as the longest of them.
  struct Alike {
    std::vector<std::size_t> which;  // of part.entries
    Section section;                 // of the longest
  };
  std::vector<Alike> kinds;
  std::map<std::string, std::size_t> byCause;
  std::vector<std::optional<Section>> sections;
  std::vector<std::size_t> tooLong, leftOut;  // numbers of entries
  for (std::size_t i = 0; i < part.entries.size(); ++i) {
    const PlacedPassage& entry = *part.entries[i].placed;
    auto s = sectionOf(part.lanes, part.meter, &entry);
    if (s) s->playing = entry.playing;
    sections.push_back(s);
    if (!s) {
      tooLong.push_back(part.entries[i].number);
      continue;
    }
    const auto [at, isNew] = byCause.emplace(causesOf(part, entry), kinds.size());
    if (isNew) kinds.push_back(Alike{{}, *s});
    Alike& its = kinds[at->second];
    its.which.push_back(i);
    if (s->units > its.section.units || endsOf(*s) > endsOf(its.section)) its.section = *s;
  }

  std::vector<Playing> playings;
  const auto add = [&](const Section& s, std::int64_t units, const std::vector<std::size_t>& which) {
    Playing p{s, {}, {}, units, {}};
    for (const std::size_t i : which) p.entries.push_back(part.entries[i].number);
    if (!listen(p, whole, left)) {
      tooLong.insert(tooLong.end(), p.entries.begin(), p.entries.end());
    } else if (p.units == 0 && units != 0) {
      leftOut.insert(leftOut.end(), p.entries.begin(), p.entries.end());
    } else {
      playings.push_back(std::move(p));
    }
  };
  std::string before, after;
  std::optional<std::int64_t> round;
  if (part.entries.empty()) {
    if (const auto s = sectionOf(part.lanes, part.meter, nullptr); s && !part.lanes.empty()) {
      round = roundOf(part, *s);
      add(*s, round.value_or(kUnitsOfALoop), {});
      if (!part.loops) before += "<p>No entry plays this passage. It is drawn as it would start.</p>\n";
    }
  }
  for (const Alike& each : kinds) add(each.section, each.section.units, each.which);

  // Then those that turn out to sound the same, the longest first, each under the first whose beginning it is.
  std::vector<std::size_t> order(playings.size());
  std::iota(order.begin(), order.end(), std::size_t{0});
  const auto complete = [&](const Playing& p) { return p.units == p.section.units; };
  std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return endsOf(playings[a].section) > endsOf(playings[b].section); });
  std::vector<std::size_t> kept;
  for (std::size_t i = 0; i < order.size();) {
    const std::vector<std::int64_t> ends = endsOf(playings[order[i]].section);
    std::map<std::string, std::size_t> beginnings;
    for (const std::size_t k : kept)
      if (complete(playings[k])) beginnings.emplace(soundOf(playings[k], ends), k);
    for (; i < order.size() && endsOf(playings[order[i]].section) == ends; ++i) {
      Playing& p = playings[order[i]];
      if (complete(p)) {
        const auto [at, isNew] = beginnings.emplace(soundOf(p, ends), order[i]);
        if (!isNew) {
          auto& entries = playings[at->second].entries;
          entries.insert(entries.end(), p.entries.begin(), p.entries.end());
          continue;
        }
      }
      kept.push_back(order[i]);
    }
  }
  for (const std::size_t k : kept) std::sort(playings[k].entries.begin(), playings[k].entries.end());
  std::sort(kept.begin(), kept.end(), [&](std::size_t a, std::size_t b) { return playings[a].entries < playings[b].entries; });

  std::vector<Reach> reaches(part.lanes.size());
  for (const std::size_t k : kept)
    for (std::size_t lane = 0; lane < part.lanes.size(); ++lane)
      for (const Mark& mark : playings[k].lanes[lane]) {
        Reach& r = reaches[lane];
        r.low = r.any ? std::min(r.low, mark.hit.step) : mark.hit.step;
        r.high = r.any ? std::max(r.high, mark.hit.step) : mark.hit.step;
        r.any = true;
      }

  // One scale for all of them, so that they can be compared.
  std::int64_t longest = 1, across = kUnitsInRow;
  for (const std::size_t k : kept) longest = std::max(longest, playings[k].units);
  while (across > 1 && across / 2 >= longest) across /= 2;

  std::string out;
  bool rulesGiven = false;
  for (const std::size_t k : kept) {
    const Playing& p = playings[k];
    const Section& s = p.section;
    std::string title, notes;
    if (!p.entries.empty()) title = entriesOf(p.entries);
    // Those that end sooner than what is drawn.
    std::map<std::pair<std::int64_t, bool>, std::vector<std::size_t>> sooner;
    for (std::size_t i = 0; i < part.entries.size(); ++i)
      if (sections[i] && std::binary_search(p.entries.begin(), p.entries.end(), part.entries[i].number) && endsOf(*sections[i]) != endsOf(s))
        sooner[{sections[i]->units, sections[i]->cutShort}].push_back(part.entries[i].number);
    for (const auto& [end, which] : sooner)
      notes += "<p class=\"note\">" + entriesOf(which) + (which.size() == 1 ? " ends " : " end ") + (end.second ? "within " + spanOf(s, end.first - 1, end.first) : "after " + unitsOf(s, end.first)) + ".</p>\n";
    if (s.cutShort && complete(p)) notes += "<p class=\"note\">The last " + std::string(s.bars ? "bar" : "whole note") + " is cut short.</p>\n";
    if (part.entries.empty())
      notes += "<p class=\"note\">" + (round && p.units == *round ? "After " + unitsOf(s, p.units) + " it comes round again" : "The first " + unitsOf(s, p.units)) + ".</p>\n";
    else if (!complete(p))
      after += std::string("<p class=\"left-out\">Of ") + (p.entries.size() == 1 ? "entry " : "entries ") + numbered(p.entries) + ", " + spanOf(s, p.units, s.units) + (s.units - p.units == 1 ? " is" : " are") + " not drawn, to keep the page small. <b>groovespec show</b> prints any bars that it is asked for.</p>\n";
    out += "<div class=\"playing\">\n";

    struct Stretch {
      std::int64_t from, units;
      std::vector<std::string> drawings, shapes;
      std::int64_t times;
    };
    std::vector<Stretch> stretches;
    for (std::int64_t from = 0; from < p.units; from += kUnitsInRow) {
      Stretch next{from, std::min(kUnitsInRow, p.units - from), {}, {}, 1};
      for (std::size_t lane = 0; lane < part.lanes.size(); ++lane) {
        next.drawings.push_back(drawingOf(p, lane, reaches[lane], part.meter, from, next.units, across));
        next.shapes.push_back(next.drawings.back().substr(next.drawings.back().find(" height=")));
      }
      const bool cut = s.cutShort && from + next.units == s.units;
      if (!stretches.empty() && !cut && stretches.back().units == next.units && stretches.back().shapes == next.shapes) ++stretches.back().times;
      else stretches.push_back(std::move(next));
    }
    for (const Stretch& each : stretches) {
      std::string heads;
      for (std::int64_t u = 0; u < across; ++u)
        heads += "<span>" + (u >= each.units ? "" : (u == 0 ? std::string(s.bars ? "bar " : "whole note ") : "") + std::to_string(each.from + u + 1)) + "</span>";
      std::string label = title.empty() ? "" : "<b class=\"entries\">" + title + "</b>";
      if (each.times > 1) label += (label.empty() ? "" : " ") + std::string("<span class=\"times\">") + std::to_string(each.times) + " times, to " + (s.bars ? "bar " : "whole note ") + std::to_string(each.from + each.times * each.units) + "</span>";
      label += notes;
      title.clear();
      notes.clear();
      out += "<div class=\"stretch\">\n" + block("row heads", "<div>" + label + "</div>", "<div class=\"counts\" style=\"grid-template-columns: repeat(" + std::to_string(across) + ", 1fr)\">" + heads + "</div>");
      for (std::size_t lane = 0; lane < part.lanes.size(); ++lane) {
        const auto beside = std::find_if(part.beside.begin(), part.beside.end(), [&](const Part::Beside& b) { return b.lane == part.lanes[lane].name; });
        if (rulesGiven || beside == part.beside.end()) {
          out += block("row", "<div class=\"rules\"><b class=\"of\">" + escaped(part.lanes[lane].name) + "</b></div>", each.drawings[lane]);
        } else {
          Part::Beside with = *beside;
          with.rules += scaleOf(part.lanes[lane], reaches[lane]);
          out += block("row lane", rulesOf(with), each.drawings[lane]);
        }
      }
      rulesGiven = true;
      out += "</div>\n";
    }
    out += "</div>\n";
  }
  // A lane that is not played has only its rules, and so has every lane where nothing could be drawn.
  for (const Part::Beside& lane : part.beside) {
    const bool played = std::any_of(part.lanes.begin(), part.lanes.end(), [&](const PerformedLane& each) { return each.name == lane.lane; });
    if (!played || !rulesGiven) out += "<div class=\"row lane\">" + rulesOf(lane) + "</div>\n";
  }
  if (part.beside.empty()) out += "<p>Nothing plays.</p>\n";
  std::sort(leftOut.begin(), leftOut.end());
  std::sort(tooLong.begin(), tooLong.end());
  if (!leftOut.empty())
    after += "<p class=\"left-out\">" + entriesOf(leftOut) + (leftOut.size() == 1 ? " is" : " are") + " not drawn, to keep the page small. <b>groovespec show</b> prints any bars that it is asked for.</p>\n";
  if (!tooLong.empty()) after += "<p class=\"left-out\">" + entriesOf(tooLong) + (tooLong.size() == 1 ? " is" : " are") + " not drawn: the times are too long to work out here.</p>\n";
  if (part.entries.empty() && !part.lanes.empty() && kept.empty()) after += "<p class=\"left-out\">Its hits are not drawn: there are too many of them for a page, or the times are too long to work out here.</p>\n";
  return before + out + after;
}

}  // namespace groovespec::command
