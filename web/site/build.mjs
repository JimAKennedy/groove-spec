// SPDX-License-Identifier: Apache-2.0
//
//     node web/site/build.mjs <folder of groovespec.mjs> <folder for the site>
//
// Makes the site: files that any web server can serve, from any path.
import { build } from "esbuild";
import { execFileSync } from "node:child_process";
import {
  copyFileSync, existsSync, mkdirSync, readFileSync, readdirSync, rmSync, statSync, writeFileSync,
} from "node:fs";
import { basename, dirname, join, relative, resolve } from "node:path";
import { fileURLToPath } from "node:url";

import { chapterOf } from "./chapters.mjs";

const HERE = dirname(fileURLToPath(import.meta.url));
const ROOT = resolve(HERE, "../..");
const GUIDE = join(ROOT, "docs/guide");
const REFERENCES = join(ROOT, "docs/references.md");
const GITHUB = "https://github.com/JimAKennedy/groove-spec";

/** What a link in the chapter at `from` is on the page. Throws when it leads nowhere. */
export function pageLink(target, from = join(GUIDE, "x.md")) {
  if (/^(https?:|#)/.test(target)) return target;
  const [path, part] = target.split("#");
  const file = resolve(dirname(from), path);
  if (!file.startsWith(ROOT) || !existsSync(file))
    throw new Error(`${basename(from)}: there is nothing at ${target}`);
  const end = part ? `#${part}` : "";
  if (dirname(file) === GUIDE || file === REFERENCES) return basename(file).replace(/\.md$/, ".html") + end;
  const kind = statSync(file).isDirectory() ? "tree" : "blob";
  return `${GITHUB}/${kind}/main/${relative(ROOT, file)}${end}`;
}

/** What the site describes: { says, commit }, from what `git describe --tags --long` prints. */
export function describes(described) {
  const [, release, later, commit] = described.trim().match(/^(v\d+\.\d+\.\d+)-(\d+)-g([0-9a-f]+)$/) ?? [];
  if (!release) throw new Error(`cannot tell a release from "${described.trim()}"`);
  return { says: later === "0" ? release : `${release} and later changes`, commit };
}

function described() {
  const git = ["describe", "--tags", "--long", "--match", "v[0-9]*"];
  try {
    return describes(execFileSync("git", git, { cwd: ROOT, encoding: "utf8", stdio: "pipe" }));
  } catch (error) {
    throw new Error("the site says which release it describes, and there is none here: git fetch --tags", { cause: error });
  }
}

// The fonts are under the OFL, which lets anyone serve them with its text beside them.
const SERVED = ["MIT", "ISC", "BSD-2-Clause", "BSD-3-Clause", "Apache-2.0", "OFL-1.1"];
// These are only run, here and in CI. Nothing of them is served or kept in the repository.
const FOR_THE_BUILD = [...SERVED, "MPL-2.0", "PSF-2.0", "0BSD", "BlueOak-1.0.0", "CC0-1.0"];
// Astro installs sharp to resize pictures, and parts of it are under the LGPL. There are no pictures, and it is
// switched off in astro.config.mjs. The owner accepted it by name on 2026-12-28, and no other package of its kind.
const BY_NAME = /^@img\/sharp-/;
const LESSER = /^(Apache-2\.0 AND )?LGPL-3\.0-or-later( AND MIT)?$/;

const nameOf = (path) => path.replace(/^.*node_modules\//, "");

/** The names of the packages in `lock` whose licence is not one we take. */
export function refusedLicences(lock) {
  const taken = (name, { dev, license }) =>
    (dev ? FOR_THE_BUILD : SERVED).includes(license) || (dev && BY_NAME.test(name) && LESSER.test(license));
  return Object.entries(lock.packages)
    .filter(([path, each]) => path !== "" && !taken(nameOf(path), each))
    .map(([path, { license }]) => `${nameOf(path)}: ${license}`);
}

// A package that says its licence and leaves the text to another of the same project.
const TEXT_IS_IN = { "@pagefind/default-ui": "pagefind" };

/** The licence of a package as its folder has it: a file, or a folder of files. */
function licenceOf(name) {
  const folder = join(HERE, "node_modules", TEXT_IS_IN[name] ?? name);
  const found = readdirSync(folder).find((each) => /^licen[cs]e/i.test(each));
  if (!found) throw new Error(`${name} has no licence file to copy`);
  const path = join(folder, found);
  const files = statSync(path).isDirectory() ? readdirSync(path).sort().map((each) => join(path, each)) : [path];
  return files.map((each) => readFileSync(each, "utf8")).join("\n");
}

/** The text of notices.txt for the packages `names`. */
export function noticesOf(names, lock) {
  const parts = [...names].sort().map((name) => {
    const { version, license } = lock.packages[`node_modules/${name}`] ?? {};
    if (!version) throw new Error(`${name} is not in the lock file`);
    if (!SERVED.includes(license)) throw new Error(`${name} is served, and its licence is ${license}`);
    return `${name} ${version} (${license})\n\n${licenceOf(name)}`;
  });
  return ["The guide's pages contain these packages.\n", ...parts].join(`\n${"-".repeat(72)}\n\n`);
}

/** The packages that the live specs are made with. */
const ofThePage = (lock) => Object.entries(lock.packages).filter(([path, { dev }]) => path !== "" && !dev).map(([path]) => nameOf(path));

// Nothing is loaded from elsewhere, and nothing can be sent anywhere: connect-src is 'none'.
// The editor writes its own styles, which is all that 'unsafe-inline' is for.
const POLICY =
  "default-src 'none'; script-src 'self' 'wasm-unsafe-eval'; style-src 'self' 'unsafe-inline'; " +
  "img-src 'self' data:; connect-src 'none'; form-action 'none'; base-uri 'none'";

// The first thing on every page. The owner chose the words.
const NOTICE = `<aside class="notice" aria-label="About this site">
<p>Under construction and subject to change. Any music theory here is included for experimental purposes: always refer
to <a href="references.html">the references</a>.</p>
</aside>`;

function page({ title, main, chapters, version, here = "" }) {
  const links = chapters
    .map(({ file, title: name }, i) => {
      const current = file === here ? ' aria-current="page"' : "";
      return `<li><a href="${file}"${current}>${i + 1}. ${name}</a></li>`;
    })
    .join("\n");
  return `<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta http-equiv="Content-Security-Policy" content="${POLICY}">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="color-scheme" content="light dark">
<title>${title} - Groove spec</title>
<link rel="icon" href="data:,">
<link rel="stylesheet" href="style.css">
<script type="module" src="main.js"></script>
</head>
<body>
${NOTICE}
<header>
<a class="home" href="index.html">Groove spec</a>
<nav aria-label="Guide">
<details>
<summary>Chapters</summary>
<ol>
${links}
</ol>
</details>
<a href="workspace.html"${here === "workspace.html" ? ' aria-current="page"' : ""}>Empty page</a>
<a href="references.html"${here === "references.html" ? ' aria-current="page"' : ""}>References</a>
</nav>
</header>
<main>
${main}
</main>
<footer>
<span>This describes ${version.says}, at <a href="${GITHUB}/commit/${version.commit}">${version.commit}</a>.</span>
<a href="${GITHUB}">The repository</a>
<a href="notices.txt">Licences</a>
</footer>
</body>
</html>
`;
}

async function buildSite(moduleFolder, out) {
  const lock = JSON.parse(readFileSync(join(HERE, "package-lock.json"), "utf8"));
  const refused = refusedLicences(lock);
  if (refused.length > 0) throw new Error(`licences to look at first: ${refused.join("; ")}`);

  const chapters = readdirSync(GUIDE)
    .filter((name) => name.endsWith(".md"))
    .sort()
    .map((name) => {
      const path = join(GUIDE, name);
      const made = chapterOf(readFileSync(path, "utf8"), (target) => pageLink(target, path));
      return { ...made, file: name.replace(/\.md$/, ".html") };
    });

  const version = described();
  const pageOf = (parts) => page({ ...parts, chapters, version });

  rmSync(out, { recursive: true, force: true });
  mkdirSync(out, { recursive: true });
  const write = (name, text) => writeFileSync(join(out, name), text);
  for (const [i, { file, title, html }] of chapters.entries()) {
    const next = chapters[i + 1];
    const onward = next ? `<p class="next"><a href="${next.file}">Next: ${next.title}</a></p>` : "";
    write(file, pageOf({ title, main: `<article>${html}${onward}</article>`, here: file }));
  }
  const paths = [...new Set(chapters.map(({ path }) => path.name))].map((name) => {
    const on = chapters.filter(({ path }) => path.name === name);
    const list = on.map(({ file, title }) =>
      `<li value="${chapters.findIndex((each) => each.file === file) + 1}"><a href="${file}">${title}</a></li>`);
    return `<h2>${name}</h2>\n<p>${on[0].path.says}</p>\n<ol class="chapters">\n${list.join("\n")}\n</ol>`;
  });
  write("index.html", pageOf({ title: "The guide", main: `<article>
<h1>Write grooves as text</h1>
<p>A groove spec is a text that says what each drum plays, exactly. This guide teaches you to write one. Every
example can be changed, seen and heard on the page.</p>
<p>Start at the first chapter. If you know the language already, the <a href="workspace.html">empty page</a> is
yours to write on.</p>
${paths.join("\n")}
</article>` }));
  write("workspace.html", pageOf({ title: "Empty page", here: "workspace.html", main: `<article>
<h1>Your own spec</h1>
<p>What you write here is kept in this browser and sent nowhere. Save it as a file to keep it for good.</p>
<div id="workspace"><noscript>This page needs JavaScript.</noscript></div>
</article>` }));
  const { title, html } = chapterOf(readFileSync(REFERENCES, "utf8"), (target) => pageLink(target, REFERENCES));
  write("references.html", pageOf({ title, here: "references.html", main: `<article class="references">${html}</article>` }));
  write("notices.txt", noticesOf(ofThePage(lock), lock));

  for (const name of ["groovespec.mjs", "groovespec-wasm.mjs"])
    copyFileSync(join(moduleFolder, name), join(out, name));
  copyFileSync(join(HERE, "src/style.css"), join(out, "style.css"));
  await build({
    entryPoints: [join(HERE, "src/main.js")],
    outfile: join(out, "main.js"),
    bundle: true,
    minify: true,
    format: "esm",
    target: "es2022",
    external: ["./groovespec.mjs"],
    legalComments: "none", // they are in notices.txt
    logLevel: "warning",
  });
}

if (process.argv[1] === fileURLToPath(import.meta.url)) {
  const [moduleFolder, out] = process.argv.slice(2);
  if (!out) {
    console.error("usage: node build.mjs <folder of groovespec.mjs> <folder for the site>");
    process.exit(2);
  }
  await buildSite(resolve(moduleFolder), resolve(out));
}
