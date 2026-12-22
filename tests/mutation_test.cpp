// SPDX-License-Identifier: Apache-2.0
//
// A deterministic in-house mutation fuzzer, in place of a libFuzzer run: mutated
// documents must never crash the reader, `check` or `readCapabilities`.
#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <random>
#include <string>
#include <variant>
#include <vector>

#include "documents.h"
#include "groovespec/capabilities.h"
#include "groovespec/document.h"

namespace {

using groovespec::Capabilities;
using groovespec::Document;
using groovespec::Error;
using groovespec::Limits;
using groovespec::Missing;
using groovespec::Problem;
using groovespec::testing::documentsUnder;
using groovespec::testing::documentText;

using Read = std::variant<Document, std::vector<Problem>>;

constexpr std::uint64_t kSeed = 20261222;
constexpr int kMutantsPerDocument = 500;

// Every draw is its own statement: function arguments are unsequenced.
class Mutator {
 public:
  Mutator() : rng_(kSeed) {}

  std::string mutate(std::string text) {
    const std::size_t edits = 1 + draw(4);
    for (std::size_t i = 0; i < edits; ++i) edit(text);
    return text;
  }

 private:
  std::uint64_t draw(std::uint64_t n) {
    const std::uint64_t raw = rng_();
    return raw % n;
  }

  void edit(std::string& t) {
    static const std::vector<std::string> kInserts = {
        "{", "}", "[", "]", "\"", ",", ":", "\\", "0", "-", ".", "e", "\xFF", "\xC3\xA9"};
    const std::uint64_t kind = draw(5);
    if (kind == 4 && t.empty()) return;
    switch (kind) {
      case 0: {  // flip one bit of a random byte
        if (t.empty()) return;
        const std::size_t at = draw(t.size());
        const std::uint64_t bit = draw(8);
        t[at] = static_cast<char>(static_cast<unsigned char>(t[at]) ^ (1u << bit));
        return;
      }
      case 1: {  // delete a random byte
        if (t.empty()) return;
        const std::size_t at = draw(t.size());
        t.erase(at, 1);
        return;
      }
      case 2: {  // truncate at a random offset
        const std::size_t at = draw(t.size() + 1);
        t.resize(at);
        return;
      }
      case 3: {  // insert a token at a random offset
        const std::size_t which = draw(kInserts.size());
        const std::size_t at = draw(t.size() + 1);
        t.insert(at, kInserts[which]);
        return;
      }
      default: {  // copy a slice of up to 64 bytes to a random offset
        const std::size_t from = draw(t.size());
        const std::size_t len = 1 + draw(64);
        const std::size_t to = draw(t.size() + 1);
        const std::string slice = t.substr(from, len);
        t.insert(to, slice);
        return;
      }
    }
  }

