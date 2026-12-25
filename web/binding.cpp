// SPDX-License-Identifier: Apache-2.0
//
// The C functions that groovespec.mjs calls. Nobody else should: what they take and give
// changes with that file.
#include <emscripten.h>
#include <groovespec/capabilities.h>
#include <groovespec/document.h>
#include <groovespec/perform.h>

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "json_writer.h"
#include "place.h"

namespace {

using namespace groovespec;

enum State { kPerformed, kRefused, kBadDeclaration };

struct Piece {
  State state = kPerformed;
  std::string json;   // the result, or what is wrong with the declaration
  std::string lanes;  // their names in the order of the spec, as JSON
  double length = -1;
  Performance performance;
};

std::string laneNames(const Document& document) {
  std::string out = "[";
  for (const Lane& lane : document.lanes) {
    if (out.size() > 1) out += ", ";
    out += command::quoted(lane.name);
  }
  return out + "]";
}

long double wholeNotes(Time t) {
  return static_cast<long double>(t.num) / static_cast<long double>(t.den);
}

}  // namespace

extern "C" {

EMSCRIPTEN_KEEPALIVE Piece* gs_perform(const char* text, std::size_t size, const char* declaration,
                                       std::size_t declarationSize) {
  auto* piece = new Piece;
  std::optional<Capabilities> engine;
  if (declaration != nullptr) {
    auto declared = readCapabilities({declaration, declarationSize});
    if (const auto* error = std::get_if<Error>(&declared)) {
      piece->state = kBadDeclaration;
      piece->json = error->message;
      return piece;
    }
    engine = std::get<Capabilities>(std::move(declared));
  }
  const std::string_view spec(text, size);
  auto result = perform(spec, engine);
  if (auto* refusals = std::get_if<std::vector<Refusal>>(&result)) {
    command::place(spec, *refusals);
    piece->state = kRefused;
    piece->json = command::toJson(*refusals);
    return piece;
  }
  piece->performance = std::get<Performance>(std::move(result));
  piece->json = command::toJson(piece->performance);
  piece->lanes = laneNames(std::get<Document>(read(spec)));
  if (!piece->performance.arrangement.empty()) {
    const PlacedPassage& last = piece->performance.arrangement.back();
    piece->length = static_cast<double>(wholeNotes(last.start) + wholeNotes(last.length));
  }
  return piece;
}

EMSCRIPTEN_KEEPALIVE int gs_state(const Piece* piece) { return piece->state; }
EMSCRIPTEN_KEEPALIVE double gs_length(const Piece* piece) { return piece->length; }
EMSCRIPTEN_KEEPALIVE const char* gs_json(const Piece* piece) { return piece->json.data(); }
EMSCRIPTEN_KEEPALIVE std::size_t gs_json_size(const Piece* piece) { return piece->json.size(); }
EMSCRIPTEN_KEEPALIVE const char* gs_lanes(const Piece* piece) { return piece->lanes.data(); }
EMSCRIPTEN_KEEPALIVE std::size_t gs_lanes_size(const Piece* piece) { return piece->lanes.size(); }
EMSCRIPTEN_KEEPALIVE void gs_close(Piece* piece) { delete piece; }

}  // extern "C"
