// SPDX-License-Identifier: Apache-2.0
// The pages in Chrome: what is read, typed, marked and drawn.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { test } from "node:test";

import { chapterOf } from "../chapters.mjs";
import {
  CHAPTER, CHAPTERS, PAGES, REFERENCES, SITE, barsOf, boxOf, drawn, editorOf, example, forEach, groovespec, inOrder, onPage, openAll, played, rounded, underlined, upToDate, write,
} from "./browser.mjs";

test("a chapter can be read without JavaScript", () =>
  onPage(CHAPTER, async (page) => {
    assert.equal(await page.locator("h1").innerText(), "A first rhythm");
    assert.match(await page.locator('[data-name="one-kick"]').innerText(), /"euclid": \[4, 16\]/);
    await page.getByText("Hint").click();
    assert.ok(await page.getByText("how many hits there are").isVisible());
  }, { javaScriptEnabled: false }));

test("every heading and every entry is at the address it has always had", async () => {
  const references = readFileSync(new URL("../../../docs/references.md", import.meta.url), "utf8");
  const ids = (html) => [...html.matchAll(/ id="([^"]+)"/g)].map(([, id]) => id);
  const places = [
    ...[...CHAPTERS, ...REFERENCES].map(({ address, html }) => ({ address, wanted: ids(html) })),
    { address: `${SITE}/references.html`, wanted: ids(chapterOf(references).html) },
    { address: `${SITE}/workspace.html`, wanted: ["workspace"] },
    { address: `${SITE}/index.html`, wanted: [] },
  ];
  assert.ok(places[0].wanted.includes("try-it"), String(places[0].wanted));
  await forEach(places, ({ address, wanted }) => onPage(address, async (page) => {
    const here = await page.evaluate(() => [...document.querySelectorAll("main [id]")].map(({ id }) => id));
    assert.deepEqual(wanted.filter((id) => !here.includes(id)), [], address);
  }));
});

const NOTICE = "Under construction and subject to change. Any music theory here is included for experimental purposes: " +
  "always refer to the references.";

test("every page has the notice above its title, on a screen, on a phone, on paper and without JavaScript", async () => {
  assert.ok(PAGES.length >= CHAPTERS.length + 3, String(PAGES));
  const ways = [{}, { viewport: { width: 360, height: 740 } }, { javaScriptEnabled: false }, { print: true }];
  await forEach(PAGES.flatMap((address) => ways.map((way) => [address, way])), ([address, { print, ...options }]) =>
    onPage(address, async (page) => {
      if (print) await page.emulateMedia({ media: "print" });
      const notice = page.locator("main > :first-child");
      assert.equal((await notice.innerText()).trim(), NOTICE, address);
      assert.ok(await notice.isVisible());
      const boxOfThe = (place) => place.evaluate((each) => {
        const { bottom, top, right } = each.getBoundingClientRect();
        return { bottom, top, right };
      });
      const { bottom, top, right } = await boxOfThe(notice);
      const title = await boxOfThe(page.locator("h1"));
      assert.ok(bottom <= title.top + 0.5, `${address}: the notice ends at ${bottom}, and the title starts at ${title.top}`);
      // On a phone the bar has a second row, with the contents of the page.
      const bars = print ? [] : await page.locator("header.header, mobile-starlight-toc nav").all();
      for (const bar of bars)
        if (await bar.isVisible()) assert.ok(top >= (await boxOfThe(bar)).bottom - 0.5, `${address}: a bar covers the notice`);
      assert.ok(right <= (await page.evaluate(() => innerWidth)));
      assert.equal(await notice.getByRole("button").count(), 0);
      assert.equal(await notice.getByRole("link").evaluate((each) => each.href), `${SITE}/references.html`);
    }, options));
});

