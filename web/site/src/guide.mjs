// SPDX-License-Identifier: Apache-2.0
// Gives Starlight the pages as pages.mjs makes them, from Markdown that stays in docs/.
import { pages } from "../pages.mjs";

export const guide = () => ({
  name: "guide",
  async load({ store, parseData }) {
    store.clear();
    for (const { id, title, html, headings } of pages())
      store.set({
        id,
        data: await parseData({ id, data: { title } }),
        filePath: `src/content/docs/${id}.md`, // Starlight wants one, and shows it nowhere
        rendered: { html, metadata: { headings } },
      });
  },
});
