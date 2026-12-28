---
class: gated
---

# How to cite a work

For anyone who adds a statement about music, a study of a piece, or a method from a paper. The works are listed in the
[references](references.md).

## When a source is needed

- **A statement about a work, a person, a place, a tradition or a published method** needs a source, with its page or section.
- **A number, a scale or a rhythm taken from a work** needs one too, in the file that has it: the `comment` of a spec, the `source` of a
  conformance case, or a comment in the code.
- **A choice made here** is called one. "The tempo is chosen here" is enough.
- **A remark on how a rhythm feels** needs none. The references page says that such remarks are ours.

If you cannot find a source that you can open, leave the statement out.

## Adding one

1. **Open the work,** and read the page that you want to cite. A search result, an abstract or another author's summary is not the work.
2. **Write what the page says,** and no more. Copy numbers from the page, and compare them again once the spec is written. When two sources
   differ, or a source contradicts itself, say so where you use it.
3. **Name it by surname and year,** then the page: `Haynes (2009), p. 17`. In Markdown, link the name to the entry:
   `[Haynes (2009)](references.md#ref-haynes-2009)`. The check of the references finds works by this form.
4. **Add an entry** to the references, if there is none:

   ```markdown
   - <span id="ref-haynes-2009"></span>Haynes, Winston Gregory, II (2009). *Title*. Publisher. <https://…>\
     *Cited for:* what it is cited for, in the [page that cites it](page.md). **Checked on 2026-12-28** against the whole work.
   ```

5. **Run the check:** `python3 tools/check_references.py`.

Don't put a copy of a work, or a passage or figure from it, into this repository. It is public, and most of the works are in copyright.

## What "checked" means

An entry ends with one of these, and with the day:

| Verdict | It says that |
|---|---|
| `against the whole work.` | All of it was at hand. Its authors, title, year and place agree with the entry, and it treats what we cite it for |
| `against part of the work: …` | Only what is named was opened, such as some pages |
| `against a record of the work: …` | The work itself was not seen, and only what a library or a database says of it |

A work that you know only through another goes under "Known only through another work". It has no verdict of its own, and says
`*As quoted in*` with a link to the entry of the work that you read.

Opening a work and comparing a claim with its page are two things. The verdict is about the first. For the second, look at the page each time you
write or change a claim. A program can do neither of them.

## What the checks find

| Check | Finds | When |
|---|---|---|
| `tools/check_references.py` | A work named anywhere that has no entry, an entry without a verdict, an entry that nothing cites, a page that names a work without a link to its entry, and the address of a paper that no entry has | On every change |
| `research-provenance` of jk-standards | A link to an entry that is not there, and a page of research that does not say what is ours | On every change |
| `doc-drift` of jk-standards | A new or changed study when the references were not touched | On every change |
| `tools/report_links.py` | Links that no longer lead to a page | Each week |

None of them finds a work that is named without its year, a claim that names no work, or a claim that its source does not support. Those are for a reader to find.

**Exceptions.** Something can look like a work and be none, such as a piece of music with its year. Put `reference-ok:` and the reason in the same
paragraph. In Markdown that is a comment, `<!-- reference-ok: the years are those of the pieces -->`. In a JSON file it stands in the same
string, in square brackets. When a change to a study takes nothing new from any work, say so in a commit: `Docs-Not-Affected: docs/references.md: <reason>`.

## When a link has died

The weekly report keeps one GitHub issue, opened when a link dies and closed when all are well. It stops nobody from merging.

- **Gone:** find the work at a new address, and compare it with the entry before you change the link. If it is nowhere, look for another work that supports the
  claim. Failing that, take the claim out.
- **No answer:** wait. Look into it when the link has been there for some weeks.
- **Refuses programs:** the page is probably there. Open it yourself now and then.

To see the report at any time, run `python3 tools/report_links.py`. For a single address, put it after the command.
