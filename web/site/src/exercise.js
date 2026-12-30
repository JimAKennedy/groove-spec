// SPDX-License-Identifier: Apache-2.0
import { Box } from "./box.js";
import { make } from "./dom.js";
import { voicesOf } from "./drums.js";
import { verdict } from "./verdict.js";

/** A box that can be checked against the text of the answer. */
export function exercise(groovespec, player, text, answer, options) {
  const result = make("p", { class: "verdict", role: "status" });
  const box = new Box(groovespec, player, text, { ...options, changed: () => result.replaceChildren() });
  const check = () => {
    box.perform(); // what is there now, and not a moment ago
    if (!box.right) return (result.textContent = "Put the spec right first. What is wrong is under it.");
    const model = groovespec.perform(answer);
    const { right, says } = verdict(box.piece, model, box.timeline, [box.editor.text, answer].map(voicesOf));
    model.close();
    result.classList.toggle("right", right);
    result.textContent = says;
  };
  box.tools.append(make("button", { type: "button", onclick: check }, "Check"));
  box.element.append(result);
  return box;
}
