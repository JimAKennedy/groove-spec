// SPDX-License-Identifier: Apache-2.0
// node run_node.mjs <groovespec.mjs>: a question on each line of standard input, an answer
// on each line of standard output.
import { createInterface } from "node:readline";
import { pathToFileURL } from "node:url";

import { answer } from "./answer.mjs";

const { load } = await import(pathToFileURL(process.argv[2]));
const groovespec = await load();
for await (const line of createInterface({ input: process.stdin }))
  process.stdout.write(`${JSON.stringify(answer(groovespec, JSON.parse(line)))}\n`);
