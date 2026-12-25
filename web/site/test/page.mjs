// SPDX-License-Identifier: Apache-2.0
// The pages in Chrome: what is read, typed, marked and drawn.
import assert from "node:assert/strict";
import { test } from "node:test";

import {
  CHAPTER, SITE, barsOf, boxOf, drawn, editorOf, example, groovespec, inOrder, onPage, played, rounded, underlined, upToDate, write,
} from "./browser.mjs";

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
