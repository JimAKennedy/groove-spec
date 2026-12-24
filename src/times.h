// SPDX-License-Identifier: Apache-2.0
//
// Arithmetic on times in whole notes. Each function is empty when 64 bits do not hold
// its working. Internal: no public header includes it.
#pragma once

#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>

#include "groovespec/pulse.h"

namespace groovespec::detail {

// a * b and a + b, for a and b of 0 or more.
inline std::optional<std::int64_t> product(std::int64_t a, std::int64_t b) {
  if (b != 0 && a > std::numeric_limits<std::int64_t>::max() / b) return std::nullopt;
  return a * b;
}
inline std::optional<std::int64_t> sum(std::int64_t a, std::int64_t b) {
  if (a > std::numeric_limits<std::int64_t>::max() - b) return std::nullopt;
  return a + b;
}

// `count` lengths of `length`, for a count of 0 or more. A reduced length gives a
// reduced time.
inline std::optional<Time> repeated(Time length, std::int64_t count) {
  const std::int64_t g = std::gcd(count, length.den);
  const auto num = product(length.num, count / g);
  if (!num) return std::nullopt;
  return Time{*num, length.den / g};
}

inline std::optional<Time> added(Time a, Time b) {
  const std::int64_t g = std::gcd(a.den, b.den);
  const auto x = product(a.num, b.den / g), y = product(b.num, a.den / g);
  if (!x || !y) return std::nullopt;
  // Two of these fit in 64 bits unsigned, and dividing may bring the sum back in range.
  const std::uint64_t num = static_cast<std::uint64_t>(*x) + static_cast<std::uint64_t>(*y);
  // Any factor the sum shares with the denominator is one of g.
  const std::uint64_t h = std::gcd(num, static_cast<std::uint64_t>(g));
  const auto den = product(a.den / g, b.den / static_cast<std::int64_t>(h));
  if (!den || num / h > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
    return std::nullopt;
  return Time{static_cast<std::int64_t>(num / h), *den};
}

}  // namespace groovespec::detail
