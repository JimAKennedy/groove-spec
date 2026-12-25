// SPDX-License-Identifier: Apache-2.0
// Where the bars of a piece are. A passage without a meter is counted in whole notes.
import { Fraction } from "./fraction.js";

const WHOLE_NOTE = new Fraction(1n);
const MOST_BEATS = 64; // more than this are not worth a line each

export class Timeline {
  #entries;

  constructor({ performance }) {
    const entries = performance.arrangement ?? [{ start: "0/1", length: null }];
    let first = 0;
    this.#entries = entries.map(({ passage = null, start, length }) => {
      const { meter, lanes } = passage === null ? performance : performance.passages[passage];
      const bar = meter ? Fraction.of(meter.pulse).times(meter.bar) : WHOLE_NOTE;
      const long = length === null ? null : Fraction.of(length);
      // An entry may end inside a bar; what is left of it is a shorter one.
      const whole = long && long.over(bar);
      const bars = long ? Number(whole) + (bar.times(whole).lessThan(long) ? 1 : 0) : Infinity;
      const entry = { passage, meter, lanes, start: Fraction.of(start), length: long, bar, bars, first };
      first += bars;
      return entry;
    });
    /** How many there are: Infinity for a groove that goes on for ever. */
    this.bars = first;
  }

  /**
   * Bar `i`, counted from 0: { start, end } in whole notes, the passage's name or null, its
   * number in its entry, how many the entry has, whether it is `metered`, and its `beats`,
   * each { at, weight }. `lanes` are what the passage plays, and `from` is when it began.
   */
  bar(i) {
    const entry = this.#entries.findLast(({ first, bars }) => first <= i && bars > 0);
    const inEntry = i - entry.first;
    const offset = entry.bar.times(inEntry);
    let end = offset.plus(entry.bar);
    if (entry.length?.lessThan(end)) end = entry.length;
    const from = entry.start.plus(offset);
    return {
      start: +from,
      end: +entry.start.plus(end),
      passage: entry.passage,
      inEntry,
      ofEntry: entry.bars,
      metered: Boolean(entry.meter),
      lanes: entry.lanes,
      from: +entry.start,
      beats: entry.meter ? this.#beats(entry.meter, inEntry, from, entry.start.plus(end)) : [],
    };
  }

  #beats({ pulse, bar, weights }, inEntry, from, end) {
    if (bar > MOST_BEATS) return [];
    const beats = [];
    for (let i = 0; i < bar; i++) {
      const at = from.plus(Fraction.of(pulse).times(i));
      const weight = weights[(inEntry * bar + i) % weights.length];
      if (weight > 0 && at.lessThan(end)) beats.push({ at: +at, weight });
    }
    return beats;
  }

  /** The number of the bar that `time` is in; the last one, after the end. */
  barAt(time) {
    const entry = this.#entries.findLast(({ start, bars }) => +start <= time && bars > 0);
    if (!entry) return 0;
    let inEntry = Math.min(Math.floor((time - entry.start) / entry.bar), entry.bars - 1);
    // Division rounds, so the bar before or after may be the right one.
    while (inEntry > 0 && +entry.start.plus(entry.bar.times(inEntry)) > time) inEntry--;
    while (inEntry + 1 < entry.bars && +entry.start.plus(entry.bar.times(inEntry + 1)) <= time) inEntry++;
    return entry.first + inEntry;
  }
}
