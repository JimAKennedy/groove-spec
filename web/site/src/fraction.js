// SPDX-License-Identifier: Apache-2.0
// Exact times. The library rounds each time once, from a fraction; a bar's start worked
// out the same way is the same number, so a hit on a barline falls in the bar it begins.
const gcd = (a, b) => (b ? gcd(b, a % b) : a);

export class Fraction {
  constructor(num, den = 1n) {
    const common = gcd(num, den) || 1n;
    this.num = num / common;
    this.den = den / common;
  }
  /** From "3/16", as a performance has it. */
  static of(text) {
    const [num, den] = text.split("/");
    return new Fraction(BigInt(num), BigInt(den ?? 1));
  }
  plus(b) {
    return new Fraction(this.num * b.den + b.num * this.den, this.den * b.den);
  }
  minus(b) {
    return new Fraction(this.num * b.den - b.num * this.den, this.den * b.den);
  }
  times(whole) {
    return new Fraction(this.num * BigInt(whole), this.den);
  }
  /** How many times `b` goes into this, whole. */
  over(b) {
    return (this.num * b.den) / (this.den * b.num);
  }
  lessThan(b) {
    return this.num * b.den < b.num * this.den;
  }
  valueOf() {
    return Number(this.num) / Number(this.den);
  }
}
