// SPDX-License-Identifier: Apache-2.0
//
// The groovespec command, run without a process. tools/compare_command.py runs the program
// itself, and compares its JSON with the Python evaluator's.
#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "cases.h"
#include "command.h"

namespace {

struct Ran {
  int code;
  std::string out, err;
};

Ran run(const std::vector<std::string>& arguments, const std::string& in = "") {
  std::istringstream input(in);
  std::ostringstream out, err;
  const int code = groovespec::command::run(arguments, input, out, err);
  return Ran{code, out.str(), err.str()};
}

// A file that lasts as long as the test.
class File {
public:
  File(const std::string& name, const std::string& text)
      : path_(std::filesystem::temp_directory_path() /
              ("groovespec-" + std::string(::testing::UnitTest::GetInstance()
                                               ->current_test_info()->name()) + "-" + name)) {
    std::ofstream(path_, std::ios::binary) << text;
  }
  ~File() {
    std::error_code ignored;
    std::filesystem::remove(path_, ignored);
  }
  File(const File&) = delete;
  File& operator=(const File&) = delete;
  std::string name() const { return path_.string(); }

private:
  std::filesystem::path path_;
};

const char* const kFour = R"({"schemaVersion": 1,
 "ensemble": {"lanes": {"kick": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]}
)";

// Two passages, three entries, two lanes, two accent levels and a process.
const char* const kPiece = R"({"schemaVersion": 3,
 "meter": "4/4",
 "ensemble": {"lanes": {"kick": {"pulse": "1/16"}, "hat": {"pulse": "1/8"}}},
 "passages": {
   "A": {"statements": [
     {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]}}}]},
   "B": {"statements": [
     {"play": {"lane": "kick", "pattern": {"euclid": [4, 16]},
               "accent": [{"meter": "bar"}, {"meter": "beat"}]}},
     {"play": {"lane": "hat", "pattern": {"euclid": [3, 8]}}},
     {"process": {"type": "construction", "lane": "hat", "span": [0, 2]}}]}},
 "arrangement": [
   {"passage": "A", "bars": 4}, {"passage": "B", "bars": 4}, {"passage": "A", "bars": 4}]}
)";

std::string checkOf(const std::string& spec) {
  const Ran ran = run({"check", "-"}, spec);
  EXPECT_EQ(ran.code, 1);
  EXPECT_EQ(ran.err, "");
  return ran.out;
}

std::string checkAgainst(const std::string& spec, const std::string& declaration) {
  const File engine("engine.json", declaration);
  const Ran ran = run({"check", "-", "--engine", engine.name()}, spec);
  EXPECT_EQ(ran.code, 1);
  EXPECT_EQ(ran.err, "");
  return ran.out;
}

std::string playing(const std::string& pattern) {
  return "{\"schemaVersion\": 1,\n \"ensemble\": {\"lanes\": {\"kick\": {\"pulse\": \"1/16\"}}},\n"
         " \"patterns\": {\"a\": {\"ref\": \"b\"}, \"b\": {\"ref\": \"a\"}},\n"
         " \"statements\": [\n   {\"play\": {\"lane\": \"kick\", \"pattern\": " + pattern + "}}]}\n";
}

TEST(CommandCheck, AValidSpec) {
  const File spec("spec.json", kFour);
  const Ran ran = run({"check", spec.name()});
  EXPECT_EQ(ran.code, 0);
  EXPECT_EQ(ran.out, spec.name() + ": valid\n");
  EXPECT_EQ(ran.err, "");
}

TEST(CommandCheck, StandardInput) {
  const Ran ran = run({"check", "-"}, kPiece);
  EXPECT_EQ(ran.code, 0);
  EXPECT_EQ(ran.out, "<stdin>: valid\n");
}

TEST(CommandCheck, AnEngineThatCanPlayIt) {
  const File engine("engine.json", R"({"capabilitiesVersion": 1, "operators": ["euclid"]})");
  const Ran ran = run({"check", "-", "--engine", engine.name()}, kFour);
  EXPECT_EQ(ran.code, 0);
  EXPECT_EQ(ran.out, "<stdin>: valid, and '" + engine.name() + "' can play it\n");
}

