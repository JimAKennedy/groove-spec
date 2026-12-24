// SPDX-License-Identifier: Apache-2.0
#include "command.h"

#include <groovespec/capabilities.h>
#include <groovespec/document.h>
#include <groovespec/perform.h>

#include <filesystem>
#include <fstream>
#include <istream>
#include <iterator>
#include <optional>
#include <ostream>
#include <system_error>
#include <utility>
#include <variant>

#include "json_writer.h"
#include "needs.h"
#include "place.h"

namespace groovespec::command {
namespace {

constexpr const char* kUsage =
    "usage: groovespec check SPEC [--engine DECLARATION]\n"
    "       groovespec json  SPEC [--engine DECLARATION]\n"
    "       groovespec needs SPEC\n"
    "\n"
    "  check   say whether a spec is valid, or what is wrong and where\n"
    "  json    print what a spec plays, or why it is refused, as JSON\n"
    "  needs   print what an engine must have to play a spec, as its declaration\n"
    "\n"
    "SPEC is a file, or - for standard input.\n"
    "\n"
    "  --engine DECLARATION   refuse what the engine that file declares cannot play\n"
    "\n"
    "Exit code: 0 for a valid spec, 1 for a refused one, 2 for wrong use.\n";

struct Request {
  std::string command, spec;
  std::optional<std::string> engine;
};

// Wrong use of the command: a sentence for a person.
struct Misuse {
  std::string message;
};

std::variant<Request, Misuse> parse(const std::vector<std::string>& arguments) {
  Request request;
  request.command = arguments[0];
  const bool takesEngine = request.command == "check" || request.command == "json";
  if (!takesEngine && request.command != "needs")
    return Misuse{"there is no command '" + request.command + "'"};
  std::optional<std::string> spec;
  for (std::size_t i = 1; i < arguments.size(); ++i) {
    const std::string& a = arguments[i];
    if (a == "--engine" && takesEngine) {
      if (request.engine) return Misuse{a + " is given twice"};
      if (++i == arguments.size()) return Misuse{a + " needs a file"};
      request.engine = arguments[i];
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

  auto result = perform(*text, engine);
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
  out << toJson(std::get<Performance>(result)) << "\n";
  return kValid;
}

}  // namespace groovespec::command
