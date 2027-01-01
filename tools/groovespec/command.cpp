// SPDX-License-Identifier: Apache-2.0
#include "command.h"

#include <groovespec/capabilities.h>
#include <groovespec/document.h>
#include <groovespec/perform.h>

#include <charconv>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <istream>
#include <iterator>
#include <limits>
#include <optional>
#include <ostream>
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>

#include "grid.h"
#include "json_writer.h"
#include "needs.h"
#include "page.h"
#include "place.h"
#include "roll.h"

namespace groovespec::command {
namespace {

constexpr const char* kUsage =
    "usage: groovespec check SPEC [--engine DECLARATION] [--seed N]\n"
    "       groovespec json  SPEC [--engine DECLARATION] [--seed N]\n"
    "       groovespec needs SPEC\n"
    "       groovespec page  SPEC [--seed N]\n"
    "       groovespec roll  SPEC [--seed N]\n"
    "       groovespec show  SPEC [--bars A-B | --whole-notes A-B] [--seed N]\n"
    "\n"
    "  check   say whether a spec is valid, or what is wrong and where\n"
    "  json    print what a spec plays, or why it is refused, as JSON\n"
    "  needs   print what an engine must have to play a spec, as its declaration\n"
    "  page    print a web page that lays a spec out, to read, print or send\n"
    "  roll    print a web page that draws every note by time and pitch, to move about in\n"
    "  show    print what sounds, bar by bar\n"
    "\n"
    "SPEC is a file, or - for standard input.\n"
    "\n"
    "  --engine DECLARATION   refuse what the engine that file declares cannot play\n"
    "  --bars A-B             show these bars, counted from 1 through the whole piece\n"
    "  --whole-notes A-B      the same for a spec with no meter, which has no bars\n"
    "  --seed N               draw what a law leaves to chance from N, not from the spec's seed\n"
    "\n"
    "Exit code: 0 for a valid spec, 1 for a refused one, 2 for wrong use.\n";

struct Request {
  std::string command, spec;
  std::optional<std::string> engine;
  std::optional<Range> range;
  std::string counted;  // the option that gave the range
  std::optional<std::int64_t> seed;
};

// Wrong use of the command: a sentence for a person.
struct Misuse {
  std::string message;
};

// The greatest seed a spec can have.
constexpr std::int64_t kGreatestSeed = 9007199254740991;

std::optional<std::int64_t> number(std::string_view digits, std::int64_t least, std::int64_t most) {
  std::int64_t value = 0;
  const char* const end = digits.data() + digits.size();
  const auto read = std::from_chars(digits.data(), end, value);
  if (read.ec != std::errc() || read.ptr != end || value < least || value > most) return std::nullopt;
  return value;
}

// "A-B", or "A" for one, from 1.
std::optional<Range> rangeOf(const std::string& text) {
  constexpr std::int64_t kMost = std::numeric_limits<std::int64_t>::max();
  const std::string_view whole = text;
  const std::size_t dash = whole.find('-');
  const auto from = number(whole.substr(0, dash), 1, kMost);
  const auto to = dash == std::string_view::npos ? from : number(whole.substr(dash + 1), 1, kMost);
  if (!from || !to || *from > *to) return std::nullopt;
  return Range{*from, *to};
}

std::variant<Request, Misuse> parse(const std::vector<std::string>& arguments) {
  Request request;
  request.command = arguments[0];
  const bool takesEngine = request.command == "check" || request.command == "json";
  const bool takesRange = request.command == "show";
  const bool takesSeed = takesEngine || takesRange || request.command == "page" || request.command == "roll";
  if (!takesSeed && request.command != "needs")
    return Misuse{"there is no command '" + request.command + "'"};
  std::optional<std::string> spec;
  for (std::size_t i = 1; i < arguments.size(); ++i) {
    const std::string& a = arguments[i];
    if (a == "--engine" && takesEngine) {
      if (request.engine) return Misuse{a + " is given twice"};
      if (++i == arguments.size()) return Misuse{a + " needs a file"};
      request.engine = arguments[i];
    } else if ((a == "--bars" || a == "--whole-notes") && takesRange) {
      if (request.range) return Misuse{"one range at a time: " + request.counted + " and " + a};
      request.range = ++i < arguments.size() ? rangeOf(arguments[i]) : std::nullopt;
      if (!request.range) return Misuse{a + " needs a range such as 1-16"};
      request.counted = a;
    } else if (a == "--seed" && takesSeed) {
      if (request.seed) return Misuse{a + " is given twice"};
      request.seed = ++i < arguments.size() ? number(arguments[i], 0, kGreatestSeed) : std::nullopt;
      if (!request.seed)
        return Misuse{a + " needs a whole number from 0 to " + std::to_string(kGreatestSeed)};
    } else if (a.size() > 1 && a[0] == '-') {
      return Misuse{"'" + request.command + "' has no option '" + a + "'"};
    } else if (spec) {
      return Misuse{"one spec at a time: '" + *spec + "' and '" + a + "'"};
    } else {
      spec = a;
    }
  }
  if (!spec) return Misuse{"'" + request.command + "' needs a spec: a file, or - for standard input"};
  request.spec = *spec;
  return request;
}

std::optional<std::string> readAll(std::istream& in) {
  std::string text{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
  if (in.bad()) return std::nullopt;
  return text;
}

std::optional<std::string> readFile(const std::string& name) {
  std::error_code ignored;
  // Opening a directory succeeds on some platforms, and reads as nothing.
  if (std::filesystem::is_directory(name, ignored)) return std::nullopt;
  std::ifstream file(name, std::ios::binary);
  if (!file) return std::nullopt;
  return readAll(file);
}

// One line for each refusal, in the form editors turn into a link.
std::string explained(const std::string& name, const std::vector<Refusal>& refusals) {
  std::string out;
  for (const Refusal& r : refusals)
    out += name + ":" + std::to_string(r.line) + ":" + std::to_string(r.column) + ": " + r.reason +
           "\n";
  return out;
}

}  // namespace

int run(const std::vector<std::string>& arguments, std::istream& in, std::ostream& out,
        std::ostream& err) {
  const auto misuse = [&](const std::string& message) {
    err << "groovespec: " << message << "\n";
    return kWrongUse;
  };
  if (arguments.empty()) {
    err << kUsage;
    return kWrongUse;
  }
  if (arguments[0] == "--help" || arguments[0] == "-h") {
    out << kUsage;
    return kValid;
  }
  auto parsed = parse(arguments);
  if (const auto* wrong = std::get_if<Misuse>(&parsed))
    return misuse(wrong->message + "; see groovespec --help");
  const Request& request = std::get<Request>(parsed);

  std::optional<Capabilities> engine;
  if (request.engine) {
    const auto text = readFile(*request.engine);
    if (!text) return misuse("cannot read '" + *request.engine + "'");
    auto declared = readCapabilities(*text);
    if (const auto* e = std::get_if<Error>(&declared))
      return misuse("'" + *request.engine + "' is not a declaration: " + e->message);
    engine = std::get<Capabilities>(std::move(declared));
  }
  const auto text = request.spec == "-" ? readAll(in) : readFile(request.spec);
  if (!text) return misuse("cannot read '" + request.spec + "'");

  const std::string name = request.spec == "-" ? "<stdin>" : request.spec;

  auto result = perform(*text, engine, {}, request.seed);
  if (auto* refusals = std::get_if<std::vector<Refusal>>(&result)) {
    place(*text, *refusals);
    // `check` and `json` were asked about it. The others were asked for something else.
    if (request.command == "json")
      out << toJson(*refusals) << "\n";
    else
      (request.command == "check" ? out : err) << explained(name, *refusals);
    return kRefused;
  }
  if (request.command == "check") {
    out << name << ": valid";
    if (request.engine) out << ", and '" << *request.engine << "' can play it";
    out << "\n";
    return kValid;
  }
  if (request.command == "needs") {
    out << toJson(needsOf(std::get<Document>(read(*text))));
    return kValid;
  }
  const Performance& performance = std::get<Performance>(result);
  if (request.command == "page" || request.command == "roll") {
    Document document = std::get<Document>(read(*text));
    if (document.seed && request.seed) document.seed = request.seed;
    const std::string title = request.spec == "-" ? "Groove spec" : std::filesystem::path(request.spec).stem().string();
    out << (request.command == "page" ? page : roll)(document, performance, title);
    return kValid;
  }
  if (request.command == "show") {
    if (request.range && hasMeter(performance) != (request.counted == "--bars"))
      return misuse(hasMeter(performance)
                        ? "this spec has a meter; use --bars"
                        : "this spec has no meter, so it has no bars; use --whole-notes");
    const auto shown = grid(performance, request.range);
    if (const auto* none = std::get_if<NoGrid>(&shown)) return misuse(none->reason);
    out << std::get<std::string>(shown);
    return kValid;
  }
  out << toJson(performance) << "\n";
  return kValid;
}

}  // namespace groovespec::command
