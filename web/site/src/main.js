// SPDX-License-Identifier: Apache-2.0
// Makes the specs of a chapter live. Without this they are text, which can still be read.
import { load } from "./groovespec.mjs";

import { Box } from "./box.js";
import { Player } from "./player.js";

const groovespec = await load();
const player = new Player();

const LABELS = {
  live: "Example",
  refused: "Example with a mistake",
  exercise: "Exercise",
  answer: "Answer",
};

function open(place) {
  const { kind, name } = place.dataset;
  const text = place.querySelector("code").textContent.trimEnd();
  const box = new Box(groovespec, player, text, { label: `${LABELS[kind]}: ${name.replaceAll("-", " ")}` });
  place.replaceChildren(box.element);
  place.classList.add("open");
}

for (const place of document.querySelectorAll(".spec")) {
  const closed = place.closest("details:not([open])");
  if (closed) closed.addEventListener("toggle", () => open(place), { once: true });
  else open(place);
}
document.documentElement.dataset.ready = "yes";
