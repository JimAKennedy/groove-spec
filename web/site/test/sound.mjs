// SPDX-License-Identifier: Apache-2.0
// What is heard, in Chrome: every sound that a page starts is written down, and compared
// with the library. In a file of its own, so that it runs beside page.mjs.
import assert from "node:assert/strict";
import { test } from "node:test";

import {
  CHAPTER, barsOf, boxOf, editorOf, example, groovespec, onPage, write,
} from "./browser.mjs";

const soundsOf = (page) =>
  page.evaluate(() => window.sounds.map(({ lane, when, asked }) => ({ lane, when, asked })));
const soundsUntil = (page, count) => page.waitForFunction((n) => window.sounds.length >= n, count);
/** That `sounds` are what the library plays from `place`, at `bpm`, and none too late. */
function assertPlayed(sounds, piece, place, bpm) {
  const expected = piece.hitsBetween(place, piece.length ?? place + 400).slice(0, sounds.length);
  const origin = sounds[0].when - ((expected[0].at - place) * 240) / bpm;
  assert.equal(expected.length, sounds.length);
  sounds.forEach(({ lane, when, asked }, i) => {
    assert.equal(lane, expected[i].lane, `sound ${i}`);
    assert.ok(Math.abs(when - (origin + ((expected[i].at - place) * 240) / bpm)) < 0.001, `sound ${i}, at ${when}`);
    assert.ok(when >= asked, `sound ${i} was ${asked - when} s late`);
  });
}

test("a piece is heard as the library plays it, from any bar", () =>
  onPage(CHAPTER, async (page) => {
    const box = boxOf(page, "one-kick");
    const text = example("pieces/polymetric");
    await write(page, box, text);
    await box.getByLabel("Tempo").fill("300");
    await box.getByLabel("Go to").fill("30");
    await box.getByLabel("Go to").press("Enter");
    await box.getByRole("button", { name: "Play" }).click();
    await soundsUntil(page, 60);
    // The grid has the bar that sounds.
    await box.locator(".cursor:not([hidden])").waitFor();
    await page.waitForFunction(() => Number(document.querySelector(".rows .ruler .bar").textContent) > 30);
    await box.getByRole("button", { name: "Stop" }).click();
    const piece = groovespec.perform(text);
    const sounds = await soundsOf(page);
    assertPlayed(sounds, piece, barsOf(piece)[29], 300);
    assert.equal(await box.getByLabel("Go to").inputValue(), "30"); // back where it began
    await page.waitForTimeout(200);
    assert.equal((await soundsOf(page)).length, sounds.length);
  }));

test("the tempo changes while it plays, and no hit is lost", () =>
  onPage(CHAPTER, async (page) => {
    const box = boxOf(page, "one-kick");
    await box.getByLabel("Tempo").fill("240");
    await box.getByRole("button", { name: "Play" }).click();
    await soundsUntil(page, 4);
    await box.getByLabel("Tempo").fill("300");
    await box.getByLabel("Tempo").press("Enter");
    const before = (await soundsOf(page)).length;
    await soundsUntil(page, before + 5);
    const gaps = (await soundsOf(page)).map(({ when }) => when).map((when, i, all) => when - all[i - 1]).slice(1);
    const near = (a, b) => Math.abs(a - b) < 0.001;
    const turn = gaps.findIndex((gap) => !near(gap, 0.25)); // the one that has both tempos
    assert.ok(turn >= 1 && gaps[turn] >= 0.199 && gaps[turn] <= 0.251, String(gaps));
    assert.ok(gaps.slice(turn + 1).length >= 2 && gaps.slice(turn + 1).every((gap) => near(gap, 0.2)), String(gaps));
    await box.getByLabel("Tempo").fill("9999");
    await box.getByLabel("Tempo").press("Enter");
    assert.equal(await box.getByLabel("Tempo").inputValue(), "300");
  }));

test("a lane is muted, and an edit is heard, while it plays", () =>
  onPage(CHAPTER, async (page) => {
    const box = boxOf(page, "kick-and-hat");
    await box.getByRole("button", { name: "Play" }).click();
    await soundsUntil(page, 4);
    // Each time that a busy machine held the page up, on the clock of the audio. The player sends
    // sounds out 0.15 s ahead, and leaves a gap when it is held up for longer.
    await page.evaluate(() => {
      const audio = window.sounds[0].node.context;
      window.pauses = [];
      let last = audio.currentTime;
      setInterval(() => {
        const now = audio.currentTime;
        if (now - last > 0.1) window.pauses.push({ end: now, long: now - last });
        last = now;
      }, 10);
    });
    const gainOf = (lane) => page.evaluate((name) => {
      const { node } = window.sounds.findLast((sound) => sound.lane === name);
      return node.to.to.gain.value;
    }, lane);
    await box.getByRole("button", { name: "Mute hat" }).click();
    assert.deepEqual([await gainOf("hat"), await gainOf("kick")], [0, 1]);
    await box.getByRole("button", { name: "Mute hat" }).click();
    assert.equal(await gainOf("hat"), 1);

    const text = await editorOf(box).innerText();
    await write(page, box, text.replaceAll('"hat"', '"clap"'));
    await page.waitForFunction(() => window.sounds.at(-1).lane === "clap" || window.sounds.at(-2).lane === "clap");
    const count = (await soundsOf(page)).length;
    await write(page, box, "{"); // refused, so the last one that was right goes on
    await soundsUntil(page, count + 4);
    const whens = (await soundsOf(page)).filter(({ lane }) => lane !== "kick").map(({ when }) => Math.round(when * 1000));
    const pauses = (await page.evaluate(() => window.pauses)).map(({ end, long }) => ({ end: end * 1000, long: long * 1000 }));
    // The eighths, of the hat and then the clap, have not lost a beat, and a kick at the same
    // time does not stand in for one: every quarter of a second there is one. Only a
    // pause that ended between two of them may put them further apart, and by no more than it lasted.
    for (let i = 0; i < whens.length - 1; i++) {
      const held = pauses.filter(({ end }) => end > whens[i] && end < whens[i + 1]).reduce((sum, { long }) => sum + long, 0);
      assert.ok(whens[i + 1] - whens[i] <= 251 + held, `${whens}; held up: ${JSON.stringify(pauses)}`);
    }
  }));

