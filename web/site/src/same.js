// SPDX-License-Identifier: Apache-2.0
// Whether two pieces sound the same: the same lanes, at the same times, at the same accent
// levels, for the same length. How they are written does not matter.
import { Fraction } from "./fraction.js";

const BLOCK = 8; // whole notes compared at once
const FARTHEST = 20000; // whole notes; two pieces that agree so far are not looked at beyond

const gcd = (a, b) => (b ? gcd(b, a % b) : a);
/** The shortest time that both go into a whole number of times. */
const together = (a, b) => new Fraction((a.num * b.num) / gcd(a.num, b.num), gcd(a.den, b.den));
const later = (a, b) => (a.lessThan(b) ? b : a);

/** Of a loop: when its last process has finished, and how long it then takes to come round. */
function courseOf({ performance: { lanes } }) {
  let settled = new Fraction(0n);
  let round = new Fraction(1n);
  for (const { pulse, period, changes = [], shifts = [], breaks = [] } of Object.values(lanes)) {
    round = together(round, Fraction.of(pulse).times(period));
    for (const { every } of breaks) round = together(round, Fraction.of(every));
    for (const { start, at } of changes)
      for (const time of [start, ...at]) settled = later(settled, Fraction.of(time));
    for (const { at } of shifts) settled = later(settled, Fraction.of(at));
  }
  return { settled, round };
}

/**
 * null when they sound the same, or { lane, at, accent }, where they first do not: `accent`
 * says that both have the hit, at another level. Or { lengths }, when one goes on longer;
 * or { unsure: at }, when they agree up to there and it is too much to go on.
 */
export function difference(a, b) {
  const loops = [a, b].map(({ length }) => length === null);
  let end;
  if (loops[0] && loops[1]) {
    const [one, other] = [courseOf(a), courseOf(b)];
    end = +later(one.settled, other.settled).plus(together(one.round, other.round));
  } else {
    end = Math.min(a.length ?? Infinity, b.length ?? Infinity);
  }
  for (let from = 0; from < end; from += BLOCK) {
    if (from >= FARTHEST) return { unsure: from };
    const to = Math.min(end, from + BLOCK);
    let hits;
    try {
      hits = [a, b].map((piece) => new Map(piece.hitsBetween(from, to).map((hit) => [`${hit.at} ${hit.lane}`, hit])));
    } catch (error) {
      if (!(error instanceof RangeError)) throw error;
      return { unsure: from };
    }
    const unlike = [];
    for (const [mine, others] of [hits, hits.toReversed()])
      for (const [key, { lane, at, level }] of mine)
        if (others.get(key)?.level !== level) unlike.push({ lane, at, accent: others.has(key) });
    if (unlike.length > 0) return unlike.reduce((first, each) => (each.at < first.at ? each : first));
  }
  return a.length === b.length ? null : { lengths: [a.length, b.length] };
}
