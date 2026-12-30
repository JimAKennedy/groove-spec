// SPDX-License-Identifier: Apache-2.0
// A live spec: the editor, what is wrong, the grid, and what plays it.
import { make } from "./dom.js";
import { NOTE, drumOf, rangesOf, soundsOf, speedOf, voicesOf } from "./drums.js";
import { Editor } from "./editor.js";
import { Fraction } from "./fraction.js";
import { Grid } from "./grid.js";
import { PLUCKED_AT, frequencyOf } from "./notes.js";
import { Timeline } from "./timeline.js";

const PAUSE = 250; // after the last key, in milliseconds
const [SLOWEST, FASTEST] = [30, 300];
const stillness = matchMedia("(prefers-reduced-motion: reduce)");
const MOST_REFUSALS = 10; // more are counted, and not listed

export class Box {
  #groovespec;
  #player;
  #bpm; // the tempo it opened with
  #from = 0; // the bar that it was last played from
  #start;
  #timer = 0;
  #piece = null; // the last that was right, which the grid shows
  #voices = {}; // what its lanes name
  #changed;

  /** `changed(box)` is called after each time the text is performed. */
  constructor(groovespec, player, text, { label, bpm = 120, changed = () => {}, reset = true } = {}) {
    this.#groovespec = groovespec;
    this.#player = player;
    this.#start = text;
    this.#bpm = bpm;
    this.#changed = changed;
    this.editor = new Editor(text, label, () => {
      clearTimeout(this.#timer);
      this.element.setAttribute("aria-busy", "true");
      this.#timer = setTimeout(() => this.perform(), PAUSE);
    });
    this.refusals = make("div", { class: "refusals", role: "status" });
    this.grid = new Grid({
      onMute: (muted) => this.#plays && player.mute(muted),
      onMove: (bar) => this.#plays && this.#play(bar),
    });
    this.#button = make("button", {
      type: "button", class: "play",
      onclick: () => (this.#plays ? player.stop() : this.#play(this.grid.first)),
    }, "Play");
    this.#tempo = make("input", {
      type: "number", min: SLOWEST, max: FASTEST, value: bpm,
      onchange: () => {
        this.#tempo.value = this.bpm;
        if (this.#plays) player.tempo(this.bpm);
      },
    });
    this.#note = make("span", { role: "status" });
    this.tools = make("div", { class: "tools" }, this.#button,
      make("label", {}, "Tempo ", this.#tempo), this.#note);
    if (reset)
      this.tools.append(make("button", { type: "button", onclick: () => this.reset() }, "Reset"));
    this.element = make("section", { class: "box", "aria-label": label },
      this.editor.element, this.refusals, this.grid.element, this.tools);
    this.perform();
  }

  #button;
  #tempo;
  #note;
  get #plays() {
    return this.#player.box === this;
  }
  #play(bar) {
    this.#from = bar;
    this.#note.textContent = "";
    this.#button.textContent = "Stop";
    this.grid.quiet = true;
    this.#player.play(this, this.timeline.bar(bar).start);
  }

  // What the player asks of a box.
  get bpm() {
    const wanted = Math.round(Number(this.#tempo.value)) || 120;
    return Math.min(FASTEST, Math.max(SLOWEST, wanted));
  }
  get muted() {
    return this.grid.muted;
  }
  /** Every drum that the piece needs. */
  get drums() {
    const { lanes, passages = { "": { lanes } } } = this.#piece.performance;
    return new Set(Object.values(passages).flatMap((each) =>
      Object.entries(each.lanes).flatMap(([lane, { stratum, origin }]) =>
        origin !== undefined ? [NOTE] : [drumOf(lane, stratum), ...Object.values(this.#soundsOf(lane, stratum)).map(({ drum }) => drum)])));
  }
  #soundsOf(lane, stratum) {
    return soundsOf(lane, stratum, this.#voices[lane] ?? []);
  }
  /** The { drum, speed, lasts } of a hit. It `lasts` for so many whole notes, or, if undefined, for as long as its drum rings. */
  sound({ lane, at, voice, step, length: lasts }) {
    const { stratum, pitchUnit, origin, pulse } = this.timeline.bar(this.timeline.barAt(at)).lanes[lane] ?? {};
    // A lane of notes that does not say how long they last holds each for a pulse.
    if (origin !== undefined)
      return { drum: NOTE, speed: frequencyOf(origin, pitchUnit, step ?? 0) / PLUCKED_AT, lasts: lasts ?? +Fraction.of(pulse) };
    // A lane that nothing chooses for plays its first voice.
    const { drum, speed } = this.#soundsOf(lane, stratum)[voice ?? this.#voices[lane]?.[0]] ??
      { drum: drumOf(lane, stratum), speed: 1 };
    return { drum, speed: step === undefined ? speed : speed * speedOf(pitchUnit, step), lasts };
  }
  moved(place) {
    const end = this.#piece.length;
    if (end !== null && place >= end) return;
    this.grid.follow(stillness.matches ? this.timeline.bar(this.timeline.barAt(place)).start : place);
  }
  stopped(why) {
    this.#button.textContent = "Play";
    this.grid.follow(null);
    this.grid.quiet = false;
    this.grid.show(Math.min(this.#from, Math.max(0, this.timeline.bars - 1)));
    this.#note.textContent = why ?? "";
  }

  /** The last piece that was right, or null. */
  get piece() {
    return this.#piece;
  }
  /** Whether the text, as it is now, is right. */
  right = false;

  /** Puts everything back as it opened. Undoing in the editor brings the text back. */
  reset() {
    if (this.#plays) this.#player.stop();
    this.#from = 0;
    this.#tempo.value = this.#bpm;
    this.#note.textContent = "";
    this.grid.reset();
    this.editor.text = this.#start;
    this.perform();
  }

  /** Performs the text as it is now, without waiting for a pause. */
  perform() {
    clearTimeout(this.#timer);
    const piece = this.#groovespec.perform(this.editor.text);
    this.right = !piece.refused;
    const refused = piece.refused ?? [];
    this.editor.mark(refused);
    this.#list(refused);
    if (this.right) {
      const before = this.#piece;
      this.#piece = piece;
      this.#voices = voicesOf(this.editor.text);
      this.timeline = new Timeline(piece);
      this.grid.use(piece, this.timeline, this.#voices, rangesOf(this.editor.text));
      before?.close();
      this.#button.disabled = this.timeline.bars === 0;
      if (this.#plays) this.#player.mute(this.muted);
    } else {
      this.grid.stale = true;
      this.#button.disabled = this.#piece === null;
    }
    this.element.setAttribute("aria-busy", "false");
    this.#changed(this);
  }

  #list(refused) {
    const items = refused.slice(0, MOST_REFUSALS).map((each) =>
      make("li", {}, make("button", { type: "button", onclick: () => this.editor.goTo(each) },
        `Line ${each.line}, column ${each.column}: ${each.reason}`)));
    const more = refused.length - items.length;
    if (more > 0) items.push(make("li", {}, `And ${more} more.`));
    this.refusals.replaceChildren(...(items.length > 0 ? [make("ul", {}, ...items)] : []));
  }
}
