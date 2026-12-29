// SPDX-License-Identifier: Apache-2.0
import starlight from "@astrojs/starlight";
import { defineConfig, passthroughImageService } from "astro/config";

import { BASE, GITHUB, chapters, reference } from "./pages.mjs";

const all = chapters();
const paths = [...new Set(all.map(({ path }) => path.name))];
const STORAGE = `for (const name of ["localStorage", "sessionStorage"])
  try { window[name]; } catch { Object.defineProperty(window, name, { value: undefined }); }`;

export default defineConfig({
  site: "https://jimakennedy.github.io",
  base: BASE,
  build: { format: "file" }, // 01-a-first-rhythm.html, as the addresses have always been
  image: { service: passthroughImageService() }, // so that sharp is never run
  vite: { build: { assetsInlineLimit: 0 } }, // a font inside a stylesheet is refused by the policy
  integrations: [
    starlight({
      title: "Groove spec",
      titleDelimiter: "-",
      description: "A guide to writing drum rhythms as text, with examples to change, see and hear.",
      social: [{ icon: "github", label: "The repository", href: GITHUB }],
      components: { Banner: "./src/components/Banner.astro", Footer: "./src/components/Footer.astro" },
      customCss: ["./src/style.css"],
      expressiveCode: false, // the live specs have an editor of their own
      head: [
        // Where a browser refuses to keep anything, merely naming the storage is an error. Starlight looks whether it is
        // there, so there it is taken away.
        { tag: "script", content: STORAGE },
        { tag: "script", attrs: { type: "module", src: `${BASE}/main.js` } },
      ],
      sidebar: [
        ...paths.map((name) => ({
          label: name,
          items: all.flatMap(({ id, title, path }, i) => (path.name === name ? [{ label: `${i + 1}. ${title}`, slug: id }] : [])),
        })),
        { label: "Reference", items: reference().map(({ id, title }) => ({ label: title, slug: id })) },
        { label: "Empty page", slug: "workspace" },
        { label: "References", slug: "references" },
      ],
    }),
  ],
});
