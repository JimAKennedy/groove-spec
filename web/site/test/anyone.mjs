// SPDX-License-Identifier: Apache-2.0
// That anyone can use the pages: by keyboard, on a phone, without colour, without motion.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { createRequire } from "node:module";
import { test } from "node:test";

import { CHAPTER, CHAPTERS, SITE, boxOf, editorOf, example, onPage, upToDate, write } from "./browser.mjs";

const axe = readFileSync(createRequire(import.meta.url).resolve("axe-core/axe.min.js"), "utf8");
const PAGES = [`${SITE}/`, ...CHAPTERS.map(({ address }) => address), `${SITE}/workspace.html`];
const openAll = (page) =>
  page.evaluate(() => document.querySelectorAll("details").forEach((each) => (each.open = true)));

async function assertNoFaults(page, when) {
  await page.evaluate(axe);
  const { violations } = await page.evaluate(() => window.axe.run());
  const said = violations.flatMap(({ id, nodes }) => nodes.map(({ target, failureSummary }) => `${id}: ${target}: ${failureSummary}`));
  assert.deepEqual(said, [], when);
}

for (const colorScheme of ["light", "dark"])
  test(`no fault is found in any page, in ${colorScheme}`, () =>
    Promise.all(PAGES.map((address) => onPage(address, async (page) => {
      await page.locator("html[data-ready]").waitFor();
      await openAll(page);
      await assertNoFaults(page, address);
      const box = page.locator(".box").first();
      if ((await box.count()) === 0) return;
      // The same with a piece on the grid, playing, a lane muted, and then a mistake.
      const place = box.locator("..");
      await write(page, place, example("pieces/polymetric"));
      await box.getByRole("button", { name: "Mute kick" }).click();
      await box.getByRole("button", { name: "Play" }).click();
      await assertNoFaults(page, `${address}, playing`);
      await box.getByRole("button", { name: "Stop" }).click();
      await write(page, place, "[");
      await assertNoFaults(page, `${address}, with a mistake`);
      if (address !== CHAPTER) return;
      await page.getByRole("button", { name: "Check" }).click();
      await assertNoFaults(page, `${address}, checked`);
    }, { colorScheme }))));

test("chapter 1 is worked through with the keyboard alone", () =>
  onPage(`${SITE}/`, async (page) => {
    const focused = () => page.evaluate(() => {
      const { activeElement: at } = document;
      const box = at.closest(".spec")?.dataset;
      const { outlineStyle } = getComputedStyle(at.closest(".cm-editor") ?? at);
      const { top, bottom } = at.getBoundingClientRect();
      return {
        what: at.matches(".cm-content") ? "editor" : (at.getAttribute("aria-label") ?? at.labels?.[0]?.textContent ?? at.textContent).trim(),
        where: box ? `${box.name} ${box.kind}` : "",
        seen: outlineStyle !== "none" && bottom > 0 && top < innerHeight,
      };
    });
    const tabTo = async (what, where = "") => {
      for (let i = 0; i < 80; i++) {
        await page.keyboard.press("Tab");
        const at = await focused();
        assert.ok(at.seen, `where the keyboard is cannot be seen: ${JSON.stringify(at)}`);
        if (at.what === what && at.where === where) return;
      }
      assert.fail(`Tab does not lead to ${what} in ${where}`);
    };
    await tabTo("A first rhythm");
    await page.keyboard.press("Enter");
    await page.locator("html[data-ready]").waitFor();

    await tabTo("Play", "one-kick live");
    await page.keyboard.press("Space");
    await page.waitForFunction(() => window.sounds.length > 2);
    await page.keyboard.press("Space");
    assert.equal(await page.locator(".cursor:not([hidden])").count(), 0);

    await tabTo("editor", "too-many refused");
    await tabTo("Line 4, column 41: euclid: more hits than steps", "too-many refused");
    await page.keyboard.press("Enter"); // to the mistake, before its brace
    for (let i = 0; i < '{"euclid": ['.length; i++) await page.keyboard.press("ArrowRight");
    await page.keyboard.press("Delete"); // 17 becomes 7
    await upToDate(boxOf(page, "too-many"));
    assert.equal(await boxOf(page, "too-many").locator(".row .hit").count(), 7 * await boxOf(page, "too-many").locator(".ruler .bar").count());

    await tabTo("editor", "twice-the-hats exercise");
    const last = process.platform === "darwin" ? "Meta+ArrowDown" : "Control+End";
    await page.keyboard.press(last);
    for (let i = 0; i < ", 16]}}}]}".length; i++) await page.keyboard.press("ArrowLeft");
    await page.keyboard.press("Backspace");
    await page.keyboard.type("8");
    await tabTo("Check", "twice-the-hats exercise");
    await page.keyboard.press("Enter");
    assert.equal(await page.locator(".verdict").innerText(), "Right. It sounds just like the answer.");
    await tabTo("Hint");
    await page.keyboard.press("Enter");
    assert.ok(await page.getByText("how many hits there are").isVisible());
  }));

