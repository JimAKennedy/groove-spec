// SPDX-License-Identifier: Apache-2.0
// The automatic check for accessibility faults, contrast among them, over every page.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { createRequire } from "node:module";
import { test } from "node:test";

import {
  CHAPTER, CHAPTERS, PAGES, SITE, browser, example, forEach, onPage, openAll, write,
} from "./browser.mjs";

const axe = readFileSync(createRequire(import.meta.url).resolve("axe-core/axe.min.js"), "utf8");

async function assertNoFaults(page, when) {
  await page.evaluate(axe);
  const { violations } = await page.evaluate(() => window.axe.run());
  const said = violations.flatMap(({ id, nodes }) => nodes.map(({ target, failureSummary }) => `${id}: ${target}: ${failureSummary}`));
  assert.deepEqual(said, [], when);
}

for (const colorScheme of ["light", "dark"])
  test(`no fault is found in any page, in ${colorScheme}`, () =>
    forEach(PAGES, (address) => onPage(address, async (page) => {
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
    }, { colorScheme })));

// Starlight draws other keys on the search button for each system, so one machine sees one of them.
for (const [platform, name] of [["MacIntel", "Search ⌘ K"], ["Linux x86_64", "Search Ctrl K"], ["Win32", "Search Ctrl K"]])
  test(`the search button has the name that is drawn on it, on ${platform}`, () =>
    onPage(CHAPTER, async (page) => {
      await page.addInitScript((value) => Object.defineProperty(navigator, "platform", { get: () => value }), platform);
      await page.reload();
      await page.locator("html[data-ready]").waitFor();
      assert.equal(await page.locator("button[data-open-modal]").getAttribute("aria-label"), name);
      await assertNoFaults(page, platform);
    }));

/** The faces that Chrome draws the text of an element with, whatever its style asks for. */
async function facesOf(page, selector) {
  const client = await page.context().newCDPSession(page);
  await client.send("DOM.enable");
  await client.send("CSS.enable");
  const { root } = await client.send("DOM.getDocument");
  const { nodeId } = await client.send("DOM.querySelector", { nodeId: root.nodeId, selector });
  assert.ok(nodeId, selector);
  const { fonts } = await client.send("CSS.getPlatformFontsForNode", { nodeId });
  return [...new Set(fonts.map(({ familyName, isCustomFont }) => `${familyName}${isCustomFont ? "" : ", of this machine"}`))];
}

test("text is in Source Serif, menus and tables in Inter, and specs in JetBrains Mono", async () => {
  const assertFaces = async (page, face, selectors) => {
    for (const selector of selectors) assert.deepEqual((await facesOf(page, selector)).map((each) => each.replace(/ Variable$| (Regular|SemiBold)$/, "")), [face], selector);
  };
  await onPage(CHAPTERS[1].address, async (page) => {
    await page.locator("html[data-ready]").waitFor();
    await page.evaluate(() => document.fonts.ready);
    await assertFaces(page, "Source Serif 4", ["h1", ".sl-markdown-content h2", ".sl-markdown-content > p"]);
    await assertFaces(page, "Inter", [".notice p", "nav.sidebar a", "starlight-toc a", ".header kbd kbd:last-child", ".box .play", ".box label", ".row .name span", ".where", ".ruler .bar", ".about span", ".pagination-links a"]);
    await assertFaces(page, "JetBrains Mono", [".cm-line", ".cm-gutterElement", ".sl-markdown-content > p code"]);
  });
  await onPage(`${SITE}/references.html`, async (page) => {
    await page.evaluate(() => document.fonts.ready);
    await assertFaces(page, "Source Serif 4", [".sl-markdown-content li em"]);
  });
});

test("headings have the sizes of the style guide", async () => {
  for (const [width, wanted] of [[1360, [38, 31, 25]], [390, [31, 25, 20]]])
    await onPage(CHAPTER, async (page) => {
      const sizes = await page.evaluate(() => {
        document.querySelector(".sl-markdown-content").append(Object.assign(document.createElement("h3"), { textContent: "x" }));
        return ["h1", ".sl-markdown-content h2", ".sl-markdown-content h3"].map((each) => parseFloat(getComputedStyle(document.querySelector(each)).fontSize));
      });
      assert.deepEqual(sizes, wanted, `${width} wide`);
    }, { viewport: { width, height: 900 } });
});

test("a page whose fonts do not come can still be read", async () => {
  for (const width of [1360, 360]) {
    const context = await browser.newContext({ viewport: { width, height: 800 } });
    const page = await context.newPage();
    await page.route("**/*.woff2", (route) => route.abort());
    await page.goto(CHAPTER);
    await page.locator("html[data-ready]").waitFor();
    assert.match((await facesOf(page, "h1")).join(), /of this machine/);
    assert.equal(await page.evaluate(() => document.documentElement.scrollWidth), width);
    const cut = await page.evaluate(() => [...document.querySelectorAll("nav.sidebar a, .box button, .notice p, h1, h2")]
      .filter((each) => each.checkVisibility() && each.scrollWidth > each.clientWidth + 1 && getComputedStyle(each).display !== "inline").map((each) => each.textContent));
    assert.deepEqual(cut, []);
    await context.close();
  }
});

test("the strip of the line numbers is as tall as the empty page's editor, and adds nothing to scroll", () =>
  onPage(`${SITE}/workspace.html`, async (page) => {
    await page.locator("html[data-ready]").waitFor();
    const [strip, editor, scrolled] = await page.evaluate(() => {
      const scroller = document.querySelector(".cm-scroller");
      return [document.querySelector(".cm-gutters").offsetHeight, scroller.offsetHeight, scroller.scrollHeight];
    });
    assert.deepEqual([strip, scrolled], [editor, editor]);
  }));

test("the style guide has the value of every colour, in light and in dark", () => {
  const read = (path) => readFileSync(new URL(path, import.meta.url), "utf8");
  const used = [...read("../src/colours.css").matchAll(/--([a-z]+): light-dark\((#[0-9a-f]{6}), (#[0-9a-f]{6})\);/g)].map(([, ...each]) => each);
  const told = [...read("../../../docs/site-style.md").matchAll(/^\| `([a-z]+)` \|.*\| `(#[0-9a-f]{6})` \| `(#[0-9a-f]{6})` \|$/gm)].map(([, ...each]) => each);
  assert.ok(used.length > 8);
  assert.deepEqual(told, used);
});