  std::mt19937_64 rng_;
};

Capabilities sixtyFour() {
  auto r = groovespec::readCapabilities(documentText("capabilities/sixty-four.json"));
  EXPECT_TRUE(std::holds_alternative<Capabilities>(r));
  return std::get<Capabilities>(r);
}

void expectSane(const Read& r, const Capabilities& caps, const std::string& file) {
  if (const auto* doc = std::get_if<Document>(&r)) {
    auto checked = groovespec::check(*doc, caps, Limits{4096});
    if (const auto* e = std::get_if<Error>(&checked)) {
      EXPECT_FALSE(e->message.empty()) << file;
    } else {
      for (const Missing& m : std::get<std::vector<Missing>>(checked))
        EXPECT_FALSE(m.unsupported.empty()) << file;
    }
    return;
  }
  const auto& problems = std::get<std::vector<Problem>>(r);
  ASSERT_FALSE(problems.empty()) << file;
  bool malformed = false;
  for (const Problem& p : problems) {
    if (p.kind == Problem::Kind::Malformed) malformed = true;
    EXPECT_GE(p.line, 1u) << file;
    EXPECT_FALSE(p.reason.empty()) << file;
  }
  if (malformed) {
    EXPECT_EQ(problems.size(), 1u) << file;
    EXPECT_EQ(problems[0].kind, Problem::Kind::Malformed) << file;
  }
}

TEST(Mutation, CorpusIsReadAsWritten) {
  EXPECT_GE(documentsUnder("").size(), 25u);

  Read psappha = groovespec::read(documentText("valid/psappha.json"));
  ASSERT_TRUE(std::holds_alternative<Document>(psappha));
  const Document& d = std::get<Document>(psappha);
  EXPECT_EQ(d.lanes.size(), 3u);
  ASSERT_EQ(d.plays.size(), 3u);
  EXPECT_EQ(d.plays[2].lane, "b3");

  Read two = groovespec::read(documentText("malformed/two-plays.json"));
  ASSERT_TRUE(std::holds_alternative<std::vector<Problem>>(two));
  const auto& problems = std::get<std::vector<Problem>>(two);
  ASSERT_EQ(problems.size(), 1u);
  EXPECT_EQ(problems[0].kind, Problem::Kind::Malformed);
  EXPECT_EQ(problems[0].pointer, std::optional<std::string>("/statements/1"));

  auto caps = groovespec::readCapabilities(documentText("capabilities/sixty-four.json"));
  ASSERT_TRUE(std::holds_alternative<Capabilities>(caps));
  EXPECT_EQ(std::get<Capabilities>(caps).maxPeriod, std::optional<std::int64_t>(64));
}

TEST(Mutation, ReadNeverCrashes) {
  const Capabilities caps = sixtyFour();
  Mutator mutator;
  for (const std::string& file : documentsUnder("")) {
    const std::string original = documentText(file);
    for (int i = 0; i < kMutantsPerDocument; ++i) {
      const std::string mutant = mutator.mutate(original);
      expectSane(groovespec::read(mutant), caps, file);
      if (::testing::Test::HasFatalFailure()) return;
    }
  }
}

TEST(Mutation, ReadCapabilitiesNeverCrashes) {
  Mutator mutator;
  for (const std::string& file : documentsUnder("capabilities")) {
    const std::string original = documentText(file);
    for (int i = 0; i < kMutantsPerDocument; ++i) {
      const auto r = groovespec::readCapabilities(mutator.mutate(original));
      if (const auto* e = std::get_if<Error>(&r)) {
        EXPECT_EQ(e->kind, Error::Kind::InvalidArgument) << file;
        EXPECT_FALSE(e->message.empty()) << file;
      } else {
        const Capabilities& c = std::get<Capabilities>(r);
        if (c.maxLanes) {
          EXPECT_GT(*c.maxLanes, 0u) << file;
        }
        if (c.maxPeriod) {
          EXPECT_GT(*c.maxPeriod, 0) << file;
        }
      }
    }
  }
}

void expectOneMalformed(const std::string& text, const std::string& what) {
  const Read r = groovespec::read(text);
  ASSERT_TRUE(std::holds_alternative<std::vector<Problem>>(r)) << what;
  const auto& problems = std::get<std::vector<Problem>>(r);
  ASSERT_EQ(problems.size(), 1u) << what;
  EXPECT_EQ(problems[0].kind, Problem::Kind::Malformed) << what;
}

TEST(Mutation, HostileTexts) {
  auto repeat = [](const std::string& s, std::size_t n) {
    std::string out;
    out.reserve(s.size() * n);
    for (std::size_t i = 0; i < n; ++i) out += s;
    return out;
  };
  expectOneMalformed(repeat("[", 100000), "100000 [");
  expectOneMalformed(repeat("{\"a\":", 100000), "100000 {\"a\":");
  // Balanced, so the text is JSON but for its depth: only the depth check refuses it.
  expectOneMalformed(repeat("[", 100000) + repeat("]", 100000), "100000 [ and 100000 ]");
  expectOneMalformed(repeat("{\"a\":", 100000) + "0" + repeat("}", 100000),
                     "100000 nested objects");
  expectOneMalformed(std::string(1000000, 'x'), "1,000,000 x");
  expectOneMalformed(std::string(10000, '7'), "integer of 10000 digits");
  expectOneMalformed("1e999999", "1e999999");
  expectOneMalformed("-", "-");
  expectOneMalformed("\"\\u", "\"\\u");
  expectOneMalformed("\"\\ud800\"", "\"\\ud800\"");

  std::string expr = R"({"euclid": [4, 16]})";
  for (int i = 0; i < 1000; ++i) expr = R"({"complement": )" + expr + "}";
  expectOneMalformed(
      R"({"schemaVersion": 1, "ensemble": {"lanes": {"kick": {"pulse": "1/16"}}}, )"
      R"("statements": [{"play": {"lane": "kick", "pattern": )" +
          expr + "}}]}",
      "1000 complements");
}

}  // namespace
