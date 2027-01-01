// SPDX-License-Identifier: Apache-2.0
//
// How a roll looks and what it does when it is pressed. A literal is kept under the 16 kB that one compiler allows.
#include "roll.h"

namespace groovespec::command {

const char* const kRollStyle = R"~(:root { color-scheme: light dark; --paper: #f7f6f2; --raised: #f0edea; --line: #d8d6d3; --ink: #28251d; --quiet: #5a5957; --accent: #01696f; --heading: #0c4e54;
 --lane-1: #257de0; --lane-2: #f47230; --lane-3: #00b894; --lane-4: #f2a600; --lane-5: #ee7fac; --lane-6: #008a17; --lane-7: #6a4ce2; --lane-8: #ec4647; }
@media (prefers-color-scheme: dark) {
 :root { --paper: #1a1916; --raised: #252320; --line: #3a3836; --ink: #e0ddd8; --quiet: #a5a29e; --accent: #4dbcc2; --heading: #a9e0e3;
 --lane-1: #338ced; --lane-2: #e76624; --lane-3: #00a888; --lane-4: #d28e05; --lane-5: #e24d8b; --lane-6: #0aac23; --lane-7: #9887ef; --lane-8: #eb6263; }
}
* { box-sizing: border-box; }
[hidden] { display: none !important; }
body { margin: 0; background: var(--paper); color: var(--ink); font: 0.875rem/1.4 system-ui, sans-serif; }
main { padding: 0.75rem 1rem 1rem; display: flex; flex-direction: column; gap: 0.5rem; min-height: 100vh; }
header { display: flex; flex-wrap: wrap; align-items: baseline; gap: 0 1rem; }
h1 { font: 600 1.375rem/1.2 Charter, Georgia, serif; color: var(--heading); margin: 0; overflow-wrap: anywhere; }
p { margin: 0; color: var(--quiet); }
#tools, #lanes, .set { display: flex; flex-wrap: wrap; align-items: center; gap: 0.25rem 1.25rem; }
.set { gap: 0.25rem; }
.set label { margin-left: 0.5rem; }
#lanes { gap: 0.25rem 0.75rem; }
button, select { font: inherit; color: var(--ink); background: var(--raised); border: 1px solid var(--quiet); border-radius: 4px; padding: 0.15rem 0.6rem; min-height: 1.75rem; max-width: 20rem; }
button:hover, select:hover { border-color: var(--accent); }
:focus-visible { outline: 2px solid var(--accent); outline-offset: 1px; }
.lane { display: inline-flex; align-items: center; gap: 0.3rem; }
.lane label { display: inline-flex; align-items: center; gap: 0.3rem; }
.lane i { width: 0.75rem; height: 0.75rem; border-radius: 2px; }
.lane button { min-height: 0; padding: 0 0.35rem; font-size: 0.75rem; color: var(--quiet); border-color: var(--line); }
#map { width: 100%; height: 56px; border: 1px solid var(--line); cursor: pointer; touch-action: none; display: block; }
#view { flex: 1 0 24rem; height: 24rem; overflow: auto; border: 1px solid var(--line); position: relative; }
#roll { position: sticky; top: 0; left: 0; display: block; }
#tip { position: fixed; pointer-events: none; background: var(--raised); border: 1px solid var(--quiet); border-radius: 4px; padding: 0.3rem 0.5rem; max-width: 18rem; white-space: pre-line; z-index: 1; }
#table { overflow-x: auto; }
table { border-collapse: collapse; margin-top: 0.5rem; font-variant-numeric: tabular-nums; }
th, td { border-bottom: 1px solid var(--line); padding: 0.15rem 0.6rem; text-align: right; font-weight: 400; white-space: nowrap; }
thead th { color: var(--quiet); }
tr > :first-child { text-align: left; }
)~";

const char* const kRollScript[2] = {R"~("use strict";
const $ = (id) => document.getElementById(id);
const piece = JSON.parse($("piece").textContent);
// A hit as it comes: lane, time, how long (0: the lane does not say), place, voice, mark (-1: none), accent level (0: none).
const LANE = 0, AT = 1, LASTS = 2, PLACE = 3, VOICE = 4, MARK = 5, LEVEL = 6;
const MARKS = ["ppp", "pp", "p", "mp", "mf", "f", "ff", "fff"];
const NAMES = ["C", "C\u266f", "D", "E\u266d", "E", "F", "F\u266f", "G", "A\u266d", "A", "B\u266d", "B"];
const GUTTER = 104, RULER = 40, WIDEST = 8e6;
const hits = piece.hits.sort((a, b) => a[AT] - b[AT] || a[LANE] - b[LANE]);
const longest = hits.reduce((most, h) => Math.max(most, h[LASTS]), 0);
const view = $("view"), space = $("space"), canvas = $("roll"), map = $("map"), tip = $("tip");
const shown = new Set(piece.lanes.map((_, i) => i));
const many = (n, one) => `${n.toLocaleString("en")} ${one}${n === 1 ? "" : "s"}`;
let perWhole = 100, row = 8, bands = [], rows = 1, colours = {}, drawnMap = null, waiting = false;

// Units, which are bars or whole notes, are counted from 1 through the piece.
let counted = 1;
for (const s of piece.sections) { s.first = counted; counted += s.units; }
const unitWord = piece.sections.some((s) => s.bars) ? "bar" : "whole note";

function noteName(place) {
  const nearest = Math.round(place), cents = Math.round((place - nearest) * 100);
  return NAMES[((nearest % 12) + 12) % 12] + (Math.floor(nearest / 12) + 4) + (cents ? ` ${cents > 0 ? "+" : "\u2212"}${Math.abs(cents)} cents` : "");
}
function drumName(lane, voice, place) {
  const its = piece.lanes[lane];
  return its.name + (its.voices.length ? "." + its.voices[voice] : "") + (place ? ` ${place > 0 ? "+" : "\u2212"}${Math.abs(place)}` : "");
}

// Bands stand one under another, each a stretch of notes or a list of drums. A row is a semitone. A drum has two, so that its name has room.
function arrange() {
  const pitched = new Map(), drums = new Map();
  for (const h of hits) {
    if (piece.lanes[h[LANE]].notes) {
      const key = $("apart").checked ? h[LANE] : -1;
      const band = pitched.get(key) ?? { lane: key, low: Infinity, high: -Infinity };
      band.low = Math.min(band.low, Math.floor(h[PLACE])); band.high = Math.max(band.high, Math.ceil(h[PLACE]));
      pitched.set(key, band);
    } else drums.set([h[LANE], h[VOICE], h[PLACE]].join(), [h[LANE], h[VOICE], h[PLACE]]);
  }
  bands = [...pitched.values()].sort((a, b) => a.lane - b.lane);
  if (drums.size) bands.push({ drums: [...drums.values()].sort((a, b) => a[0] - b[0] || a[1] - b[1] || b[2] - a[2]) });
  rows = 0;
  for (const band of bands) {
    band.top = rows;
    band.size = band.drums ? 2 : 1;
    band.rows = (band.drums ? band.drums.length : band.high - band.low + 1) * band.size;
    if (band.drums) band.of = new Map(band.drums.map((d, i) => [d.join(), i * band.size]));
    rows += band.rows + 2;
  }
  rows = Math.max(1, rows - 2);
  for (const h of hits) {
    const notes = piece.lanes[h[LANE]].notes;
    const band = notes ? pitched.get($("apart").checked ? h[LANE] : -1) : bands[bands.length - 1];
    h.size = band.size;
    h.row = band.top + (notes ? band.high - h[PLACE] : band.of.get([h[LANE], h[VOICE], h[PLACE]].join()));
  }
}

const wide = () => view.clientWidth - GUTTER - 8, tall = () => view.clientHeight - RULER - 8;
function zoom(time, height, about = wide() / 2) {
  const at = (view.scrollLeft + about) / perWhole, middle = (view.scrollTop + tall() / 2) / row;
  const least = wide() / (piece.end || 1);
  perWhole = Math.max(least, Math.min(time, Math.max(least, Math.min(4096, WIDEST / (piece.end || 1)))));
  row = Math.max(Math.min(2, tall() / rows), Math.min(40, height));
  resize();
  view.scrollLeft = at * perWhole - about;
  view.scrollTop = middle * row - tall() / 2;
  draw();
}
function resize() {
  space.style.width = `${Math.floor(GUTTER + piece.end * perWhole + 8)}px`;
  space.style.height = `${Math.max(view.clientHeight, Math.floor(RULER + rows * row + 8))}px`;
}
const fitRow = () => Math.max(3, Math.min(28, tall() / rows));
function fit() { zoom(0, fitRow()); draw(); }
function goTo(from, until) {
  zoom(wide() / (until - from), row);
  view.scrollLeft = from * perWhole;
  draw();
}

function sized(c, width, height) {
  const scale = window.devicePixelRatio || 1;
  if (c.width !== Math.round(width * scale) || c.height !== Math.round(height * scale)) {
    c.width = Math.round(width * scale); c.height = Math.round(height * scale);
  }
  const g = c.getContext("2d");
  g.setTransform(scale, 0, 0, scale, 0, 0);
  g.clearRect(0, 0, width, height);
  return g;
}
function readColours() {
  const style = getComputedStyle(document.documentElement);
  for (const name of ["paper", "raised", "line", "ink", "quiet", "accent"]) colours[name] = style.getPropertyValue("--" + name).trim();
  // A ninth lane and those after it have no colour of their own: the names tell them apart.
  colours.lanes = piece.lanes.map((_, i) => (i < 8 ? style.getPropertyValue("--lane-" + (i + 1)).trim() : colours.quiet));
  drawnMap = null;
}
const strength = (h) => (h[MARK] >= 0 ? 0.3 + (0.7 * (h[MARK] + 1)) / 8 : h[LEVEL] ? 1 : 0.65);
// The first hit that starts at `time` or after it.
function from(time) {
  let low = 0, high = hits.length;
  while (low < high) { const middle = (low + high) >> 1; if (hits[middle][AT] < time) low = middle + 1; else high = middle; }
  return low;
}
function box(h) {
  const x = GUTTER + h[AT] * perWhole - view.scrollLeft, y = RULER + h.row * row - view.scrollTop;
  const gap = row >= 6 ? 1 : 0;
  // One that does not say how long it lasts is a short mark.
  return [x, y + gap / 2, h[LASTS] ? Math.max(1.5, h[LASTS] * perWhole - (h[LASTS] * perWhole > 4 ? 1 : 0)) : Math.min(5, Math.max(2, row / 2)), Math.max(1.5, row * h.size - gap)];
}
)~",
R"~(
function draw() {
  if (waiting) return;
  waiting = true;
  requestAnimationFrame(() => { waiting = false; drawNow(); drawMap(); });
}
function drawNow() {
  const width = view.clientWidth, height = view.clientHeight, left = view.scrollLeft, top = view.scrollTop;
  canvas.style.width = `${width}px`; canvas.style.height = `${height}px`;
  const g = sized(canvas, width, height);
  const X = (time) => GUTTER + time * perWhole - left, Y = (r) => RULER + r * row - top;
  const end = Math.min(width, X(piece.end));
  const start = left / perWhole, until = (left + width - GUTTER) / perWhole;
  g.font = "12px system-ui, sans-serif"; g.textBaseline = "middle";

  g.save(); g.beginPath(); g.rect(GUTTER, RULER, width - GUTTER, height - RULER); g.clip();
  // The black keys are shaded, and each C has a line below it.
  for (const band of bands) for (let r = Math.max(0, Math.floor((Math.floor(top / row) - band.top) / band.size)) * band.size; r < band.rows && Y(band.top + r) < height; r += band.size) {
    const pitch = (((band.high - r) % 12) + 12) % 12, y = Y(band.top + r);
    if (!band.drums && [1, 3, 6, 8, 10].includes(pitch)) { g.fillStyle = colours.raised; g.fillRect(GUTTER, y, end - GUTTER, row); }
    if (band.drums || pitch === 0) { g.fillStyle = colours.line; g.fillRect(GUTTER, Math.round(y + row * band.size) - 1, end - GUTTER, 1); }
  }
  for (const s of piece.sections) {
    if (s.until < start || s.at > until) continue;
    const line = (time, colour, thick) => { g.fillStyle = colour; g.fillRect(Math.round(X(time)), RULER, thick, height - RULER); };
    if (s.weights && s.pulse * perWhole >= 9) {
      const last = Math.min(Math.ceil((s.until - s.at) / s.pulse - 1e-6), Math.ceil((until - s.at) / s.pulse));
      g.globalAlpha = 0.5;
      for (let p = Math.max(0, Math.floor((start - s.at) / s.pulse)); p < last; ++p)
        if (s.weights[p % s.weights.length] > 0) line(s.at + p * s.pulse, colours.line, 1);
      g.globalAlpha = 1;
    }
    if (s.unit * perWhole >= 5)
      for (let u = Math.max(0, Math.floor((start - s.at) / s.unit)); u < s.units && s.at + u * s.unit <= until; ++u) line(s.at + u * s.unit, colours.line, 1);
    line(s.at, colours.quiet, 1);
  }
  for (let i = from(start - longest); i < hits.length && hits[i][AT] <= until; ++i) {
    const h = hits[i];
    if (!shown.has(h[LANE])) continue;
    const [x, y, w, t] = box(h);
    if (y > height || y + t < RULER || x + w < GUTTER) continue;
    g.globalAlpha = strength(h); g.fillStyle = colours.lanes[h[LANE]]; g.fillRect(x, y, w, t);
    if (h[LEVEL] && t >= 5 && w >= 3) { g.globalAlpha = 1; g.strokeStyle = colours.ink; g.lineWidth = 1; g.strokeRect(x + 0.5, y + 0.5, w - 1, t - 1); }
  }
  g.restore();

  // Names of notes and drums, as many as there is room for.
  g.fillStyle = colours.paper; g.fillRect(0, RULER, GUTTER, height - RULER);
  g.save(); g.beginPath(); g.rect(0, RULER, GUTTER, height - RULER); g.clip();
  for (const band of bands) {
    const lane = band.drums || band.lane < 0 ? null : piece.lanes[band.lane].name;
    for (let r = 0; r < band.rows; r += band.size) {
      const y = Y(band.top + r) + (row * band.size) / 2, drum = r / band.size;
      if (y < RULER - row || y > height + row) continue;
      const place = band.drums ? 0 : band.high - r, every = band.drums ? Math.ceil(12 / (row * band.size)) : row >= 12 ? 1 : 12;
      if ((band.drums ? drum : place) % every) continue;
      g.fillStyle = !band.drums && place % 12 === 0 ? colours.ink : colours.quiet; g.textAlign = "right";
      g.fillText(band.drums ? drumName(...band.drums[drum]) : noteName(place), GUTTER - 6, y, GUTTER - 10);
    }
    if (lane) {  // it stays in sight while any of its band is
      g.textAlign = "left"; g.fillStyle = colours.ink;
      g.fillText(lane, 4, Math.min(Math.max(Y(band.top) + 7, RULER + 8), Y(band.top + band.rows) - 7), GUTTER - 36);
    }
  }
  g.restore();

  // Sections, and under them the numbers of the bars.
  g.fillStyle = colours.paper; g.fillRect(0, 0, width, RULER);
  g.save(); g.beginPath(); g.rect(GUTTER, 0, width - GUTTER, RULER); g.clip();
  g.textAlign = "left";
  let free = GUTTER;
  for (const s of piece.sections) {
    if (s.until < start || s.at > until) continue;
    const x = X(s.at), to = X(s.until), stays = Math.max(x, GUTTER);
    g.fillStyle = colours.quiet; g.fillRect(Math.round(x), 0, 1, RULER);
    if (to - stays > 28) {
      g.save(); g.beginPath(); g.rect(stays, 0, to - stays - 4, 20); g.clip();
      g.fillStyle = colours.ink; g.fillText(s.name, stays + 4, 11); g.restore();
    }
    const step = [1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024].find((n) => n * s.unit * perWhole >= 30) ?? 2048;
    for (let u = Math.max(0, Math.floor((start - s.at) / s.unit)); u < s.units && s.at + u * s.unit <= until; ++u) {
      const at = X(s.at + u * s.unit);
      if ((u % step && u) || at < free) continue;
      const number = String(s.first + u);
      g.fillStyle = colours.quiet; g.fillText(number, at + 4, 30);
      free = at + 10 + g.measureText(number).width;
    }
  }
  g.restore();
  g.fillStyle = colours.quiet; g.textAlign = "right"; g.fillText(unitWord, GUTTER - 6, 30);
  g.fillRect(0, RULER - 1, width, 1); g.fillRect(GUTTER - 1, 0, 1, height);
}

// The whole piece, drawn once and kept, and a frame round what is in view.
function drawMap() {
  const width = map.clientWidth, height = map.clientHeight, x = (t) => (t / (piece.end || 1)) * width;
  if (!drawnMap || drawnMap.wide !== width) {
    drawnMap = document.createElement("canvas"); drawnMap.wide = width;
    const g = sized(drawnMap, width, height);
    for (const h of hits) {
      if (!shown.has(h[LANE])) continue;
      g.globalAlpha = strength(h); g.fillStyle = colours.lanes[h[LANE]];
      g.fillRect(x(h[AT]), 2 + (h.row / rows) * (height - 4), Math.max(1, x(h[LASTS])), Math.max(1, (h.size * (height - 4)) / rows));
    }
    g.globalAlpha = 1; g.fillStyle = colours.quiet;
    for (const s of piece.sections) if (s.at > 0) g.fillRect(Math.round(x(s.at)), 0, 1, height);
  }
  const g = sized(map, width, height);
  g.drawImage(drawnMap, 0, 0, width, height);
  const left = x(view.scrollLeft / perWhole), right = Math.min(width, x((view.scrollLeft + view.clientWidth - GUTTER) / perWhole));
  g.strokeStyle = colours.accent; g.lineWidth = 2; g.strokeRect(left + 1, 1, Math.max(4, right - left - 2), height - 2);
}

function hitUnder(x, y) {
  if (x < GUTTER || y < RULER) return null;
  const time = (x - GUTTER + view.scrollLeft) / perWhole;
  let best = null, nearest = 5;  // a small mark is as easy to point at as one of five pixels round it
  for (let i = from(time - longest - 10 / perWhole); i < hits.length && hits[i][AT] <= time + 6 / perWhole; ++i) {
    if (!shown.has(hits[i][LANE])) continue;
    const [left, top, w, t] = box(hits[i]);
    const off = Math.max(left - x, x - left - w, 0) + Math.max(top - y, y - top - t, 0);
    if (off < nearest || (off === 0 && nearest === 0)) { nearest = off; best = hits[i]; }
  }
  return best;
}
function fraction(t) {
  for (let d = 1; d <= 960; ++d) if (Math.abs(t * d - Math.round(t * d)) < 1e-6) return d === 1 ? String(Math.round(t)) : `${Math.round(t * d)}/${d}`;
  return t.toFixed(3);
}
function told(h) {
  const lane = piece.lanes[h[LANE]];
  const s = piece.sections.find((each) => h[AT] < each.until - 1e-9) ?? piece.sections[piece.sections.length - 1];
  const unit = Math.floor((h[AT] - s.at) / s.unit + 1e-6), into = Math.max(0, h[AT] - s.at - unit * s.unit);
  const lines = [lane.notes ? `${noteName(h[PLACE])}, ${drumName(h[LANE], h[VOICE], 0)}` : drumName(h[LANE], h[VOICE], h[PLACE])];
  lines.push(`${s.bars ? "Bar" : "Whole note"} ${s.first + unit}` + (s.pulse ? `, beat ${+(into / s.pulse + 1).toFixed(3)}` : `, ${fraction(into)} in`) + (s.name ? `, ${s.name}` : ""));
  const more = [h[MARK] >= 0 ? MARKS[h[MARK]] : "", h[LEVEL] ? (h[LEVEL] === 1 ? "accented" : `accented, level ${h[LEVEL]}`) : "", h[LASTS] ? `lasts ${fraction(h[LASTS])} of a whole note` : ""].filter(Boolean);
  if (more.length) lines.push(more.join(", "));
  return lines.join("\n");
}

function table() {
  const counts = piece.sections.map(() => piece.lanes.map(() => 0));
  let s = 0;
  for (const h of hits) { while (s + 1 < piece.sections.length && h[AT] >= piece.sections[s].until - 1e-9) ++s; ++counts[s][h[LANE]]; }
  const made = document.createElement("table");
  const line = (to, tag, cells) => { const tr = to.insertRow(); cells.forEach((c, i) => { const cell = document.createElement(i ? tag : "th"); cell.textContent = c; tr.append(cell); }); };
  line(made.createTHead(), "th", ["Section", unitWord === "bar" ? "Bars" : "Whole notes", ...piece.lanes.map((l) => l.name), "All"]);
  const body = made.createTBody();
  piece.sections.forEach((each, i) => line(body, "td", [`${i + 1} ${each.name}`, `${each.first}\u2013${each.first + each.units - 1}`, ...counts[i], counts[i].reduce((a, b) => a + b, 0)]));
  $("table").append(made);
}

function start() {
  $("facts").textContent = [many(counted - 1, unitWord), many(hits.length, "hit"), many(piece.lanes.length, "lane"), ...(piece.seed === null ? [] : [`seed ${piece.seed}`])].join(", ") +
    (piece.loops ? ". It loops for ever, and this is how it starts." : piece.whole ? "" : ". The piece goes on, and is too long to draw further.");
  if (!hits.length) return;
  $("tools").hidden = false;
  $("sections").append(new Option("Whole piece", "-1"));
  piece.sections.forEach((s, i) => $("sections").append(new Option(`${i + 1} ${s.name} (${s.first}\u2013${s.first + s.units - 1})`, String(i))));
  const pick = (i) => { $("sections").value = String(i); if (i < 0) fit(); else goTo(piece.sections[i].at, piece.sections[i].until); };
  const step = (by) => pick(Math.max(-1, Math.min(piece.sections.length - 1, Number($("sections").value) + by)));
  $("sections").onchange = () => pick(Number($("sections").value));
  $("before").onclick = () => step(-1); $("after").onclick = () => step(1);
  $("longer").onclick = () => zoom(perWhole * 1.5, row); $("shorter").onclick = () => zoom(perWhole / 1.5, row);
  $("higher").onclick = () => zoom(perWhole, row * 1.3); $("lower").onclick = () => zoom(perWhole, row / 1.3);
  $("fit").onclick = () => pick(-1);
  $("apart").onchange = () => { arrange(); drawnMap = null; row = fitRow(); resize(); draw(); };

  const boxes = [], lanes = $("lanes");
  const show = () => { boxes.forEach((b, i) => (b.checked ? shown.add(i) : shown.delete(i))); drawnMap = null; tip.hidden = true; draw(); };
  piece.lanes.forEach((lane, i) => {
    const its = document.createElement("span"), label = document.createElement("label"), check = document.createElement("input"), patch = document.createElement("i"), only = document.createElement("button");
    its.className = "lane"; check.type = "checkbox"; check.checked = true; check.onchange = show; boxes.push(check);
    patch.style.background = `var(--${i < 8 ? "lane-" + (i + 1) : "quiet"})`;
    only.type = "button"; only.textContent = "only"; only.setAttribute("aria-label", `Show only ${lane.name}`);
    only.onclick = () => { boxes.forEach((b, j) => (b.checked = j === i)); show(); };
    label.append(check, patch, lane.name); its.append(label, only); lanes.append(its);
  });
  const all = document.createElement("button"); all.type = "button"; all.textContent = "All lanes";
  all.onclick = () => { boxes.forEach((b) => (b.checked = true)); show(); }; lanes.append(all);

  view.onscroll = () => { tip.hidden = true; draw(); };
  view.addEventListener("wheel", (e) => {
    if (!e.ctrlKey && !e.metaKey) return;
    e.preventDefault();
    zoom(perWhole * Math.exp(-Math.max(-60, Math.min(60, e.deltaY)) / 150), row, Math.max(0, e.clientX - view.getBoundingClientRect().left - GUTTER));
  }, { passive: false });
  view.onkeydown = (e) => {
    if (e.ctrlKey || e.metaKey || e.altKey) return;
    const does = { "+": () => zoom(perWhole * 1.5, row), "=": () => zoom(perWhole * 1.5, row), "-": () => zoom(perWhole / 1.5, row), 0: () => pick(-1), "[": () => step(-1), "]": () => step(1) }[e.key];
    if (does) { e.preventDefault(); does(); }
  };
  canvas.onpointermove = (e) => {
    const at = canvas.getBoundingClientRect(), x = e.clientX - at.left, y = e.clientY - at.top, h = hitUnder(x, y);
    canvas.style.cursor = y < RULER && x > GUTTER ? "pointer" : "";
    tip.hidden = !h;
    if (!h) return;
    tip.textContent = told(h);
    tip.style.left = `${Math.min(e.clientX + 14, window.innerWidth - tip.offsetWidth - 8)}px`;
    tip.style.top = `${Math.min(e.clientY + 14, window.innerHeight - tip.offsetHeight - 8)}px`;
  };
  canvas.onpointerleave = () => (tip.hidden = true);
  canvas.onclick = (e) => {
    const at = canvas.getBoundingClientRect(), x = e.clientX - at.left;
    if (e.clientY - at.top > RULER || x < GUTTER) return;
    const time = (x - GUTTER + view.scrollLeft) / perWhole, i = piece.sections.findIndex((s) => time >= s.at && time < s.until);
    if (i >= 0) pick(i);
  };
  const jump = (e) => { const at = map.getBoundingClientRect(); view.scrollLeft = ((e.clientX - at.left) / at.width) * piece.end * perWhole - wide() / 2; draw(); };
  map.onpointerdown = (e) => { map.setPointerCapture(e.pointerId); jump(e); };
  map.onpointermove = (e) => { if (e.buttons) jump(e); };
  matchMedia("(prefers-color-scheme: dark)").addEventListener("change", () => { readColours(); draw(); });
  readColours(); arrange(); table(); fit();
  let width = view.clientWidth;
  new ResizeObserver(() => { const whole = perWhole <= (width - GUTTER - 8) / piece.end + 1e-9; width = view.clientWidth; if (whole) fit(); else zoom(perWhole, row); }).observe(view);
}
start();
)~"};

}  // namespace groovespec::command
