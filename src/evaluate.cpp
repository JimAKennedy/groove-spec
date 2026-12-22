// SPDX-License-Identifier: Apache-2.0
#include <groovespec/evaluate.h>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

namespace groovespec {

namespace {

Error invalid(std::string message) {
    Error e;
    e.kind = Error::Kind::InvalidArgument;
    e.message = std::move(message);
    return e;
}

Error tooLong(std::int64_t needs, const Limits& limits) {
    Error e;
    e.kind = Error::Kind::PeriodTooLong;
    e.message = "period " + std::to_string(needs) + " is longer than the limit " +
                std::to_string(limits.maxPeriod);
    e.needs = needs;
    e.limit = limits.maxPeriod;
    return e;
}

// Pass one. Checks the arguments and returns the period, allocating nothing
// proportional to it. Returns an Error when the pattern is illegal or too long.
Result<std::int64_t> checkedPeriod(const Pattern& p, const Limits& limits) {
    switch (p.op()) {
    case Pattern::Op::Euclid: {
        const std::int64_t k = p.ints()[0];
        const std::int64_t n = p.ints()[1];
        if (n <= 0) {
            return invalid("euclid: the number of steps must be positive");
        }
        if (k < 0) {
            return invalid("euclid: the number of hits cannot be negative");
        }
        if (k > n) {
            return invalid("euclid: more hits than steps");
        }
        if (n > limits.maxPeriod) {
            return tooLong(n, limits);
        }
        return n;
    }
    case Pattern::Op::Residue: {
        const std::int64_t m = p.ints()[0];
        if (m <= 0) {
            return invalid("residue: the modulus must be positive");
        }
        if (p.list().empty()) {
            return invalid("residue: the list of remainders is empty");
        }
        for (const std::int64_t r : p.list()) {
            if (r < 0 || r >= m) {
                return invalid("residue: a remainder is outside 0 to modulus - 1");
            }
        }
        if (m > limits.maxPeriod) {
            return tooLong(m, limits);
        }
        return m;
    }
    case Pattern::Op::Cells: {
        if (p.list().empty()) {
            return invalid("cells: the list of cells is empty");
        }
        for (const std::int64_t size : p.list()) {
            if (size <= 0) {
                return invalid("cells: a cell size must be positive");
            }
        }
        // Stop as soon as the sum passes the limit, so it cannot overflow.
        std::int64_t sum = 0;
        for (const std::int64_t size : p.list()) {
            if (size > limits.maxPeriod - sum) {
                const std::int64_t room = std::numeric_limits<std::int64_t>::max() - sum;
                return tooLong(size > room ? std::numeric_limits<std::int64_t>::max() : sum + size,
                               limits);
            }
            sum += size;
        }
        return sum;
    }
    case Pattern::Op::Fixed: {
        const std::int64_t steps = p.ints()[0];
        if (steps <= 0) {
            return invalid("fixed: steps must be positive");
        }
        for (const std::int64_t onset : p.list()) {
            if (onset < 0 || onset >= steps) {
                return invalid("fixed: an onset is outside 0 to steps - 1");
            }
        }
        std::vector<std::int64_t> sorted(p.list());
        std::sort(sorted.begin(), sorted.end());
        if (std::adjacent_find(sorted.begin(), sorted.end()) != sorted.end()) {
            return invalid("fixed: an onset is repeated");
        }
        if (steps > limits.maxPeriod) {
            return tooLong(steps, limits);
        }
        return steps;
    }
    default:
        return invalid("no evaluation for this operator");
    }
}

// Onsets of euclid(k, n) by the sequence-pairing procedure: k sequences [1] and
// n - k sequences [0]; while more than one remainder sequence is left, pair the
// remainders onto the leading sequences; read the result a then b.
//
// At every step all leading sequences are identical, and so are all remainder
// sequences, so the state is two (sequence, count) pairs. Rounds that leave the
// same side as the remainder are applied together, which keeps the work to
// O(n log n) however few hits there are.
std::vector<std::int64_t> euclidOnsets(std::int64_t k, std::int64_t n) {
    std::vector<std::int64_t> onsets;
    if (k == 0) {
        return onsets;  // silent; the loop below would not end
    }
    using Sequence = std::vector<bool>;
    Sequence lead{true};
    Sequence rest{false};
    std::int64_t leadCount = k;
    std::int64_t restCount = n - k;
    while (restCount > 1) {
        if (leadCount <= restCount) {
            // The remainder stays the same sequence for t rounds: round j pairs
            // `leadCount` of them onto the leading sequences, while at least two
            // (and at least `leadCount`) remain.
            const std::int64_t floor = std::max<std::int64_t>(leadCount, 2);
            const std::int64_t t = (restCount - floor) / leadCount + 1;
            for (std::int64_t j = 0; j < t; ++j) {
                lead.insert(lead.end(), rest.begin(), rest.end());
            }
            restCount -= t * leadCount;
        } else {
            // One round: every remainder sequence pairs, and the surplus leading
            // sequences become the remainder.
            Sequence paired = lead;
            paired.insert(paired.end(), rest.begin(), rest.end());
            const std::int64_t surplus = leadCount - restCount;
            leadCount = restCount;
            rest = std::move(lead);
            lead = std::move(paired);
            restCount = surplus;
        }
    }
    std::int64_t pulse = 0;
    const auto emit = [&](const Sequence& s, std::int64_t count) {
        for (std::int64_t c = 0; c < count; ++c) {
            for (const bool hit : s) {
                if (hit) {
                    onsets.push_back(pulse);
                }
                ++pulse;
            }
        }
    };
    emit(lead, leadCount);
    emit(rest, restCount);
    return onsets;
}

// Pass two. The arguments are valid and the period is within the limit, so this
// allocates no more than the checked period.
Onsets build(const Pattern& p, std::int64_t period) {
    Onsets out{period, {}};
    switch (p.op()) {
    case Pattern::Op::Euclid:
        out.pulses = euclidOnsets(p.ints()[0], p.ints()[1]);
        break;
    case Pattern::Op::Residue:
        out.pulses = p.list();
        std::sort(out.pulses.begin(), out.pulses.end());
        out.pulses.erase(std::unique(out.pulses.begin(), out.pulses.end()), out.pulses.end());
        break;
    case Pattern::Op::Cells: {
        std::int64_t start = 0;
        for (const std::int64_t size : p.list()) {
            out.pulses.push_back(start);
            start += size;
        }
        break;
    }
    case Pattern::Op::Fixed:
        out.pulses = p.list();
        std::sort(out.pulses.begin(), out.pulses.end());
        break;
    default:
        break;  // refused in pass one
    }
    return out;
}

}  // namespace

Result<Onsets> evaluate(const Pattern& pattern, const PatternTable& /*table*/, Limits limits) {
    const Result<std::int64_t> period = checkedPeriod(pattern, limits);
    if (std::holds_alternative<Error>(period)) {
        return std::get<Error>(period);
    }
    return build(pattern, std::get<std::int64_t>(period));
}

}  // namespace groovespec
