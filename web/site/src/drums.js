// SPDX-License-Identifier: Apache-2.0
// A drum for each lane and voice, worked out here and not recorded.
import { pluck } from "./notes.js";

/** What a lane with an origin plays in place of a drum. */
export const NOTE = "note";

/** The first word that is in a lane's name says its drum, by its number in General MIDI. */
export const DRUMS = [
  ["kick", 36], ["bass", 36], ["snare", 38], ["open", 46], ["pedal", 44],
  ["hat", 42], ["hh", 42], ["ride", 51], ["crash", 49], ["cym", 51],
  ["tom", 45], ["clap", 39], ["rim", 37], ["stick", 37], ["bell", 56],
  ["tamb", 54], ["shaker", 70], ["conga", 63], ["bongo", 60], ["clave", 75],
  ["block", 76], ["triangle", 81],
];
/** The drum of a voice, by its lane's drum and its name, where General MIDI has one. */
export const VOICES = [
  [42, "closed", 42], [42, "pedal", 44], [42, "open", 46], [45, "low", 45],
  [45, "mid", 47], [45, "high", 50], [51, "bell", 53], [60, "low", 61],
  [60, "high", 60], [63, "low", 64], [63, "mute", 62], [63, "open", 63],
];
const OF_A_STRATUM = { low: 36, mid: 38, high: 42 };

export function drumOf(lane, stratum) {
  const name = lane.toLowerCase();
  return DRUMS.find(([word]) => name.includes(word))?.[1] ?? OF_A_STRATUM[stratum] ?? 76;
}

/** The voices that each lane of a right spec names, in its order: { hat: ["closed", "open"] }. */
export const voicesOf = (text) =>
  Object.fromEntries(Object.entries(JSON.parse(text).ensemble.lanes)
    .filter(([, { voices }]) => voices).map(([lane, { voices }]) => [lane, voices]));

/** How far each lane of notes can go, in steps from its origin: { cello: [-16, 24] }. */
export const rangesOf = (text) =>
  Object.fromEntries(Object.entries(JSON.parse(text).ensemble.lanes)
    .filter(([, { pitch }]) => pitch?.origin !== undefined).map(([lane, { pitch }]) => [lane, pitch.range]));

/** { drum, speed } for each of a lane's voices, by name. No two are the same. */
export function soundsOf(lane, stratum, voices) {
  const own = drumOf(lane, stratum);
  const known = voices.map((voice) => VOICES.find(([of, name]) => of === own && name === voice)?.[2]);
  // The others are the lane's drum, lower or higher by how far they are named from the voice that has it.
  const at = Math.max(0, known.indexOf(own));
  return Object.fromEntries(voices.map((voice, i) => [voice,
    known[i] === undefined ? { drum: own, speed: 2 ** ((i - at) / 6) } : { drum: known[i], speed: 1 }]));
}

/** How fast a drum is played to be `step` steps of `unit`, a fraction of an octave, above its own sound. */
export const speedOf = (unit, step) => {
  const [num, den] = unit.split("/").map(Number);
  return 2 ** ((step * num) / den);
};

const seconds = (rate, length) => new Float32Array(Math.ceil(rate * length));

/** Tones, each [frequency, loudness], that die away in `decay` seconds. */
const tones = (length, decay, ...each) => (rate) =>
  seconds(rate, length).map((_, i) =>
    each.reduce((sum, [f, loud]) => sum + loud * Math.sin((2 * Math.PI * f * i) / rate), 0) *
    Math.exp(-i / rate / decay));

/** A tone that falls from one frequency to another, as a drum's skin does. */
const falling = (length, decay, from, to, loud) => (rate) => {
  let phase = 0;
  return seconds(rate, length).map((_, i) => {
    phase += (2 * Math.PI * (to + (from - to) * Math.exp(-i / rate / 0.03))) / rate;
    return loud * Math.sin(phase) * Math.exp(-i / rate / decay);
  });
};

