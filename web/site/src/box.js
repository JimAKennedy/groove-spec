// SPDX-License-Identifier: Apache-2.0
// A live spec: the editor, what is wrong, and the grid.
import { make } from "./dom.js";
import { Editor } from "./editor.js";
import { Grid } from "./grid.js";
import { Timeline } from "./timeline.js";

const PAUSE = 250; // after the last key, in milliseconds
const MOST_REFUSALS = 10; // more are counted, and not listed

export class Box {
  #groovespec;
  #start;
  #timer = 0;
  #piece = null; // the last that was right, which the grid shows
  #changed;

  /** `changed(box)` is called after each time the text is performed. */
  constructor(groovespec, text, { label, changed = () => {}, reset = true } = {}) {
    this.#groovespec = groovespec;
    this.#start = text;
    this.#changed = changed;
    this.editor = new Editor(text, label, () => {
      clearTimeout(this.#timer);
      this.element.setAttribute("aria-busy", "true");
      this.#timer = setTimeout(() => this.perform(), PAUSE);
    });
    this.refusals = make("div", { class: "refusals", role: "status" });
    this.grid = new Grid();
    this.tools = make("div", { class: "tools" });
    if (reset)
      this.tools.append(make("button", { type: "button", onclick: () => this.reset() }, "Reset"));
    this.element = make("section", { class: "box", "aria-label": label },
      this.editor.element, this.refusals, this.grid.element, this.tools);
    this.perform();
  }

  /** The last piece that was right, or null. */
  get piece() {
    return this.#piece;
  }
  /** Whether the text, as it is now, is right. */
  right = false;

  reset() {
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
      this.timeline = new Timeline(piece);
      this.grid.use(piece, this.timeline);
      before?.close();
    } else {
      this.grid.stale = true;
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
