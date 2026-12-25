// SPDX-License-Identifier: Apache-2.0
import { Box } from "./box.js";
import { make } from "./dom.js";
import { difference } from "./same.js";

/** What to tell someone whose `piece` is compared with the answer. It does not give it away. */
export function verdict(piece, answer, timeline) {
  const found = difference(piece, answer);
  if (found === null) return { right: true, says: "Right. It sounds just like the answer." };
  if ("unsure" in found) return { right: false, says: "It is too long to compare with the answer." };
  if ("lengths" in found) {
    const [mine, its] = found.lengths;
    if (its === null) return { right: false, says: "Not yet. Yours ends, and the answer goes on for ever." };
    if (mine === null) return { right: false, says: "Not yet. Yours goes on for ever, and the answer ends." };
    return { right: false, says: `Not yet. Yours is ${mine < its ? "shorter" : "longer"} than the answer.` };
  }
  const { metered } = timeline.bar(timeline.barAt(found.at));
  const where = `${metered ? "bar" : "whole note"} ${timeline.barAt(found.at) + 1}`;
  const what = found.accent ? `the accents of ${found.lane} are` : `${found.lane} is`;
  return { right: false, says: `Not yet. In ${where}, ${what} different.` };
}

/** A box that can be checked against the text of the answer. */
export function exercise(groovespec, player, text, answer, options) {
  const result = make("p", { class: "verdict", role: "status" });
  const box = new Box(groovespec, player, text, { ...options, changed: () => result.replaceChildren() });
  const check = () => {
    box.perform(); // what is there now, and not a moment ago
    if (!box.right) return (result.textContent = "Put the spec right first. What is wrong is under it.");
    const model = groovespec.perform(answer);
    const { right, says } = verdict(box.piece, model, box.timeline);
    model.close();
    result.classList.toggle("right", right);
    result.textContent = says;
  };
  box.tools.append(make("button", { type: "button", onclick: check }, "Check"));
  box.element.append(result);
  return box;
}
