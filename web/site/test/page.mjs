// SPDX-License-Identifier: Apache-2.0
// The site in the Chrome that is installed. tools/check_guide.py runs it, and sets SITE to
// the address it is served from and GROOVESPEC_MODULE to the module.
import assert from "node:assert/strict";
import { after, test } from "node:test";
import { chromium } from "playwright-core";

const SITE = process.env.SITE;
const CHAPTER = `${SITE}/01-a-first-rhythm.html`;
const browser = await chromium.launch(
  process.env.CHROME ? { executablePath: process.env.CHROME } : { channel: "chrome" },
);
after(() => browser.close());

/** Runs `body` with a page at `address`, and fails on any error or request that leaves the site. */
export async function onPage(address, body, options = {}) {
  const context = await browser.newContext(options);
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
    await page.goto(address);
    await body(page, context);
    assert.deepEqual(wrong, []);
  } finally {
    await context.close();
  }
}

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
