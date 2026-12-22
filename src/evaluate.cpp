// SPDX-License-Identifier: Apache-2.0
#include <groovespec/evaluate.h>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <iterator>
#include <numeric>
#include <string>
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

Error tooLongBeyond64(const Limits& limits) {
    Error e;
    e.kind = Error::Kind::PeriodTooLong;
    e.message = "period is longer than 64 bits hold, and longer than the limit " +
                std::to_string(limits.maxPeriod);
    e.needs = 0;
    e.limit = limits.maxPeriod;
    return e;
}

// Pass one. Checks the arguments and returns the period, allocating nothing
// proportional to it. Returns an Error when the pattern is illegal or too long.
Result<std::int64_t> checkedPeriod(const Pattern& p, const Limits& limits,
                                   const PatternTable& table, std::vector<std::string>& chain) {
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
    case Pattern::Op::Union:
    case Pattern::Op::Intersect: {
        const bool isUnion = p.op() == Pattern::Op::Union;
        if (p.operands().empty()) {
            return invalid(isUnion ? "union: there are no patterns to unite"
                                   : "intersect: there are no patterns to intersect");
        }
        // The lcm of the parts' periods. Each part is within the limit, so the
        // running lcm is too, and the product is refused before it is computed.
        std::int64_t a = 1;
        for (const Pattern& part : p.operands()) {
            const Result<std::int64_t> r = checkedPeriod(part, limits, table, chain);
            if (std::holds_alternative<Error>(r)) {
                return r;
            }
            const std::int64_t b = std::get<std::int64_t>(r);
            const std::int64_t q = a / std::gcd(a, b);
            if (q > limits.maxPeriod / b) {
                if (q > std::numeric_limits<std::int64_t>::max() / b) {
                    return tooLongBeyond64(limits);
                }
                return tooLong(q * b, limits);
            }
            a = q * b;
        }
        return a;
    }
    case Pattern::Op::Complement:
    case Pattern::Op::Rotate:
        return checkedPeriod(p.operands()[0], limits, table, chain);
    case Pattern::Op::Ref: {
        const std::string& name = p.name();
        if (std::find(chain.begin(), chain.end(), name) != chain.end()) {
            Error e;
            e.kind = Error::Kind::CircularName;
            e.message = "the pattern \"" + name + "\" refers to itself";
            e.name = name;
            return e;
        }
        const auto found = table.find(name);
        if (found == table.end()) {
            Error e;
            e.kind = Error::Kind::UnknownName;
            e.message = "no pattern is named \"" + name + "\"";
            e.name = name;
            return e;
        }
        chain.push_back(name);
        Result<std::int64_t> r = checkedPeriod(found->second, limits, table, chain);
        chain.pop_back();
        return r;
    }
    }
    return invalid("unrecognised operator");  // unreachable: every operator is handled above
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

Onsets build(const Pattern& p, std::int64_t period, const Limits& limits,
             const PatternTable& table);

// Onsets of a checked operand, repeated to fill `period`, which is a multiple of
// the operand's own period and within the limit.
std::vector<std::int64_t> unrolled(const Pattern& operand, std::int64_t period,
                                   const Limits& limits, const PatternTable& table) {
    std::vector<std::string> chain;  // pass one found no cycle, so this cannot loop
    const std::int64_t own = std::get<std::int64_t>(checkedPeriod(operand, limits, table, chain));
    const Onsets o = build(operand, own, limits, table);
    std::vector<std::int64_t> out;
    out.reserve(o.pulses.size() * static_cast<std::size_t>(period / own));
    for (std::int64_t base = 0; base < period; base += own) {
        for (const std::int64_t pulse : o.pulses) {
            out.push_back(base + pulse);
        }
    }
    return out;  // sorted: each copy is sorted and the copies ascend
}

// Pass two. The arguments are valid and the period is within the limit, so this
// allocates no more than the checked period.
Onsets build(const Pattern& p, std::int64_t period, const Limits& limits,
             const PatternTable& table) {
    Onsets out{period, {}};
    switch (p.op()) {
    case Pattern::Op::Union:
        for (const Pattern& part : p.operands()) {
            const std::vector<std::int64_t> v = unrolled(part, period, limits, table);
            std::vector<std::int64_t> merged;
            merged.reserve(out.pulses.size() + v.size());
            std::set_union(out.pulses.begin(), out.pulses.end(), v.begin(), v.end(),
                           std::back_inserter(merged));
            out.pulses = std::move(merged);
        }
        break;
    case Pattern::Op::Intersect: {
        out.pulses = unrolled(p.operands()[0], period, limits, table);
        for (std::size_t i = 1; i < p.operands().size(); ++i) {
            const std::vector<std::int64_t> v = unrolled(p.operands()[i], period, limits, table);
            std::vector<std::int64_t> kept;
            std::set_intersection(out.pulses.begin(), out.pulses.end(), v.begin(), v.end(),
                                  std::back_inserter(kept));
            out.pulses = std::move(kept);
        }
        break;
    }
    case Pattern::Op::Complement: {
        const std::vector<std::int64_t> v = unrolled(p.operands()[0], period, limits, table);
        std::size_t next = 0;
        for (std::int64_t pulse = 0; pulse < period; ++pulse) {
            if (next < v.size() && v[next] == pulse) {
                ++next;
            } else {
                out.pulses.push_back(pulse);
            }
        }
        break;
    }
    case Pattern::Op::Rotate: {
        const std::vector<std::int64_t> v = unrolled(p.operands()[0], period, limits, table);
        // r % period is in (-period, period). Adding period only when it is
        // negative stays in [0, period); adding it to a positive remainder could
        // overflow when the period is above half the largest int64. The loop
        // below adds by only to a pulse below period - by, so it cannot overflow.
        std::int64_t by = p.ints()[0] % period;
        if (by < 0) {
            by += period;
        }
        for (const std::int64_t pulse : v) {
            out.pulses.push_back(pulse >= period - by ? pulse - (period - by) : pulse + by);
        }
        std::sort(out.pulses.begin(), out.pulses.end());
        break;
    }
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
    case Pattern::Op::Ref:
        return build(table.at(p.name()), period, limits, table);
    }
    return out;
}

}  // namespace

Result<Onsets> evaluate(const Pattern& pattern, const PatternTable& table, Limits limits) {
    std::vector<std::string> chain;
    const Result<std::int64_t> period = checkedPeriod(pattern, limits, table, chain);
    if (std::holds_alternative<Error>(period)) {
        return std::get<Error>(period);
    }
    return build(pattern, std::get<std::int64_t>(period), limits, table);
}

}  // namespace groovespec