// A key that a later version has says which, and not only that this one lacks it.
TEST(CommandCheck, AKeyOfALaterVersionNamesTheVersion) {
  const auto root = [](const std::string& version, const std::string& more) {
    return checkOf("{\"schemaVersion\": " + version + ",\n \"ensemble\": {\"lanes\": {}}, \"statements\": [],\n " +
                   more + "}");
  };
  EXPECT_EQ(root("1", "\"meter\": \"4/4\""), "<stdin>:3:11: meter needs schemaVersion 2\n");
  EXPECT_EQ(root("1", "\"passages\": {}"), "<stdin>:3:14: passages needs schemaVersion 2\n");
  EXPECT_EQ(root("1", "\"arrangement\": []"), "<stdin>:3:17: arrangement needs schemaVersion 2\n");
  EXPECT_EQ(root("3", "\"title\": \"\""), "<stdin>:3:11: title needs schemaVersion 4\n");
  EXPECT_EQ(root("2", "\"comment\": \"\""), "<stdin>:3:13: comment needs schemaVersion 4\n");
  EXPECT_EQ(root("3", "\"voices\": []"), "<stdin>:3:12: key not allowed: voices\n");
  for (const std::string key : {"voices", "pitch", "comment"})
    EXPECT_EQ(checkOf("{\"schemaVersion\": 3, \"statements\": [], \"ensemble\": {\"lanes\": {\"hat\": {\n\"" + key +
                      "\": 1}}}}"),
              "<stdin>:2:" + std::to_string(key.size() + 5) + ": " + key + " needs schemaVersion 4\n");
  const auto statement = [](const std::string& version, const std::string& key) {
    return checkOf("{\"schemaVersion\": " + version + ", \"ensemble\": {\"lanes\": {}}, \"statements\": [{\n\"" + key +
                   "\": {}}]}");
  };
  EXPECT_EQ(statement("3", "voice"), "<stdin>:2:10: voice needs schemaVersion 4\n");
  EXPECT_EQ(statement("1", "pitch"), "<stdin>:2:10: pitch needs schemaVersion 4\n");
  EXPECT_EQ(statement("2", "process"), "<stdin>:2:12: process needs schemaVersion 3\n");
  EXPECT_EQ(checkOf("{\"schemaVersion\": 2, \"ensemble\": {\"lanes\": {}}, \"arrangement\": [{}],\n"
                    "\"passages\": {\"A\": {\"statements\": [], \"comment\": \"\"}}}"),
            "<stdin>:2:49: comment needs schemaVersion 4\n");
}

TEST(CommandCheck, AListOfAccentsNamesItsVersion) {
  EXPECT_EQ(checkOf("{\"schemaVersion\": 1, \"ensemble\": {\"lanes\": {\"kick\": {\"pulse\": \"1/16\"}}}, \"statements\": [\n"
                    "{\"play\": {\"lane\": \"kick\", \"pattern\": {\"euclid\": [4, 16]}, \"accent\": []}}]}"),
            "<stdin>:2:69: a list of accents needs schemaVersion 2\n");
}

TEST(CommandCheck, ALaneThatNothingPlaysIsNamed) {
  EXPECT_EQ(checkOf("{\"schemaVersion\": 1, \"statements\": [],\n \"ensemble\": {\"lanes\": {\n"
                    "\"kick\": {\"pulse\": \"1/16\"},\n\"hat\": {\"pulse\": \"1/16\"}}}}"),
            "<stdin>:3:9: lane 'kick' has no play statement, so nothing says what it plays\n"
            "<stdin>:4:8: lane 'hat' has no play statement, so nothing says what it plays\n");
}