test("nothing but the editor is wider than a phone", () =>
  Promise.all(PAGES.map((address) => onPage(address, async (page) => {
    await page.locator("html[data-ready]").waitFor();
    await openAll(page);
    if ((await page.locator(".box").count()) > 0) {
      const place = page.locator(".box").first().locator("..");
      await write(page, place, example("pieces/polymetric"));
      const shown = await place.locator(".ruler .bar").count();
      assert.ok(shown >= 1 && shown <= 2, `${shown} bars`);
    }
    assert.equal(await page.evaluate(() => document.documentElement.scrollWidth), 360, address);
    const cut = await page.evaluate(() =>
      [...document.querySelectorAll("main button, main input:not([hidden]), main p, main h1, main h2")]
        .filter((each) => !each.closest(".cm-editor") && each.getBoundingClientRect().right > 360.5)
        .map((each) => each.textContent));
    assert.deepEqual(cut, []);
  }, { viewport: { width: 360, height: 740 }, hasTouch: true, isMobile: true }))));

test("an accent, a rest and a muted lane are told by their shape", () =>
  onPage(CHAPTER, async (page) => {
    const place = boxOf(page, "one-kick");
    await write(page, place, example("pieces/polymetric"));
    const look = (selector) => place.locator(selector).first().evaluate((each) => {
      const { height } = each.getBoundingClientRect();
      return { height, filled: getComputedStyle(each).backgroundColor !== "rgba(0, 0, 0, 0)" };
    });
    const heights = [];
    await place.getByLabel("Go to").fill("33");
    await place.getByLabel("Go to").press("Enter");
    for (const each of ['.hit[data-level="1"]', '.hit[data-level="0"]', ".rest"]) heights.push((await look(each)).height);
    assert.ok(heights[0] > 1.5 * heights[1] && heights[1] > 1.5 * heights[2], String(heights));
    const hit = '.row[data-lane="kick"] .hit';
    assert.ok((await look(hit)).filled);
    await place.getByRole("button", { name: "Mute kick" }).click();
    assert.ok(!(await look(hit)).filled);
    assert.match(await place.locator('.row[data-lane="kick"] .unseen').textContent(), /^kick\. 33: pulses .* with accents on /);
  }));

test("nothing glides when less motion is asked for", () =>
  onPage(CHAPTER, async (page) => {
    const place = boxOf(page, "one-kick");
    await place.getByRole("button", { name: "Play" }).click();
    await place.locator(".cursor:not([hidden])").waitFor();
    const lefts = await page.evaluate(async () => {
      const seen = new Set();
      for (let i = 0; i < 40; i++) {
        await new Promise(requestAnimationFrame);
        seen.add(document.querySelector(".cursor:not([hidden])").style.left);
      }
      return [...seen];
    });
    assert.deepEqual(lefts, ["0%"]);
    assert.ok(await editorOf(place).isVisible());
  }, { reducedMotion: "reduce" }));
