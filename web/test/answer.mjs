// SPDX-License-Identifier: Apache-2.0
// What the library says to one question of compare_web.py. Node and the page both use it.
const bytes = (base64) => Uint8Array.from(atob(base64), (c) => c.charCodeAt(0));

export function answer(groovespec, { text, declaration }) {
  try {
    const piece = groovespec.perform(
      bytes(text),
      declaration === null ? undefined : bytes(declaration),
    );
    const parsed = piece.refused ? { refused: piece.refused } : piece.performance;
    const same = JSON.stringify(parsed) === JSON.stringify(JSON.parse(piece.json));
    piece.close();
    return { json: piece.json, parsed: same };
  } catch (error) {
    return { thrown: String(error) };
  }
}
