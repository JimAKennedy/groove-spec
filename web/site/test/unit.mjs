// SPDX-License-Identifier: Apache-2.0
// The parts of the site that need no browser. tools/check_guide.py runs it, and sets
// GROOVESPEC_MODULE to the module and GUIDE_SPECS to what tools/guide_specs.py prints.
import assert from "node:assert/strict";
import { readFileSync, readdirSync } from "node:fs";
import { test } from "node:test";
import { pathToFileURL } from "node:url";

import { pageLink, refusedLicences } from "../build.mjs";
import { chapterOf } from "../chapters.mjs";

const { load } = await import(pathToFileURL(process.env.GROOVESPEC_MODULE));
const groovespec = await load();
const GUIDE = new URL("../../../docs/guide/", import.meta.url);
const chapters = readdirSync(GUIDE)
  .filter((name) => name.endsWith(".md"))
  .map((name) => {
    const markdown = readFileSync(new URL(name, GUIDE), "utf8");
    return { name: name.replace(".md", ""), markdown, ...chapterOf(markdown) };
  });

test("the page has the specs that the evaluators run", () => {
  const python = JSON.parse(process.env.GUIDE_SPECS);
  const here = chapters.flatMap(({ name, specs }) => specs.map((s) => ({ chapter: name, ...s })));
  assert.ok(here.length > 0);
  const inOrder = ({ chapter, name, kind, text }) => [chapter, name, kind, text];
  assert.deepEqual(here.map(inOrder), python.map(inOrder));
});

test("a chapter quotes the sentence that refuses its example", () => {
  for (const { name, markdown, specs } of chapters)
    for (const spec of specs.filter((s) => s.kind === "refused"))
      for (const { reason } of groovespec.perform(spec.text).refused)
        assert.ok(markdown.includes(`\`${reason}\``), `${name}, ${spec.name}: ${reason}`);
});

test("a chapter becomes a page", () => {
  const { title, html } = chapterOf(
    "---\nclass: gated\n---\n\n# A <b> title\n\nSo it is. <!-- [verified: A.B] -->\n\n" +
      '<!-- live: x -->\n```json\n{"a": "<"}\n```\n\n[there](../b.md)\n',
    (target) => `to:${target}`,
  );
  assert.equal(title, "A <b> title");
  assert.match(html, /<div class="spec" data-kind="live" data-name="x"><pre tabindex="0"><code>\{&quot;a&quot;: &quot;&lt;&quot;\}/);
  assert.match(html, /href="to:\.\.\/b\.md"/);
  assert.doesNotMatch(html, /verified|gated|<!--/);
});

test("links lead somewhere", () => {
  assert.equal(pageLink("01-a-first-rhythm.md#try-it"), "01-a-first-rhythm.html#try-it");
  assert.match(pageLink("../library.md"), /^https:\/\/github\.com\/.*\/blob\/main\/docs\/library\.md$/);
  assert.equal(pageLink("https://example.org/"), "https://example.org/");
  assert.throws(() => pageLink("../nowhere.md"), /there is nothing at/);
});

test("a licence that is not on the list is refused", () => {
  const lock = JSON.parse(readFileSync(new URL("../package-lock.json", import.meta.url)));
  assert.deepEqual(refusedLicences(lock), []);
  const packages = {
    "": {}, "node_modules/a": { license: "GPL-3.0" }, "node_modules/b": { license: "MIT" },
    "node_modules/c": { license: "MPL-2.0" }, "node_modules/d": { license: "MPL-2.0", dev: true },
    "node_modules/e": {},
  };
  assert.deepEqual(refusedLicences({ packages }), ["a: GPL-3.0", "c: MPL-2.0", "e: undefined"]);
});
