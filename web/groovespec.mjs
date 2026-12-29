// SPDX-License-Identifier: Apache-2.0
//
// The groovespec library for JavaScript, in a page or under Node. docs/javascript.md says
// how to use it. It needs groovespec-wasm.mjs beside it, and nothing else.
import instantiate from "./groovespec-wasm.mjs";

const REFUSED = 1;
const BAD_DECLARATION = 2;
const HIT_BYTES = 48; // struct Hit of binding.cpp
const MARKS = ["ppp", "pp", "p", "mp", "mf", "f", "ff", "fff"]; // as Dynamic of document.h orders them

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
  // A copy: a browser does not decode memory that can grow.
  return decoder.decode(wasm.HEAPU8.slice(start, start + size));
}

/** The library, once it is loaded: `load` promises one. */
class Library {
  #wasm;

  constructor(wasm) {
    this.#wasm = wasm;
  }

  /**
   * Performs a spec. With an engine's declaration, refuses what that engine cannot play as well.
   * Each text is a string, or a `Uint8Array` of UTF-8.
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

/** What one spec plays, or why it is refused: `perform` gives one. */
class Piece {
  #wasm;
  #at; // where the piece is in the library's memory, or 0
  #voices = []; // the names of each lane's voices

  /** The exact text of the result. `JSON.parse` rounds a whole number past 2^53. */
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
    const names = JSON.parse(textOf(wasm, wasm._gs_lanes(at), wasm._gs_lanes_size(at)));
    this.lanes = names.map(([lane]) => lane);
    this.#voices = names.map(([, voices]) => voices);
    const length = wasm._gs_length(at);
    if (length >= 0) this.length = length;
  }

  /**
   * The hits from `from` up to but not at `to`, both in whole notes from the start, in
   * order. Each has a `lane`, `at`, its time, a `level` and a `pulse`. The level is 1 for the strongest accent and 0 for
   * none, and pulses count from the start of the entry. A hit also has the `voice`, `step`,
   * `length`, in whole notes, and `dynamic` that it takes, each only where its lane gives one.
   * Blocks end to end give each hit once.
   */
  hitsBetween(from, to) {
    if (this.#at === 0)
      throw new Error(this.refused ? "a refused spec has no hits" : "this piece is closed");
    if (!Number.isFinite(from) || !Number.isFinite(to) || from < 0 || to < from)
      throw new RangeError("give two times in whole notes, the first 0 or later and not after the second");
    const wasm = this.#wasm;
    const count = wasm._gs_hits(this.#at, from, to);
    if (count === -1) throw new RangeError("this is too long to work out at once: more than 2^20 pulses");
    if (count < 0) throw new RangeError("this is too far on: past pulse 2^53 of a lane");
    const { buffer } = wasm.HEAPU8;
    const data = new DataView(buffer, wasm._gs_hits_data(this.#at), count * HIT_BYTES);
    const hits = [];
    for (let at = 0; at < data.byteLength; at += HIT_BYTES) {
      const lane = data.getInt32(at + 32, true);
      const hit = {
        lane: this.lanes[lane],
        at: data.getFloat64(at, true),
        level: data.getInt32(at + 36, true),
        pulse: data.getFloat64(at + 8, true),
      };
      const [step, length] = [data.getFloat64(at + 16, true), data.getFloat64(at + 24, true)];
      const [voice, dynamic] = [data.getInt32(at + 40, true), data.getInt32(at + 44, true)];
      if (voice >= 0) hit.voice = this.#voices[lane][voice];
      if (!Number.isNaN(step)) hit.step = step;
      if (!Number.isNaN(length)) hit.length = length;
      if (dynamic >= 0) hit.dynamic = MARKS[dynamic];
      hits.push(hit);
    }
    return hits;
  }

  /** Gives the piece's memory back. What it said can still be read. Calling it again does nothing. */
  close() {
    if (this.#at !== 0) this.#wasm._gs_close(this.#at);
    this.#at = 0;
  }
}
