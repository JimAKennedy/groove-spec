// SPDX-License-Identifier: Apache-2.0
// The bars of a piece, a row for each lane. A taller mark is a stronger accent, and a dot is
// a pulse on which nothing sounds. Where a lane has several sounds, or is tuned, a letter or a
// number under a mark says which it has. In a lane of notes a mark is as high as its pitch, as wide
// as it is heard, and thicker where it is louder.
import { make } from "./dom.js";
import { loudnessOf } from "./drums.js";
import { Fraction, asFraction } from "./fraction.js";
import { labelOfStep, labelsOf } from "./labels.js";

const MOST_BARS = 4;
const WIDTH_OF_A_BAR = 130; // in CSS pixels, below which fewer are shown
const MOST_MARKS = 4000; // more are a grey smear, and slow
const MOST_RESTS = 48; // in a bar of one lane

const listed = (items) =>
  items.length < 2 ? items.join("") : `${items.slice(0, -1).join(", ")} and ${items.at(-1)}`;

/** "closed on 0 and 2; open on 14", with what `nameOf` says of each hit, in the order they first come. */
function chosen(hits, nameOf) {
  const pulses = Map.groupBy(hits.filter((hit) => nameOf(hit) !== undefined), nameOf);
  return [...pulses].map(([name, those]) => `; ${name} on ${listed(those.map(({ pulse }) => pulse))}`).join("");
}

export class Grid {
  #piece = null;
  #timeline = null;
  #labels = {}; // of the voices of each lane
  #ranges = {}; // of each lane of notes
  #first = 0;
  #count = MOST_BARS;
  #bars = [];
  #cursors = [];
  #muted = new Set();
  #onMute;

