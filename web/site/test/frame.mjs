// SPDX-License-Identifier: Apache-2.0
// What Starlight puts round a page: the search, the switch, the menu on a phone, and the policy that holds them.
import assert from "node:assert/strict";
import { test } from "node:test";

import { CHAPTER, CHAPTERS, PAGES, SITE, browser, forEach, onPage } from "./browser.mjs";

const PHONE = { viewport: { width: 360, height: 740 }, hasTouch: true, isMobile: true };
const search = (page) => page.locator("button[data-open-modal]");
const found = (page) => page.locator("dialog .pagefind-ui__result-link");

// onPage fails when anything is asked of another site, so each of these proves that the search does not.
test("the search finds a word of a chapter and one of the references, with the keyboard alone", () =>
  onPage(`${SITE}/workspace.html`, async (page) => {
    for (const [word, file] of [["tresillo", "01-a-first-rhythm.html"], ["Villoteau", "references.html"]]) {
      await page.locator("html[data-ready]").waitFor();
      await page.locator("dialog input").waitFor({ state: "attached" }); // it is made when the page has nothing else to do
      await page.keyboard.press(process.platform === "darwin" ? "Meta+k" : "Control+k");
      await page.locator("dialog input").waitFor();
      await page.keyboard.type(word);
      const link = found(page).filter({ visible: true }).first();
      await link.waitFor();
      assert.ok((await found(page).evaluateAll((all) => all.map(({ href }) => href.split("#")[0]))).includes(`${SITE}/${file}`), word);
      for (let i = 0; i < 12 && !(await page.evaluate(() => document.activeElement.matches("dialog a"))); i++) await page.keyboard.press("Tab");
      const to = await page.evaluate(() => document.activeElement.href);
      await page.keyboard.press("Enter");
      await page.waitForURL(to);
      assert.ok((await page.locator("main").innerText()).toLowerCase().includes(word.toLowerCase()), page.url());
    }
  }));

test("the search works on a phone, and says when there is nothing", () =>
  onPage(`${SITE}/`, async (page) => {
    await search(page).tap();
    await page.locator("dialog input").fill("clave");
    await found(page).first().waitFor();
    assert.equal(await page.evaluate(() => document.documentElement.scrollWidth), 360);
    await page.locator("dialog input").fill("zzyzx");
    await page.getByText("No results for zzyzx").waitFor();
  }, PHONE));

test("the notice and the foot are no part of what is searched", () =>
  onPage(CHAPTER, async (page) => {
    await search(page).click();
    await page.locator("dialog input").fill("\"under construction and subject to change\"");
    await page.getByText(/^No results/).waitFor();
  }));

test("light and dark can be chosen, and the choice is kept from page to page", () =>
  onPage(CHAPTER, async (page) => {
    const paper = () => page.evaluate(() => Number(getComputedStyle(document.body).backgroundColor.match(/\d+/)[0]));
    assert.ok((await paper()) > 200);
    await page.locator("starlight-theme-select select").filter({ visible: true }).selectOption("dark");
    assert.ok((await paper()) < 60);
    await page.goto(CHAPTERS[1].address);
    assert.ok((await paper()) < 60);
    await page.locator("starlight-theme-select select").filter({ visible: true }).selectOption("auto");
    assert.ok((await paper()) > 200);
  }, { colorScheme: "light" }));

test("on a phone the chapters are behind a button", () =>
  onPage(CHAPTER, async (page) => {
    const second = page.locator("nav.sidebar").getByRole("link", { name: `2. ${CHAPTERS[1].title}` });
    assert.ok(!(await second.isVisible()));
    await page.getByRole("button", { name: "Menu" }).tap();
    await second.tap();
    await page.waitForURL(CHAPTERS[1].address);
    const toc = page.locator("mobile-starlight-toc");
    await toc.locator("summary").tap();
    await toc.getByRole("link", { name: "Try it" }).tap();
    assert.equal(await page.evaluate(() => location.hash), "#try-it");
  }, PHONE));

test("no page can load from another site, send to one, or run a script that was put in", () =>
  forEach(PAGES, async (address) => {
    const context = await browser.newContext();
    try {
      // The requests would go nowhere even if the page made them. None may get so far.
      const asked = [];
      await context.route((url) => !url.href.startsWith(SITE), (route) => { asked.push(route.request().url()); return route.abort(); });
      const page = await context.newPage();
      await page.goto(address);
      const refused = await page.evaluate(async () => {
        const seen = [];
        document.addEventListener("securitypolicyviolation", (event) => seen.push(event.effectiveDirective));
        const put = (tag, attributes, text = "") => document.body.append(Object.assign(document.createElement(tag), attributes, { textContent: text }));
        await fetch("https://elsewhere.invalid/").catch(() => {});
        navigator.sendBeacon("https://elsewhere.invalid/", "x");
        put("script", { src: "https://elsewhere.invalid/x.js" });
        put("script", {}, "window.ran = true");
        put("img", { src: "https://elsewhere.invalid/x.png" });
        put("link", { rel: "stylesheet", href: "https://elsewhere.invalid/x.css" });
        put("iframe", { src: "https://elsewhere.invalid/" });
        const form = document.createElement("form");
        form.action = "https://elsewhere.invalid/";
        document.body.append(form);
        form.submit();
        // A slow machine may take a while to report all eight. Then a little longer, for any that should not be there.
        for (let waited = 0; seen.length < 8 && waited < 10000; waited += 50) await new Promise((then) => setTimeout(then, 50));
        await new Promise((then) => setTimeout(then, 300));
        return { seen: [...new Set(seen)].sort(), beacons: seen.filter((each) => each === "connect-src").length, ran: window.ran === true };
      });
      assert.deepEqual(refused, {
        seen: ["connect-src", "form-action", "frame-src", "img-src", "script-src-elem", "style-src-elem"], beacons: 2, ran: false,
      }, address);
      assert.deepEqual(asked, [], address);
    } finally {
      await context.close();
    }
  }));
