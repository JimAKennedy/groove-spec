// SPDX-License-Identifier: Apache-2.0
#include "words.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>

namespace groovespec::command {
namespace {

// "1, 2 and 3"
std::string listed(const std::vector<std::string>& items) {
  std::string out;
  for (std::size_t i = 0; i < items.size(); ++i)
    out += (i == 0 ? "" : i + 1 == items.size() ? " and " : ", ") + items[i];
  return out;
}

std::vector<std::string> texts(const std::vector<std::int64_t>& numbers) {
  std::vector<std::string> out;
  for (const std::int64_t n : numbers) out.push_back(std::to_string(n));
  return out;
}

std::string joined(const std::vector<std::string>& items, const std::string& between) {
  std::string out;
  for (const std::string& item : items) out += (out.empty() ? "" : between) + item;
  return out;
}

// Of a pattern inside another.
std::string part(const Pattern& p) {
  if (p.op() == Pattern::Op::Ref) return wordsOf(p);
  return "(" + wordsOf(p) + ")";
}

std::vector<std::string> parts(const std::vector<Pattern>& patterns) {
  std::vector<std::string> out;
  for (const Pattern& p : patterns) out.push_back(part(p));
  return out;
}

// "bars 5 to 8", of a span that starts 4 bars in and ends after 8.
std::string bars(std::int64_t from, std::int64_t to) {
  if (to - from == 1) return "bar " + std::to_string(to);
  return "bars " + std::to_string(from + 1) + " to " + std::to_string(to);
}

std::string counted(std::int64_t n, const std::string& one) { return std::to_string(n) + " " + one + (n == 1 ? "" : "s"); }

// Of an accent, or of whatever else says which hits it is for.
std::string wordsOf(const Accent& a) {
  return a.pattern ? command::wordsOf(*a.pattern) : "the start of each " + escaped(a.level);
}

// Of what a lane plays. A pattern may be of the steps of a scale too, and only here is it known to be of pulses.
std::string playedOn(const Pattern& p) { return p == Pattern::residue(1, {0}) ? "every pulse" : command::wordsOf(p); }

// " counted from D4", of a sieve, or nothing where that is the lane's own origin.
std::string countedFrom(std::optional<std::int32_t> note) { return note ? " counted from " + noteName(*note) : ""; }

// What a play changes to, or, where `scales`, a statement or a law whose own origin is `held`.
std::string changes(const std::vector<Then>& then, bool scales, std::optional<std::int32_t> held = {}) {
  if (then.empty()) return "";
  std::string out;
  for (const Then& t : then) {
    const std::optional<std::int32_t> note = t.origin ? t.origin : held;
    out += "\n<li>from bar " + std::to_string(t.bar + 1) + ": " +
           (!scales ? playedOn(t.pattern) : "the scale " + (note ? part(t.pattern) + countedFrom(note) : command::wordsOf(t.pattern))) + "</li>";
  }
  return "\n<ul>" + out.substr(1) + "</ul>";
}

// One of the things a lane can have several of, by its number in a Choice or a Law.
enum class Thing { Voice, Step, Length, Dynamic };

std::string nameOf(Thing thing, std::int64_t of, const Lane& lane) {
  const auto at = static_cast<std::size_t>(of);
  switch (thing) {
    case Thing::Voice: return escaped(lane.voices.at(at));
    case Thing::Length: return toString(lane.lengths.at(at));
    case Thing::Dynamic: return toString(lane.dynamics.at(at));
    case Thing::Step: break;
  }
  return std::to_string(of);
}

// "Pitch, by place in the scale f, where 0 is its first step from step 0 up". `places` is whether any place is given.
std::string headed(Thing thing, const std::optional<Pattern>& scale, std::optional<std::int32_t> note, bool places) {
  switch (thing) {
    case Thing::Voice: return "<b>Sound</b>";
    case Thing::Length: return "<b>Length</b>";
    case Thing::Dynamic: return "<b>Loudness</b>";
    case Thing::Step: break;
  }
  if (!scale) return "<b>Pitch</b>, in steps";
  if (!places) return "<b>Pitch</b>, from the scale " + part(*scale) + countedFrom(note);
  return "<b>Pitch</b>, by place in the scale " + part(*scale) + countedFrom(note) + ", where 0 is its first step from step 0 up";
}

}  // namespace

std::string escaped(const std::string& text) {
  std::string out;
  for (const char c : text) {
    const auto byte = static_cast<unsigned char>(c);
    switch (c) {
      case '&': out += "&amp;"; break;
      case '<': out += "&lt;"; break;
      case '>': out += "&gt;"; break;
      case '"': out += "&quot;"; break;
      case '\'': out += "&#39;"; break;
      case '\r': out += "&#13;"; break;
      case '\t':
      case '\n': out += c; break;
      default:
        // HTML has no way to write the other controls. This is the sign for what cannot be shown.
        if (byte < 0x20 || byte == 0x7f) out += "\xEF\xBF\xBD";
        else out += c;
    }
  }
  return out;
}

std::string wordsOf(const Pattern& p) {
  using Op = Pattern::Op;
  const auto number = [&](std::size_t i) { return std::to_string(p.ints().at(i)); };
  switch (p.op()) {
    case Op::Euclid: return number(0) + " in " + number(1) + ", spread evenly";
    case Op::Residue:
      if (p == Pattern::residue(1, {0})) return "every count";
      return (p.list().empty() ? "no count" : (p.list().size() == 1 ? "count " : "counts ") + listed(texts(p.list()))) + " of every " + number(0);
    case Op::Cells: return "cells of " + joined(texts(p.list()), " + ");
    case Op::Fixed: return (p.list().empty() ? "none" : joined(texts(p.list()), ", ")) + " of " + number(0) + (p.ints()[0] == 1 ? " step" : " steps");
    case Op::Union: return joined(parts(p.operands()), " or ");
    case Op::Intersect: return joined(parts(p.operands()), " and ");
    case Op::Complement: return "all but " + part(p.operands()[0]);
    case Op::Rotate: return part(p.operands()[0]) + " turned by " + number(0);
    case Op::Ref: return "<i>" + escaped(p.name()) + "</i>";
    case Op::Moduli: {
      std::vector<std::string> changes;
      for (std::size_t i = 0; i + 1 < p.list().size(); i += 2)
        changes.push_back(std::to_string(p.list()[i + 1]) + " in place of " + std::to_string(p.list()[i]));
      return part(p.operands()[0]) + " with " + listed(changes) + (p.ints()[0] == 1 ? ", dropping what has no room" : "");
    }
  }
  return "";
}

std::string wordsOf(const Meter& meter) {
  const auto is = [&](Pulse pulse, const std::vector<std::pair<std::string, std::int64_t>>& levels) {
    if (meter.pulse.num != pulse.num || meter.pulse.den != pulse.den || meter.levels.size() != levels.size()) return false;
    for (std::size_t i = 0; i < levels.size(); ++i)
      if (meter.levels[i].name != levels[i].first || meter.levels[i].pattern != Pattern::residue(levels[i].second, {0})) return false;
    return true;
  };
  if (is({1, 4}, {{"bar", 4}, {"half", 2}, {"beat", 1}})) return "4/4";
  if (is({1, 4}, {{"bar", 3}, {"beat", 1}})) return "3/4";
  if (is({1, 8}, {{"bar", 6}, {"beat", 3}})) return "6/8";
  std::vector<std::string> levels;
  for (const MeterLevel& level : meter.levels) levels.push_back(escaped(level.name) + " on " + wordsOf(level.pattern));
  return "counted in " + toString(meter.pulse) + ": " + joined(levels, ", ");
}

std::string wordsOf(const Play& play) {
  std::string out = "<b>Plays</b> " + playedOn(play.pattern);
  std::vector<std::string> accents;
  for (const Accent& a : play.accents) accents.push_back(wordsOf(a));
  if (!accents.empty()) out += (accents.size() == 1 ? "; accent on " : "; strongest accent on ") + joined(accents, ", then on ");
  return out + changes(play.then, false);
}

std::string wordsOf(const Process& p) {
  const std::string over = " over " + bars(p.from, p.to);
  switch (p.type) {
    case Process::Type::Break: return "<b>Break</b>: silent for the last " + std::to_string(p.length) + " of every " + counted(p.every, "bar");
    case Process::Type::Construction: return "<b>Fills in</b> hit by hit" + over;
    case Process::Type::Reduction: return "<b>Thins out</b> hit by hit" + over;
    case Process::Type::PhaseShiftLock: break;
  }
  if (p.offset == 0) return "<b>Shifts</b> back to where it is written," + over;
  // The least number has no positive.
  std::string by = counted(p.offset, "pulse");
  if (p.offset < 0) by = by.substr(1);
  if (p.offset == -1) by = "1 pulse";
  return "<b>Shifts</b> to " + by + (p.offset > 0 ? " later" : " earlier") + " than written," + over;
}

std::string wordsOf(const Choice& c, const Lane& lane) {
  const Thing thing = c.of == Choice::Of::Voice ? Thing::Voice : c.of == Choice::Of::Step ? Thing::Step : c.of == Choice::Of::Length ? Thing::Length : Thing::Dynamic;
  const auto name = [&](std::int64_t of) { return nameOf(thing, of, lane); };
  std::string out = headed(thing, c.from, c.origin, true);
  std::vector<std::string> each;
  if (!c.cycle.empty()) {
    for (const std::int64_t of : c.cycle) each.push_back(name(of));
    out += ", in turn: " + joined(each, ", ");
  } else {
    for (const Choice::Place& place : c.where) each.push_back(name(place.use) + " on " + wordsOf(place.in));
    out += ": " + joined(each, "; ") + "; else " + name(c.otherwise);
  }
  return out + changes(c.then, true, c.origin);
}

std::string wordsOf(const Law& law, const Lane& lane) {
  std::string out;
  if (law.kind == Law::Kind::Keep) {
    const auto figures = [](const Chance& q) { return std::to_string(q.num) + "/" + std::to_string(q.den); };
    out = "<b>Chance</b> " + figures(law.keep);
    if (law.to) out += " moving to " + figures(*law.to);
    if (law.span) out += " over " + bars(law.span->from, law.span->to);
    out += " that a hit sounds";
    if (law.in) out += ", for the hits on " + wordsOf(*law.in);
  } else {
    const Thing thing = law.kind == Law::Kind::Voice ? Thing::Voice : law.kind == Law::Kind::Pitch ? Thing::Step : law.kind == Law::Kind::Length ? Thing::Length : Thing::Dynamic;
    std::vector<std::string> each;
    const auto weighing = [](std::int64_t weight) { return " (weight " + std::to_string(weight) + ")"; };
    for (const Weight& w : law.weights) each.push_back(nameOf(thing, w.of, lane) + weighing(w.weight));
    for (const WeightPlace& place : law.where) each.push_back("those in " + part(place.in) + countedFrom(place.origin ? place.origin : law.origin) + weighing(place.weight));
    if (!law.where.empty()) each.push_back("the others" + weighing(law.otherwise));
    out = headed(thing, law.from, law.origin, !law.any && law.where.empty()) + ", by chance: " + (law.any ? "any step, each as likely as the others" : joined(each, ", "));
  }
  if (law.loop) out += "; in a loop of " + counted(*law.loop, "bar");
  if (law.again) out += *law.again == Law::Again::Repeat ? "; the same choices each time the passage plays" : "; chosen anew each time the passage plays";
  if (!law.like.empty()) out += "; chosen as in passage " + escaped(law.like);
  return out + changes(law.then, true, law.origin);
}

}  // namespace groovespec::command