test("one box plays at a time, and a piece stops at its end", () =>
  onPage(CHAPTER, async (page) => {
    const first = boxOf(page, "one-kick");
    const second = boxOf(page, "three-in-eight");
    await first.getByRole("button", { name: "Play" }).click();
    await second.getByRole("button", { name: "Play" }).click();
    assert.ok(await first.getByRole("button", { name: "Play" }).isVisible());
    assert.ok(await second.getByRole("button", { name: "Stop" }).isVisible());

    await second.getByRole("button", { name: "Stop" }).click();
    const text = example("specs/toms-build");
    const piece = groovespec.perform(text);
    await write(page, first, text);
    await first.getByLabel("Tempo").fill("300");
    await first.getByLabel("Go to").fill("11");
    await first.getByLabel("Go to").press("Enter");
    await page.evaluate(() => (window.sounds.length = 0));
    await first.getByRole("button", { name: "Play" }).click();
    await first.getByRole("button", { name: "Play" }).waitFor(); // it stopped by itself
    const sounds = await soundsOf(page);
    assertPlayed(sounds, piece, 10, 300);
    assert.equal(sounds.length, piece.hitsBetween(10, 12).length);
  }));

test("the first hits are not late, however long the drums take to make", () =>
  onPage(CHAPTER, async (page) => {
    // The audio clock runs once something has played. Until then nothing can be late.
    const box = boxOf(page, "one-kick");
    await box.getByRole("button", { name: "Play" }).click();
    await page.waitForFunction(() => window.sounds.at(-1)?.node.context.currentTime > 0.1);
    await box.getByRole("button", { name: "Stop" }).click();
    // The same on every machine. To slow the browser down would multiply how slow the machine is.
    await page.evaluate(() => {
      const { createBuffer } = BaseAudioContext.prototype;
      BaseAudioContext.prototype.createBuffer = function (...all) {
        window.made = (window.made ?? 0) + 1;
        for (const until = performance.now() + 100; performance.now() < until;);
        return createBuffer.apply(this, all);
      };
      window.sounds.length = 0;
    });
    const text = example("pieces/polymetric");
    await write(page, box, text);
    await box.getByLabel("Go to").fill("33"); // where most of its drums come in together
    await box.getByLabel("Go to").press("Enter");
    await box.getByRole("button", { name: "Play" }).click();
    await soundsUntil(page, 5);
    assert.ok((await page.evaluate(() => window.made)) >= 4);
    const piece = groovespec.perform(text);
    assertPlayed((await soundsOf(page)).slice(0, 5), piece, barsOf(piece)[32], 120);
  }));

test("reset puts the whole box back as it opened", () =>
  onPage(CHAPTER, async (page) => {
    const box = boxOf(page, "twice-the-hats", "exercise");
    const button = (name) => box.getByRole("button", { name, exact: true });
    const state = async () => ({
      text: await editorOf(box).innerText(),
      tempo: await box.getByLabel("Tempo").inputValue(),
      bar: await box.getByLabel("Go to").inputValue(),
      muted: await box.locator('.mute[aria-pressed="true"], .row.muted').count(),
      playing: await button("Stop").count(),
      verdict: await box.locator(".verdict").innerText(),
    });
    const opened = await state();
    // With the text as it was, which is when nothing used to happen.
    await box.getByLabel("Tempo").fill("200");
    await button("Mute hat").click();
    await box.getByLabel("Go to").fill("9");
    await box.getByLabel("Go to").press("Enter");
    await button("Check").click();
    await button("Play").click();
    await soundsUntil(page, 2);
    await button("Reset").click();
    assert.deepEqual(await state(), opened);
    // And with another text, and then heard again: the hat is not still muted.
    await write(page, box, opened.text.replaceAll("[4, 16]", "[3, 16]"));
    await button("Mute hat").click();
    await button("Reset").click();
    assert.deepEqual(await state(), opened);
    await page.evaluate(() => (window.sounds.length = 0));
    await button("Play").click();
    await soundsUntil(page, 4);
    const gains = await page.evaluate(() => window.sounds.map(({ node }) => node.to.to.gain.value));
    assert.ok(gains.every((gain) => gain === 1), String(gains));
  }));
