// SPDX-License-Identifier: Apache-2.0
//
// Plays each spec named on the command line with the engine for drums alone, a block at a time, as an audio
// callback would. Nothing may be allocated in that. drums.cpp itself compares what is played with what it lists.
#include <cstddef>
#include <cstdlib>
#include <new>

namespace {
std::size_t allocations = 0;
}

void* operator new(std::size_t size) {
  ++allocations;
  if (void* p = std::malloc(size != 0 ? size : 1)) return p;
  throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

// The engine itself, so that what is measured is what the guide shows.
#define main drums_main
#include "../drums.cpp"
#undef main

namespace {

int check(const std::string& name) {
  std::ifstream in(name, std::ios::binary);
  const std::string json{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
  const auto engine = std::get<groovespec::Capabilities>(groovespec::readCapabilities(declaration()));
  const auto result = groovespec::perform(json, engine);
  if (!std::holds_alternative<groovespec::Performance>(result)) {
    std::cout << name << " is refused\n";
    return 1;
  }
  const auto& piece = std::get<groovespec::Performance>(result);
  std::size_t hits = 0, made = 0;
  for (const groovespec::PlacedPassage& entry : piece.arrangement)
    for (const groovespec::PerformedPassage& passage : piece.passages)
      if (passage.name == entry.passage)
        for (const groovespec::PerformedLane& lane : passage.lanes) {
          const auto [start, length] = std::pair(entry.start, entry.length);
          const std::int64_t end = sampleOf(
              {start.num * length.den + length.num * start.den, start.den * length.den});
          const std::size_t before = allocations;
          Playing playing{&lane, start, end};
          for (std::int64_t until = sampleOf(start); until < end + 512; until += 512)
            playLive(playing, until, [&](std::int64_t, std::int32_t) { ++hits; });
          made += allocations - before;
        }
  if (made == 0 && hits != 0) return 0;
  std::cout << name << ": " << hits << " hits live, and " << made << " allocations\n";
  return 1;
}

}  // namespace

int main(int argc, char** argv) {
  // That allocations are counted at all.
  const std::size_t before = allocations;
  std::vector<int>* one = new std::vector<int>(1000);
  delete one;
  if (allocations < before + 2) {
    std::cout << "allocations are not counted\n";
    return 1;
  }
  int wrong = 0;
  for (int i = 1; i < argc; ++i) wrong += check(argv[i]);
  return wrong == 0 && argc > 1 ? 0 : 1;
}
