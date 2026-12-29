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
  field: example("xenakis-studies/02-achorripsis-196-cells"),  // a grid of 28 entries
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
          // The number of each entry in the strip, whole, however little room its name has.
          assert.deepEqual(await page.evaluate(() => [...document.querySelectorAll(".block")].filter((block) => {
            const text = document.createRange();
            text.selectNodeContents(block.querySelector("b"));
            const { left, right } = text.getBoundingClientRect(), its = block.getBoundingClientRect();
            // What ends in "…" may lose the end of the number to it, though there is room for the number alone.
            const shortened = getComputedStyle(block).textOverflow === "ellipsis" && block.scrollWidth > block.clientWidth;
            return shortened || left < its.left || right > its.right - 1;
          }).map((block) => block.textContent)), [], `${name}: numbers cut in the strip`);
        })));

// What a printed page keeps whole wherever a sheet has room for it: a lane with its rules and its hits, the lanes of a
// row of bars but for the first, a table's row, the whole of the densities, and a heading with what it heads.
const WHOLE = ["#density:not(:has(.sheets))", ".sheets table", "tbody tr", ".row", ".stretch + .stretch", ".playing + .playing > .stretch:first-child"];

/** Prints a page from `above` pixels down, and gives each block that is on two sheets though it would fit on one. */
async function cutInPrint(html, above) {
  const context = await browser.newContext();
  try {
    const page = await context.newPage();
    await page.emulateMedia({ media: "print" });
    await page.setViewportSize({ width: 720, height: 960 });  // a sheet of letter paper less its margins, or narrower
    // The policy of the page forbids what the marks need, and nothing here tests it.
    await page.setContent(html.replace(/<meta http-equiv[^>]*>/, ""));
    const names = await page.evaluate(([whole, above]) => {
      document.querySelector("header").style.paddingTop = `${above}px`;
      const names = [];
      const mark = (at, name, end) => {
        const a = document.createElement("a");
        a.href = `https://mark.invalid/${name}/${end}`;
        a.style.cssText = `position: absolute; left: 0; ${end}: 4px; width: 4px; height: 4px; padding: 0; overflow: hidden; font-size: 2px; line-height: 4px`;
        a.textContent = ".";
        at.append(a);
      };
      const blocks = document.querySelectorAll(whole.join());
      for (const block of blocks) {
        if (!block.checkVisibility() || block.getBoundingClientRect().height > 850) continue;
        block.style.position = "relative";
        const within = block.tagName === "TR" ? block.cells[0] : block;
        within.style.position = "relative";
        for (const end of ["top", "bottom"]) mark(within, names.length, end);
        names.push(`${block.id || block.className || "table row"}: ${block.textContent.slice(0, 40)}`);
      }
      // A heading, and the first line of what it heads.
      for (const heading of document.querySelectorAll("h2, h3, .heads")) {
        const next = [...heading.parentElement.children].find((each) => heading.compareDocumentPosition(each) & Node.DOCUMENT_POSITION_FOLLOWING && getComputedStyle(each).display !== "none");
        for (const [each, end] of [[heading, "top"], [next, "bottom"]]) {
          const first = end === "bottom" ? next.querySelector(".heads, thead th, .strip, li") ?? next : each;
          first.style.position = "relative";
          mark(first, names.length, end === "top" ? "top" : "bottom");
        }
        names.push(`heading: ${heading.textContent.slice(0, 40)}`);
      }
      return names;
    }, [WHOLE, above]);
    const pdf = (await page.pdf({ format: "Letter", margin: { top: "0.5in", bottom: "0.5in", left: "0.5in", right: "0.5in" } })).toString("latin1");
    // Each sheet names its links, and each link its address.
    const objects = new Map([...pdf.matchAll(/(\d+) 0 obj\s*([\s\S]*?)endobj/g)].map(([, n, body]) => [n, body]));
    const sheets = [...objects.values()].filter((body) => /\/Type\s*\/Page\b/.test(body));
    const found = names.map(() => ({}));
    sheets.forEach((body, sheet) => {
      const list = /\/Annots\s*(\d+) 0 R/.exec(body);
      const refs = list ? objects.get(list[1]) : (/\/Annots\s*\[([^\]]*)\]/.exec(body) ?? ["", ""])[1];
      for (const [, n] of refs.matchAll(/(\d+) 0 R/g)) {
        const at = /mark\.invalid\/(\d+)\/(top|bottom)/.exec(objects.get(n));
        if (at) found[at[1]][at[2]] ??= sheet;  // the first: a table's heading comes again on each
      }
    });
    found.forEach(({ top, bottom }, i) => assert.ok(top !== undefined && bottom !== undefined, `no mark of ${names[i]}`));
    return { sheets: sheets.length, cut: names.filter((_, i) => found[i].top !== found[i].bottom) };
  } finally {
    await context.close();
  }
}

test("a printed page cuts nothing in two that fits on a sheet", async () => {
  // The space above moves everything against the edges of the sheets.
  const all = [];
  await forEach(["gathering", "club", "hymn", "field", "drawn"].flatMap((name) => [0, 150, 300, 450, 600, 750].map((above) => [name, above])), async ([name, above]) => {
    const { sheets, cut } = await cutInPrint(pageOf(SPECS[name]), above);
    all.push(...cut.map((block) => `${name}, ${above} down, ${block}`));
    assert.ok(name === "drawn" || sheets > 2, `${name} is on ${sheets}`);
  });
  assert.deepEqual(all, []);
});