test("the references have every entry, and every citation of a page leads to one", async () => {
  const markdown = readFileSync(new URL("../../../docs/references.md", import.meta.url), "utf8");
  const ids = [...markdown.matchAll(/<span id="(ref-[^"]+)">/g)].map(([, id]) => id);
  assert.ok(ids.length > 20);
  await onPage(`${SITE}/`, async (page) => {
    await page.locator("main > :first-child").getByRole("link").click();
    assert.equal(await page.title(), "References - Groove spec");
    assert.equal(await page.locator('nav a[aria-current="page"]').innerText(), "References");
    const here = await page.locator('[id^="ref-"]').evaluateAll((all) => all.map(({ id }) => id));
    assert.deepEqual(here, ids);
    assert.match(await page.locator("main").innerText(), /not original research[^]*rely on the works themselves, and not on this site/);
    for (const { id, says } of await page.locator('li:has([id^="ref-"])').evaluateAll((all) =>
      all.map((each) => ({ id: each.querySelector("[id]").id, says: each.innerText }))))
      assert.match(says, /Checked on \d{4}-\d{2}-\d{2}|As quoted in/, id);
  });
  await forEach(PAGES, (address) => onPage(address, async (page) => {
    const cited = await page.locator('a[href*="#ref-"]').evaluateAll((all) => all.map((each) => each.getAttribute("href")));
    for (const href of cited) {
      const [file, id] = href.split("#");
      assert.ok(["references.html", address.endsWith("/references.html") ? "" : "references.html"].includes(file), href);
      assert.ok(ids.includes(id), href);
    }
  }));
});

test("a box opens with the tempo that its chapter says, and Reset brings it back", async () => {
  const [address, name, tempo] = CHAPTERS.flatMap(({ address, specs }) => specs.map(({ name, tempo }) => [address, name, tempo])).find(([, , each]) => each) ?? [];
  assert.ok(tempo && tempo !== 120, "no chapter says a tempo");
  await onPage(address, async (page) => {
    const field = boxOf(page, name).getByLabel("Tempo");
    assert.equal(await field.inputValue(), String(tempo));
    await field.fill("60");
    await boxOf(page, name).getByRole("button", { name: "Reset" }).click();
    assert.equal(await field.inputValue(), String(tempo));
  });
});

