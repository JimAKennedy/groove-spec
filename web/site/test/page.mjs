// SPDX-License-Identifier: Apache-2.0
// The site in the Chrome that is installed. tools/check_guide.py runs it, and sets SITE to
// the address it is served from and GROOVESPEC_MODULE to the module.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { after, test } from "node:test";
import { pathToFileURL } from "node:url";
import { chromium } from "playwright-core";

const { load } = await import(pathToFileURL(process.env.GROOVESPEC_MODULE));
const groovespec = await load();
const example = (path) => readFileSync(new URL(`../../../examples/${path}.json`, import.meta.url), "utf8");
const SITE = process.env.SITE;
const CHAPTER = `${SITE}/01-a-first-rhythm.html`;
const browser = await chromium.launch(
  process.env.CHROME ? { executablePath: process.env.CHROME } : { channel: "chrome" },
);
after(() => browser.close());

/** Runs `body` with a page at `address`, and fails on any error or request that leaves the site. */
export async function onPage(address, body, options = {}) {
  const context = await browser.newContext(options);
  const page = await context.newPage();
  const wrong = [];
  page.on("pageerror", (error) => wrong.push(String(error)));
  page.on("console", (said) => said.type() === "error" && wrong.push(said.text()));
  page.on("request", (request) => {
    if (!/^(data|blob):/.test(request.url()) && !request.url().startsWith(SITE))
      wrong.push(`a request to ${request.url()}`);
  });
  page.on("response", (response) => response.status() >= 400 && wrong.push(`${response.status()} ${response.url()}`));
  try {
    await page.goto(address);
    await body(page, context);
    assert.deepEqual(wrong, []);
  } finally {
    await context.close();
  }
}

test("a chapter can be read without JavaScript", () =>
  onPage(CHAPTER, async (page) => {
    assert.equal(await page.locator("h1").innerText(), "A first rhythm");
    assert.match(await page.locator('[data-name="one-kick"]').innerText(), /"euclid": \[4, 16\]/);
    await page.getByText("Hint").click();
    assert.ok(await page.getByText("how many hits there are").isVisible());
  }, { javaScriptEnabled: false }));

test("the pages lead to each other", () =>
  onPage(`${SITE}/`, async (page) => {
    await page.locator("main").getByRole("link", { name: "A first rhythm" }).click();
    assert.equal(await page.title(), "A first rhythm - Groove spec");
    await page.getByRole("link", { name: "Empty page" }).click();
    assert.equal(await page.locator("h1").innerText(), "Your own spec");
    const notices = await (await page.request.get(`${SITE}/notices.txt`)).text();
    assert.match(notices, /@codemirror\/view .*\(MIT\)\n\nMIT License/);
  }));

const boxOf = (page, name, kind) =>
  page.locator(`.spec.open[data-name="${name}"]${kind ? `[data-kind="${kind}"]` : ""}`);
const editorOf = (box) => box.locator(".cm-content");
async function write(page, box, text) {
  await editorOf(box).focus();
  await page.keyboard.press("ControlOrMeta+a");
  await page.keyboard.insertText(text);
  await upToDate(box);
}
const upToDate = (box) => box.locator('.box[aria-busy="false"]').waitFor();
const underlined = async (box) => (await box.locator(".cm-lintRange-error").allInnerTexts()).join("");

/** What the grid shows, as [lane, where in its bar, level], a list for each bar shown. */
const drawn = (box) =>
  box.locator(".rows").evaluate((rows) => {
    const bars = [];
    for (const row of rows.querySelectorAll(".row"))
      row.querySelectorAll(".bar").forEach((bar, i) => {
        bars[i] ??= [];
        for (const hit of bar.querySelectorAll(".hit"))
          bars[i].push([row.dataset.lane, parseFloat(hit.style.left), Number(hit.dataset.level)]);
      });
    return bars;
  });
const inOrder = (hits) => hits.map((hit) => JSON.stringify(hit)).sort();
/** The same from the library, for a stretch from `start` to `end`. */
const played = (piece, start, end) =>
  piece.hitsBetween(start, end).map(({ lane, at, level }) =>
    [lane, parseFloat((((at - start) / (end - start)) * 100).toPrecision(6)), Math.min(level, 3)]);
const rounded = (hits) => hits.map(([lane, at, level]) => [lane, parseFloat(at.toPrecision(6)), level]);

