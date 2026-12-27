// SPDX-License-Identifier: Apache-2.0
//
// The draws of a law, exactly as the language design's §3.10 defines them. Every function is
// arithmetic on whole numbers modulo 2^64: nothing here allocates or keeps any state.
// Internal: no public header includes it.
#pragma once

#include <cstdint>
#include <string_view>

#include "groovespec/document.h"

namespace groovespec::chance {

// Output `i`, from 0, of the published generator SplitMix64 started from `k`.
std::uint64_t output(std::uint64_t k, std::uint64_t i);

// The 64-bit FNV-1a hash of `bytes`, going on from the hash `from` of those before them.
constexpr std::uint64_t kEmptyHash = 0xCBF29CE484222325u;
std::uint64_t hash(std::string_view bytes, std::uint64_t from = kEmptyHash);

// The key of a law of a lane. `passage` is empty at the root, and `kind` is `keep`, `voice` or `pitch`.
std::uint64_t key(std::uint64_t seed, std::string_view passage, std::string_view lane,
                  std::string_view kind);

// The draw at pulse `n`, which is modulo 2^64, in playing `playing`.
std::uint64_t draw(std::uint64_t ofLaw, std::uint64_t playing, std::uint64_t n);

// The most a draw chooses among.
constexpr std::int64_t kGreatest = 2147483647;

// The choice a draw makes among `n`, from 0 up to and not including it. `n` is from 1 to kGreatest.
std::int64_t choose(std::uint64_t drawn, std::int64_t n);

// Whether a draw keeps a hit whose chance is `passed` of `length` of the way from `from` to `to`, exactly.
// `passed` is from 0 to `length`, which is above 0, and each chance as a law's `keep` is.
bool keeps(std::uint64_t drawn, Chance from, Chance to, std::int64_t passed, std::int64_t length);

}  // namespace groovespec::chance
