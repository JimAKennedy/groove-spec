// SPDX-License-Identifier: Apache-2.0
//
// The generator of the laws, against what its two algorithms publish and against keys worked
// out by a separate script.
#include "chance.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>

namespace {

namespace chance = groovespec::chance;

TEST(Chance, GivesThePublishedOutputsOfSplitMix64) {
  EXPECT_EQ(chance::output(0, 0), 0xe220a8397b1dcdafu);
  EXPECT_EQ(chance::output(1234567, 0), 6457827717110365317u);
  EXPECT_EQ(chance::output(1234567, 1), 3203168211198807973u);
  EXPECT_EQ(chance::output(1234567, 2), 9817491932198370423u);
}

TEST(Chance, GivesThePublishedHashesOfFnv1a) {
  EXPECT_EQ(chance::hash(""), 0xcbf29ce484222325u);
  EXPECT_EQ(chance::hash("a"), 0xaf63dc4c8601ec8cu);
  EXPECT_EQ(chance::hash("foobar"), 0x85944171f73967e8u);
  EXPECT_EQ(chance::hash("bar", chance::hash("foo")), chance::hash("foobar"));
}

TEST(Chance, AKeyIsOfTheSeedAndTheNames) {
  EXPECT_EQ(chance::key(7, "A", "hat", "keep"), 0xd9a5a5a544d0b67du);
  EXPECT_EQ(chance::key(7, "A", "hat", "voice"), 0xd21bbfe4eae0e3d6u);
  EXPECT_EQ(chance::key(7, "", "snare", "keep"), 0x62cf1f80de286a44u);
  // The zeros between the names keep these apart.
  EXPECT_NE(chance::key(7, "A", "b", "keep"), chance::key(7, "", "Ab", "keep"));
}

TEST(Chance, AChoiceReachesBothEndsAndNeverBeyond) {
  const std::uint64_t most = std::numeric_limits<std::uint64_t>::max();
  for (const std::int64_t n : {std::int64_t{1}, std::int64_t{2}, std::int64_t{3}, std::int64_t{2147483647}}) {
    EXPECT_EQ(chance::choose(0, n), 0);
    EXPECT_EQ(chance::choose(most, n), n - 1);
  }
  // Only the upper 32 bits count, and the edge between two halves is exact.
  EXPECT_EQ(chance::choose(0x7fffffffffffffffu, 2), 0);
  EXPECT_EQ(chance::choose(0x8000000000000000u, 2), 1);
}

}  // namespace
