// SPDX-License-Identifier: Apache-2.0
// What a page of the site may do. Nothing comes from another site and nothing goes to one.
import { createHash } from "node:crypto";

// The scripts that stand in a page, each by its hash: five of Starlight 0.43.3, and one of astro.config.mjs. The build stops at any other, so an update
// that changes one is looked at before its new hash is written here.
const NAMED = {
  "ours, for a browser that keeps nothing": "sha256-E3N7e8/oDHWTHDkPzBI/DMPRdjI9Y8YugG7ffv4j6eg=",
  "light or dark, before the page is drawn": "sha256-CucRf0bf0xYD/oKdMuRRn1yhi9AJeUlkP4LSbkp47Ls=",
  "the keys that open the search, as this machine names them": "sha256-f/zAUE74ucc3JYp4r4QQvkJofoQdkOIhHYK+jeZ6eko=",
  "where the switch between light and dark stands": "sha256-yiTapURQAzVYqJIJXL03Gepg/022hHZUVvS4f8isCN8=",
  "which groups of the sidebar were open": "sha256-wX2yOADeV+NMngflD5uYi3vl50SHC4sfM1EmylVjlX4=",
  "how far the sidebar was scrolled": "sha256-7eCV4jtsr4t4knb3c4FCRPeu7GGZeOUGE3XvWix0XOQ=",
};

// - 'wasm-unsafe-eval' lets the library and the search run their WebAssembly, and no text as a program.
// - The editor and Starlight write their own styles, which is all that 'unsafe-inline' is for.
// - The search asks this site for its index, which is all that connect-src is for.
const policyOf = (hashes) => [
  "default-src 'none'",
  ["script-src 'self' 'wasm-unsafe-eval'", ...hashes.map((hash) => `'${hash}'`)].join(" "),
  "style-src 'self' 'unsafe-inline'", "font-src 'self'", "img-src 'self' data:", "connect-src 'self'",
  "form-action 'none'", "base-uri 'none'",
].join("; ");

/** The page with its policy as the first thing in its head. Throws at a script that is not named above. */
export function withPolicy(html) {
  if (!/<head>/.test(html)) throw new Error("a page with no head");
  const handler = html.match(/<[a-z][^<>]*\s(on[a-z]+)\s*=/i);
  if (handler) throw new Error(`an element with ${handler[1]}, which the policy refuses`);
  const hashes = [...html.matchAll(/<script\b([^>]*)>([^]*?)<\/script\s*>/gi)]
    .filter(([, attributes]) => !/\ssrc\s*=/i.test(attributes))
    .map(([, , text]) => {
      const hash = `sha256-${createHash("sha256").update(text).digest("base64")}`;
      if (!Object.values(NAMED).includes(hash))
        throw new Error(`a script that policy.mjs does not name, ${hash}: ${text.trim().slice(0, 300)}`);
      return hash;
    });
  const meta = `<meta http-equiv="Content-Security-Policy" content="${policyOf([...new Set(hashes)])}">`;
  return html.replace("<head>", () => `<head>${meta}`);
}