test("nothing of a printed page is off the side of the paper", async () => {
  await forEach(Object.entries(SPECS), async ([name, spec]) => {
    const context = await browser.newContext({ viewport: { width: 1280, height: 800 } });
    try {
      const page = await context.newPage();
      await page.setContent(pageOf(spec));
      const cells = () => page.evaluate(() => [...document.querySelectorAll("#density td")].filter((each) => each.checkVisibility()).map((each) => each.textContent).sort());
      const onScreen = await cells();
      await page.emulateMedia({ media: "print" });
      await page.setViewportSize({ width: 600, height: 960 });  // A4 with margins of an inch
      assert.deepEqual(await page.evaluate(() => [...document.querySelectorAll("main *")].filter((each) => each.checkVisibility() && each.getBoundingClientRect().right > innerWidth + 1)
        .map((each) => `${each.closest("section")?.id}: ${each.tagName} ${each.textContent.slice(0, 40)}`).slice(0, 5)), [], name);
      assert.deepEqual(await cells(), onScreen, `${name}: the densities`);
    } finally {
      await context.close();
    }
  });
});

/** Every colour that something on the page is drawn with, and one thing that has it. */
const coloursOf = (page) => page.evaluate(() => {
  const found = {};
  for (const each of document.querySelectorAll("body, body *")) {
    if (!each.checkVisibility()) continue;
    const style = getComputedStyle(each), drawn = each.matches("path, polygon");
    const has = [style.color, style.backgroundColor, ...(drawn ? [style.fill, style.stroke] : []),
      ...["Top", "Right", "Bottom", "Left"].filter((side) => parseFloat(style[`border${side}Width`])).map((side) => style[`border${side}Color`])];
    for (const colour of has) {
      const [r, g, b, a = 1] = (colour.match(/[\d.]+/g) ?? [0, 0, 0, 0]).map(Number);
      if (a) found[`#${[r, g, b].map((part) => part.toString(16).padStart(2, "0")).join("")}`] ??= `${each.tagName}.${each.getAttribute("class")}`;
    }
  }
  return found;
});

test("a page of a spec has the colours of the site, and in print only greys on white", async () => {
  const css = readFileSync(new URL("../src/colours.css", import.meta.url), "utf8");
  const site = [...css.matchAll(/--([a-z]+): light-dark\((#[0-9a-f]{6}), (#[0-9a-f]{6})\);/g)];
  for (const [i, colorScheme] of ["light", "dark"].entries()) {
    const values = Object.fromEntries(site.map(([, name, ...each]) => [name, each[i]]));
    await check("gathering", pageOf(SPECS.gathering), { colorScheme }, async (page) => {
      const found = await coloursOf(page);
      assert.deepEqual(Object.entries(found).filter(([colour]) => !Object.values(values).includes(colour)), [], colorScheme);
      const named = await page.evaluate((names) => Object.fromEntries(names.map((name) => [name, getComputedStyle(document.documentElement).getPropertyValue(`--${name}`)]).filter(([, value]) => value)), Object.keys(values));
      assert.ok(Object.keys(named).length > 6);
      for (const [name, value] of Object.entries(named)) assert.equal(value, values[name], `${name}, ${colorScheme}`);
      assert.equal(await page.evaluate(() => getComputedStyle(document.querySelector("h1")).color === getComputedStyle(document.querySelector("h2")).color), true);
      await page.emulateMedia({ media: "print" });
      const printed = await coloursOf(page);
      assert.deepEqual(Object.entries(printed).filter(([colour]) => !/^#(..)\1\1$/.test(colour)), [], "in print");
      assert.deepEqual(await page.evaluate(() => [document.body, document.querySelector("h1")].map((each) => getComputedStyle(each)).map(({ color, backgroundColor }) => [color, backgroundColor])),
        [["rgb(0, 0, 0)", "rgb(255, 255, 255)"], ["rgb(0, 0, 0)", "rgba(0, 0, 0, 0)"]]);
    });
  }
});

test("a page of a spec has its text in the machine's serif, and its labels and tables in its sans", () =>
  check("gathering", pageOf(SPECS.gathering), { colorScheme: "light" }, async (page) => {
    const faces = (selectors) => page.evaluate((all) => all.map((each) => getComputedStyle(document.querySelector(each)).fontFamily), selectors);
    assert.deepEqual([...new Set(await faces(["body", "h1", "h2", "h3", ".facts", ".comment"]))], ["Charter, Georgia, serif"]);
    assert.deepEqual([...new Set(await faces([".row", ".name", ".counts", ".key", ".strip", "table"]))], ["system-ui, sans-serif"]);
  }));

test("the check of a page finds what it is for", async () => {
  const html = pageOf(SPECS.gathering);
  const wrong = {
    image: ["</header>", '<img alt="" src="https://example.com/x.png"></header>'],
    script: ["</header>", "<script>console.log(1)</script></header>"],
    faint: [/--quiet: #\w+/.exec(html)[0], "--quiet: #cccccc"],
    wide: ["</header>", '<p style="width: 200vw">x</p></header>'],
  };
  for (const [name, [from, to]] of Object.entries(wrong)) {
    assert.ok(html.includes(from), name);
    await assert.rejects(check(name, html.replace(from, to), { colorScheme: "light" }), assert.AssertionError, name);
  }
});
