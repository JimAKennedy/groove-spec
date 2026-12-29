// SPDX-License-Identifier: Apache-2.0
// What the site is made of: the chapters of docs/guide/, the pages of docs/reference/, the references, and two pages of its own.
import { execFileSync } from "node:child_process";
import { existsSync, readFileSync, readdirSync, statSync } from "node:fs";
import { basename, dirname, join, relative, resolve } from "node:path";
import { fileURLToPath } from "node:url";

import { chapterOf } from "./chapters.mjs";

export const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "../..");
const GUIDE = join(ROOT, "docs/guide");
const REFERENCE = join(ROOT, "docs/reference");
const REFERENCES = join(ROOT, "docs/references.md");
export const BASE = "/groove-spec"; // where GitHub Pages has the site
export const GITHUB = "https://github.com/JimAKennedy/groove-spec";

/** What a link in the chapter at `from` is on the page. Throws when it leads nowhere. */
export function pageLink(target, from = join(GUIDE, "x.md")) {
  if (/^(https?:|#)/.test(target)) return target;
  const [path, part] = target.split("#");
  const file = resolve(dirname(from), path);
  if (!file.startsWith(ROOT) || !existsSync(file))
    throw new Error(`${basename(from)}: there is nothing at ${target}`);
  const end = part ? `#${part}` : "";
  if ([GUIDE, REFERENCE].includes(dirname(file)) || file === REFERENCES) return basename(file).replace(/\.md$/, ".html") + end;
  const kind = statSync(file).isDirectory() ? "tree" : "blob";
  return `${GITHUB}/${kind}/main/${relative(ROOT, file)}${end}`;
}

/** What the site describes: { says, commit }, from what `git describe --tags --long` prints. */
export function describes(described) {
  const [, release, later, commit] = described.trim().match(/^(v\d+\.\d+\.\d+)-(\d+)-g([0-9a-f]+)$/) ?? [];
  if (!release) throw new Error(`cannot tell a release from "${described.trim()}"`);
  return { says: later === "0" ? release : `${release} and later changes`, commit };
}

export function described() {
  const git = ["describe", "--tags", "--long", "--match", "v[0-9]*"];
  try {
    return describes(execFileSync("git", git, { cwd: ROOT, encoding: "utf8", stdio: "pipe" }));
  } catch (error) {
    throw new Error("the site says which release it describes, and there is none here: git fetch --tags", { cause: error });
  }
}

function read(path) {
  const { html, ...more } = chapterOf(readFileSync(path, "utf8"), (target) => pageLink(target, path));
  // Starlight writes the title, and a list of the headings.
  const body = html.replace(/<h1>[^]*?<\/h1>\n?/, "");
  const headings = [...body.matchAll(/<h2 id="([^"]+)">([^]*?)<\/h2>/g)]
    .map(([, slug, text]) => ({ depth: 2, slug, text: text.replace(/<[^>]+>/g, "") }));
  return { ...more, id: basename(path, ".md"), html: body, headings };
}

/** The chapters in their order: { id, title, path, html, headings }. */
export const chapters = () =>
  readdirSync(GUIDE).filter((name) => name.endsWith(".md")).sort().map((name) => read(join(GUIDE, name)));

const IN_ORDER = ["declaration", "refusals", "cpp-interface", "javascript-interface"];

/** The pages under "Reference", which tools/make_reference.py makes, likewise. */
export function reference() {
  const there = readdirSync(REFERENCE).filter((name) => name.endsWith(".md")).map((name) => basename(name, ".md"));
  const odd = [...there, ...IN_ORDER].filter((id) => !there.includes(id) || !IN_ORDER.includes(id));
  if (odd.length > 0) throw new Error(`docs/reference/ and the order of its pages differ in ${odd.join(", ")}`);
  return IN_ORDER.map((id) => read(join(REFERENCE, `${id}.md`)));
}

function front(all) {
  const paths = [...new Set(all.map(({ path }) => path.name))].map((name) => {
    const on = all.filter(({ path }) => path.name === name);
    const list = on.map((each) => `<li value="${all.indexOf(each) + 1}"><a href="${each.id}.html">${each.title}</a></li>`);
    const slug = name.toLowerCase().replace(/[^a-z0-9]+/g, "-");
    return { slug, name, html: `<h2 id="${slug}">${name}</h2>\n<p>${on[0].path.says}</p>\n<ol class="chapters">\n${list.join("\n")}\n</ol>` };
  });
  return {
    id: "index",
    title: "Write grooves as text",
    html: `<p>A groove spec is a text that says what each drum plays, exactly. This guide teaches you to write one. Every
example can be changed, seen and heard on the page.</p>
<p>Start at the first chapter. If you know the language already, the <a href="workspace.html">empty page</a> is
yours to write on.</p>
${paths.map(({ html }) => html).join("\n")}`,
    headings: paths.map(({ slug, name }) => ({ depth: 2, slug, text: name })),
  };
}

const EMPTY = {
  id: "workspace",
  title: "Your own spec",
  html: `<p>What you write here is kept in this browser and sent nowhere. Save it as a file to keep it for good.</p>
<div id="workspace" class="not-content"><noscript>This page needs JavaScript.</noscript></div>`,
  headings: [],
};

const NOWHERE = {
  id: "404", // GitHub Pages shows it at any address that is not there, so its link starts from the root
  title: "There is no such page",
  html: `<p>The chapters are in the list, and the guide starts at <a href="${BASE}/index.html">its first page</a>.</p>`,
  headings: [],
};

/** Every page of the site. */
export function pages() {
  const all = chapters();
  return [front(all), ...all, ...reference(), EMPTY, read(REFERENCES), NOWHERE];
}
