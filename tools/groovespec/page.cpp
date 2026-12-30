// SPDX-License-Identifier: Apache-2.0
#include "page.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <utility>
#include <vector>

#include "hits.h"
#include "section.h"
#include "times.h"
#include "words.h"

namespace groovespec::command {
namespace {

// It asks for no address, so that the page is the same wherever it is opened. Its colours are those of docs/site-style.md.
constexpr const char* kStyle = R"css(
:root { color-scheme: light dark; --paper: #f7f6f2; --raised: #f0edea; --line: #d8d6d3; --ink: #28251d; --quiet: #5a5957; --accent: #01696f; --heading: #0c4e54; --shade: #b5d5d6; }
@media (prefers-color-scheme: dark) {
  :root { --paper: #1a1916; --raised: #252320; --line: #3a3836; --ink: #e0ddd8; --quiet: #a5a29e; --accent: #4dbcc2; --heading: #a9e0e3; --shade: #17555c; }
}
@media print {
  :root { color-scheme: light; --paper: #fff; --raised: #fff; --line: #999; --ink: #000; --quiet: #333; --accent: #000; --heading: #000; --shade: #ddd; }
}
* { box-sizing: border-box; }
body { margin: 0; background: var(--paper); color: var(--ink); font: 1.0625rem/1.6 Charter, Georgia, serif; overflow-wrap: break-word; }
.row, .key, .strip, table { font-family: system-ui, sans-serif; line-height: 1.5; }
h1, h2, h3 { color: var(--heading); line-height: 1.2; }
main { max-width: 76rem; margin: 0 auto; padding: 2rem 1.5rem 4rem; }
h1 { font-size: 2.375rem; margin: 0; }
h2 { font-size: 1.5625rem; margin: 2.75rem 0 0.75rem; padding-top: 0.6rem; border-top: 1px solid var(--accent); break-after: avoid; }
h3 { font-size: 1.25rem; margin: 2rem 0 0.25rem; break-after: avoid; }
.name { font-size: 1rem; margin: 0; color: var(--ink); }
.row { display: grid; grid-template-columns: minmax(14rem, 30%) minmax(0, 1fr); gap: 0 1.5rem; padding: 0.45rem 0; border-bottom: 1px solid var(--line); break-inside: avoid; }
.playing { margin-bottom: 1.75rem; }
.heads { align-items: end; margin-top: 0.75rem; padding-bottom: 0; break-after: avoid; }
.counts { display: grid; font-size: 0.8125rem; color: var(--quiet); }
.counts span { border-left: 1px solid var(--quiet); padding-left: 0.25rem; }
.times, .key { font-size: 0.875rem; color: var(--quiet); }
.rules .note, .heads .note { margin: 0.15rem 0; }
.key { list-style: none; padding: 0; margin: 0; }
.drawing svg { display: block; width: 100%; }
.sample { width: 0.625rem; height: 1.25rem; vertical-align: -0.3rem; }
path { vector-effect: non-scaling-stroke; }
.on { fill: var(--ink); }
.off { fill: none; stroke: var(--quiet); stroke-width: 1; }
.bar, .beat { fill: none; stroke: var(--quiet); stroke-width: 1; }
.beat { stroke: var(--line); }
@media (max-width: 44rem) { .row { grid-template-columns: minmax(0, 1fr); } }
.rules { font-size: 0.875rem; line-height: 1.45; }
.rules ul { margin: 0; padding-left: 1.1rem; }
.facts { color: var(--quiet); margin: 0.35rem 0 1rem; }
.comment { max-width: 44rem; white-space: pre-line; }
.note { font-size: 0.875rem; color: var(--quiet); }
.wide { overflow-x: auto; }
table { border-collapse: collapse; width: 100%; font-variant-numeric: tabular-nums; }
th, td { text-align: left; vertical-align: top; padding: 0.4rem 0.9rem 0.4rem 0; border-bottom: 1px solid var(--line); }
tr { break-inside: avoid; }
thead th { font-size: 0.8125rem; color: var(--quiet); }
.strip { display: flex; margin-bottom: 1rem; }
.block { display: flex; flex-wrap: wrap; row-gap: 1rem; height: 2.4rem; overflow: clip; white-space: pre; background: var(--raised); border: 1px solid var(--line); border-left: 4px solid var(--accent); padding: 0.4rem 0.5rem; }
.block b { flex: none; min-width: 0.75rem; }
/* Where there is no room for some of the name, it goes to a second line, which is not shown. */
.block span { flex: 1 1 1.5rem; width: 0; min-width: 0; overflow: hidden; text-overflow: ellipsis; }
.sheets { display: none; }
.cell { position: relative; min-width: 6rem; height: 3.4rem; padding: 0; border: 1px solid var(--line); }
.cell svg { position: absolute; inset: 0; width: 100%; height: 100%; }
.cell polygon { fill: var(--shade); }
.cell span, .cell b { position: relative; display: block; padding: 0.35rem 0.5rem 0; }
.cell span { font-size: 0.8125rem; }
@media print {
  main { max-width: none; padding: 0; }
  .strip { flex-wrap: wrap; }
  .wide { display: contents; }
  .cell { min-width: 3rem; }
  #density th { overflow-wrap: anywhere; }
  .screen { display: none; }
  .sheets { display: block; }
  .sheets table { break-inside: avoid; margin-bottom: 1rem; }
  #density:not(:has(.sheets)), .stretch + .stretch, .playing + .playing > .stretch { break-inside: avoid; }
  .key { break-inside: avoid; }
}
)css";

std::string element(const std::string& tag, const std::string& classes, const std::string& inside) {
  return "<" + tag + (classes.empty() ? "" : " class=\"" + classes + "\"") + ">" + inside + "</" + tag + ">";
}

// What is wider than the page scrolls, and a keyboard can reach it.
std::string wide(const std::string& name, const std::string& inside) {
  return "<div class=\"wide\" role=\"region\" tabindex=\"0\" aria-label=\"" + name + "\">" + inside + "</div>\n";
}

std::string section(const std::string& id, const std::string& name, const std::string& inside) {
  return "<section id=\"" + id + "\">\n<h2>" + name + "</h2>\n" + inside + "</section>\n";
}

std::string number(Time t) { return t.den == 1 ? std::to_string(t.num) : std::to_string(t.num) + "/" + std::to_string(t.den); }

std::string counted(const std::string& number, const std::string& one, const std::string& many) {
  return number + " " + (number == "1" ? one : many);
}

template <class Items, class Text>
std::string joined(const Items& items, Text text) {
  std::string out;
  for (const auto& item : items) out += (out.empty() ? "" : ", ") + text(item);
  return out;
}

// Things with names, by name. It points into them.
template <class Item>
std::map<std::string, const Item*> byName(const std::vector<Item>& items) {
  std::map<std::string, const Item*> out;
  for (const Item& item : items) out.emplace(item.name, &item);
  return out;
}

std::string parts(const std::vector<Lane>& lanes) {
  struct Column {
    const char *kind, *name;
    std::string (*text)(const Lane&);  // as HTML; empty for a lane without
  };
  static constexpr Column kColumns[] = {
      {"pulse", "Pulse", [](const Lane& l) { return toString(l.pulse); }},
      {"voices", "Sounds", [](const Lane& l) { return joined(l.voices, escaped); }},
      {"pitch", "Pitch",
       [](const Lane& l) {
         if (!l.tuning) return std::string();
         return std::to_string(l.tuning->low) + " to " + std::to_string(l.tuning->high) + ", in steps of " + toString(l.tuning->unit) + " octave" +
                (l.tuning->origin ? " from " + noteName(*l.tuning->origin) : "");
       }},
      {"lengths", "Lengths", [](const Lane& l) { return joined(l.lengths, [](const Pulse& p) { return toString(p); }); }},
      {"dynamics", "Loudness", [](const Lane& l) { return joined(l.dynamics, [](Dynamic d) { return toString(d); }); }},
      {"stratum", "Register", [](const Lane& l) { return l.stratum.value_or(""); }},
      {"comment", "Comment", [](const Lane& l) { return escaped(l.comment.value_or("")); }},
  };
  std::string head = element("th", "", "Lane");
  std::vector<std::string> rows;
  for (const Lane& lane : lanes) rows.push_back(element("th", "", escaped(lane.name)));
  for (const Column& column : kColumns) {
    std::vector<std::string> cells;
    for (const Lane& lane : lanes) cells.push_back(column.text(lane));
    const bool any = std::any_of(cells.begin(), cells.end(), [](const std::string& each) { return !each.empty(); });
    if (!any && !(std::string("comment") == column.kind && std::any_of(lanes.begin(), lanes.end(), [](const Lane& l) { return l.comment.has_value(); }))) continue;
    head += element("th", "", column.name);
    for (std::size_t i = 0; i < rows.size(); ++i) rows[i] += element("td", column.kind, cells[i]);
  }
  std::string body;
  for (const std::string& row : rows) body += element("tr", "", row) + "\n";
  return section("parts", "Parts", wide("Parts", "<table><thead>" + element("tr", "", head) + "</thead>\n<tbody>" + body + "</tbody></table>"));
}

// The bars of an entry, or its whole notes, counted through the piece as `show` counts them.
struct Counted {
  std::string units;
  bool wholeBars = false;
  std::int64_t count = 0;  // 0 where 64 bits do not hold it
};

std::vector<Counted> countedThrough(const Performance& p) {
  std::vector<Counted> out;
  const auto passages = byName(p.passages);
  std::optional<std::int64_t> before = 0;
  for (const PlacedPassage& entry : p.arrangement) {
    const PerformedPassage& passage = *passages.at(entry.passage);
    const auto s = sectionOf(passage.lanes, passage.meter, &entry);
    const auto last = s && before ? detail::sum(*before, s->units) : std::nullopt;
    Counted its;
    if (last) {
      const std::string first = std::to_string(*before + 1);
      its.units = std::string(s->bars ? "bar" : "whole note") + (s->units == 1 ? " " + first : "s " + first + " to " + std::to_string(*last)) + (s->cutShort ? ", cut short" : "");
      its.wholeBars = s->bars && !s->cutShort;
      its.count = s->units;
    } else {
      its.units = "too far on to count";
    }
    before = last;
    out.push_back(std::move(its));
  }
  return out;
}

std::string arrangement(const Performance& p, const std::vector<Counted>& all) {
  if (p.arrangement.empty())
    return section("arrangement", "Arrangement", "<p>This spec has no arrangement. It goes round for ever.</p>\n");
  // Blocks are as wide as their entries are long, against the longest.
  const auto length = [](const PlacedPassage& entry) { return static_cast<double>(entry.length.num) / static_cast<double>(entry.length.den); };
  double longest = 0;
  for (const PlacedPassage& entry : p.arrangement) longest = std::max(longest, length(entry));
  std::string strip, rows;
  for (std::size_t i = 0; i < p.arrangement.size(); ++i) {
    const PlacedPassage& entry = p.arrangement[i];
    const std::string at = std::to_string(i + 1), name = escaped(entry.passage);
    const auto width = std::max<std::int64_t>(1, static_cast<std::int64_t>(length(entry) / longest * 1000));
    strip += "<div class=\"block\" style=\"flex: " + std::to_string(width) + " 1 0\">" + element("b", "", at) + element("span", "", " " + name) + "</div>";
    rows += element("tr", "", element("th", "", at) + element("td", "passage", name) + element("td", "units", all[i].units) + element("td", "start", number(entry.start)) + element("td", "notes", number(entry.length))) + "\n";
  }
  // The table says all that the strip does.
  return section("arrangement", "Arrangement",
                 "<div class=\"wide\" aria-hidden=\"true\"><div class=\"strip\">" + strip + "</div></div>\n" +
                     wide("Arrangement", "<table><thead><tr><th>Entry</th><th>Passage</th><th>Plays</th><th>Starts after, in whole notes</th><th>Lasts, in whole notes</th></tr></thead>\n<tbody>" + rows + "</tbody></table>"));
}

std::string density(const Document& d, const Performance& p) {
  if (!d.grid) return "";
  const auto figures = [](const Chance& q) {
    return q.num == 0 ? std::string("none") : q.num == q.den ? std::string("all") : std::to_string(q.num) + "/" + std::to_string(q.den);
  };
  const auto height = [](const Chance& q) { return std::to_string(1000 - (q.num * 1000 + q.den / 2) / q.den); };
  std::map<std::string, std::set<std::string>> played;  // the lanes of each passage
  for (const Passage& passage : d.passages)
    for (const Play& play : passage.plays) played[passage.name].insert(play.lane);
  const std::size_t entries = p.arrangement.size();
  std::size_t longest = 5;  // of the figures, in characters
  std::vector<std::string> heads;
  for (std::size_t e = 0; e < entries; ++e) heads.push_back(element("th", "", std::to_string(e + 1) + " " + escaped(p.arrangement[e].passage)));
  std::vector<std::vector<std::string>> rows;
  for (const Grid::Row& row : d.grid->rows) {
    std::vector<std::string> cells;
    for (std::size_t e = 0; e < row.cells.size(); ++e) {
      const bool plays = played[p.arrangement[e].passage].count(row.lane) != 0;
      std::string cell;
      if (row.cells[e]) {
        const Chance from = row.cells[e]->keep, to = row.cells[e]->to.value_or(from);
        longest = std::max({longest, figures(from).size(), figures(to).size()});
        cell = "<svg viewBox=\"0 0 1000 1000\" preserveAspectRatio=\"none\" aria-hidden=\"true\"><polygon points=\"0,1000 0," + height(from) + " 1000," + height(to) + " 1000,1000\"/></svg>" +
               element("b", "", figures(from) + (row.cells[e]->to ? " → " + figures(to) : ""));
      } else if (plays) {
        cell = element("span", "", "as written");
      }
      if (!plays) cell += element("span", "", "not played here");
      cells.push_back(element("td", "cell", cell));
    }
    rows.push_back(std::move(cells));
  }
  // The columns of some entries, `from` and those before `to`.
  const auto table = [&](std::size_t from, std::size_t to) {
    const auto row = [&](const std::string& lane, const std::vector<std::string>& cells) {
      std::string out = element("th", "", lane);
      for (std::size_t e = from; e < to; ++e) out += cells[e];
      return element("tr", "", out);
    };
    std::string body;
    for (std::size_t r = 0; r < rows.size(); ++r) body += row(escaped(d.grid->rows[r].lane), rows[r]) + "\n";
    return "<table><thead>" + row("Lane", heads) + "</thead>\n<tbody>" + body + "</tbody></table>";
  };
  std::string all = wide("Density", table(0, entries));
  // Paper does not scroll. So many columns fit on a sheet, at 10 pixels a character and 16 beside them, and leave room for the lanes.
  const std::size_t fit = 560 / (10 * longest + 16), sheets = (entries + fit - 1) / fit;
  if (sheets > 1) {
    std::string pieces;
    for (std::size_t i = 0, from = 0; i < sheets; ++i) {
      const std::size_t to = from + entries / sheets + (i < entries % sheets ? 1 : 0);
      pieces += table(from, to) + "\n";
      from = to;
    }
    all = element("div", "screen", all) + "\n" + element("div", "sheets", pieces) + "\n";
  }
  return section("density", "Density",
                 all +
                     "<p class=\"note\">How likely each hit of a lane is to sound in each entry. The shading rises with the chance, and slopes where it moves. " +
                     (d.grid->again == Law::Again::Redraw ? "Which ones do is chosen anew each time a passage plays." : "Which ones do is the same each time a passage plays.") + "</p>\n");
}

// A lane's rules, in the order of their statements.
struct Rules {
  const std::vector<Play>& plays;
  const std::vector<Process>& processes;
  const std::vector<Choice>& choices;
  const std::vector<Law>& laws;
};

std::vector<std::string> rulesOf(const Rules& all, const Lane& lane) {
  std::map<std::size_t, std::string> found;  // by statement
  for (const Play& each : all.plays)
    if (each.lane == lane.name) found[each.statement] = wordsOf(each);
  for (const Process& each : all.processes)
    if (std::count(each.lanes.begin(), each.lanes.end(), lane.name)) found[each.statement] = wordsOf(each);
  for (const Choice& each : all.choices)
    if (each.lane == lane.name) found[each.statement] = wordsOf(each, lane);
  for (const Law& each : all.laws)
    if (each.lane == lane.name) found[each.statement] = wordsOf(each, lane);
  std::vector<std::string> out;
  for (auto& [statement, words] : found) out.push_back(std::move(words));
  return out;
}

// The lanes that some statement is about, each with its rules under a heading of level `heading`.
std::vector<Part::Beside> besideOf(const Document& d, const Rules& all, const std::string& heading) {
  std::vector<Part::Beside> out;
  for (const Lane& lane : d.lanes) {
    const std::vector<std::string> rules = rulesOf(all, lane);
    if (rules.empty()) continue;
    std::string items;
    for (const std::string& each : rules) items += element("li", "rule", each) + "\n";
    const bool played = std::any_of(all.plays.begin(), all.plays.end(), [&](const Play& each) { return each.lane == lane.name; });
    if (!played) items += element("li", "", "It is not played here, so these change nothing.") + "\n";
    out.push_back(Part::Beside{lane.name, element(heading, "name", escaped(lane.name)), "\n<ul>\n" + items + "</ul>"});
  }
  return out;
}

std::string passages(const Document& d, const Performance& performance) {
  std::int64_t left = kMaxDrawn;
  if (d.passages.empty()) {
    const Part whole{performance.lanes, performance.meter, {}, true, besideOf(d, Rules{d.plays, d.processes, d.choices, d.laws}, "h3")};
    return section("passages", "What it plays", keyToHits() + "<div class=\"passage\">\n" + playingsOf(whole, left) + "</div>\n");
  }
  std::string out = keyToHits();
  for (std::size_t i = 0; i < d.passages.size(); ++i) {
    const Passage& p = d.passages[i];
    out += "<div class=\"passage\">\n" + element("h3", "", escaped(p.name)) + "\n";
    if (p.meter) out += element("p", "facts", "meter " + wordsOf(*p.meter)) + "\n";
    if (p.comment) out += element("p", "comment", escaped(*p.comment)) + "\n";
    const PerformedPassage& performed = performance.passages[i];
    Part part{performed.lanes, performed.meter, {}, false, besideOf(d, Rules{p.plays, p.processes, p.choices, p.laws}, "h4")};
    for (std::size_t e = 0; e < performance.arrangement.size(); ++e)
      if (performance.arrangement[e].passage == p.name) part.entries.push_back(Part::Entry{e + 1, &performance.arrangement[e]});
    out += playingsOf(part, left) + "</div>\n";
  }
  return section("passages", "Passages", out);
}

std::string patterns(const Document& d) {
  if (d.patternOrder.empty()) return "";
  std::string rows;
  for (const std::string& name : d.patternOrder)
    rows += element("tr", "", element("th", "", escaped(name)) + element("td", "", wordsOf(d.patterns.at(name)))) + "\n";
  return section("patterns", "Named patterns", wide("Named patterns", "<table><thead><tr><th>Name</th><th>Pattern</th></tr></thead>\n<tbody>" + rows + "</tbody></table>"));
}

std::string facts(const Document& d, const Performance& p, const std::vector<Counted>& all) {
  const bool within = std::any_of(d.passages.begin(), d.passages.end(), [](const Passage& each) { return each.meter.has_value(); });
  std::string out = d.meter ? "meter " + wordsOf(*d.meter) : within ? "meters within its passages" : "no meter";
  if (p.arrangement.empty()) {
    out += " · goes round for ever";
  } else {
    out += " · " + counted(std::to_string(p.arrangement.size()), "entry", "entries");
    std::optional<std::int64_t> bars = 0;
    for (const Counted& each : all) bars = bars && each.wholeBars ? detail::sum(*bars, each.count) : std::nullopt;
    const PlacedPassage& last = p.arrangement.back();
    if (bars) out += " · " + counted(std::to_string(*bars), "bar", "bars");
    else if (const auto end = detail::added(last.start, last.length)) out += " · " + counted(number(*end), "whole note", "whole notes");
  }
  if (d.seed) out += " · seed " + std::to_string(*d.seed);
  return out;
}

}  // namespace

std::string page(const Document& d, const Performance& p, const std::string& name) {
  const std::string title = escaped(d.title.value_or(name));
  const std::vector<Counted> all = countedThrough(p);
  std::string out = "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\">\n"
                    "<meta http-equiv=\"Content-Security-Policy\" content=\"default-src 'none'; style-src 'unsafe-inline'\">\n"
                    "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n";
  out += element("title", "", title) + "\n" + element("style", "", kStyle) + "\n</head>\n<body>\n<main>\n<header>\n";
  out += element("h1", "", title) + "\n" + element("p", "facts", facts(d, p, all)) + "\n";
  if (d.comment) out += element("p", "comment", escaped(*d.comment)) + "\n";
  out += "</header>\n" + parts(d.lanes) + arrangement(p, all) + density(d, p) + passages(d, p) + patterns(d);
  return out + "</main>\n</body>\n</html>\n";
}

}  // namespace groovespec::command