/** Hiss above `low`, and below `high` if there is one. The same every time. */
const hiss = (length, decay, loud, low, high) => (rate) => {
  let state = 1;
  let samples = seconds(rate, length).map(() => {
    state = Math.imul(state, 48271) % 0x7fffffff;
    return state / 0x7fffffff;
  });
  for (let i = 0; i < 2; i++) samples = filtered(samples, "high", low / rate);
  if (high) samples = filtered(samples, "low", high / rate);
  const peak = samples.reduce((most, x) => Math.max(most, Math.abs(x)), 0);
  return samples.map((x, i) => (loud * x * Math.exp(-i / rate / decay)) / peak);
};

/** A second-order filter that keeps what is above, or below, `at` of the sample rate. */
function filtered(samples, keeps, at) {
  const cos = Math.cos(2 * Math.PI * at);
  const alpha = Math.sin(2 * Math.PI * at) * Math.SQRT1_2;
  const sign = keeps === "high" ? 1 : -1;
  const [b0, b1] = [(1 + sign * cos) / 2, -sign * (1 + sign * cos)];
  let [x1, x2, y1, y2] = [0, 0, 0, 0];
  return samples.map((x) => {
    const y = (b0 * x + b1 * x1 + b0 * x2 + 2 * cos * y1 - (1 - alpha) * y2) / (1 + alpha);
    [x2, x1, y2, y1] = [x1, x, y1, y];
    return y;
  });
}

const both = (a, b) => (rate) => {
  const [x, y] = [a(rate), b(rate)];
  return (x.length > y.length ? x : y).map((_, i) => (x[i] ?? 0) + (y[i] ?? 0));
};

const SOUNDS = {
  [NOTE]: pluck,
  36: falling(0.35, 0.11, 150, 48, 1),
  37: both(tones(0.06, 0.012, [1700, 0.35]), hiss(0.04, 0.008, 0.2, 2000)),
  38: both(hiss(0.2, 0.05, 0.4, 1200), tones(0.2, 0.05, [190, 0.4])),
  39: hiss(0.2, 0.045, 0.5, 900, 5000),
  42: hiss(0.08, 0.02, 0.62, 7000),
  44: hiss(0.06, 0.012, 0.5, 6000),
  45: falling(0.35, 0.1, 200, 110, 0.6),
  46: hiss(0.3, 0.09, 0.45, 6500),
  47: falling(0.35, 0.1, 250, 145, 0.6),
  49: hiss(1.6, 0.45, 0.35, 3500),
  50: falling(0.3, 0.09, 320, 195, 0.55),
  51: both(hiss(0.5, 0.05, 0.14, 8000), tones(0.5, 0.14, [3150, 0.07], [4730, 0.05], [5980, 0.04])),
  53: tones(0.7, 0.2, [2100, 0.16], [3420, 0.1]),
  54: both(hiss(0.15, 0.04, 0.35, 7500), tones(0.15, 0.04, [5200, 0.08])),
  56: tones(0.25, 0.06, [562, 0.2], [845, 0.2]),
  60: falling(0.18, 0.045, 520, 430, 0.45),
  61: falling(0.2, 0.055, 390, 320, 0.45),
  62: falling(0.06, 0.015, 420, 380, 0.45),
  63: falling(0.2, 0.05, 380, 310, 0.45),
  64: falling(0.25, 0.07, 270, 215, 0.45),
  70: hiss(0.09, 0.03, 0.35, 5000),
  75: tones(0.08, 0.015, [2450, 0.35]),
  76: tones(0.1, 0.02, [900, 0.35], [1390, 0.2]),
  81: tones(0.9, 0.3, [4100, 0.12], [6350, 0.08]),
};

/** The samples of a drum, at `rate` samples a second. */
export const soundOf = (drum, rate) => SOUNDS[drum](rate);

const ORDINARY = 0.5;
const MARKS = { ppp: 0.1, pp: 0.17, p: 0.26, mp: 0.37, mf: ORDINARY, f: 0.65, ff: 0.8, fff: 0.98 };

/** How loud a hit is, by its accent level and its dynamic, if it has one. */
export function loudnessOf(level, dynamic) {
  const accented = level === 0 ? ORDINARY : Math.max(0.65, 1.15 - 0.15 * level);
  return dynamic === undefined ? accented : MARKS[dynamic] + (accented - ORDINARY) / 2;
}
