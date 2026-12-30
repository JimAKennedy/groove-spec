// SPDX-License-Identifier: Apache-2.0
// A chapter of docs/guide/ as HTML, with its specs marked for the page to make live.
// tools/guide_specs.py says how a chapter is written, and refuses one that is not.
import MarkdownIt from "markdown-it";

const MARKER = /^<!-- (live|exercise|answer): ([a-z0-9-]+)( refused)?(?: tempo (\d+))?(?: piece [a-z0-9-]+)?(?: builds on [a-z0-9-]+\/[a-z0-9-]+)? -->\s*$/;

const PATH = /^\*\*Path: ([^.*]+)\.\*\* (.*)$/m; // guide_specs.py has the paths, and refuses others

/**
 * { title, path: { name, html }, html, specs: [{ name, kind, text, tempo }] }. `linkTo` turns the target of a link in
 * the chapter into one for the page.
 */
export function chapterOf(markdown, linkTo = (target) => target) {
  const markdownIt = new MarkdownIt({ html: true });
  const { escapeHtml } = markdownIt.utils;
  const text = markdown.replace(/^---\n[^]*?\n---\n/, "");
  const tokens = markdownIt.parse(text, {});
  const specs = [];
  const headings = {}; // how often each address has been wanted
  let title = "";
  let marker = null;
  for (const [i, token] of tokens.entries()) {
    if (token.type === "heading_open" && token.tag === "h1") title = tokens[i + 1].content;
    if (token.type === "heading_open" && /^h[23]$/.test(token.tag)) {
      const id = tokens[i + 1].content.replace(/`/g, "").toLowerCase().replace(/[^a-z0-9]+/g, "-");
      headings[id] = (headings[id] ?? -1) + 1;
      token.attrSet("id", headings[id] ? `${id}-${headings[id]}` : id);
    }
    const found = token.type === "html_block" && token.content.match(MARKER);
    if (found) {
      marker = { name: found[2], kind: found[3] ? "refused" : found[1], tempo: found[4] && Number(found[4]) };
      token.content = "";
    } else if (token.type === "html_block" && token.content.startsWith("<!--")) {
      // One for tools/fill_docs.py, alone on its line. Text after it would be read as HTML.
      if (!/^<!--(?:(?!-->)[^])*-->\s*$/.test(token.content))
        throw new Error(`a comment starts a line of text: ${token.content.trim().slice(0, 90)}`);
      token.content = "";
    } else if (token.type === "fence" && marker) {
      specs.push({ ...marker, text: token.content });
      token.meta = marker;
      marker = null;
    }
    for (const child of token.children ?? []) {
      if (child.type === "link_open") child.attrSet("href", linkTo(child.attrGet("href")));
      // A citation is for the check that reads it, and not for the reader.
      if (child.type === "html_inline" && child.content.startsWith("<!--")) child.content = "";
    }
  }
  markdownIt.renderer.rules.fence = (all, i) => {
    const { content, info, meta } = all[i];
    const code = `<pre tabindex="0"><code>${escapeHtml(content)}</code></pre>\n`;
    if (!meta) return `<div class="code" data-language="${escapeHtml(info)}">${code}</div>\n`;
    return `<div class="spec" data-kind="${meta.kind}" data-name="${meta.name}"${meta.tempo ? ` data-tempo="${meta.tempo}"` : ""}>${code}</div>\n`;
  };
  const [, name, says] = text.match(PATH) ?? [];
  const said = name && markdownIt.parseInline(says, {});
  for (const child of said?.[0].children ?? [])
    if (child.type === "link_open") child.attrSet("href", linkTo(child.attrGet("href")));
  return { title, path: name && { name, html: markdownIt.renderer.render(said, markdownIt.options, {}) }, html: markdownIt.renderer.render(tokens, markdownIt.options, {}), specs };
}
