// SPDX-License-Identifier: Apache-2.0
// What stands under a mark of the grid: which sound a hit has, in a letter or a number.

const initials = (name) => name.split(/[^a-z0-9]+/i).map((part) => part[0] ?? "").join("");
const allDiffer = (all) => new Set(all).size === all.length;

/** A short label for each name, by name: its initials, or its shortest beginning that no other has. */
export function labelsOf(names) {
  const short = names.map(initials);
  const labels = allDiffer(short) && short.every(Boolean) ? short : names.map((name) => {
    for (let size = 1; size < name.length; size++)
      if (names.every((other) => other === name || !other.startsWith(name.slice(0, size)))) return name.slice(0, size);
    return name;
  });
  return Object.fromEntries(names.map((name, i) => [name, labels[i]]));
}

/** A step as it is shown: +3, 0 or −2. */
export const labelOfStep = (step) => (step > 0 ? `+${step}` : String(step).replace("-", "\u2212"));
