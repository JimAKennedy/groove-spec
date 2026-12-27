// SPDX-License-Identifier: Apache-2.0
#include "moduli.h"

#include <algorithm>
#include <utility>

namespace groovespec::detail {
namespace {

// What `changes`, from and to by turns, make of `modulus`.
std::int64_t changedBy(const std::vector<std::int64_t>& changes, std::int64_t modulus) {
    for (std::size_t i = 0; i + 1 < changes.size(); i += 2) {
        if (changes[i] == modulus) {
            return changes[i + 1] < 1 ? modulus : changes[i + 1];
        }
    }
    return modulus;
}

}  // namespace

Moduli::Id Moduli::under(const Pattern& p, Id outer) {
    const auto [at, isNew] = ids_.emplace(Key{p.list(), p.ints()[0] != 0, outer}, steps_.size() + 1);
    if (isNew) {
        steps_.push_back(Step{&at->first, depth(outer) + 1});
    }
    return at->second;
}

std::int64_t Moduli::modulus(std::int64_t modulus, Id id) const {
    for (; id != 0; id = std::get<2>(*steps_[id - 1].key)) {
        modulus = changedBy(std::get<0>(*steps_[id - 1].key), modulus);
    }
    return modulus;
}

std::vector<std::int64_t> Moduli::remainders(std::int64_t modulus, std::vector<std::int64_t> remainders, Id id) const {
    for (; id != 0; id = std::get<2>(*steps_[id - 1].key)) {
        const auto& [changes, drop, rest] = *steps_[id - 1].key;
        const std::int64_t to = changedBy(changes, modulus);
        if (to < modulus) {
            if (drop) {
                remainders.erase(std::remove_if(remainders.begin(), remainders.end(), [to](std::int64_t r) { return r >= to; }),
                                 remainders.end());
            }
            for (std::int64_t& r : remainders) {
                r %= to;
            }
            std::sort(remainders.begin(), remainders.end());
            remainders.erase(std::unique(remainders.begin(), remainders.end()), remainders.end());
        }
        modulus = to;
    }
    std::sort(remainders.begin(), remainders.end());
    return remainders;
}

std::int64_t Moduli::changed(const Pattern& p, std::int64_t modulus) { return changedBy(p.list(), modulus); }

}  // namespace groovespec::detail
