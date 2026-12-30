// SPDX-License-Identifier: Apache-2.0
// Plays one box at a time. A timer asks the library for the hits a little ahead of the
// audio clock, and each is started at its exact time on that clock.
import { Clock } from "./clock.js";
import { loudnessOf, soundOf } from "./drums.js";

const AHEAD = 0.15; // seconds
const AHEAD_UNSEEN = 1.6; // a page that is not looked at gets a timer once a second
const EVERY = 30; // milliseconds
const SOON = 0.06; // seconds from pressing play to the first hit
const RELEASE = 0.012; // seconds, in which a note that ends dies away, so that it does not click
const MOST_HITS = 500; // to start at once

export class Player {
  #audio = null;
  #out;
  #sounds = new Map(); // by drum
  #lanes = new Map(); // a gain for each lane that has played
  #sources = new Set(); // started, and not over yet
  #held = new Map(); // by lane, its last note, until the next one ends it: { source, loudness, ends }
  #playing = null; // { box, clock, done, timer }

  constructor() {
    document.addEventListener("visibilitychange", () => this.#more());
  }

  get box() {
    return this.#playing?.box ?? null;
  }

  /**
   * Plays the piece of `box` from `place`, in whole notes. A box has `piece`, `muted`,
   * `bpm`, its `drums`, `sound(hit)`, its { drum, speed, lasts }, `moved(place)` for each picture while it plays, and `stopped(why)`.
   */
  play(box, place) {
    if (this.#playing && this.#playing.box !== box) this.stop();
    this.#silence();
    this.#audio ??= this.#open();
    this.#audio.resume();
    // Before the clock is read, since on a slow machine it takes longer than SOON.
    for (const drum of box.drums) this.#soundOf(drum);
    const clock = new Clock(this.#audio.currentTime + SOON, place, box.bpm);
    this.#playing = { box, clock, done: place, timer: setInterval(() => this.#more(), EVERY) };
    this.mute(box.muted);
    this.#more();
    this.#show();
  }

  stop(why = null) {
    if (!this.#playing) return;
    const { box } = this.#playing;
    this.#silence();
    box.stopped(why);
  }

  /** Changes the tempo from the first hit that has not been sent out. */
  tempo(bpm) {
    this.#playing?.clock.change(this.#playing.done, bpm);
  }

  mute(muted) {
    for (const [lane, gain] of this.#lanes) gain.gain.value = muted.has(lane) ? 0 : 1;
  }

  #open() {
    const audio = new AudioContext({ latencyHint: "interactive" });
    this.#out = new DynamicsCompressorNode(audio, { threshold: -8, ratio: 8, attack: 0.002, release: 0.1 });
    this.#out.connect(audio.destination);
    return audio;
  }

  #silence() {
    clearInterval(this.#playing?.timer);
    this.#playing = null;
    for (const source of this.#sources) source.stop();
    this.#sources.clear();
    this.#held.clear();
  }

  #more() {
    if (!this.#playing) return;
    const { box, clock, done } = this.#playing;
    const { piece } = box;
    const now = this.#audio.currentTime;
    if (piece.length !== null && done >= piece.length) {
      if (now >= clock.when(done)) this.stop();
      return;
    }
    // A timer that came too late leaves a gap, and not all that was missed at once.
    if (clock.when(done) < now) clock.hold(done, now + SOON);
    let until = clock.at(now + (document.hidden ? AHEAD_UNSEEN : AHEAD));
    if (piece.length !== null) until = Math.min(until, piece.length);
    if (until > done) {
      let hits;
      try {
        hits = piece.hitsBetween(done, until);
      } catch (error) {
        if (!(error instanceof RangeError)) throw error;
        return this.stop("There are too many pulses here to play.");
      }
      if (hits.length > MOST_HITS) return this.stop("There are too many hits here to play.");
      for (const hit of hits) this.#start(box, hit, clock);
      this.#playing.done = until;
    }
  }

  #start(box, hit, clock) {
    const { lane, at, level, dynamic } = hit;
    const { drum, speed, lasts } = box.sound(hit);
    const when = clock.when(at);
    const source = new AudioBufferSourceNode(this.#audio, { buffer: this.#soundOf(drum), playbackRate: speed });
    const loudness = new GainNode(this.#audio, { gain: loudnessOf(level, dynamic) });
    source.connect(loudness).connect(this.#gainOf(lane, box.muted));
    source.lane = lane; // for a test to read
    source.onended = () => this.#sources.delete(source);
    this.#sources.add(source);
    source.start(when);
    // A lane is one line: a note is over when the next one begins.
    const before = this.#held.get(lane);
    if (before && before.ends > when) this.#end(before, when);
    this.#held.delete(lane);
    if (lasts === undefined) return;
    const note = { source, loudness };
    this.#end(note, clock.when(at + lasts));
    this.#held.set(lane, note);
  }

  /** Ends a note at `when`, or sooner than it was going to. */
  #end(note, when) {
    note.ends = when;
    note.loudness.gain.setTargetAtTime(0, when, RELEASE);
    note.source.stop(when + 6 * RELEASE);
  }

  #soundOf(drum) {
    if (!this.#sounds.has(drum)) {
      const samples = soundOf(drum, this.#audio.sampleRate);
      const buffer = this.#audio.createBuffer(1, samples.length, this.#audio.sampleRate);
      buffer.copyToChannel(samples, 0);
      this.#sounds.set(drum, buffer);
    }
    return this.#sounds.get(drum);
  }

  #gainOf(lane, muted) {
    if (!this.#lanes.has(lane)) {
      const gain = new GainNode(this.#audio, { gain: muted.has(lane) ? 0 : 1 });
      gain.connect(this.#out);
      this.#lanes.set(lane, gain);
    }
    return this.#lanes.get(lane);
  }

  #show() {
    if (!this.#playing) return;
    const { box, clock } = this.#playing;
    box.moved(clock.at(this.#audio.currentTime - (this.#audio.outputLatency || 0)));
    requestAnimationFrame(() => this.#playing?.clock === clock && this.#show());
  }
}
