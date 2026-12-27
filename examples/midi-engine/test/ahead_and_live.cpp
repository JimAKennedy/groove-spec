// SPDX-License-Identifier: Apache-2.0
//
// Plays each spec named on the command line ahead, and then live in blocks of several sizes.
// The notes must be the same, and playing live must allocate nothing.
#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <new>
#include <string>
#include <tuple>
#include <vector>

#include "engine.h"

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

using namespace midi_engine;

namespace {

bool before(const Note& a, const Note& b) {
  return std::tie(a.tick, a.track, a.velocity, a.voice, a.step, a.ticks) <
         std::tie(b.tick, b.track, b.velocity, b.voice, b.step, b.ticks);
}

int check(const std::string& name) {
  std::ifstream in(name, std::ios::binary);
  const std::string json{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
  const auto loaded = load(json, std::nullopt);
  if (!std::holds_alternative<Song>(loaded)) {
    std::cout << name << " is refused\n";
    return 1;
  }
  const Song& song = std::get<Song>(loaded);
  auto ahead = std::get<std::vector<Note>>(playAhead(song));
  std::sort(ahead.begin(), ahead.end(), before);
  for (const std::int64_t block : {1, 7, 480, 100000}) {
    if (block < 100 && song.ticks > 1000000) continue;  // the same blocks, too many of them
    std::vector<Note> live(ahead.size() + 1);
    std::size_t count = 0;
    bool late = false;
    Player player(song);
    const std::size_t so_far = allocations;
    for (std::int64_t now = 0; now <= song.ticks; now += block)
      player.next(block, [&](const Note& note) {
        late = late || note.tick < now || note.tick >= now + block;
        if (count < live.size()) live[count] = note;
        ++count;
      });
    const std::size_t made = allocations - so_far;
    live.resize(std::min(count, live.size()));
    std::sort(live.begin(), live.end(), before);
    const bool same = std::equal(live.begin(), live.end(), ahead.begin(), ahead.end(),
                                 [](const Note& a, const Note& b) { return !before(a, b) && !before(b, a); });
    if (!same || late || made != 0) {
      std::cout << name << ", blocks of " << block << ": " << count << " notes live and "
                << ahead.size() << " ahead, " << made << " allocations"
                << (late ? ", a note outside its block" : "") << "\n";
      return 1;
    }
  }
  return 0;
}

}  // namespace

int main(int argc, char** argv) {
  // That allocations are counted at all.
  const std::size_t before_it = allocations;
  std::vector<int>* one = new std::vector<int>(1000);
  delete one;
  if (allocations < before_it + 2) {
    std::cout << "allocations are not counted\n";
    return 1;
  }
  int wrong = 0;
  for (int i = 1; i < argc; ++i) wrong += check(argv[i]);
  return wrong == 0 && argc > 1 ? 0 : 1;
}
