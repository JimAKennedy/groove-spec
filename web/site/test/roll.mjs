// SPDX-License-Identifier: Apache-2.0
// What `groovespec roll` writes, opened from a file in a browser with no network, and used.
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
const place = mkdtempSync(join(tmpdir(), "groovespec-roll-"));
after(() => rmSync(place, { recursive: true }));

// Two notes of a tune over a drum: C4 for a quarter at bar 1, and G4, accented and ff, for an eighth at bar 2.
const SMALL = JSON.stringify({
  schemaVersion: 6, title: "<b>small</b>", meter: "4/4",
  ensemble: { lanes: {
    tune: { pulse: "1/4", pitch: { unit: "1/12 octave", origin: "C4", range: [0, 12] }, lengths: ["1/4", "1/8"], dynamics: ["p", "ff"] },
    kick: { pulse: "1/4" } } },
  passages: {
    A: { statements: [{ play: { lane: "tune", pattern: { fixed: [0], steps: 4 } } }, { play: { lane: "kick", pattern: { euclid: [4, 4] } } }] },
    B: { statements: [{ play: { lane: "tune", pattern: { fixed: [0], steps: 4 }, accent: { residue: [1, [0]] } } }, { pitch: { lane: "tune", cycle: [7] } },
      { length: { lane: "tune", cycle: ["1/8"] } }, { dynamic: { lane: "tune", cycle: ["ff"] } }] } },
  arrangement: [{ passage: "A", bars: 1 }, { passage: "B", bars: 1 }],
});
const SPECS = {
  small: SMALL,
  toms: example("specs/toms-build"),  // drums alone
  drawn: example("specs/drawn"),  // no arrangement
  field: example("xenakis-studies/02-achorripsis-196-cells"),
  quarters: example("xenakis-studies/03-nomos-alpha-two-sieves"),
  tempi: example("xenakis-studies/10-persephassa-six-tempi"),  // no meter, and more lanes than colours
  silent: JSON.stringify({ schemaVersion: 1, ensemble: { lanes: { a: { pulse: "1/4" } } }, statements: [{ play: { lane: "a", pattern: { euclid: [0, 4] } } }] }),
};
const rollOf = (spec) => execFileSync(process.env.GROOVESPEC, ["roll", "-"], { input: spec, encoding: "utf8", maxBuffer: 1 << 28 });

async function open(name, options, body) {
  const file = join(place, `${name}-${Object.values(options).map((each) => JSON.stringify(each).replace(/\W/g, "")).join("-")}.html`);
  writeFileSync(file, rollOf(SPECS[name]));
  const address = pathToFileURL(file).href;
  const context = await browser.newContext(options);
  try {
    await context.setOffline(true);
    const page = await context.newPage(), wrong = [];
    page.on("pageerror", (error) => wrong.push(String(error)));
    page.on("console", (said) => wrong.push(said.text()));
    page.on("request", (request) => request.url() !== address && wrong.push(`a request to ${request.url()}`));
    await page.goto(address);
    await settled(page);
    await body(page);
    assert.deepEqual(wrong, [], name);
  } finally {
    await context.close();
  }
}
// Two frames on, what was asked for is drawn.
const settled = (page) => page.evaluate(() => new Promise((done) => requestAnimationFrame(() => requestAnimationFrame(() => requestAnimationFrame(done)))));
const ruled = (page) => page.evaluate(() => ({ left: view.scrollLeft, wide: space.offsetWidth, shown: view.clientWidth }));
/** The colour at the middle of hit number `n` of the piece, as it is on the canvas, and where that is in the window. */
const middleOf = (page, n) => page.evaluate((n) => {
  const [x, y, w, t] = box(hits[n]), at = canvas.getBoundingClientRect(), scale = devicePixelRatio;
  const one = document.createElement("canvas").getContext("2d");  // a copy, since Chrome has advice for who reads the same one twice
  one.drawImage(canvas, -Math.round((x + w / 2) * scale), -Math.round((y + t / 2) * scale));
  const pixel = one.getImageData(0, 0, 1, 1).data;
  return { x: at.left + x + w / 2, y: at.top + y + t / 2, pixel: [...pixel] };
}, n);

for (const colorScheme of ["light", "dark"])
  for (const width of [320, 1280])
    test(`a roll stands alone and reads well, ${colorScheme}, ${width} wide`, () =>
      forEach(Object.keys(SPECS), (name) => open(name, { colorScheme, viewport: { width, height: 800 } }, async (page) => {
        const { wide, screen } = await page.evaluate(() => ({ wide: document.documentElement.scrollWidth, screen: document.documentElement.clientWidth }));
        assert.ok(wide <= screen, `${name} is ${wide} wide on a screen of ${screen}`);
        // The policy of the page lets in no script but one that is evaluated from outside, as this is.
        await page.evaluate(axe);
        const { violations } = await page.evaluate(() => window.axe.run());
        assert.deepEqual(violations.flatMap(({ id, nodes }) => nodes.map(({ target }) => `${id}: ${target}`)), [], name);
        if (name === "small") assert.equal(await page.title(), "<b>small</b>");
      })));

