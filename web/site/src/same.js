// SPDX-License-Identifier: Apache-2.0
// Whether two pieces sound the same: the same lanes, at the same times, at the same accent
// levels, with the same voices, steps, lengths and dynamics, for the same length. How they are written does not matter.
import { Fraction } from "./fraction.js";
import { frequencyOf } from "./notes.js";

const BLOCK = 8; // whole notes compared at once
const DRAWS = new Fraction(64n); // whole notes for which draws are compared, since they never come round
const FARTHEST = 20000; // whole notes; two pieces that agree so far are not looked at beyond

const gcd = (a, b) => (b ? gcd(b, a % b) : a);
/** The shortest time that both go into a whole number of times. */
const together = (a, b) => new Fraction((a.num * b.num) / gcd(a.num, b.num), gcd(a.den, b.den));
const later = (a, b) => (a.lessThan(b) ? b : a);

/** Of a loop: when its last process has finished, and how long it then takes to come round. */
function courseOf({ performance: { lanes } }) {
  let settled = new Fraction(0n);
  let round = new Fraction(1n);
  for (const { pulse, period, laws = [], changes = [], shifts = [], breaks = [], then = [] } of Object.values(lanes)) {
    round = together(round, Fraction.of(pulse).times(period));
    if (laws.length > 0) settled = later(settled, DRAWS);
    for (const { span } of laws) if (span) settled = later(settled, Fraction.of(span[1]).plus(DRAWS));
    for (const { at, lane } of then) {
      settled = later(settled, laws.length > 0 ? Fraction.of(at).plus(DRAWS) : Fraction.of(at));
      round = together(round, Fraction.of(lane.pulse).times(lane.period));
    }
    for (const { every } of breaks) round = together(round, Fraction.of(every));
    for (const { start, at } of changes)
      for (const time of [start, ...at]) settled = later(settled, Fraction.of(time));
    for (const { at } of shifts) settled = later(settled, Fraction.of(at));
  }
  return { settled, round };
}

/** What tells two hits at one time apart, or null. `firsts` are the first voice that the lane of each names, if any,
 * and `tunings` how the lane of each is tuned. */
function unlikeness(one, other, firsts, tunings) {
  if (!other) return "hit";
  if (one.level !== other.level) return "accent";
  // A lane that nothing chooses for plays its first voice, and step 0.
  const [mine, its] = [one.voice ?? firsts[0], other.voice ?? firsts[1]];
  const unnamed = (mine === undefined && its === firsts[1]) || (its === undefined && mine === firsts[0]);
  if (mine !== its && !unnamed) return "voice";
  const [high, itsHigh] = [one, other].map(({ step = 0 }, i) => tunings[i].from + step * tunings[i].unit);
  if (tunings[0].drum !== tunings[1].drum || Math.abs(high - itsHigh) > 1e-9) return "step";
  if (one.length !== other.length) return "length";
  return one.dynamic === other.dynamic ? null : "dynamic";
}

/** How `lane` is tuned: whether it is a `drum`, how many octaves its step 0 is above A4 if it is not, and its `unit`. */
function tuningOf({ performance }, lane) {
  const all = Object.values(performance.passages ?? { "": performance }).map(({ lanes }) => lanes[lane]);
  const { origin, pitchUnit } = all.find((each) => each?.pitchUnit !== undefined) ?? {};
  return { drum: origin === undefined, from: origin === undefined ? 0 : Math.log2(frequencyOf(origin, "1/12", 0) / 440),
    unit: pitchUnit === undefined ? 1 : +Fraction.of(pitchUnit) };
}

/**
 * null when they sound the same, or { lane, at, what }, where they first do not: `what` is
 * "hit" when only one has it, and else what differs, "accent", "voice", "step", "length" or "dynamic". `voices` are what
 * the lanes of each name, as voicesOf gives them. Or { lengths }, when one goes on longer;
 * or { unsure: at }, when they agree up to there and it is too much to go on.
 */
export function difference(a, b, voices = [{}, {}]) {
  const loops = [a, b].map(({ length }) => length === null);
  const tuned = Object.fromEntries([...new Set([...a.lanes, ...b.lanes])].map((lane) =>
    [lane, [a, b].map((piece) => tuningOf(piece, lane))]));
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
    for (const [mine, others, named, way] of [[...hits, voices, (two) => two], [...hits.toReversed(), voices.toReversed(), (two) => two.toReversed()]])
      for (const [key, hit] of mine) {
        const what = unlikeness(hit, others.get(key), named.map((each) => each[hit.lane]?.[0]), way(tuned[hit.lane]));
        if (what) unlike.push({ lane: hit.lane, at: hit.at, what });
      }
    if (unlike.length > 0) return unlike.reduce((first, each) => (each.at < first.at ? each : first));
  }
  return a.length === b.length ? null : { lengths: [a.length, b.length] };
}
