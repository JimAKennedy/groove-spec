// SPDX-License-Identifier: Apache-2.0
// The automatic check for accessibility faults, contrast among them, over every page.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { createRequire } from "node:module";
import { test } from "node:test";

import {
  CHAPTER, PAGES, example, forEach, onPage, openAll, write,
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