test("a mistake is marked at its place as it is typed, and cleared when it is put right", () =>
  onPage(CHAPTER, async (page) => {
    const box = boxOf(page, "one-kick");
    const text = await editorOf(box).innerText();
    assert.equal(await box.locator(".refusals li").count(), 0);
    await write(page, box, text.replace("[4, 16]", "[17, 16]"));
    const refusal = box.locator(".refusals button");
    await refusal.waitFor();
    const [{ line, column, reason }] = groovespec.perform(text.replace("[4, 16]", "[17, 16]")).refused;
    assert.equal(await refusal.innerText(), `Line ${line}, column ${column}: ${reason}`);
    assert.equal(await underlined(box), '{"euclid": [17, 16]}');
    assert.match(await box.locator(".where").innerText(), /^Not up to date/);
    assert.equal((await drawn(box))[0].length, 4); // as it was

    await refusal.click();
    await page.keyboard.press("Delete"); // where it went to: the brace is gone
    await upToDate(box);
    assert.notEqual(await box.locator(".refusals button").first().innerText(), `Line ${line}, column ${column}: ${reason}`);
    await write(page, box, text.replace("[4, 16]", "[7, 16]"));
    assert.equal(await box.locator(".refusals li").count(), 0);
    assert.equal(await underlined(box), "");
    assert.equal((await drawn(box))[0].length, 7);

    await box.getByRole("button", { name: "Reset" }).click();
    assert.equal(await editorOf(box).innerText(), text);
    assert.equal((await drawn(box))[0].length, 4);
  }));

test("an example that is refused on purpose says why, and has no grid", () =>
  onPage(CHAPTER, async (page) => {
    const box = boxOf(page, "too-many");
    assert.match(await box.locator(".refusals").innerText(), /^Line 4, column \d+: euclid: more hits than steps$/);
    assert.ok(!(await box.locator(".grid").isVisible()));
  }));

test("the grid shows what the library says, in every bar", () =>
  onPage(CHAPTER, async (page) => {
    const box = boxOf(page, "one-kick");
    for (const name of ["pieces/phasing", "pieces/club", "pieces/polymetric", "specs/toms-build"]) {
      const text = example(name);
      const piece = groovespec.perform(text);
      await write(page, box, text);
      await box.getByLabel("Go to").fill("1");
      await box.getByLabel("Go to").press("Enter");
      let marks = 0;
      let from = 0;
      for (;;) {
        // The bars that the page shows follow each other, so the library is asked for each.
        const bars = await box.locator(".rows").evaluate((rows) => rows.querySelectorAll(".ruler .bar").length);
        const shown = await drawn(box);
        assert.equal(shown.length, bars);
        for (const bar of shown) {
          const end = barsOf(piece)[from + 1];
          const start = barsOf(piece)[from++];
          assert.deepEqual(inOrder(rounded(bar)), inOrder(played(piece, start, end)), `${name}, bar ${from}`);
          marks += bar.length;
        }
        const later = box.getByRole("button", { name: "Later" });
        if (await later.isDisabled()) break;
        await later.click();
      }
      assert.equal(from, barsOf(piece).length - 1);
      assert.equal(marks, piece.hitsBetween(0, piece.length).length);
    }
  }));

/** Where each bar starts, and the end; worked out from the performance and not by the page's code. */
function barsOf({ performance, length }) {
  const number = (fraction) => fraction.split("/").reduce((a, b) => a / b);
  const starts = performance.arrangement.flatMap(({ passage, start, length: long }) => {
    const { pulse, bar } = performance.passages[passage].meter;
    const one = number(pulse) * bar;
    return Array.from({ length: Math.ceil(number(long) / one) }, (_, i) => number(start) + i * one);
  });
  return [...starts, length];
}

test("whatever is typed, the page goes on working", () =>
  onPage(CHAPTER, async (page) => {
    const box = boxOf(page, "one-kick");
    for (const text of ["", "{", "[[[[", "\u{1D11E}", '{"schemaVersion": 1, "ensemble": {"lanes": {}}, "statements": []}',
      '{"schemaVersion": 1,\n"ensemble": {"lanes": {"kick": {"pulse": "1/1048576"}}},\n"statements": [{"play": {"lane": "kick", "pattern": {"euclid": [1, 1]}}}]}']) {
      await write(page, box, text);
    }
    assert.match(await box.locator(".rows").innerText(), /too many pulses here to draw/);
    await box.getByRole("button", { name: "Reset" }).click();
    assert.equal((await drawn(box))[0].length, 4);
  }));

test("the line numbers stand beside their lines, in a box further down too", () =>
  onPage(CHAPTER, async (page) => {
    const box = boxOf(page, "twice-the-hats", "exercise");
    await box.scrollIntoViewIfNeeded();
    const tops = () => box.evaluate((element) => {
      const top = (each) => Math.round(each.getBoundingClientRect().top);
      const numbers = [...element.querySelectorAll(".cm-lineNumbers .cm-gutterElement")];
      return [numbers.filter((n) => n.offsetHeight > 0).map(top), [...element.querySelectorAll(".cm-line")].map(top)];
    });
    await page.waitForFunction((at) => performance.now() > at, await page.evaluate(() => performance.now() + 200));
    const [numbers, lines] = await tops();
    assert.equal(lines.length, 7);
    assert.deepEqual(numbers, lines);
  }));