// One spec for each kind of refusal.
TEST(CommandCheck, SaysWhatIsWrongAndWhere) {
  EXPECT_EQ(checkOf("{\"schemaVersion\": 1,\n oops"),
            "<stdin>:2:2: a string key is expected\n");
  EXPECT_EQ(checkOf("{\"schemaVersion\": 1,\n \"ensemble\": {\"lanes\": {}},\n"
                    " \"statements\": [], \"x\": 1}"),
            "<stdin>:3:25: key not allowed: x\n");
  EXPECT_EQ(checkOf(playing("{\"euclid\": [5, 4]}")),
            "<stdin>:5:41: euclid: more hits than steps\n");
  EXPECT_EQ(checkOf(playing("{\"ref\": \"c\"}")),
            "<stdin>:5:41: no pattern is named \"c\"\n");
  EXPECT_EQ(checkOf(playing("{\"ref\": \"a\"}")),
            "<stdin>:5:41: the pattern \"a\" refers to itself\n");
  // Two, since the reader reports every reserved construct at once.
  EXPECT_EQ(checkOf("{\"schemaVersion\": 1,\n \"ensemble\": {\"lanes\": {}},\n"
                    " \"style\": 1,\n \"statements\": [{\"lock\": {}}]}"),
            "<stdin>:3:11: reserved for a later version: style\n"
            "<stdin>:4:26: reserved for a later version: lock\n");
  // An entry of three sixteenths, in which the hat plays eighths.
  EXPECT_EQ(checkOf(R"({"schemaVersion": 2,
 "ensemble": {"lanes": {"kick": {"pulse": "1/16"}, "hat": {"pulse": "1/8"}}},
 "passages": {"A": {"statements": [
   {"play": {"lane": "kick", "pattern": {"euclid": [1, 4]}}},
   {"play": {"lane": "hat", "pattern": {"euclid": [1, 4]}}}]}},
 "arrangement": [
   {"passage": "A", "pulses": 3, "of": "kick"}]}
)"),
            "<stdin>:7:4: the passage 'A' lasts 3/16 of a whole note, which is not a whole number of pulses of lane 'hat'\n");
  // The library's own limits, which are not the language's.
  EXPECT_EQ(checkOf(playing("{\"residue\": [65537, [0]]}")),
            "<stdin>:5:41: period 65537 is longer than the limit 65536\n");
}

TEST(CommandCheck, MissingCapabilitiesHavePlaces) {
  const char* const kNothing = R"({"capabilitiesVersion": 3, "operators": [], "accent": false,
    "arrangement": true, "maxLanes": 1, "maxPassages": 1, "maxEntries": 2, "maxPeriod": 4,
    "pulses": ["1/16"]})";
  EXPECT_EQ(checkAgainst(kPiece, kNothing),
            "<stdin>:3:24: the document has 2 lanes; this engine's limit is 1\n"
            "<stdin>:4:14: the document has 2 passages; this engine's limit is 1\n"
            "<stdin>:12:17: the document's arrangement has 3 entries; this engine's limit is 2\n"
            "<stdin>:6:6: in passage 'A', lane 'kick' uses the operator 'euclid', which this engine "
            "does not support\n"
            "<stdin>:8:6: in passage 'B', lane 'kick' uses the operator 'euclid', which this engine "
            "does not support\n"
            "<stdin>:8:6: in passage 'B', lane 'kick' has accents, which this engine does not "
            "support\n"
            "<stdin>:8:6: in passage 'B', lane 'kick' needs a period of 16 pulses; this engine's "
            "limit is 4\n"
            "<stdin>:10:6: in passage 'B', lane 'hat' uses the operator 'euclid', which this engine "
            "does not support\n"
            "<stdin>:10:6: in passage 'B', lane 'hat' has a pulse of 1/8, which this engine does "
            "not support\n"
            "<stdin>:10:6: in passage 'B', lane 'hat' needs a period of 8 pulses; this engine's "
            "limit is 4\n"
            "<stdin>:11:6: in passage 'B', statement 2 is a process of type 'construction', which "
            "this engine does not support\n");
  // Without an arrangement, its size is not asked about.
  EXPECT_EQ(checkAgainst(kPiece, R"({"capabilitiesVersion": 3, "operators": ["euclid"],
    "accentLevels": 1, "processes": ["construction"]})"),
            "<stdin>:12:17: the document has an arrangement, which this engine does not support\n"
            "<stdin>:8:6: in passage 'B', lane 'kick' has 2 accent levels; this engine's limit is "
            "1\n");
  EXPECT_EQ(checkAgainst(kFour, R"({"capabilitiesVersion": 1, "operators": []})"),
            "<stdin>:4:4: lane 'kick' uses the operator 'euclid', which this engine does not "
            "support\n");
}