test("a refusal on the page of them can be mended in its box", async () => {
  const [address, { specs }] = [`${SITE}/refusals.html`, REFERENCES[1]];
  await onPage(address, async (page) => {
    for (const { name, kind } of specs)
      assert.equal(await boxOf(page, name).locator(".refusals li").count(), kind === "refused" ? 1 : 0, name);
    const box = boxOf(page, "too-many-hits");
    await write(page, box, specs.find(({ name }) => name === "too-many-hits").text.replace("[5, 4]", "[3, 4]"));
    await box.locator(".refusals li").waitFor({ state: "detached" });
    assert.ok(await box.getByRole("button", { name: "Play" }).isEnabled());
  });
  await onPage(`${SITE}/cpp-interface.html`, async (page) => {
    assert.equal(await page.locator("h3#hitat + p").count(), 1);
    assert.match(await page.locator("h3#hitat ~ .code").first().innerText(), /^std::optional<Sounding> hitAt\(/);
  });
});

test("the pages lead to each other", () =>
  onPage(`${SITE}/`, async (page) => {
    await page.locator("main").getByRole("link", { name: "A first rhythm" }).click();
    assert.equal(await page.title(), "A first rhythm - Groove spec");
    await page.getByRole("link", { name: "Empty page" }).click();
    assert.equal(await page.locator("h1").innerText(), "Your own spec");
    assert.match(await page.locator("footer").innerText(), /This describes v\d+\.\d+\.\d+( and later changes)?, at [0-9a-f]{7,}\./);
    const notices = await (await page.request.get(`${SITE}/notices.txt`)).text();
    assert.match(notices, /@codemirror\/view .*\(MIT\)\n\nMIT License/);
    for (const served of ["@astrojs/starlight", "pagefind", "@pagefind/default-ui", "@fontsource-variable/inter"])
      assert.ok(notices.includes(`\n${served} `), served);
  }));

test("every page has the chapters, and each chapter its contents and its neighbours", async () => {
  await forEach(PAGES, (address) => onPage(address, async (page) => {
    const listed = await page.locator("nav.sidebar a").evaluateAll((all) => all.filter((each) => each.checkVisibility()).map(({ href, textContent }) => [href, textContent.trim()]));
    assert.deepEqual(listed, [
      ...CHAPTERS.map((chapter, i) => [chapter.address, `${i + 1}. ${chapter.title}`]),
      ...REFERENCES.map(({ address, title }) => [address, title]),
      [`${SITE}/workspace.html`, "Empty page"], [`${SITE}/references.html`, "References"],
    ], address);
    const open = await page.locator('nav.sidebar a[aria-current="page"]').evaluateAll((all) => all.map(({ href }) => href));
    assert.deepEqual(open, listed.map(([href]) => href).filter((href) => href === address), address);
  }));
  await onPage(CHAPTERS[1].address, async (page) => {
    const contents = page.locator("starlight-toc");
    await contents.getByRole("link", { name: "Try it" }).click();
    assert.equal(await page.evaluate(() => location.hash), "#try-it");
    assert.ok(await page.locator("#try-it").evaluate((each) => each.getBoundingClientRect().top >= document.querySelector("header").offsetHeight));
    await page.getByRole("link", { name: `Next 3. ${CHAPTERS[2].title}` }).click();
    assert.equal(await page.locator("h1").innerText(), CHAPTERS[2].title);
  });
});

test("without JavaScript the page is as light or dark as the system", async () => {
  const paper = {};
  for (const colorScheme of ["light", "dark"])
    await onPage(CHAPTER, async (page) => {
      const [red] = (await page.evaluate(() => getComputedStyle(document.body).backgroundColor)).match(/\d+/g);
      paper[colorScheme] = Number(red);
    }, { javaScriptEnabled: false, colorScheme });
  assert.ok(paper.light > 200 && paper.dark < 60, JSON.stringify(paper));
});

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

test("the grid says which voice or step each hit has, and shows it by a letter or a number", () =>
  onPage(CHAPTER, async (page) => {
    const box = boxOf(page, "one-kick");
    const shown = (lane) => box.locator(`.row[data-lane="${lane}"] .bar`).first()
      .evaluate((bar) => [...bar.querySelectorAll(".label")].map((label) => label.textContent));
    const said = async (lane) => (await box.locator(`.row[data-lane="${lane}"] .unseen`).textContent()).split(". ")[1];
    await write(page, box, example("specs/voices"));
    assert.deepEqual(await shown("hat"), [..."ccccccco"]);
    assert.deepEqual(await shown("toms"), [..."llhll"]);
    assert.match(await said("hat"), /pulses 0, 2, 4, 6, 8, 10, 12 and 14; closed on 0, 2, 4, 6, 8, 10 and 12; open on 14/);
    assert.equal(await box.locator(".key").innerText(), "hat: c closed, o open. toms: l low, h high.");
    await write(page, box, example("specs/tuned"));
    assert.deepEqual(await shown("bass"), ["0", "0", "+3"]);
    assert.match(await said("bass"), /pulses 0, 5 and 10; step 0 on 0 and 5; step 3 on 10/);
    // A drum spec has no more in its grid than before.
    await write(page, box, example("pieces/club"));
    assert.equal(await box.locator(".label, .key:visible, .row.told").count(), 0);
  }));

test("a note is as high as its pitch and as wide as it is heard, and a louder one is thicker", () =>
  onPage(CHAPTER, async (page) => {
    const box = boxOf(page, "one-kick");
    const text = example("pieces/two-fields");
    await write(page, box, text);
    const row = box.locator('.row[data-lane="cello"]');
    const bars = await row.locator(".bar").count();
    const marks = await row.locator(".hit").evaluateAll((all) => all.map((mark) => {
      const { left, bottom, width, height } = mark.getBoundingClientRect();
      const bar = mark.closest(".bar").getBoundingClientRect();
      return { left, bottom, width, height, whole: bar.width, floor: bar.bottom, top: mark.getBoundingClientRect().top, ceiling: bar.top };
    }));
    const hits = groovespec.perform(text).hitsBetween(0, bars).filter(({ lane }) => lane === "cello");
    assert.equal(marks.length, hits.length);
    assert.ok(hits.length > 5);
    hits.forEach(({ at, step, length }, i) => {
      const lasts = Math.min(length, (hits[i + 1]?.at ?? bars) - at, bars - at);
      assert.ok(Math.abs(marks[i].width - lasts * marks[i].whole) < 4, `note ${i}: ${marks[i].width}, ${lasts * marks[i].whole}`);
      assert.ok(marks[i].top >= marks[i].ceiling - 0.5 && marks[i].bottom <= marks[i].floor + 0.5, `note ${i} is in its row`);
      hits.forEach((other, j) => {
        if (step > other.step) assert.ok(marks[i].bottom < marks[j].bottom - 0.5, `${step} is above ${other.step}`);
      });
    });
    const thick = (mark) => marks[hits.findIndex(({ dynamic, level }) => dynamic === mark && level === 0)].height;
    assert.ok(thick("p") < thick("mf") && thick("mf") < thick("f"));
    const said = (await row.locator(".unseen").textContent()).split(". ")[1];
    assert.match(said, /length 1\/4 on 0, 3 and 6; length 1\/8 on 5; f on 0; mf on 3 and 6; p on 5/);
  }));

test("the labels under the marks do not touch, on a screen or a phone, and can be read", async () => {
  const size = { screen: { width: 1280, height: 800 }, phone: { width: 360, height: 740 } };
  const text = (extra, statement) => JSON.stringify({
    schemaVersion: 4, meter: "4/4", ensemble: { lanes: { hat: { pulse: "1/16", ...extra } } },
    statements: [{ play: { lane: "hat", pattern: { euclid: [16, 16] } } }, statement],
  });
  const dense = [
    text({ voices: ["closed", "pedal", "open"] }, { voice: { lane: "hat", cycle: ["closed", "open", "pedal"] } }),
    text({ pitch: { unit: "1/12 octave", range: [-9, 9] } }, { pitch: { lane: "hat", cycle: [-9, 8, 0] } }),
  ];
  await Promise.all(Object.entries(size).map(([name, viewport]) =>
    onPage(CHAPTER, async (page) => {
      const box = boxOf(page, "one-kick");
      for (const spec of dense) {
        await write(page, box, spec);
        const places = await box.locator(".row .label").evaluateAll((all) => all.map((each) => {
          const { left, right, top, bottom } = each.getBoundingClientRect();
          return { left, right, top, bottom, floor: each.closest(".row").getBoundingClientRect().bottom,
            line: each.closest(".bar").getBoundingClientRect().left + 2, size: parseFloat(getComputedStyle(each).fontSize) };
        }));
        assert.ok(places.length >= 16);
        places.forEach((each, i) => {
          assert.ok(each.size >= 11, `${name}: ${each.size} px`);
          assert.ok(each.bottom <= each.floor + 0.5, `${name}: a label is cut off`);
          assert.ok(each.left >= each.line, `${name}: a label is on the line of its bar`);
          for (const other of places.slice(0, i))
            assert.ok(each.left >= other.right - 0.5 || each.top >= other.bottom - 0.5 || other.top >= each.bottom - 0.5, `${name}: ${i} touches another`);
        });
      }
    }, { viewport })));
});

test("someone who writes drums sees no control for anything else", async () => {
  // Every control there is, so that a new one has to be thought about here.
  const FOR_DRUMS = /^(Play|Stop|Tempo|Reset|Check|Earlier|Later|Go to|Mute [a-z_]+|Open a file|Save as a file|Line \d+, column \d+: .+)$/;
  const assertForDrums = async (page) => {
    const names = await page.locator("main :is(button, input, select, textarea, [role=slider], [role=switch])")
      .evaluateAll((all) => all.filter((each) => each.checkVisibility()).map((each) =>
        (each.getAttribute("aria-label") ?? each.labels?.[0]?.textContent ?? each.textContent).trim()));
    assert.ok(names.includes("Play"));
    assert.deepEqual(names.filter((name) => !FOR_DRUMS.test(name)), [], page.url());
  };
  await forEach(CHAPTERS.filter(({ path }) => path.name === "Drums"), ({ address }) =>
    onPage(address, async (page) => {
      await openAll(page);
      await assertForDrums(page);
    }));
  await onPage(`${SITE}/workspace.html`, async (page) => {
    const box = page.locator("#workspace");
    for (const piece of ["club", "phasing", "polymetric"]) {
      await write(page, box, example(`pieces/${piece}`));
      await assertForDrums(page);
    }
  });
});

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

test("an exercise is right when it sounds like the answer, however it is written", () =>
  onPage(CHAPTER, async (page) => {
    const box = boxOf(page, "twice-the-hats", "exercise");
    const verdict = box.locator(".verdict");
    const check = () => box.getByRole("button", { name: "Check" }).click();
    const text = await editorOf(box).innerText();
    const withHat = (pattern) => text.replace(/("hat", "pattern": ).*(\}\}\]\})$/, `$1${pattern}$2`);
    await check();
    assert.equal(await verdict.innerText(), "Not yet. In whole note 1, hat is different.");
    for (const right of ['{"euclid": [8, 16]}', '{"euclid": [1, 2]}', '{"residue": [4, [0, 2]]}']) {
      await write(page, box, withHat(right));
      assert.equal(await verdict.innerText(), ""); // what was said was of another text
      await check();
      assert.equal(await verdict.innerText(), "Right. It sounds just like the answer.", right);
    }
    await write(page, box, withHat('{"euclid": [17, 16]}'));
    await check();
    assert.match(await verdict.innerText(), /^Put the spec right first/);

    await page.getByText("Answer", { exact: true }).click();
    const answer = boxOf(page, "twice-the-hats", "answer");
    assert.match(await editorOf(answer).innerText(), /\[8, 16\]/);
  }));

