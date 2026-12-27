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

// Each pair is one step of the way either side of where the chance meets the draw, as exact fractions
// in a separate script say.
TEST(Chance, AMovingChanceIsComparedExactly) {
  constexpr std::int64_t kMost = std::numeric_limits<std::int64_t>::max();
  struct Row {
    std::uint64_t upper;
    groovespec::Chance from, to;
    std::int64_t passed, length;
    bool kept;
  };
  const Row rows[] = {
      {2147483648u, {0, 1}, {1, 1}, 1, 2, false},
      {2147483647u, {0, 1}, {1, 1}, 1, 2, true},
      {2147483648u, {0, 1}, {1, 1}, 4611686018427387903, kMost, false},
      {2147483648u, {0, 1}, {1, 1}, 4611686018427387904, kMost, true},
      {2147483648u, {1, 1}, {0, 1}, 4611686018427387903, kMost, true},
      {2147483648u, {1, 1}, {0, 1}, 4611686018427387904, kMost, false},
      {2724953954u, {202128585, 1352662845}, {1918102982, 2147483647}, 6014799647911743654, kMost, false},
      {2724953954u, {202128585, 1352662845}, {1918102982, 2147483647}, 6014799647911743655, kMost, true},
      {1158677336u, {156848650, 2105304789}, {1215994887, 2147483645}, 727004904450976633, 1830748358292272386, false},
      {1158677336u, {156848650, 2105304789}, {1215994887, 2147483645}, 727004904450976634, 1830748358292272386, true},
      {1043732568u, {12957713, 20562661}, {157622200, 2147483645}, 6413508403184418177, kMost, true},
      {1043732568u, {12957713, 20562661}, {157622200, 2147483645}, 6413508403184418178, kMost, false},
      {1095983971u, {905072499, 2147483646}, {203588198, 2147483647}, 4695025138394018664, kMost, true},
      {1095983971u, {905072499, 2147483646}, {203588198, 2147483647}, 4695025138394018665, kMost, false},
  };
  for (const Row& row : rows) {
    // The lower half of a draw does not count.
    for (const std::uint64_t lower : {std::uint64_t{0}, std::uint64_t{0xffffffff}})
      EXPECT_EQ(chance::keeps(row.upper << 32 | lower, row.from, row.to, row.passed, row.length), row.kept) << row.upper << " at " << row.passed;
  }
}

TEST(Chance, AMovingChanceIsAtItsEndsAsOneThatStays) {
  for (std::int64_t den = 1; den < 12; ++den)
    for (std::int64_t num = 0; num <= den; ++num)
      for (std::uint64_t i = 0; i < 200; ++i) {
        const std::uint64_t drawn = chance::output(static_cast<std::uint64_t>(num * 12 + den), i);
        const bool kept = chance::choose(drawn, den) < num;
        const groovespec::Chance here{num, den}, there{1, 3};
        ASSERT_EQ(chance::keeps(drawn, here, there, 0, 7), kept);
        ASSERT_EQ(chance::keeps(drawn, there, here, 7, 7), kept);
        ASSERT_EQ(chance::keeps(drawn, here, here, 3, 7), kept);
      }
}

}  // namespace
