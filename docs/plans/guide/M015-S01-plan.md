---
class: gated
---

# M015/S01 — The guide is built with Starlight

**Slice:** M015/S01 in `docs/plans/guide/ledger.md`

**Design:** `docs/plans/guide/M015-S01-design.md`

## Task status

- [x] Task 1 — The packages, and the licences they come under
- [ ] Task 2 — The site is built with Starlight
- [ ] Task 3 — The policy and the search are held to what they may do, and the slice closed

## Definition of Done

- [ ] Astro and Starlight build the site from the same files in `docs/`, which still read as plain Markdown on GitHub, and every address that the published site has today still leads to the same page and heading
- [ ] Every page has the list of chapters, its own contents, the search and the switch between light and dark, and all can be used with the keyboard and on a phone
- [ ] The search finds a word in a chapter and in the references, and asks nothing of any other site
- [ ] The notice, the live specs, the exercises, the empty page, the references, the release described and the licences are all there, and every test of the guide that is not about the old frame passes unchanged
- [ ] A page can still load nothing from another site and send nothing to one, and a test fails when the policy is loosened or a script that it does not name is added
- [ ] Every licence among the packages is one that we accept by name, with the reason written down, and the notices have those of all that is served, the fonts among them

## Validation

Tokens `format`, `doc-discipline`, `references`, `conformance`, `wasm` and `guide`, each as in `.jk/validations.yml`, with `GITHUB_BASE_REF=main` for `doc-discipline`. Every other token runs once more before the slice is closed.

## Task 1 — The packages, and the licences they come under

**Files:** `web/site/package.json`, `web/site/package-lock.json`, `web/site/build.mjs`, `web/site/test/unit.mjs`.

**Produces:** `refusedLicences(lock)` with the wider rule, and `noticesOf(names, lock)`, which gives the text of `notices.txt` for the packages named.

1. In `unit.mjs`, extend the test of the licences and see it fail: OFL-1.1 passes for what is served; BlueOak-1.0.0 and CC0-1.0 only for the build; `sharp` and `@img/sharp-*` pass by name for the build only;
   another package under LGPL is refused.
2. Add `astro` and `@astrojs/starlight` as packages for the build, and the three fonts as packages that are served, pinned at the versions Poly has. Widen the lists, with the reason beside each.
3. The site is still built the old way, and token `guide` passes.

## Task 2 — The site is built with Starlight

**Files:** `web/site/build.mjs`, new `web/site/astro.config.mjs`, `web/site/src/content.config.ts`, `web/site/src/guide.mjs`, `web/site/src/components/Banner.astro` and `Footer.astro`, `web/site/src/style.css`,
`web/site/chapters.mjs`, the tests, `.github/workflows/ci.yml`, `.gitignore`.

**Consumes:** `noticesOf`. **Produces:** the site in `build-guide/site`, and `web/site/policy.mjs` with the hashes of the scripts that a page may have.

1. Before anything changes, write down every address of the present site, with the headings and entries of each page, in the test as data made from `docs/`: each `h2` and each `ref-` is at the address it has now. It passes on the old site.
2. Change the tests of the frame, and see them fail: where the notice stands, the chapter list, "On this page", the link to the page that is open, the foot, 404, and the licences of what is served against the packages that the bundler took in.
3. Write the loader, the configuration, the two components and the build. The build puts the policy on each page, and stops at a script that `policy.mjs` does not name.
4. The colours of the live specs are mapped to Starlight's own light and dark for now. S02 replaces them.
5. Every test that is not about the frame passes unchanged. Node in CI goes to 24.

## Task 3 — The policy and the search are held to what they may do, and the slice closed

**Files:** new `web/site/test/frame.mjs`, `tools/check_guide.py`, `web/site/test/unit.mjs`, the evidence, the ledger.

1. Tests in Chrome: the search finds a word of a chapter and one of the references, by keyboard and on a phone, with every request on our own site; the switch changes the scheme and it lasts to the next page, and a specimen of each control has a visible focus;
   the sidebar opens on a phone; a request to another site, a script added to a page, and a form are each refused by the browser on every kind of page.
2. In `unit.mjs`: a page with a script that is not named makes the build stop.
3. See each fail on a policy loosened by hand, and put it back.
4. Compare the addresses of the published site, fetched once by hand, with the new one.
5. Run every token. Evidence, boxes, rows, and commit.