test("the whole piece is in view at first, and a section when it is chosen", () =>
  open("field", { viewport: { width: 1280, height: 800 } }, async (page) => {
    const first = await ruled(page);
    assert.ok(first.wide <= first.shown + 1);
    await page.selectOption("#sections", "5");
    await settled(page);
    const spans = () => page.evaluate(() => { const s = piece.sections[Number($("sections").value)]; return [s.at * perWhole - view.scrollLeft, (s.until - s.at) * perWhole - wide()]; });
    for (const off of await spans()) assert.ok(Math.abs(off) < 2, `${off} pixels off`);
    await page.click("#after");
    assert.equal(await page.inputValue("#sections"), "6");
    await settled(page);
    for (const off of await spans()) assert.ok(Math.abs(off) < 2, `${off} pixels off`);
    await page.focus("#view");
    await page.keyboard.press("[");
    assert.equal(await page.inputValue("#sections"), "5");
    await page.keyboard.press("0");
    await settled(page);
    assert.deepEqual(await ruled(page), first);
  }));

test("a note says what it is, and goes when its lane is hidden", () =>
  open("small", { viewport: { width: 1280, height: 800 }, colorScheme: "light" }, async (page) => {
    const number = await page.evaluate(() => hits.findIndex((h) => h[LANE] === 0 && h[AT] === 1));
    const before = await middleOf(page, number);
    await page.mouse.move(before.x, before.y);
    assert.equal(await page.locator("#tip").innerText(), "G4, tune\nBar 2, beat 1, B\nff, accented, lasts 1/8 of a whole note");
    await page.click("text=only >> nth=1");
    await settled(page);
    const change = async () => Math.max(...(await middleOf(page, number)).pixel.map((part, i) => Math.abs(part - before.pixel[i])));
    assert.ok((await change()) > 20);
    await page.mouse.move(before.x + 1, before.y);
    assert.equal(await page.locator("#tip").isVisible(), false);
    await page.click("text=All lanes");
    await settled(page);
    assert.ok((await change()) <= 2);  // a browser may round a colour otherwise the second time
  }));

test("higher notes are higher, in one staff and in many, and drums are under them", () =>
  forEach(["small", "field", "quarters", "tempi"], (name) => open(name, { viewport: { width: 1280, height: 800 } }, async (page) => {
    for (const apart of [false, true]) {
      if (apart) await page.check("#apart");
      await settled(page);
      assert.equal(await page.evaluate((apart) => {
        let wrong = 0;
        const notes = hits.filter((h) => piece.lanes[h[LANE]].notes), drums = hits.filter((h) => !piece.lanes[h[LANE]].notes);
        for (let i = 1; i < notes.length; ++i) {
          const [a, b] = [notes[i - 1], notes[i]];
          if ((!apart || a[LANE] === b[LANE]) && Math.abs(b.row - a.row - (a[PLACE] - b[PLACE])) > 1e-9) ++wrong;
          if (apart && a[LANE] < b[LANE] && a.row >= b.row) ++wrong;
        }
        const lowest = notes.reduce((most, h) => Math.max(most, h.row), -1);
        return wrong + drums.filter((h) => h.row <= lowest).length;
      }, apart), 0, name);
    }
  })));

test("zooming keeps the place that is pointed at, and the small picture goes to a place", () =>
  open("field", { viewport: { width: 1280, height: 800 } }, async (page) => {
    const at = await page.locator("#view").boundingBox(), x = at.x + 700;
    const time = () => page.evaluate((x) => (x - view.getBoundingClientRect().left - GUTTER + view.scrollLeft) / perWhole, x);
    await page.mouse.move(x, at.y + 200);
    const before = await time(), { wide } = await ruled(page);
    await page.keyboard.down("Control");
    for (let i = 0; i < 4; ++i) await page.mouse.wheel(0, -100);
    await page.keyboard.up("Control");
    await settled(page);
    assert.ok((await ruled(page)).wide > wide * 2);
    assert.ok(Math.abs((await time()) - before) < 0.1);
    const map = await page.locator("#map").boundingBox();
    await page.mouse.click(map.x + map.width * 0.75, map.y + 20);
    await settled(page);
    const middle = await page.evaluate(() => (view.scrollLeft + wide() / 2) / perWhole / piece.end);
    assert.ok(Math.abs(middle - 0.75) < 0.01, `at ${middle}`);
  }));

test("the table counts every hit once", () =>
  forEach(["small", "field", "drawn"], (name) => open(name, {}, async (page) => {
    const counts = await page.evaluate(() => [...document.querySelectorAll("#table tbody tr")].map((tr) => [...tr.cells].slice(2).map((cell) => Number(cell.textContent))));
    for (const row of counts) assert.equal(row.slice(0, -1).reduce((a, b) => a + b, 0), row.at(-1));
    assert.equal(counts.reduce((sum, row) => sum + row.at(-1), 0), await page.evaluate(() => hits.length));
    if (name === "small") assert.deepEqual(counts, [[1, 4, 5], [1, 0, 1]]);
  })));

test("the colours that a roll shares with the site are the site's", () =>
  forEach(["light", "dark"], (colorScheme) => open("small", { colorScheme }, async (page) => {
    const css = readFileSync(new URL("../src/colours.css", import.meta.url), "utf8");
    for (const [, name, light, dark] of css.matchAll(/--([a-z]+): light-dark\((#[0-9a-f]{6}), (#[0-9a-f]{6})\);/g)) {
      const value = await page.evaluate((name) => getComputedStyle(document.documentElement).getPropertyValue(`--${name}`), name);
      if (value) assert.equal(value, { light, dark }[colorScheme], name);
    }
  })));
