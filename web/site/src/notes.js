// SPDX-License-Identifier: Apache-2.0
// The sound of a lane that has an origin: a plain plucked tone, worked out here and not recorded.
import { Fraction } from "./fraction.js";

const LETTERS = { C: 0, D: 2, E: 4, F: 5, G: 7, A: 9, B: 11 };
const SIGNS = { "#": 1, b: -1, "": 0 };

/** In hertz, the note `step` steps of `unit`, a fraction of an octave, above `origin`, such as "F#3". A4 is 440. */
export function frequencyOf(origin, unit, step) {
  const [, letter, sign, octave] = /^([A-G])([#b]?)(-?\d+)$/.exec(origin);
  const fromA4 = LETTERS[letter] + SIGNS[sign] - 9 + 12 * (Number(octave) - 4);
  return 440 * 2 ** (fromA4 / 12 + step * +Fraction.of(unit));
}

/** What pluck() sounds at when it is not sped up, in hertz. */
export const PLUCKED_AT = 220;

/** The samples of a plucked tone, at `rate` samples a second. Its higher parts die away sooner. */
export function pluck(rate) {
  const samples = new Float32Array(rate * 4);
  for (let part = 1; part <= 8; part++)
    for (let i = 0; i < samples.length; i++)
      samples[i] += (0.5 / part ** 1.5) * Math.sin((2 * Math.PI * PLUCKED_AT * part * i) / rate) *
        Math.exp((-i / rate) * (0.8 + 0.6 * part)) * Math.min(1, i / rate / 0.003);
  return samples;
}
