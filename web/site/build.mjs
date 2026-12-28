// SPDX-License-Identifier: Apache-2.0
//
//     node web/site/build.mjs <folder of groovespec.mjs> <folder for the site>
//
// Makes the site: files for a web server to serve under /groove-spec, as GitHub Pages does.
import { build as buildPages } from "astro";
import { build as bundle } from "esbuild";
import { copyFileSync, cpSync, readFileSync, readdirSync, rmSync, statSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";

import { withPolicy } from "./policy.mjs";

export { describes, pageLink } from "./pages.mjs";

const HERE = dirname(fileURLToPath(import.meta.url));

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

// What reaches a reader without the bundler of the pages seeing it: the search, whose files Pagefind writes.
const UNSEEN = ["pagefind", "@pagefind/default-ui"];

/** Takes down which packages the scripts and styles of the pages are made from. */
const watching = (served) => ({
  name: "groovespec:what-is-served",
  generateBundle(_, files) {
    for (const { type, moduleIds = [] } of Object.values(files)) {
      if (type !== "chunk" || this.environment.name !== "client") continue;
      for (const id of moduleIds) {
        const [, name] = id.match(/.*\/node_modules\/((?:@[^/]+\/)?[^/]+)\//) ?? [];
        if (name) served.add(name);
      }
    }
  },
});

// What Starlight 0.43.3 writes, and what a page of ours has in its place.
const MENDS = [
  // It says "dark" until its script has run. Without the word the page is as the reader's system is.
  [/(<html\b[^>]*) data-theme="dark"/, "$1"],
];

function mended(html) {
  return MENDS.reduce((page, [from, to]) => {
    if (!from.test(page)) throw new Error(`Starlight no longer writes ${from}: see whether it still has to be mended`);
    return page.replace(from, to);
  }, html);
}

async function buildSite(moduleFolder, out) {
  const lock = JSON.parse(readFileSync(join(HERE, "package-lock.json"), "utf8"));
  const refused = refusedLicences(lock);
  if (refused.length > 0) throw new Error(`licences to look at first: ${refused.join("; ")}`);

  const live = Object.entries(lock.packages).filter(([path, { dev }]) => path !== "" && !dev).map(([path]) => nameOf(path));
  const served = new Set([...live, ...UNSEEN, "@astrojs/starlight"]);
  process.env.ASTRO_TELEMETRY_DISABLED = "1"; // it would tell Astro's makers about each build
  // Astro finds its packages from the folder it builds in, so that has to be beside them. The site is moved after.
  const beside = join(HERE, "node_modules/.site");
  await buildPages({ root: HERE, outDir: beside, cacheDir: join(HERE, "node_modules/.astro"), logLevel: "warn", vite: { plugins: [watching(served)] } });
  rmSync(out, { recursive: true, force: true });
  cpSync(beside, out, { recursive: true });
  rmSync(beside, { recursive: true });

  for (const name of readdirSync(out).filter((each) => each.endsWith(".html"))) {
    const html = mended(readFileSync(join(out, name), "utf8"));
    writeFileSync(join(out, name), withPolicy(html));
  }
  writeFileSync(join(out, "notices.txt"), noticesOf(served, lock));
  for (const name of ["groovespec.mjs", "groovespec-wasm.mjs"])
    copyFileSync(join(moduleFolder, name), join(out, name));
  await bundle({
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
