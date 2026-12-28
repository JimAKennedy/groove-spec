---
class: gated
---

# M014/S01 — plan: every page says what it is, and where its sources are

**Slice:** `M014/S01` in `docs/plans/guide/ledger.md`
**Design:** approved in chat on 2026-12-28, and recorded in `M014-decisions.md`

## Task status

- [x] Task 1 — The bibliography, and the check that citations lead to it
- [ ] Task 2 — The references page and the notice on the site, and the slice closed

## Definition of Done

- [ ] Every page of the site, the first page, the empty page and the references among them, shows the approved notice above its content, with a link to the references, and a page added later has it without anyone remembering
- [ ] The notice can be read without JavaScript, by a screen reader, in light and dark, on a phone and on paper, and does not cover what is under it
- [ ] The site has a page of references. It lists every work cited in the guide, the README, the language design, the examples, the conformance cases and the code, each marked as checked or not yet checked
- [ ] The page says that nothing there is original research, and that the works and not this site are to be relied on
- [ ] `M014-downloads.md` lists every work and link on that page, with where to get each and the file name to save it under, and says which cannot be had, so that the owner can download them
- [ ] `research-provenance` runs in CI over the documents, the README and the examples' READMEs, and has been seen to fail on a citation with no entry

## Validation

| Token | Command |
|---|---|
| `format` | `pre-commit run --all-files` |
| `doc-discipline` | `cmake -S examples/midi-engine -B build-docs -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TOOLS=ON && cmake --build build-docs --parallel && jk-standards all && python3 tools/check_documented.py` |
| `conformance` | `python3 tools/run_conformance.py && cmake -S . -B build-command -DCMAKE_BUILD_TYPE=Release -DGROOVESPEC_BUILD_TESTS=OFF && cmake --build build-command --parallel && python3 tools/compare_command.py build-command/tools/groovespec/groovespec` |
| `wasm` | `emcmake cmake -S . -B build-wasm -DCMAKE_BUILD_TYPE=Release && cmake --build build-wasm --parallel && ctest --test-dir build-wasm --output-on-failure --no-tests=error` |
| `guide` | `python3 tools/check_guide.py` |

Every task runs every token whose script exists before its commit, those of no slice here included, since CI does. `references` has none until S02.

## Task 1 — The bibliography, and the check that citations lead to it

**Closes:** GG63, GG74, and the document of GG62.
**Files:** `docs/references.md`, `jk-standards.yaml`, `skills-lock.json`, `.pre-commit-config.yaml`, `.github/docs-drift-map.yml`, the READMEs of the three example collections, `docs/language-design.md`, `M014-downloads.md`.
**Consumes:** the sources sections of the three READMEs, and the citations in the language design, the cases and the code.
**Produces:** entries `<span id="ref-NAME-YEAR"></span>`, whose ids are never changed, for chapters and documents to link to, and for Task 2 to make a page of.

1. Configure `research_provenance` with `docs/references.md` as `bib_file`, before the file exists, over `docs`, `README.md` and the examples' READMEs. Run the check: it fails for want of the file.
2. Write `docs/references.md`: `provenance: research`, the sentence that nothing is original research, the works by subject, those known only through another work apart, and an attribution note. Each entry has authors, year, title, place, link, what it is cited for, and "Not yet checked".
3. Turn the source lists of the READMEs into links to the entries, keeping which part of a work was used. Link the citations in the language design. The two dead addresses go with the lists.
4. Run the check: it passes. Misspell one link in a README: it fails there. Take out the provenance sentence: it fails. Put both back.
5. Add the skill `research-provenance` to `skills-lock.json` by `jk-standards install-skills`, and the check's hook to `.pre-commit-config.yaml`. `install-skills --check` passes.
6. Map the READMEs to `docs/references.md` in the drift map.
7. Compare the ids of the page with `M014-downloads.md` in both directions, by a script that is not kept, and complete the list.
8. Every token, evidence, commit.

## Task 2 — The references page and the notice on the site, and the slice closed

**Closes:** GG60, GG61, GG62.
**Files:** `web/site/build.mjs`, `web/site/src/style.css`, `web/site/test/browser.mjs`, `web/site/test/page.mjs`, `web/site/test/unit.mjs`, `tools/check_guide.py`, plans.
**Consumes:** `docs/references.md` from Task 1, and `chapterOf`, which makes a page of any Markdown.
**Produces:** `references.html`, and a notice in the template of every page.

1. `tools/check_guide.py` tells the tests the folder of the built site. `PAGES` in `browser.mjs` becomes every HTML file in it, so that all tests of all pages take in a new one.
2. Tests, seen failing: on every page the notice is the first thing in the body, says the approved text, and its link leads to the references. It is there without JavaScript, in print and at 360 pixels, and overlaps nothing. The page of references has every id of `docs/references.md`, and each link to a `ref-` in any page leads to an element there. `pageLink` turns `../references.md` into `references.html`, and keeps what follows a `#`.
3. `build.mjs`: the page, the menu and the notice. `style.css`: its look. The tests pass, those for accessibility faults in both colour schemes and for width among them.
4. Look at the pages, on a wide screen, on a phone, in the dark and as print.
5. Every token, evidence, the ledger's boxes and rows, commit.
