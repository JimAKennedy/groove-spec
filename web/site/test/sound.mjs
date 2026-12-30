// SPDX-License-Identifier: Apache-2.0
// What is heard, in Chrome: every sound that a page starts is written down, and compared
// with the library. In a file of its own, so that it runs beside page.mjs.
import assert from "node:assert/strict";
import { test } from "node:test";

import {
  CHAPTER, barsOf, boxOf, editorOf, example, groovespec, onPage, pausesOf, write,
} from "./browser.mjs";

const soundsOf = (page) =>
  page.evaluate(() => window.sounds.map(({ lane, when, asked }) => ({ lane, when, asked })));
const soundsUntil = (page, count) => page.waitForFunction((n) => window.sounds.length >= n, count);
/**
 * That `sounds` are what the library plays from `place`, at `bpm`, and none too late. All that follow a gap may be later,
 * by no more than the page was held up in it.
 */
function assertPlayed(sounds, heldUp, piece, place, bpm) {
  const expected = piece.hitsBetween(place, piece.length ?? place + 400).slice(0, sounds.length);
  assert.equal(expected.length, sounds.length);
  let origin = sounds[0].when - ((expected[0].at - place) * 240) / bpm;
  sounds.forEach(({ lane, when, asked }, i) => {
    assert.equal(lane, expected[i].lane, `sound ${i}`);
    const late = when - (origin + ((expected[i].at - place) * 240) / bpm);
    if (Math.abs(late) >= 0.001) {
      const most = i > 0 ? heldUp(sounds[i - 1].when * 1000, when * 1000) / 1000 : 0;
      assert.ok(late > 0 && late <= most, `sound ${i}, at ${when}, is ${late} s late; ${heldUp}`);
      origin += late;
    }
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
    assertPlayed(sounds, await pausesOf(page), piece, barsOf(piece)[29], 300);
    assert.equal(await box.getByLabel("Go to").inputValue(), "30"); // back where it began
    await page.waitForTimeout(200);
    assert.equal((await soundsOf(page)).length, sounds.length);
  }));

test("a page that is held up leaves a gap and loses no hit, and nothing else may be late", () =>
  onPage(CHAPTER, async (page) => {
    const box = boxOf(page, "one-kick");
    const text = example("pieces/polymetric");
    await write(page, box, text);
    await box.getByLabel("Tempo").fill("300");
    await box.getByRole("button", { name: "Play" }).click();
    await soundsUntil(page, 6);
    await page.evaluate(() => {
      for (const until = performance.now() + 400; performance.now() < until;);
    });
    await soundsUntil(page, (await soundsOf(page)).length + 12);
    const sounds = await soundsOf(page);
    const heldUp = await pausesOf(page);
    await box.getByRole("button", { name: "Stop" }).click();
    const piece = groovespec.perform(text);
    const played = (all, pauses = heldUp) => () => assertPlayed(all, pauses, piece, 0, 300);
    played(sounds)();
    assert.throws(played(sounds, () => 0), /s late/); // there was a gap
    const last = sounds.length - 1;
    const moved = (i, by) => sounds.map((sound, n) => (n >= i ? { ...sound, when: sound.when + by } : sound));
    assert.throws(played(moved(last, 0.005)), /s late/);
    assert.throws(played(moved(last, -0.005)), /s late/);
    assert.throws(played(sounds.toSpliced(last - 4, 1)));
    // The gap itself, longer than the page was held up.
    const gap = sounds.findIndex(({ when }, i) => i > 0 && heldUp(sounds[i - 1].when * 1000, when * 1000) > 0);
    assert.throws(played(moved(gap, 0.2)), /s late/);
  }));

test("each voice has a sound, and a tuned drum the speed of its step", () =>
  onPage(CHAPTER, async (page) => {
    const box = boxOf(page, "one-kick");
    /** What it plays: each hit with a number for the sample it starts, and its speed. */
    const heard = async (text, count) => {
      await write(page, box, text);
      await page.evaluate(() => (window.sounds.length = 0));
      await box.getByRole("button", { name: "Play" }).click();
      await soundsUntil(page, count);
      const sounds = (await soundsOf(page)).slice(0, count);
      const samples = await page.evaluate((n) => {
        const made = [];
        return window.sounds.slice(0, n).map(({ node }) => {
          if (!made.includes(node.buffer)) made.push(node.buffer);
          return [made.indexOf(node.buffer), node.playbackRate.value];
        });
      }, count);
      await box.getByRole("button", { name: "Stop" }).click();
      const piece = groovespec.perform(text);
      assertPlayed(sounds, await pausesOf(page), piece, 0, 300);
      return { hits: piece.hitsBetween(0, 8).slice(0, count), samples };
    };
    await box.getByLabel("Tempo").fill("300");

    const voiced = await heard(example("specs/voices"), 26);
    const byVoice = new Map(voiced.hits.map(({ lane, voice }, i) => [`${lane}.${voice}`, voiced.samples[i][0]]));
    assert.deepEqual([...byVoice.keys()].sort(), ["hat.closed", "hat.open", "toms.high", "toms.low"]);
    assert.equal(new Set(byVoice.values()).size, 4);
    voiced.hits.forEach(({ lane, voice }, i) => assert.equal(voiced.samples[i][0], byVoice.get(`${lane}.${voice}`)));

    const tuned = await heard(example("specs/tuned"), 10);
    tuned.hits.forEach(({ step }, i) => assert.ok(Math.abs(tuned.samples[i][1] - 2 ** (step / 12)) < 1e-6, `hit ${i}`));
    assert.ok(new Set(tuned.hits.map(({ step }) => step)).size > 2);
  }));

