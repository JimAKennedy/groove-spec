// SPDX-License-Identifier: Apache-2.0
// Makes the specs of a chapter live. Without this they are text, which can still be read.
import { load } from "./groovespec.mjs";

import { Box } from "./box.js";
import { exercise } from "./exercise.js";
import { Player } from "./player.js";
import { workspace } from "./workspace.js";

// The keys that open the search are drawn on its button, so they belong in its name. Starlight
// writes them with no space between, and the text of the button would be "SearchCtrlK".
const search = document.querySelector("button[data-open-modal]");
search?.querySelectorAll("kbd").forEach((key) => key.before(" "));
const drawn = search?.innerText.replace(/\s+/g, " ").trim();
if (drawn) search.setAttribute("aria-label", drawn);

const groovespec = await load();
const player = new Player();

const LABELS = {
  live: "Example",
  refused: "Example with a mistake",
  exercise: "Exercise",
  answer: "Answer",
};

// They are read before any is opened, which takes the text away.
const answers = new Map(
  [...document.querySelectorAll('.spec[data-kind="answer"]')].map((place) => [place.dataset.name, place.textContent]));

function open(place) {
  const { kind, name, tempo } = place.dataset;
  const options = { label: `${LABELS[kind]}: ${name.replaceAll("-", " ")}`, bpm: tempo && Number(tempo) };
  const text = place.querySelector("code").textContent.trimEnd();
  const box = kind === "exercise"
    ? exercise(groovespec, player, text, answers.get(name), options)
    : new Box(groovespec, player, text, options);
  place.replaceChildren(box.element);
  place.classList.add("open", "not-content"); // Starlight then leaves its styles out
}

for (const place of document.querySelectorAll(".spec")) {
  const closed = place.closest("details:not([open])");
  if (closed) closed.addEventListener("toggle", () => open(place), { once: true });
  else open(place);
}
document.getElementById("workspace")?.replaceChildren(workspace(groovespec, player));
document.documentElement.dataset.ready = "yes";