  /** `onMute(muted)` is given the set of the lanes that are muted. */
  constructor({ onMute = () => {}, onMove = () => {} } = {}) {
    this.#onMute = onMute;
    this.where = make("p", { class: "where", "aria-live": "polite" });
    this.back = make("button", { type: "button", onclick: () => this.#step(-1, onMove) }, "Earlier");
    this.on = make("button", { type: "button", onclick: () => this.#step(1, onMove) }, "Later");
    this.go = make("input", {
      type: "number", min: 1, value: 1,
      onchange: () => {
        const wanted = Math.round(Number(this.go.value)) || 1;
        this.show(Math.min(Math.max(wanted, 1), Math.min(this.#timeline.bars, Number.MAX_SAFE_INTEGER)) - 1);
        onMove(this.first);
      },
    });
    this.pages = make("div", { class: "pages" }, this.back, make("label", {}, "Go to ", this.go), this.on);
    this.rows = make("div", { class: "rows" });
    this.key = make("p", { class: "key", "aria-hidden": "true", hidden: true }); // a screen reader is told the names
    this.element = make("div", { class: "grid", hidden: true }, this.where, this.rows, this.key, this.pages);
    new ResizeObserver(() => {
      const count = this.#room();
      if (count !== this.#count && this.#piece) {
        this.#count = count;
        this.#draw();
      } else {
        this.#settle();
      }
    }).observe(this.element);
  }

  get first() {
    return this.#first;
  }
  get muted() {
    return this.#muted;
  }

  /** Shows another piece, at the bar where the last one was if it has it. `voices` are what its lanes
   * name, and `ranges` how far its lanes of notes go. */
  use(piece, timeline, voices = {}, ranges = {}) {
    this.#ranges = ranges;
    this.#labels = Object.fromEntries(Object.entries(voices).map(([lane, names]) => [lane, labelsOf(names)]));
    this.#piece = piece;
    this.#timeline = timeline;
    this.element.hidden = false;
    this.stale = false;
    this.#count = this.#room();
    this.#first = Math.min(this.#first, Math.max(0, timeline.bars - 1));
    this.#draw();
  }

  /** Back to the first bar with every lane heard. It is drawn when a piece is next used. */
  reset() {
    this.#first = 0;
    this.#muted.clear();
    this.#onMute(this.#muted);
  }

  set stale(stale) {
    this.element.classList.toggle("stale", stale);
    if (this.#timeline) this.#say(stale);
    this.#isStale = stale;
  }
  #isStale = false;

  /** While it follows the music, a screen reader is not told of every bar. */
  set quiet(quiet) {
    this.where.setAttribute("aria-live", quiet ? "off" : "polite");
  }

  /** Shows the bars from number `i` on. */
  show(i) {
    this.#first = i;
    this.#draw();
  }

  /** Puts the line at `time`, turning to its bar; null takes it away. */
  follow(time) {
    if (time === null) {
      for (const cursor of this.#cursors) cursor.hidden = true;
      return;
    }
    const bar = this.#timeline.barAt(time);
    if (bar < this.#first || bar >= this.#first + this.#bars.length)
      this.show(bar - (bar % this.#count));
    this.#bars.forEach(({ start, end }, i) => {
      const inside = time >= start && time < end;
      this.#cursors[i].hidden = !inside;
      if (inside) this.#cursors[i].style.left = `${((time - start) / (end - start)) * 100}%`;
    });
  }

  #step(way, onMove) {
    this.show(Math.max(0, Math.min(this.#first + way * this.#count, this.#timeline.bars - 1)));
    onMove(this.#first);
  }

  #room() {
    const width = this.element.clientWidth - 130; // the names of the lanes
    return Math.min(MOST_BARS, Math.max(1, Math.floor(width / WIDTH_OF_A_BAR))) || 1;
  }

  #say(stale) {
    const [bar] = this.#bars;
    const { bars } = this.#timeline;
    if (!bar) return (this.where.textContent = "It has no length, and plays nothing.");
    const kind = bar.metered ? "Bar" : "Whole note";
    const passage = bar.passage === null ? "" : `, in ${bar.passage}: ${bar.inEntry + 1} of ${bar.ofEntry}`;
    const of = bars === Infinity ? "" : ` of ${bars}`;
    this.where.textContent = `${stale ? "Not up to date. " : ""}${kind} ${this.#first + 1}${of}${passage}`;
  }

  #draw() {
    const { bars: all } = this.#timeline;
    this.#bars = [];
    for (let i = this.#first; i < Math.min(all, this.#first + this.#count); i++)
      this.#bars.push(this.#timeline.bar(i));
    this.#say(this.#isStale);
    this.back.disabled = this.#first === 0;
    this.on.disabled = this.#first + this.#count >= all;
    this.go.value = this.#first + 1;
    this.pages.hidden = all <= this.#count;
    this.rows.style.setProperty("--bars", this.#bars.length);

    let hits = [];
    try {
      if (this.#bars.length > 0) hits = this.#piece.hitsBetween(this.#bars[0].start, this.#bars.at(-1).end);
      if (hits.length > MOST_MARKS) throw new RangeError("too many to draw");
    } catch (error) {
      if (!(error instanceof RangeError)) throw error;
      this.rows.replaceChildren(make("p", {}, "There are too many pulses here to draw."));
      this.#cursors = [];
      this.key.hidden = true;
      return;
    }
    this.#cursors = this.#bars.map(() => make("div", { class: "cursor", hidden: true }));
    this.rows.replaceChildren(
      this.#ruler(),
      ...this.#piece.lanes.map((lane) => this.#row(lane, hits.filter((hit) => hit.lane === lane))),
      make("div", { class: "cursors", "aria-hidden": "true" }, make("span", { class: "name" }),
        ...this.#cursors.map((cursor) => make("div", { class: "bar" }, cursor))),
    );
    const voiced = this.#piece.lanes.filter((lane) => hits.some((hit) => hit.lane === lane && hit.voice !== undefined));
    this.key.textContent = voiced.map((lane) =>
      `${lane}: ${Object.entries(this.#labels[lane]).map(([name, label]) => `${label} ${name}`).join(", ")}.`).join(" ");
    this.key.hidden = voiced.length === 0;
    this.#settle();
  }

  /** Puts every other label of a row a line lower, where they would touch. */
  #settle() {
    for (const row of this.rows.querySelectorAll(".row.told")) {
      const places = [...row.querySelectorAll(".label")].map((label) => label.getBoundingClientRect());
      row.classList.toggle("close", places.some(({ left }, i) => i > 0 && left < places[i - 1].right + 1));
    }
  }

  #ruler() {
    const numbers = this.#bars.map((_, i) => make("span", { class: "bar" }, String(this.#first + i + 1)));
    return make("div", { class: "ruler", "aria-hidden": "true" }, make("span", { class: "name" }), ...numbers);
  }

  #row(lane, hits) {
    const muted = this.#muted.has(lane);
    const mute = make("button", {
      type: "button", class: "mute", "aria-pressed": String(muted), "aria-label": `Mute ${lane}`,
      onclick: () => {
        if (!this.#muted.delete(lane)) this.#muted.add(lane);
        const now = this.#muted.has(lane);
        mute.setAttribute("aria-pressed", String(now));
        row.classList.toggle("muted", now);
        this.#onMute(this.#muted);
      },
    }, "Mute");
    const bars = this.#bars.map((bar) => this.#bar(bar, lane, hits.filter(({ at }) => at >= bar.start && at < bar.end),
      hits.find(({ at }) => at >= bar.end)?.at ?? this.#bars.at(-1).end));
    const row = make("div", { class: "row", "data-lane": lane },
      make("span", { class: "name" }, make("span", { title: lane }, lane), mute),
      ...bars.map(({ element }) => element),
      make("span", { class: "unseen" }, `${lane}. ${bars.map(({ said }) => said).join(" ")}`));
    row.classList.toggle("muted", muted);
    row.classList.toggle("told", hits.some(({ voice, step }) => voice !== undefined || step !== undefined));
    row.classList.toggle("notes", lane in this.#ranges);
    let count = 0;
    for (const label of row.querySelectorAll(".label")) label.classList.toggle("lower", count++ % 2 === 1);
    return row;
  }

  /** `next` is when the lane sounds next after the bar, or when what is shown ends. */
  #bar(bar, lane, hits, next) {
    const at = (time) => `left:${((time - bar.start) / (bar.end - bar.start)) * 100}%`;
    const marks = bar.beats.map(({ at: beat, weight }) =>
      make("i", { class: weight > 1 ? "beat strong" : "beat", style: at(beat) }));
    const voice = bar.lanes[lane];
    if (voice) {
      const pulse = +Fraction.of(voice.pulse);
      const from = Math.ceil((bar.start - bar.from) / pulse - 1e-9);
      const to = Math.ceil((bar.end - bar.from) / pulse - 1e-9);
      const sounding = new Set(hits.map((hit) => hit.pulse));
      if (to - from <= MOST_RESTS)
        for (let p = from; p < to; p++)
          if (!sounding.has(p)) marks.push(make("i", { class: "rest", style: at(bar.from + p * pulse) }));
    }
    hits.forEach((hit, i) => {
      const { at: time, level, voice, step, dynamic } = hit;
      const style = [at(time)];
      const loud = loudnessOf(level, dynamic);
      if (lane in this.#ranges) {
        const [low, high] = this.#ranges[lane];
        const lasts = Math.min(hit.length ?? +Fraction.of(bar.lanes[lane].pulse), (hits[i + 1]?.at ?? next) - time);
        style.push(`width:max(3px, ${(lasts / (bar.end - bar.start)) * 100}% - 2px)`,
          `--high:${high === low ? 0 : ((step ?? 0) - low) / (high - low)}`, `--loud:${loud}`);
      } else if (dynamic !== undefined) {
        style.push(`--tall:${Math.min(1, loud) * 0.92}`);
      }
      marks.push(make("i", { class: "hit", "data-level": Math.min(level, 3), style: style.join(";") }));
      const label = [voice && this.#labels[lane][voice], step !== undefined && labelOfStep(step)].filter(Boolean).join(" ");
      if (label) marks.push(make("span", { class: "label", style: at(time) }, label));
    });
    const accents = hits.filter(({ level }) => level > 0).map(({ pulse }) => pulse);
    const number = this.#first + this.#bars.indexOf(bar) + 1;
    const said = hits.length === 0
      ? `${number}: silent.`
      : `${number}: pulses ${listed(hits.map(({ pulse }) => pulse))}` +
        `${accents.length > 0 ? `, with accents on ${listed(accents)}` : ""}` +
        `${chosen(hits, ({ voice }) => voice)}${chosen(hits, ({ step }) => (step === undefined ? undefined : `step ${step}`))}` +
        `${chosen(hits, ({ length }) => (length === undefined ? undefined : `length ${asFraction(length)}`))}` +
        `${chosen(hits, ({ dynamic }) => dynamic)}.`;
    return { element: make("div", { class: "bar", "aria-hidden": "true" }, ...marks), said };
  }
}
