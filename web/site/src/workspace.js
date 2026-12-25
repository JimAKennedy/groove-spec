// SPDX-License-Identifier: Apache-2.0
// The empty page: a box whose text is kept in this browser, opened from a file and saved.
import { Box } from "./box.js";
import { make } from "./dom.js";

const KEPT = "groove-spec";
const MOST_BYTES = 2 ** 21;
const FIRST = `{"schemaVersion": 1,
 "ensemble": {"lanes": {"kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]}`;

// A browser may be told to keep nothing, and then even asking throws.
function kept() {
  try {
    return localStorage.getItem(KEPT);
  } catch {
    return null;
  }
}
function keep(text) {
  try {
    localStorage.setItem(KEPT, text);
    return true;
  } catch {
    return false;
  }
}

export function workspace(groovespec, player) {
  const note = make("p", { class: "verdict", role: "status" });
  let name = "groove.json";
  const box = new Box(groovespec, player, kept() ?? FIRST, {
    label: "Your spec",
    reset: false,
    changed: (now) => {
      note.textContent = keep(now.editor.text) ? "" : "This browser does not keep what you write. Save it as a file.";
    },
  });

  const file = make("input", { type: "file", accept: ".json,application/json", hidden: true, onchange: open });
  async function open() {
    const [chosen] = file.files;
    file.value = ""; // so that the same one can be opened again
    if (!chosen) return;
    if (chosen.size > MOST_BYTES) return (note.textContent = `${chosen.name} is too big for this page.`);
    try {
      // The mark some programs put before a text is left in, for the library to speak of.
      const decoder = new TextDecoder("utf-8", { fatal: true, ignoreBOM: true });
      const text = decoder.decode(await chosen.arrayBuffer());
      name = chosen.name;
      box.editor.text = text; // undoing it brings back what was there
      box.perform();
    } catch (error) {
      if (!(error instanceof TypeError)) throw error;
      note.textContent = `${chosen.name} is not a text in UTF-8.`;
    }
  }
  function save() {
    const address = URL.createObjectURL(new Blob([box.editor.text], { type: "application/json" }));
    make("a", { href: address, download: name }).click();
    setTimeout(() => URL.revokeObjectURL(address), 10_000);
  }
  addEventListener("pagehide", () => keep(box.editor.text));

  box.tools.append(
    make("button", { type: "button", onclick: () => file.click() }, "Open a file"), file,
    make("button", { type: "button", onclick: save }, "Save as a file"));
  box.element.append(note);
  box.element.classList.add("tall");
  return box.element;
}
