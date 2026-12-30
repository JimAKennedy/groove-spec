// SPDX-License-Identifier: Apache-2.0
// What an exercise says of an attempt.
import { difference } from "./same.js";

const WHAT = {
  hit: (lane) => `${lane} is`,
  accent: (lane) => `the accents of ${lane} are`,
  voice: (lane) => `the sounds of ${lane} are`,
  step: (lane) => `the tuning of ${lane} is`,
  length: (lane) => `the lengths of ${lane} are`,
  dynamic: (lane) => `the dynamics of ${lane} are`,
};

/** What to tell someone whose `piece` is compared with the answer. It does not give it away.
 * `voices` are what the lanes of each name. */
export function verdict(piece, answer, timeline, voices) {
  const found = difference(piece, answer, voices);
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
  return { right: false, says: `Not yet. In ${where}, ${WHAT[found.what](found.lane)} different.` };
}
