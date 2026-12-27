// SPDX-License-Identifier: Apache-2.0
// What `groovespec page` writes, opened from a file in a browser with no network.
// tools/check_guide.py sets GROOVESPEC to the command.
import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { createRequire } from "node:module";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { after, test } from "node:test";
import { pathToFileURL } from "node:url";

import { browser, example, forEach } from "./browser.mjs";

const axe = readFileSync(createRequire(import.meta.url).resolve("axe-core/axe.min.js"), "utf8");
const place = mkdtempSync(join(tmpdir(), "groovespec-page-"));
after(() => rmSync(place, { recursive: true }));

const markup = "<img src=https://example.com/x.png onerror=alert(1)><script>document.title = 1</script>";
const passages = Array.from({ length: 40 }, (_, i) => `a_passage_with_a_long_name_${i}`);
const SPECS = {
  gathering: example("pieces/gathering"),
  club: example("pieces/club"),
  hymn: example("ancient-greek-and-byzantine-as-modes/04-delphic-hymn"),
  drawn: example("specs/drawn"),  // no arrangement
  markup: JSON.stringify({
    schemaVersion: 7, title: markup, comment: markup,
    ensemble: { lanes: { a: { pulse: "1/4", comment: markup } } },
    passages: { A: { comment: markup, statements: [{ play: { lane: "a", pattern: { euclid: [1, 4] } } }] } },
    arrangement: [{ passage: "A", pulses: 4, of: "a" }],
  }),
  long: JSON.stringify({
    schemaVersion: 7, title: "x".repeat(300), seed: 1, meter: "4/4",
    ensemble: { lanes: { ["l".repeat(64)]: { pulse: "1/4", voices: passages.map((_, i) => `voice_${i}`) } } },
    passages: Object.fromEntries(passages.map((name) => [name, { statements: [{ play: { lane: "l".repeat(64), pattern: { euclid: [1, 4] } } }] }])),
    arrangement: passages.map((passage) => ({ passage, bars: 1 })),
    grid: { again: "redraw", keep: { ["l".repeat(64)]: passages.map(() => ["1/2", "2/3"]) } },
  }),
};

const pageOf = (spec) => execFileSync(process.env.GROOVESPEC, ["page", "-"], { input: spec, encoding: "utf8" });

/** Opens `html` as a file, alone, and fails on anything it asks for, logs, or gets wrong for some reader. */
async function check(name, html, options, body = async () => {}) {
  const file = join(place, `${name}-${Object.values(options).map((each) => JSON.stringify(each).replace(/\W/g, "")).join("-")}.html`);
  writeFileSync(file, html);
  const address = pathToFileURL(file).href;
  const context = await browser.newContext(options);
  try {
    await context.setOffline(true);
    const page = await context.newPage();
    const wrong = [];
    page.on("pageerror", (error) => wrong.push(String(error)));
    page.on("console", (said) => wrong.push(said.text()));
    page.on("dialog", (dialog) => { wrong.push("a dialog"); return dialog.dismiss(); });
    page.on("request", (request) => request.url() !== address && wrong.push(`a request to ${request.url()}`));
    await page.goto(address);
    const { wide, screen } = await page.evaluate(() => ({ wide: document.documentElement.scrollWidth, screen: document.documentElement.clientWidth }));
    if (wide > screen) wrong.push(`it is ${wide} wide on a screen of ${screen}`);
    await page.evaluate(axe);
    const { violations } = await page.evaluate(() => window.axe.run());
    for (const { id, nodes } of violations) for (const { target, failureSummary } of nodes) wrong.push(`${id}: ${target}: ${failureSummary}`);
    await body(page);
    assert.deepEqual(wrong, [], name);
  } finally {
    await context.close();
  }
}

for (const colorScheme of ["light", "dark"])
  for (const width of [320, 1280])
    test(`a page of a spec stands alone and reads well, ${colorScheme}, ${width} wide`, () =>
      forEach(Object.entries(SPECS), ([name, spec]) =>
        check(name, pageOf(spec), { colorScheme, viewport: { width, height: 800 } }, async (page) => {
          if (name === "markup") assert.equal(await page.title(), markup);
        })));

test("the check of a page finds what it is for", async () => {
  const html = pageOf(SPECS.gathering);
  const wrong = {
    image: ["</header>", '<img alt="" src="https://example.com/x.png"></header>'],
    script: ["</header>", "<script>console.log(1)</script></header>"],
    faint: ["--quiet: #5c564b", "--quiet: #cccccc"],
    wide: ["</header>", '<p style="width: 200vw">x</p></header>'],
  };
  for (const [name, [from, to]] of Object.entries(wrong)) {
    assert.ok(html.includes(from), name);
    await assert.rejects(check(name, html.replace(from, to), { colorScheme: "light" }), assert.AssertionError, name);
  }
});
