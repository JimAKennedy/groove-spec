// SPDX-License-Identifier: Apache-2.0
//
// The changes of moduli that a part of a pattern stands under (design §3.1), each list of them
// known by a number, so that a name can be evaluated once for each list it is met under.
// Internal: no public header includes it.
#pragma once

#include <groovespec/pattern.h>

#include <cstddef>
#include <cstdint>
#include <map>
#include <tuple>
#include <vector>

namespace groovespec::detail {

class Moduli {
public:
    // A list of changes, the first to be made at its head. 0 is the empty list.
    using Id = std::size_t;

    // The list whose head is `p`, a `moduli`, and whose rest is `outer`.
    Id under(const Pattern& p, Id outer);

    // How many changes `id` makes, one after another.
    std::size_t depth(Id id) const { return id == 0 ? 0 : steps_[id - 1].depth; }

    // What `modulus` becomes. A new modulus below 1 is passed over: it is refused elsewhere.
    std::int64_t modulus(std::int64_t modulus, Id id) const;

    // What the remainders of `modulus`, each in [0, modulus), become: sorted and all different.
    std::vector<std::int64_t> remainders(std::int64_t modulus, std::vector<std::int64_t> remainders, Id id) const;

    // What the changes of `p`, a `moduli`, alone make of `modulus`.
    static std::int64_t changed(const Pattern& p, std::int64_t modulus);

private:
    using Key = std::tuple<std::vector<std::int64_t>, bool, Id>;  // from and to by turns, whether to drop, the rest
    struct Step {
        const Key* key;  // of `ids_`, whose keys stay where they are
        std::size_t depth;
    };
    std::map<Key, Id> ids_;
    std::vector<Step> steps_;
};

}  // namespace groovespec::detail