const WORKSPACE = `${SITE}/workspace.html`;

test("the empty page keeps what is written, and opens and saves files as they are", () =>
  onPage(WORKSPACE, async (page) => {
    const box = page.locator("#workspace");
    const club = example("pieces/club");
    const saved = async () => {
      const coming = page.waitForEvent("download");
      await box.getByRole("button", { name: "Save as a file" }).click();
      const download = await coming;
      return [download.suggestedFilename(), readFileSync(await download.path())];
    };
    const files = {
      "club.json": Buffer.from(club),
      "windows.json": Buffer.from(club.replaceAll("\n", "\r\n")),
      "marked.json": Buffer.from("\uFEFF" + '{"é𝄞": 1}\n'),
    };
    for (const [name, buffer] of Object.entries(files)) {
      await box.locator('input[type="file"]').setInputFiles({ name, mimeType: "application/json", buffer });
      await page.waitForFunction((size) => new Blob([localStorage.getItem("groove-spec")]).size === size, buffer.length);
      const [as, bytes] = await saved();
      assert.equal(as, name);
      assert.ok(bytes.equals(buffer), name);
    }
    await box.locator('input[type="file"]').setInputFiles({ name: "x.json", mimeType: "application/json", buffer: Buffer.from([0x22, 0xff]) });
    await box.getByText("x.json is not a text in UTF-8.").waitFor();

    await write(page, box, club);
    await page.reload();
    await box.locator(".grid").waitFor();
    assert.match(await box.locator(".where").innerText(), /^Bar 1 of \d+, in /);
    assert.equal(await page.evaluate(() => localStorage.getItem("groove-spec")), club);
  }));

