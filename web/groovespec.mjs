// SPDX-License-Identifier: Apache-2.0
//
// The groovespec library for JavaScript, in a page or under Node. docs/javascript.md says
// how to use it. It needs groovespec-wasm.mjs beside it, and nothing else.
import instantiate from "./groovespec-wasm.mjs";

const REFUSED = 1;
const BAD_DECLARATION = 2;

let loading;

/** A promise of the library. It is made once, however often this is called. */
export function load() {
  loading ??= instantiate().then((wasm) => new Library(wasm));
  return loading;
}

const encoder = new TextEncoder();
const decoder = new TextDecoder("utf-8", { fatal: true, ignoreBOM: true });

function bytesOf(text, what) {
  if (typeof text === "string") return encoder.encode(text);
  if (text instanceof Uint8Array) return text;
  throw new TypeError(`${what} must be a string or a Uint8Array`);
}

function textOf(wasm, start, size) {
  return decoder.decode(wasm.HEAPU8.subarray(start, start + size));
}

class Library {
  #wasm;

  constructor(wasm) {
    this.#wasm = wasm;
  }

  /**
   * Performs a spec. With an engine's declaration, refuses what that engine cannot play.
   * Close the piece when done with it. Throws when the declaration is itself wrong.
   */
  perform(text, declaration) {
    const wasm = this.#wasm;
    const spec = bytesOf(text, "a spec");
    const engine = declaration === undefined ? null : bytesOf(declaration, "a declaration");
    // Memory can move when it grows, so HEAPU8 is read afresh after every call.
    const copied = (bytes) => {
      if (bytes === null) return 0;
      const at = wasm._malloc(bytes.length + 1); // one more, so that none is not null
      if (at === 0) throw new RangeError("there is not enough memory for this text");
      wasm.HEAPU8.set(bytes, at);
      return at;
    };
    let specAt = 0;
    let engineAt = 0;
    let made;
    try {
      specAt = copied(spec);
      engineAt = copied(engine);
      made = wasm._gs_perform(specAt, spec.length, engineAt, engine?.length ?? 0);
    } finally {
      wasm._free(specAt);
      wasm._free(engineAt);
    }
    if (wasm._gs_state(made) === BAD_DECLARATION) {
      const fault = textOf(wasm, wasm._gs_json(made), wasm._gs_json_size(made));
      wasm._gs_close(made);
      throw new Error(fault);
    }
    return new Piece(wasm, made);
  }
}

class Piece {
  #wasm;
  #at; // where the piece is in the library's memory, or 0

  /** The exact text of the result. JSON.parse rounds a whole number past 2^53. */
  json;
  /** What is wrong with the spec, or null: each with a line, a column and a reason. */
  refused = null;
  /** What the spec plays, as `groovespec json` prints it, or null when it is refused. */
  performance = null;
  /** The names of the lanes, in the order of the spec. */
  lanes = [];
  /** The length of an arrangement in whole notes, or null for what loops for ever. */
  length = null;

  constructor(wasm, at) {
    this.#wasm = wasm;
    this.#at = at;
    this.json = textOf(wasm, wasm._gs_json(at), wasm._gs_json_size(at));
    const result = JSON.parse(this.json);
    if (wasm._gs_state(at) === REFUSED) {
      this.refused = result.refused;
      this.close();
      return;
    }
    this.performance = result;
    this.lanes = JSON.parse(textOf(wasm, wasm._gs_lanes(at), wasm._gs_lanes_size(at)));
    const length = wasm._gs_length(at);
    if (length >= 0) this.length = length;
  }

  /** Gives the piece's memory back. What it said can still be read. */
  close() {
    if (this.#at !== 0) this.#wasm._gs_close(this.#at);
    this.#at = 0;
  }
}
