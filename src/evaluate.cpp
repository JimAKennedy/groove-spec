// SPDX-License-Identifier: Apache-2.0
#include <groovespec/evaluate.h>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <iterator>
#include <numeric>
#include <unordered_map>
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

// The names met so far in one evaluation. Names are resolved by an explicit stack
// (see periodOf), never by recursion, and each is resolved once.
struct Names {
    struct Entry {
        bool done = false;  // false while the name is being resolved
        std::int64_t period = 0;
    };
    const PatternTable& table;
    const Limits& limits;
    std::unordered_map<std::string, Entry> entries;
    std::vector<std::string> order;  // names in the order they finished: dependencies first
    std::string need;                // set when checkedPeriod meets an unresolved name
    // Pass two: the onsets of each finished name, one bit per pulse.
    std::unordered_map<std::string, std::vector<bool>> bits;
};

// Pass one. Checks the arguments and returns the period, allocating nothing
// proportional to it. Returns an Error when the pattern is illegal or too long.
Result<std::int64_t> checkedPeriod(const Pattern& p, Names& names) {
    const Limits& limits = names.limits;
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
            const Result<std::int64_t> r = checkedPeriod(part, names);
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
        return checkedPeriod(p.operands()[0], names);
    case Pattern::Op::Ref: {
        const std::string& name = p.name();
        const auto seen = names.entries.find(name);
        if (seen != names.entries.end()) {
            if (seen->second.done) {
                return seen->second.period;
            }
            Error e;
            e.kind = Error::Kind::CircularName;
            e.message = "the pattern \"" + name + "\" refers to itself";
            e.name = name;
            return e;
        }
        if (names.table.find(name) == names.table.end()) {
            Error e;
            e.kind = Error::Kind::UnknownName;
            e.message = "no pattern is named \"" + name + "\"";
            e.name = name;
            return e;
        }
        names.need = name;  // not yet resolved: the driver resolves it, then asks again
        return invalid("a referenced pattern is not yet resolved");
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

// Pass one over the whole document. Resolves the names reachable from `root`
// with an explicit stack, so the depth of a chain of names cannot overflow the
// call stack, and each name is checked once however often it is referred to.
// A name on the stack is in progress; meeting it again is a cycle, and the name
// is the first one met twice. When checkedPeriod meets a name it has not resolved
// it stops; the name is pushed and the frame is checked again once it is done.
// The frame is re-checked once per distinct name in one expression, so the work
// is proportional to the size of that expression times its distinct references.
Result<std::int64_t> periodOf(const Pattern& root, Names& names) {
    struct Frame {
        const Pattern* expr;
        std::string name;  // empty for the root
    };
    std::vector<Frame> stack;
    stack.push_back({&root, std::string()});
    for (;;) {
        names.need.clear();
        const Result<std::int64_t> r = checkedPeriod(*stack.back().expr, names);
        if (!names.need.empty()) {
            const std::string need = names.need;
            names.entries.emplace(need, Names::Entry{});
            stack.push_back({&names.table.at(need), need});
            continue;
        }
        if (std::holds_alternative<Error>(r)) {
            return r;
        }
        if (stack.back().name.empty()) {
            return r;
        }
        Names::Entry& entry = names.entries.at(stack.back().name);
        entry.done = true;
        entry.period = std::get<std::int64_t>(r);
        names.order.push_back(stack.back().name);
        stack.pop_back();
    }
}

// Onsets of a checked operand, repeated to fill `period`, which is a multiple of
// the operand's own period and within the limit.
std::vector<std::int64_t> unrolled(const Onsets& o, std::int64_t period) {
    std::vector<std::int64_t> out;
    out.reserve(o.pulses.size() * static_cast<std::size_t>(period / o.period));
    for (std::int64_t base = 0; base < period; base += o.period) {
        for (const std::int64_t pulse : o.pulses) {
            out.push_back(base + pulse);
        }
    }
    return out;  // sorted: each copy is sorted and the copies ascend
}

// The lcm of the periods of already-built parts. Pass one has checked that it is
// within the limit, so it cannot overflow.
std::int64_t commonPeriod(const std::vector<Onsets>& parts) {
    std::int64_t a = 1;
    for (const Onsets& o : parts) {
        a = a / std::gcd(a, o.period) * o.period;
    }
    return a;
}

std::vector<Onsets> buildAll(const std::vector<Pattern>& operands, const Names& names);
Onsets build(const Pattern& p, const Names& names);

std::vector<Onsets> buildAll(const std::vector<Pattern>& operands, const Names& names) {
    std::vector<Onsets> parts;
    parts.reserve(operands.size());
    for (const Pattern& part : operands) {
        parts.push_back(build(part, names));
    }
    return parts;
}

// Pass two. The arguments are valid and every period is within the limit, so this
// allocates no more than the checked periods. It does not check again: each
// part's period comes with its onsets. Recursion is over one expression only;
// names were resolved, once each, before this runs.
Onsets build(const Pattern& p, const Names& names) {
    Onsets out{0, {}};
    switch (p.op()) {
    case Pattern::Op::Union: {
        const std::vector<Onsets> parts = buildAll(p.operands(), names);
        out.period = commonPeriod(parts);
        for (const Onsets& part : parts) {
            const std::vector<std::int64_t> v = unrolled(part, out.period);
            std::vector<std::int64_t> merged;
            merged.reserve(out.pulses.size() + v.size());
            std::set_union(out.pulses.begin(), out.pulses.end(), v.begin(), v.end(),
                           std::back_inserter(merged));
            out.pulses = std::move(merged);
        }
        break;
    }
    case Pattern::Op::Intersect: {
        const std::vector<Onsets> parts = buildAll(p.operands(), names);
        out.period = commonPeriod(parts);
        out.pulses = unrolled(parts[0], out.period);
        for (std::size_t i = 1; i < parts.size(); ++i) {
            const std::vector<std::int64_t> v = unrolled(parts[i], out.period);
            std::vector<std::int64_t> kept;
            std::set_intersection(out.pulses.begin(), out.pulses.end(), v.begin(), v.end(),
                                  std::back_inserter(kept));
            out.pulses = std::move(kept);
        }
        break;
    }
    case Pattern::Op::Complement: {
        const Onsets o = build(p.operands()[0], names);
        out.period = o.period;
        std::size_t next = 0;
        for (std::int64_t pulse = 0; pulse < out.period; ++pulse) {
            if (next < o.pulses.size() && o.pulses[next] == pulse) {
                ++next;
            } else {
                out.pulses.push_back(pulse);
            }
        }
        break;
    }
    case Pattern::Op::Rotate: {
        const Onsets o = build(p.operands()[0], names);
        const std::int64_t period = o.period;
        out.period = period;
        // r % period is in (-period, period). Adding period only when it is
        // negative stays in [0, period); adding it to a positive remainder could
        // overflow when the period is above half the largest int64. The loop
        // below adds by only to a pulse below period - by, so it cannot overflow.
        std::int64_t by = p.ints()[0] % period;
        if (by < 0) {
            by += period;
        }
        for (const std::int64_t pulse : o.pulses) {
            out.pulses.push_back(pulse >= period - by ? pulse - (period - by) : pulse + by);
        }
        std::sort(out.pulses.begin(), out.pulses.end());
        break;
    }
    case Pattern::Op::Euclid:
        out.period = p.ints()[1];
        out.pulses = euclidOnsets(p.ints()[0], p.ints()[1]);
        break;
    case Pattern::Op::Residue:
        out.period = p.ints()[0];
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
        out.period = start;
        break;
    }
    case Pattern::Op::Fixed:
        out.period = p.ints()[0];
        out.pulses = p.list();
        std::sort(out.pulses.begin(), out.pulses.end());
        break;
    case Pattern::Op::Ref: {
        const std::vector<bool>& b = names.bits.at(p.name());
        out.period = static_cast<std::int64_t>(b.size());
        for (std::size_t i = 0; i < b.size(); ++i) {
            if (b[i]) {
                out.pulses.push_back(static_cast<std::int64_t>(i));
            }
        }
        break;
    }
    }
    return out;
}

}  // namespace

Result<Onsets> evaluate(const Pattern& pattern, const PatternTable& table, Limits limits) {
    Names names{table, limits, {}, {}, {}, {}};
    const Result<std::int64_t> period = periodOf(pattern, names);
    if (std::holds_alternative<Error>(period)) {
        return std::get<Error>(period);
    }
    // Pass two, names first: each is built once, from the names it refers to.
    for (const std::string& name : names.order) {
        const Onsets o = build(table.at(name), names);
        std::vector<bool> b(static_cast<std::size_t>(o.period), false);
        for (const std::int64_t pulse : o.pulses) {
            b[static_cast<std::size_t>(pulse)] = true;
        }
        names.bits.emplace(name, std::move(b));
    }
    return build(pattern, names);
}

}  // namespace groovespec
