// SPDX-License-Identifier: Apache-2.0
import { docsSchema } from "@astrojs/starlight/schema";
import { defineCollection } from "astro:content";

import { guide } from "./guide.mjs";

export const collections = { docs: defineCollection({ loader: guide(), schema: docsSchema() }) };
