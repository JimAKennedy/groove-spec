// SPDX-License-Identifier: Apache-2.0
#include "chance.h"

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

}  // namespace groovespec::chance
