// SPDX-License-Identifier: Apache-2.0
// Where a refusal points, in a JavaScript string.

/**
 * { from, to }: the indexes of the first character of the value at `line` and `column`, and
 * of the one after its last. A column counts characters, and a string counts some as two.
 */
export function placeOf(text, line, column) {
  const lines = text.split("\n");
  const before = lines.slice(0, line - 1).reduce((sum, each) => sum + each.length + 1, 0);
  const from = before + [...(lines[line - 1] ?? "")].slice(0, column - 1).join("").length;
  if (from >= text.length) return { from: Math.max(0, text.trimEnd().length - 1), to: text.length };
  return { from, to: endOfValue(text, from) };
}

function endOfValue(text, from) {
  const lineEnd = text.indexOf("\n", from) === -1 ? text.length : text.indexOf("\n", from);
  if (!'"{['.includes(text[from])) {
    const word = text.slice(from, lineEnd).match(/^[^\s,\]}]+/);
    return from + (word ? word[0].length : [...text.slice(from)][0].length);
  }
  let depth = 0;
  for (let i = from; i < text.length; i++) {
    if (text[i] === '"') {
      for (i++; i < text.length && text[i] !== '"'; i++) if (text[i] === "\\") i++;
      if (i >= text.length) break;
    } else if ("{[".includes(text[i])) depth++;
    else if ("}]".includes(text[i])) depth--;
    if (depth === 0) return i + 1;
  }
  return Math.max(lineEnd, from + 1); // it is never closed
}
