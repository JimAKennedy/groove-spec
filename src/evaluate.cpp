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

// The lcm of two periods, each within the limit, refused against the limit before
// the product is computed. `needs` is 0 when the lcm is beyond 64 bits.
Result<std::int64_t> lcmWithin(std::int64_t a, std::int64_t b, const Limits& limits) {
    const std::int64_t q = a / std::gcd(a, b);
    if (q > limits.maxPeriod / b) {
        if (q > std::numeric_limits<std::int64_t>::max() / b) {
            return tooLongBeyond64(limits);
        }
        return tooLong(q * b, limits);
    }
    return q * b;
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
    // A name whose own check failed, and why. checkedPeriod reports that error where
    // the name is referred to, so the first problem in reading order wins.
    std::string failedName;
    Error failure;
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
        std::vector<std::int64_t> sorted(p.list());
        std::sort(sorted.begin(), sorted.end());
        if (std::adjacent_find(sorted.begin(), sorted.end()) != sorted.end()) {
            return invalid("residue: a remainder is repeated");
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
                // 0 says the sum does not fit in 64 bits, as for a union's lcm.
                const std::int64_t room = std::numeric_limits<std::int64_t>::max() - sum;
                return tooLong(size > room ? 0 : sum + size, limits);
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
            const Result<std::int64_t> l = lcmWithin(a, b, limits);
            if (std::holds_alternative<Error>(l)) {
                return l;
            }
            a = std::get<std::int64_t>(l);
        }
        return a;
    }
    case Pattern::Op::Complement:
    case Pattern::Op::Rotate:
        return checkedPeriod(p.operands()[0], names);
    case Pattern::Op::Ref: {
        // periodOf has resolved every name this expression refers to before it
        // checks the expression, except one that is unknown, in progress or failed.
        const std::string& name = p.name();
        const auto seen = names.entries.find(name);
        if (seen != names.entries.end()) {
            if (seen->second.done) {
                return seen->second.period;
            }
            if (name == names.failedName) {
                return names.failure;
            }
            Error e;
            e.kind = Error::Kind::CircularName;
            e.message = "the pattern \"" + name + "\" refers to itself";
            e.name = name;
            return e;
        }
        Error e;
        e.kind = Error::Kind::UnknownName;
        e.message = "no pattern is named \"" + name + "\"";
        e.name = name;
        return e;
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

// The names an expression refers to, in the order they are read: depth first, left
// to right, the order checkedPeriod meets them.
void collectRefs(const Pattern& p, std::vector<const std::string*>& out) {
    if (p.op() == Pattern::Op::Ref) {
        out.push_back(&p.name());
        return;
    }
    for (const Pattern& part : p.operands()) {
        collectRefs(part, out);
    }
}

// Pass one over the whole document. Resolves the names reachable from `root`
// with an explicit stack, so the depth of a chain of names cannot overflow the
// call stack, and each name is checked once however often it is referred to.
// A name on the stack is in progress; meeting it again is a cycle, and the name
// is the first one met twice.
//
// A frame first resolves, in reading order, each name its expression refers to,
// then checks the expression once. If a name is unknown or in progress, or its
// own check fails, the expression is checked at that point, so whichever problem
// comes first in reading order is the one reported. The work is linear in the
// total size of the expressions reached.
Result<std::int64_t> periodOf(const Pattern& root, Names& names) {
    struct Frame {
        const Pattern* expr;
        std::string name;  // empty for the root
        std::vector<const std::string*> refs;
        std::size_t next = 0;
    };
    const auto open = [](const Pattern& expr, std::string name) {
        Frame f{&expr, std::move(name), {}, 0};
        collectRefs(expr, f.refs);
        return f;
    };
    std::vector<Frame> stack;
    stack.push_back(open(root, std::string()));
    for (;;) {
        Frame& top = stack.back();
        // Resolve the next name that is unresolved and can be.
        bool pushed = false;
        while (top.next < top.refs.size()) {
            const std::string& name = *top.refs[top.next];
            const auto seen = names.entries.find(name);
            if (seen != names.entries.end()) {
                if (!seen->second.done) {
                    break;  // in progress: checkedPeriod reports the cycle
                }
                ++top.next;
                continue;
            }
            const auto target = names.table.find(name);
            if (target == names.table.end()) {
                break;  // unknown: checkedPeriod reports it
            }
            names.entries.emplace(name, Names::Entry{});
            ++top.next;
            stack.push_back(open(target->second, name));
            pushed = true;
            break;
        }
        if (pushed) {
            continue;
        }
        Result<std::int64_t> r = checkedPeriod(*top.expr, names);
        if (std::holds_alternative<Error>(r)) {
            // This name failed; each frame below reports it where it is referred to.
            while (stack.back().name.size() != 0) {
                names.failedName = stack.back().name;
                names.failure = std::get<Error>(r);
                stack.pop_back();
                r = checkedPeriod(*stack.back().expr, names);
                if (!std::holds_alternative<Error>(r)) {
                    break;  // unreachable: the failed name is in this expression
                }
            }
            return r;
        }
        if (top.name.empty()) {
            return r;
        }
        Names::Entry& entry = names.entries.at(top.name);
        entry.done = true;
        entry.period = std::get<std::int64_t>(r);
        names.order.push_back(top.name);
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

Onsets build(const Pattern& p, const Names& names);

// Pass two. The arguments are valid and every period is within the limit, so this
// allocates no more than the checked periods. It does not check again: each
// part's period comes with its onsets. Recursion is over one expression only;
// names were resolved, once each, before this runs.
Onsets build(const Pattern& p, const Names& names) {
    Onsets out{0, {}};
    switch (p.op()) {
    case Pattern::Op::Union:
    case Pattern::Op::Intersect: {
        // Fold the operands in one at a time, so memory is the result and one
        // operand. Pass one checked that the running lcm stays within the limit.
        const bool isUnion = p.op() == Pattern::Op::Union;
        out = build(p.operands()[0], names);
        for (std::size_t i = 1; i < p.operands().size(); ++i) {
            const Onsets o = build(p.operands()[i], names);
            const std::int64_t period = out.period / std::gcd(out.period, o.period) * o.period;
            const std::vector<std::int64_t> a = unrolled(out, period);
            const std::vector<std::int64_t> b = unrolled(o, period);
            std::vector<std::int64_t> merged;
            if (isUnion) {
                std::set_union(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(merged));
            } else {
                std::set_intersection(a.begin(), a.end(), b.begin(), b.end(),
                                      std::back_inserter(merged));
            }
            out = Onsets{period, std::move(merged)};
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
    Names names{table, limits, {}, {}, {}, {}, {}};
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

Result<Hits> evaluateLane(const Pattern& hits, const std::optional<Pattern>& accent,
                          const PatternTable& table, Limits limits) {
    Result<Onsets> h = evaluate(hits, table, limits);
    if (std::holds_alternative<Error>(h)) {
        return std::get<Error>(h);
    }
    const Onsets& base = std::get<Onsets>(h);
    if (!accent) {
        return Hits{base, std::vector<bool>(base.pulses.size(), false)};
    }
    Result<Onsets> a = evaluate(*accent, table, limits);
    if (std::holds_alternative<Error>(a)) {
        return std::get<Error>(a);
    }
    const Onsets& stress = std::get<Onsets>(a);
    const Result<std::int64_t> l = lcmWithin(base.period, stress.period, limits);
    if (std::holds_alternative<Error>(l)) {
        return std::get<Error>(l);
    }
    const std::int64_t period = std::get<std::int64_t>(l);
    std::vector<bool> accentBits(static_cast<std::size_t>(stress.period), false);
    for (const std::int64_t pulse : stress.pulses) {
        accentBits[static_cast<std::size_t>(pulse)] = true;
    }
    Hits out;
    out.onsets.period = period;
    for (std::int64_t offset = 0; offset < period; offset += base.period) {
        for (const std::int64_t pulse : base.pulses) {
            const std::int64_t at = offset + pulse;
            out.onsets.pulses.push_back(at);
            out.accented.push_back(accentBits[static_cast<std::size_t>(at % stress.period)]);
        }
    }
    return out;
}

}  // namespace groovespec
