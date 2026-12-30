// SPDX-License-Identifier: Apache-2.0
// What the tests in Chrome share: the one that is installed, and ways to work a live spec.
// tools/check_guide.py sets SITE to the address of the site, SITE_FOLDER to where its files are,
// and GROOVESPEC_MODULE to the module.
import assert from "node:assert/strict";
import { readFileSync, readdirSync } from "node:fs";
import { after } from "node:test";
import { pathToFileURL } from "node:url";
import { chromium } from "playwright-core";

import { chapterOf } from "../chapters.mjs";

const { load } = await import(pathToFileURL(process.env.GROOVESPEC_MODULE));
export const groovespec = await load();
export const example = (path) => readFileSync(new URL(`../../../examples/${path}.json`, import.meta.url), "utf8");
export const SITE = process.env.SITE;
const GUIDE = new URL("../../../docs/guide/", import.meta.url);
/** Every chapter: { address, title, specs }. */
export const CHAPTERS = readdirSync(GUIDE).filter((name) => name.endsWith(".md")).sort().map((name) => ({
  address: `${SITE}/${name.replace(".md", ".html")}`,
  ...chapterOf(readFileSync(new URL(name, GUIDE), "utf8")),
}));
const REFERENCE = new URL("../../../docs/reference/", import.meta.url);
/** The pages under "Reference", in their order: the same. */
export const REFERENCES = ["declaration", "refusals", "cpp-interface", "javascript-interface"].map((name) => ({
  address: `${SITE}/${name}.html`,
  ...chapterOf(readFileSync(new URL(`${name}.md`, REFERENCE), "utf8")),
}));
export const CHAPTER = `${SITE}/01-a-first-rhythm.html`;
export const browser = await chromium.launch(
  process.env.CHROME ? { executablePath: process.env.CHROME } : { channel: "chrome" },
);
after(() => browser.close());

/** Runs `body` for each, a few at a time: a page of each chapter at once is a lot to draw. */
export async function forEach(all, body) {
  const left = [...all];
  const worker = async () => {
    while (left.length > 0) await body(left.shift());
  };
  await Promise.all([worker(), worker(), worker()]);
}

/** Runs `body` with a page at `address`, and fails on any error or request that leaves the site. */
export async function onPage(address, body, options = {}) {
  const context = await browser.newContext(options);
  context.setDefaultTimeout(8000);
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
    // Every sound that is started: its lane, when, and the gain of its lane at the time asked.
    await page.addInitScript(() => {
      window.sounds = [];
      // Each time that a busy machine holds the page up, from the first sound on, by the clock of the audio. The
      // player sends sounds out 0.15 s ahead, and leaves a gap when it is held up for longer.
      window.pauses = [];
      let watched = null;
      const watch = (audio) => {
        if (watched === audio) return;
        watched = audio;
        let last = audio.currentTime;
        setInterval(() => {
          const now = audio.currentTime;
          if (now - last > 0.1) window.pauses.push({ end: now * 1000, long: (now - last) * 1000 });
          last = now;
        }, 10);
      };
      const { connect } = AudioNode.prototype;
      AudioNode.prototype.connect = function (to, ...rest) {
        this.to = to;
        return connect.call(this, to, ...rest);
      };
      const { start } = AudioBufferSourceNode.prototype;
      AudioBufferSourceNode.prototype.start = function (when) {
        window.sounds.push({ lane: this.lane, when, asked: this.context.currentTime, node: this });
        watch(this.context);
        return start.call(this, when);
      };
      const { stop } = AudioBufferSourceNode.prototype;
      AudioBufferSourceNode.prototype.stop = function (when) {
        if (when !== undefined) this.ends = when;
        return stop.call(this, when);
      };
    });
    await page.goto(address);
    await body(page, context);
    assert.deepEqual(wrong, []);
  } finally {
    await context.close();
  }
}

/** A function: for how long the page was held up by pauses that ended between two times, all in milliseconds. */
export async function pausesOf(page) {
  const pauses = await page.evaluate(() => window.pauses);
  const heldUp = (from, to) => pauses.filter(({ end }) => end > from && end < to).reduce((sum, { long }) => sum + long, 0);
  heldUp.toString = () => `held up: ${JSON.stringify(pauses)}`;
  return heldUp;
}

export const boxOf = (page, name, kind) =>
  page.locator(`.spec.open[data-name="${name}"]${kind ? `[data-kind="${kind}"]` : ""}`);
export const editorOf = (box) => box.locator(".cm-content");
export async function write(page, box, text) {
  await editorOf(box).focus();
  await page.keyboard.press("ControlOrMeta+a");
  await page.keyboard.insertText(text);
  await upToDate(box);
}
export const upToDate = (box) => box.locator('.box[aria-busy="false"]').waitFor();
export const underlined = async (box) => (await box.locator(".cm-lintRange-error").allInnerTexts()).join("");

/** What the grid shows, as [lane, where in its bar, level], a list for each bar shown. */
export const drawn = (box) =>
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
export const inOrder = (hits) => hits.map((hit) => JSON.stringify(hit)).sort();
/** The same from the library, for a stretch from `start` to `end`. */
export const played = (piece, start, end) =>
  piece.hitsBetween(start, end).map(({ lane, at, level }) =>
    [lane, parseFloat((((at - start) / (end - start)) * 100).toPrecision(6)), Math.min(level, 3)]);
export const rounded = (hits) => hits.map(([lane, at, level]) => [lane, parseFloat(at.toPrecision(6)), level]);

/** Where each bar starts, and the end; worked out from the performance and not by the page's code. */
export function barsOf({ performance, length }) {
  const number = (fraction) => fraction.split("/").reduce((a, b) => a / b);
  const starts = performance.arrangement.flatMap(({ passage, start, length: long }) => {
    const { pulse, bar } = performance.passages[passage].meter;
    const one = number(pulse) * bar;
    return Array.from({ length: Math.ceil(number(long) / one) }, (_, i) => number(start) + i * one);
  });
  return [...starts, length];
}

/** Every page of the site, whichever they are. */
export const PAGES = readdirSync(process.env.SITE_FOLDER).filter((name) => name.endsWith(".html")).sort()
  .map((name) => `${SITE}/${name === "index.html" ? "" : name}`);
export const openAll = (page) =>
  page.evaluate(() => document.querySelectorAll(".sl-markdown-content details").forEach((each) => (each.open = true)));
