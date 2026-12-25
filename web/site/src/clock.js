// SPDX-License-Identifier: Apache-2.0
// From places in a piece, in whole notes, to seconds on the audio clock, and back. Each
// change of tempo starts a new stretch, so nothing that was already sent out moves.
export class Clock {
  #stretches;

  constructor(seconds, place, bpm) {
    this.#stretches = [{ seconds, place, bpm }];
  }
  /** When `place` sounds. */
  when(place) {
    const s = this.#stretches.findLast((each) => each.place <= place) ?? this.#stretches[0];
    return s.seconds + ((place - s.place) * 240) / s.bpm;
  }
  /** Which place sounds at `seconds`; before the start, the start. */
  at(seconds) {
    const s = this.#stretches.findLast((each) => each.seconds <= seconds);
    return s ? s.place + ((seconds - s.seconds) * s.bpm) / 240 : this.#stretches[0].place;
  }
  /** Goes on at `bpm` from `place`, which must not be before the last change. */
  change(place, bpm) {
    this.#go(this.when(place), place, bpm);
  }
  /** Goes on from `place` at `seconds`, later than it was due. */
  hold(place, seconds) {
    this.#go(seconds, place, this.#stretches.at(-1).bpm);
  }
  #go(seconds, place, bpm) {
    // The one before is kept, because what is heard now is a little behind.
    const before = this.#stretches.filter((each) => each.place < place).slice(-3);
    this.#stretches = [...before, { seconds, place, bpm }];
  }
}
