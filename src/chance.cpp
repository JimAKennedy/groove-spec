// SPDX-License-Identifier: Apache-2.0
#include "chance.h"

#include <array>
#include <cstddef>

namespace groovespec::chance {

std::uint64_t output(std::uint64_t k, std::uint64_t i) {
  std::uint64_t z = k + (i + 1) * 0x9E3779B97F4A7C15u;
  z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9u;
  z = (z ^ (z >> 27)) * 0x94D049BB133111EBu;
  return z ^ (z >> 31);
}

std::uint64_t hash(std::string_view bytes, std::uint64_t from) {
  for (const char byte : bytes) from = (from ^ static_cast<unsigned char>(byte)) * 0x100000001B3u;
  return from;
}

std::uint64_t key(std::uint64_t seed, std::string_view passage, std::string_view lane,
                  std::string_view kind) {
  char bytes[8];
  for (int i = 0; i < 8; ++i) bytes[i] = static_cast<char>(static_cast<unsigned char>(seed >> (8 * i)));
  const std::string_view zero("\0", 1);
  std::uint64_t h = hash(std::string_view(bytes, sizeof bytes));
  h = hash(zero, hash(passage, h));
  return hash(kind, hash(zero, hash(lane, h)));
}

std::uint64_t draw(std::uint64_t ofLaw, std::uint64_t playing, std::uint64_t n) {
  return output(output(ofLaw, playing), n);
}

std::int64_t choose(std::uint64_t drawn, std::int64_t n) {
  return static_cast<std::int64_t>((drawn >> 32) * static_cast<std::uint64_t>(n) >> 32);
}

namespace {

// a * b * c, for a and c below 2^63 and b below 2^32, in parts of 32 bits, the lowest last.
using Wide = std::array<std::uint64_t, 6>;
Wide product(std::uint64_t a, std::uint64_t b, std::uint64_t c) {
  constexpr std::uint64_t kLow = 0xFFFFFFFFu;
  Wide out = {0, 0, 0, 0, a >> 32, a & kLow};
  // Each time the last factor's part times every part, and then what each passes on to the one before.
  const auto times = [&](std::uint64_t by) {
    Wide made = {};
    std::uint64_t carry = 0;
    for (std::size_t i = made.size(); i-- > 0;) {
      const std::uint64_t sum = out[i] * by + carry;
      made[i] = sum & kLow;
      carry = sum >> 32;
    }
    return made;
  };
  out = times(b);
  const Wide high = times(c >> 32), low = times(c & kLow);
  std::uint64_t carry = 0;
  for (std::size_t i = out.size(); i-- > 0;) {
    const std::uint64_t sum = low[i] + (i + 1 < high.size() ? high[i + 1] : 0) + carry;
    out[i] = sum & kLow;
    carry = sum >> 32;
  }
  return out;
}

}  // namespace

bool keeps(std::uint64_t drawn, Chance from, Chance to, std::int64_t passed, std::int64_t length) {
  // With u the upper half of the draw, the hit is kept when u / 2^32 is below the chance, which is when
  // a * to.den * (length - passed) + b * from.den * passed is above 0, a and b being these. Both are below 2^63.
  const auto u = static_cast<std::int64_t>(drawn >> 32);
  const std::int64_t a = (from.num << 32) - u * from.den, b = (to.num << 32) - u * to.den;
  const std::int64_t left = length - passed;
  if (passed == 0 || left == 0) return (left == 0 ? b : a) > 0;
  if (a >= 0 && b >= 0) return a > 0 || b > 0;
  if (a <= 0 && b <= 0) return false;
  const auto size = [](std::int64_t x) { return static_cast<std::uint64_t>(x < 0 ? -x : x); };
  const Wide first = product(size(a), static_cast<std::uint64_t>(to.den), static_cast<std::uint64_t>(left));
  const Wide second = product(size(b), static_cast<std::uint64_t>(from.den), static_cast<std::uint64_t>(passed));
  return a > 0 ? first > second : second > first;
}

}  // namespace groovespec::chance