test("a note has its pitch, and lasts for its length or until the next of its lane", () =>
  onPage(CHAPTER, async (page) => {
    const box = boxOf(page, "one-kick");
    await box.getByLabel("Tempo").fill("300");
    const text = example("pieces/two-fields");
    await write(page, box, text);
    await box.getByRole("button", { name: "Play" }).click();
    await soundsUntil(page, 60);
    const notes = await page.evaluate(() => window.sounds.map(({ lane, when, node }) =>
      ({ lane, when, ends: node.ends, speed: node.playbackRate.value, loud: node.to.gain.value })));
    await box.getByRole("button", { name: "Stop" }).click();
    const piece = groovespec.perform(text);
    const hits = piece.hitsBetween(0, 8);
    const heldUp = await pausesOf(page);
    assertPlayed((await soundsOf(page)).slice(0, notes.length), heldUp, piece, 0, 300);
    const cello = notes.map((note, i) => ({ ...note, ...hits[i] })).filter(({ lane }) => lane === "cello");
    assert.ok(cello.length > 8);
    cello.slice(0, -1).forEach(({ when, ends, speed, step, length, at }, i) => {
      const lasts = (Math.min(length, cello[i + 1].at - at) * 240) / 300;
      const most = lasts + 0.1 + heldUp(when * 1000, cello[i + 1].when * 1000) / 1000;
      assert.ok(ends - when > lasts && ends - when < most, `note ${i} lasts ${ends - when}, not ${lasts}`);
      assert.ok(Math.abs(speed / cello[0].speed - 2 ** ((step - cello[0].step) / 24)) < 1e-5, `note ${i}`);
    });
    // Its marks are heard: of two notes, the one marked louder is.
    const loud = (mark) => cello.find(({ dynamic, level }) => dynamic === mark && level === 0).loud;
    assert.ok(loud("p") < loud("mf") && loud("mf") < loud("f"));
    // A drum with no lengths rings as its own sound decides.
    assert.ok(notes.filter(({ lane }) => lane === "kick").every(({ ends }) => ends === undefined));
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
    const whens = (await soundsOf(page)).map(({ when }) => when * 1000);
    const heldUp = await pausesOf(page);
    // Every gap is that of its tempo, or longer by no more than the page was held up in it.
    const fits = (i, shortest, longest = shortest) => {
      const gap = whens[i + 1] - whens[i];
      return gap >= shortest - 1 && gap <= longest + 1 + heldUp(whens[i], whens[i + 1]);
    };
    const said = `${whens}; ${heldUp}`;
    let turn = 0; // the gap that has both tempos
    while (turn < whens.length - 1 && whens[turn + 1] - whens[turn] >= 249) assert.ok(fits(turn++, 250), said);
    assert.ok(turn >= 1 && fits(turn, 200, 250), said);
    assert.ok(whens.length - turn >= 4, said);
    for (let i = turn + 1; i < whens.length - 1; i++) assert.ok(fits(i, 200), said);
    await box.getByLabel("Tempo").fill("9999");
    await box.getByLabel("Tempo").press("Enter");
    assert.equal(await box.getByLabel("Tempo").inputValue(), "300");
  }));

test("a lane is muted, and an edit is heard, while it plays", () =>
  onPage(CHAPTER, async (page) => {
    const box = boxOf(page, "kick-and-hat");
    await box.getByRole("button", { name: "Play" }).click();
    await soundsUntil(page, 4);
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
    const heldUp = await pausesOf(page);
    // The eighths, of the hat and then the clap, have not lost a beat, and a kick at the same
    // time does not stand in for one: every quarter of a second there is one.
    for (let i = 0; i < whens.length - 1; i++)
      assert.ok(whens[i + 1] - whens[i] <= 251 + heldUp(whens[i], whens[i + 1]), `${whens}; ${heldUp}`);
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
    assertPlayed(sounds, await pausesOf(page), piece, 10, 300);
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
    assertPlayed((await soundsOf(page)).slice(0, 5), await pausesOf(page), piece, barsOf(piece)[32], 120);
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