test("the empty page works in a browser that keeps nothing, and says so", () =>
  onPage(WORKSPACE, async (page) => {
    await page.addInitScript(() =>
      Object.defineProperty(window, "localStorage", { configurable: true, get() { throw new DOMException("no", "SecurityError"); } })); // as Chrome has it
    await page.reload();
    const box = page.locator("#workspace");
    await box.getByText("This browser does not keep what you write.").waitFor();
    assert.equal((await drawn(box))[0].length, 4);
  }));

test("every chapter's specs are live, and its exercises can be done", () =>
  forEach(CHAPTERS, ({ address, title, specs }) => onPage(address, async (page) => {
    assert.equal(await page.locator("h1").innerText(), title);
    await page.locator("html[data-ready]").waitFor();
    for (const { name, kind } of specs) {
      if (kind === "answer") continue; // it is opened by the reader
      const box = boxOf(page, name, kind);
      assert.equal(await box.locator(".refusals li").count() > 0, kind === "refused", `${title}: ${name}`);
      if (kind !== "exercise") continue;
      const check = async () => {
        await box.getByRole("button", { name: "Check" }).click();
        return box.locator(".verdict").innerText();
      };
      assert.match(await check(), /^Not yet\. /, name);
      await write(page, box, specs.find((each) => each.kind === "answer" && each.name === name).text);
      assert.equal(await check(), "Right. It sounds just like the answer.", name);
    }
  })));