TEST(Command, WrongUse) {
  const File spec("spec.json", kFour);
  const File broken("broken.json", "{\"capabilitiesVersion\": 1}");
  const std::string absent = spec.name() + ".absent";
  const std::string directory = std::filesystem::temp_directory_path().string();
  const std::vector<std::pair<std::vector<std::string>, std::string>> wrong = {
      {{}, "usage: groovespec"},
      {{"chekc", spec.name()}, "there is no command 'chekc'"},
      {{"check"}, "'check' needs a spec"},
      {{"check", spec.name(), spec.name()}, "one spec at a time"},
      {{"check", spec.name(), "--loud"}, "'check' has no option '--loud'"},
      {{"check", spec.name(), "--engine"}, "--engine needs a file"},
      {{"check", spec.name(), "--engine", "a", "--engine", "b"}, "--engine is given twice"},
      {{"check", absent}, "cannot read '" + absent + "'"},
      {{"check", directory}, "cannot read '" + directory + "'"},
      {{"check", spec.name(), "--seed"}, "--seed needs a whole number from 0 to 9007199254740991"},
      {{"check", spec.name(), "--seed", "-1"}, "--seed needs a whole number"},
      {{"check", spec.name(), "--seed", "9007199254740992"}, "--seed needs a whole number"},
      {{"check", spec.name(), "--seed", "7x"}, "--seed needs a whole number"},
      {{"check", spec.name(), "--seed", "7", "--seed", "8"}, "--seed is given twice"},
      {{"needs", spec.name(), "--seed", "7"}, "'needs' has no option '--seed'"},
      {{"check", spec.name(), "--engine", absent}, "cannot read '" + absent + "'"},
      {{"check", spec.name(), "--engine", broken.name()}, "is not a declaration: "},
  };
  for (const auto& [arguments, message] : wrong) {
    const Ran ran = run(arguments);
    EXPECT_EQ(ran.code, 2) << message;
    EXPECT_EQ(ran.out, "") << message;
    EXPECT_NE(ran.err.find(message), std::string::npos) << ran.err;
  }
}

TEST(Command, Help) {
  const Ran ran = run({"--help"});
  EXPECT_EQ(ran.code, 0);
  EXPECT_EQ(ran.err, "");
  for (const char* word : {"check", "json", "--engine", "SPEC", "Exit code"})
    EXPECT_NE(ran.out.find(word), std::string::npos) << word;
}

// `document` with its seed at the root changed to `seed`, or without one where that is empty.
std::string reseeded(const std::string& document, const std::string& seed) {
  const std::string key = "\"seed\": 7, ";
  const std::size_t at = document.find(key);
  EXPECT_NE(at, std::string::npos);
  return document.substr(0, at) + (seed.empty() ? "" : "\"seed\": " + seed + ", ") +
         document.substr(at + key.size());
}

const std::string kChance = R"({"schemaVersion": 5, "seed": 7, "meter": "4/4",
 "ensemble": {"lanes": {"hat": {"pulse": "1/16"}}},
 "statements": [
   {"play": {"lane": "hat", "pattern": {"euclid": [16, 16]}}},
   {"law": {"lane": "hat", "keep": "1/2"}}]}
)";

TEST(CommandSeed, PlaysAsTheDocumentWithThatSeed) {
  for (const std::string command : {"show", "json", "check"}) {
    const std::string written = run({command, "-"}, kChance).out;
    for (const std::string seed : {"0", "7", "8", "9007199254740991"}) {
      const Ran asked = run({command, "-", "--seed", seed}, kChance);
      EXPECT_EQ(asked.code, 0) << asked.err;
      EXPECT_EQ(asked.out, run({command, "-"}, reseeded(kChance, seed)).out) << command << seed;
      EXPECT_EQ(asked.out == written, seed == "7" || command == "check") << command << seed;
    }
  }
}

TEST(CommandSeed, DoesNotStandInForTheDocuments) {
  for (const std::string command : {"show", "json", "check"}) {
    const std::string without = reseeded(kChance, "");
    const Ran ran = run({command, "-", "--seed", "8"}, without);
    EXPECT_EQ(ran.code, 1);
    EXPECT_EQ(ran.out + ran.err, run({command, "-"}, without).out + run({command, "-"}, without).err);
    EXPECT_NE((ran.out + ran.err).find("add "), std::string::npos) << ran.out << ran.err;
  }
}

TEST(CommandSeed, ChangesNothingWithoutALaw) {
  for (const auto& c : groovespec::testing::performingCases()) {
    if (c.text.find("\"law\"") != std::string::npos || c.text.find("\"grid\"") != std::string::npos) continue;
    EXPECT_EQ(run({"json", "-", "--seed", "12345"}, c.text).out, run({"json", "-"}, c.text).out) << c.name;
  }
}

TEST(CommandJson, ARefusalIsStandardOutput) {
  const Ran ran = run({"json", "-"}, playing("{\"euclid\": [5, 4]}"));
  EXPECT_EQ(ran.code, 1);
  EXPECT_EQ(ran.err, "");
  EXPECT_EQ(ran.out.rfind("{\"refused\": [{\"kind\": \"invalid-argument\"", 0), 0u) << ran.out;
}

}  // namespace
