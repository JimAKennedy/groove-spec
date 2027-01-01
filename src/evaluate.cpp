// SPDX-License-Identifier: Apache-2.0
#include <groovespec/evaluate.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <iterator>
#include <map>
#include <numeric>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <string>
#include <utility>
#include <vector>

#include "moduli.h"
#include "reduce.h"
#include "sieve.h"
#include "steps.h"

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

using Under = detail::Moduli::Id;  // the changes of moduli something stands under

// A name under changes of moduli, as one text. No name holds a NUL.
std::string keyOf(const std::string& name, Under under) {
    return under == 0 ? name : name + '\0' + std::to_string(under);
}

// The names met so far by one Evaluator. Names are resolved by an explicit stack
// (see periodOf), never by recursion, and each is resolved once for each list of changes of
// moduli it is met under.
struct Names {
    struct Entry {
        std::int64_t period = 0;
        std::size_t place = 0;  // in `order`
    };
    struct Met {
        std::string name;
        Under under;
    };
    Names(const PatternTable& t, Limits l, detail::Moduli& m, Names* b, bool lists)
        : table(t), limits(l), moduli(m), budget(b ? *b : *this), listing(lists) {}
    const PatternTable& table;
    const Limits limits;
    detail::Moduli& moduli;
    Names& budget;  // whose work what stands under changes of moduli is counted in
    std::unordered_map<std::string, Entry> entries;  // those resolved, by keyOf
    std::unordered_set<std::string> open;  // names being resolved, whatever they are under
    std::vector<Met> order;  // names in the order they finished: dependencies first
    // The moduli of each name's own formula, sorted, for those a `moduli` has asked about.
    std::unordered_map<std::string, std::vector<std::int64_t>> written;
    // A name whose own check failed, by keyOf, and why. checkedPeriod reports that error where
    // the name is referred to, so the first problem in reading order wins.
    std::string failed;
    Error failure;
    // Pass two: the onsets of each finished name, one bit per pulse, by keyOf.
    std::unordered_map<std::string, std::vector<bool>> bits;
    std::int64_t work = 0;  // counted so far, never above limits.maxWork
    // Whether periods are worked out. When not, pass one finds the same faults in the same
    // order, and every pattern that is right has a period, whatever it says.
    const bool listing;
};

// Counts `pulses` of work, or returns the Error of having none left.
std::optional<Error> spend(std::int64_t pulses, Names& names) {
    if (names.limits.maxWork == INT64_MAX) {
        return std::nullopt;
    }
    if (pulses <= names.limits.maxWork - names.work) {
        names.work += pulses;
        return std::nullopt;
    }
    Error e;
    e.kind = Error::Kind::TooMuchWork;
    e.message = "evaluating this takes more work than the limit of " +
                std::to_string(names.limits.maxWork) + " pulses";
    e.limit = names.limits.maxWork;
    return e;
}

Result<std::int64_t> uncountedPeriod(const Pattern& p, Under under, Names& names);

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

// The moduli of the formula `p` gives, sorted, where `names.written` has those of every name it
// refers to. What it reads is counted.
Result<std::vector<std::int64_t>> moduliOf(const Pattern& p, Names& names) {
    std::vector<std::int64_t> out;
    if (p.op() == Pattern::Op::Residue) {
        out.push_back(p.ints()[0]);
    } else if (p.op() == Pattern::Op::Ref) {
        out = names.written.at(p.name());
    }
    for (const Pattern& part : p.operands()) {
        auto of = moduliOf(part, names);
        if (std::holds_alternative<Error>(of)) {
            return of;
        }
        const auto& more = std::get<std::vector<std::int64_t>>(of);
        out.insert(out.end(), more.begin(), more.end());
    }
    if (p.op() == Pattern::Op::Moduli) {
        for (std::int64_t& modulus : out) {
            modulus = detail::Moduli::changed(p, modulus);
        }
    }
    if (std::optional<Error> e = spend(static_cast<std::int64_t>(out.size() + p.list().size()) + 1, names.budget)) {
        return *std::move(e);
    }
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
    return out;
}

// The same for any `p` whose names have all been resolved, so that none goes round.
Result<std::vector<std::int64_t>> writtenModuli(const Pattern& p, Names& names) {
    std::vector<const std::string*> stack;
    collectRefs(p, stack);
    while (!stack.empty()) {
        const std::string& name = *stack.back();
        if (names.written.count(name) != 0) {
            stack.pop_back();
            continue;
        }
        const Pattern& expr = names.table.at(name);
        std::vector<const std::string*> refs;
        collectRefs(expr, refs);
        const std::size_t before = stack.size();
        for (const std::string* ref : refs) {
            if (names.written.count(*ref) == 0) {
                stack.push_back(ref);
            }
        }
        if (stack.size() != before) {
            continue;
        }
        auto of = moduliOf(expr, names);
        if (std::holds_alternative<Error>(of)) {
            return of;
        }
        names.written.emplace(name, std::get<std::vector<std::int64_t>>(std::move(of)));
        stack.pop_back();
    }
    return moduliOf(p, names);
}

// What is wrong with the changes of `p`, a `moduli` whose own pattern is right.
std::optional<Error> checkChanges(const Pattern& p, Names& names) {
    const std::vector<std::int64_t>& changes = p.list();
    if (changes.empty()) {
        return invalid("moduli: no modulus is changed");
    }
    std::vector<std::int64_t> from;
    for (std::size_t i = 0; i < changes.size(); i += 2) {
        if (changes[i + 1] < 1) {
            return invalid("moduli: " + std::to_string(changes[i + 1]) + " cannot be a modulus, which is at least 1");
        }
        from.push_back(changes[i]);
    }
    std::sort(from.begin(), from.end());
    if (std::adjacent_find(from.begin(), from.end()) != from.end()) {
        return invalid("moduli: a modulus is changed twice");
    }
    const auto known = writtenModuli(p.operands()[0], names);
    if (const auto* e = std::get_if<Error>(&known)) {
        return *e;
    }
    const auto& there = std::get<std::vector<std::int64_t>>(known);
    for (std::size_t i = 0; i < changes.size(); i += 2) {
        if (!std::binary_search(there.begin(), there.end(), changes[i])) {
            return invalid("moduli: no residue of the pattern has the modulus " + std::to_string(changes[i]));
        }
    }
    return std::nullopt;
}

// Pass one. Checks the arguments and returns the period, allocating nothing
// proportional to it. Returns an Error when the pattern is illegal, too long, or
// more work than is left; pass two does the work counted here.
Result<std::int64_t> checkedPeriod(const Pattern& p, Under under, Names& names) {
    if (under != 0) {
        // A name costs more than its period to keep, and there may be one for each way to change it.
        constexpr std::int64_t kKept = 64;
        const auto reads = static_cast<std::int64_t>((p.list().size() + 1) * names.moduli.depth(under));
        if (std::optional<Error> e = spend(kKept + reads, names.budget)) {
            return *std::move(e);
        }
    }
    Result<std::int64_t> r = uncountedPeriod(p, under, names);
    if (const auto* period = std::get_if<std::int64_t>(&r)) {
        if (std::optional<Error> e = spend(*period, names)) {
            return *std::move(e);
        }
    }
    return r;
}

// checkedPeriod without this expression's own work; its parts' work is counted.
Result<std::int64_t> uncountedPeriod(const Pattern& p, Under under, Names& names) {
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
        std::int64_t m = p.ints()[0];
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
        m = names.moduli.modulus(m, under);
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
            const Result<std::int64_t> r = checkedPeriod(part, under, names);
            if (std::holds_alternative<Error>(r)) {
                return r;
            }
            if (!names.listing) {
                continue;
            }
            const std::int64_t b = std::get<std::int64_t>(r);
            const Result<std::int64_t> l = lcmWithin(a, b, limits);
            if (std::holds_alternative<Error>(l)) {
                return l;
            }
            a = std::get<std::int64_t>(l);
            if (std::optional<Error> e = spend(a, names)) {
                return *std::move(e);
            }
        }
        return a;
    }
    case Pattern::Op::Complement:
    case Pattern::Op::Rotate:
        return checkedPeriod(p.operands()[0], under, names);
    case Pattern::Op::Moduli: {
        const Result<std::int64_t> r = checkedPeriod(p.operands()[0], names.moduli.under(p, under), names);
        if (std::holds_alternative<Error>(r)) {
            return r;
        }
        if (std::optional<Error> e = checkChanges(p, names)) {
            return *std::move(e);
        }
        return r;
    }
    case Pattern::Op::Ref: {
        // periodOf has resolved every name this expression refers to before it
        // checks the expression, except one that is unknown, in progress or failed.
        const std::string& name = p.name();
        const std::string key = keyOf(name, under);
        const auto seen = names.entries.find(key);
        if (seen != names.entries.end()) {
            return seen->second.period;
        }
        if (key == names.failed) {
            return names.failure;
        }
        if (names.open.count(name) != 0) {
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

// A name an expression refers to, and the changes of moduli it does so under.
struct Reference {
    const std::string* name;
    Under under;
};

// Those of `p`, in the order collectRefs gives them.
void collectReferences(const Pattern& p, Under under, detail::Moduli& moduli, std::vector<Reference>& out) {
    if (p.op() == Pattern::Op::Ref) {
        out.push_back(Reference{&p.name(), under});
        return;
    }
    if (p.op() == Pattern::Op::Moduli) {
        under = moduli.under(p, under);
    }
    for (const Pattern& part : p.operands()) {
        collectReferences(part, under, moduli, out);
    }
}

// Pass one, over everything `root` reaches. Resolves the names reachable from `root`
// with an explicit stack, so the depth of a chain of names cannot overflow the
// call stack, and each name is checked once however often it is referred to under the same changes.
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
        Under under;
        std::string name;  // empty for the root
        std::vector<Reference> refs;
        std::size_t next = 0;
    };
    const auto open = [&names](const Pattern& expr, Under under, std::string name) {
        Frame f{&expr, under, std::move(name), {}, 0};
        collectReferences(expr, under, names.moduli, f.refs);
        return f;
    };
    std::vector<Frame> stack;
    // On an error, the names in progress are forgotten: they have no value, and a
    // later evaluation must not take them for a cycle.
    const auto forget = [&names] {
        names.open.clear();
        names.failed.clear();
    };
    stack.push_back(open(root, 0, std::string()));
    for (;;) {
        Frame& top = stack.back();
        // Resolve the next name that is unresolved and can be.
        bool pushed = false;
        while (top.next < top.refs.size()) {
            const std::string& name = *top.refs[top.next].name;
            const Under under = top.refs[top.next].under;
            if (names.entries.count(keyOf(name, under)) != 0) {
                ++top.next;
                continue;
            }
            if (names.open.count(name) != 0) {
                break;  // in progress: checkedPeriod reports the cycle
            }
            const auto target = names.table.find(name);
            if (target == names.table.end()) {
                break;  // unknown: checkedPeriod reports it
            }
            names.open.insert(name);
            ++top.next;
            stack.push_back(open(target->second, under, name));
            pushed = true;
            break;
        }
        if (pushed) {
            continue;
        }
        Result<std::int64_t> r = checkedPeriod(*top.expr, top.under, names);
        if (std::holds_alternative<Error>(r)) {
            // This name failed; each frame below reports it where it is referred to.
            while (stack.back().name.size() != 0) {
                names.failed = keyOf(stack.back().name, stack.back().under);
                names.failure = std::get<Error>(r);
                stack.pop_back();
                r = checkedPeriod(*stack.back().expr, stack.back().under, names);
                if (!std::holds_alternative<Error>(r)) {
                    break;  // unreachable: the failed name is in this expression
                }
            }
            forget();
            return r;
        }
        if (top.name.empty()) {
            return r;
        }
        names.entries.emplace(keyOf(top.name, top.under), Names::Entry{std::get<std::int64_t>(r), names.order.size()});
        names.open.erase(top.name);
        names.order.push_back(Names::Met{top.name, top.under});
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

// Pass two. The arguments are valid and every period is within the limit, so this
// allocates no more than the checked periods. It does not check again: each
// part's period comes with its onsets. Recursion is over one expression only;
// names were resolved, once each, before this runs.
Onsets build(const Pattern& p, Under under, Names& names) {
    Onsets out{0, {}};
    switch (p.op()) {
    case Pattern::Op::Union:
    case Pattern::Op::Intersect: {
        // Fold the operands in one at a time, so memory is the result and one
        // operand. Pass one checked that the running lcm stays within the limit.
        const bool isUnion = p.op() == Pattern::Op::Union;
        out = build(p.operands()[0], under, names);
        for (std::size_t i = 1; i < p.operands().size(); ++i) {
            const Onsets o = build(p.operands()[i], under, names);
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
    case Pattern::Op::Moduli:
        return build(p.operands()[0], names.moduli.under(p, under), names);
    case Pattern::Op::Complement: {
        const Onsets o = build(p.operands()[0], under, names);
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
        const Onsets o = build(p.operands()[0], under, names);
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
        out.period = names.moduli.modulus(p.ints()[0], under);
        out.pulses = names.moduli.remainders(p.ints()[0], p.list(), under);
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
        const std::vector<bool>& b = names.bits.at(keyOf(p.name(), under));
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

std::vector<bool> bitsOf(const Onsets& o) {
    std::vector<bool> bits(static_cast<std::size_t>(o.period), false);
    for (const std::int64_t pulse : o.pulses) {
        bits[static_cast<std::size_t>(pulse)] = true;
    }
    return bits;
}

}  // namespace

struct Evaluator::State {
    State(const PatternTable& table, const Limits& limits)
        : names(table, limits, moduli, nullptr, true),
          asked(table, Limits{std::numeric_limits<std::int64_t>::max(), std::numeric_limits<std::int64_t>::max()}, moduli,
                &names, false) {}
    detail::Moduli moduli = {};
    Names names;
    std::size_t built = 0;  // how many of names.order have their bits
    Names asked;  // those reached by `within`, whose periods are not worked out
    std::vector<std::string> met = {};  // the names of both, each after every name it refers to
    std::unordered_set<std::string> isMet = {};

    void meet(const std::vector<Names::Met>& order, std::size_t from) {
        for (std::size_t i = from; i < order.size(); ++i) {
            if (isMet.insert(order[i].name).second) {
                met.push_back(order[i].name);
            }
        }
    }
};

Evaluator::Evaluator(const PatternTable& table, Limits limits)
    : state_(new State(table, limits)) {}

Evaluator::~Evaluator() = default;

Result<Onsets> Evaluator::evaluate(const Pattern& pattern) {
    Names& names = state_->names;
    const Result<std::int64_t> period = periodOf(pattern, names);
    state_->meet(names.order, state_->built);
    // Pass two, names first: each is built once, from the names it refers to. The
    // names that finished before an error are built too, since they are kept.
    for (; state_->built < names.order.size(); ++state_->built) {
        const Names::Met& met = names.order[state_->built];
        names.bits.emplace(keyOf(met.name, met.under), bitsOf(build(names.table.at(met.name), met.under, names)));
    }
    if (std::holds_alternative<Error>(period)) {
        return std::get<Error>(period);
    }
    return build(pattern, 0, names);
}

std::optional<Error> Evaluator::evaluateName(const std::string& name) {
    Names& names = state_->names;
    if (state_->isMet.count(name) != 0) {
        return std::nullopt;
    }
    Result<Onsets> r = evaluate(names.table.at(name));
    if (std::holds_alternative<Error>(r)) {
        return std::get<Error>(std::move(r));
    }
    const Onsets& onsets = std::get<Onsets>(r);
    names.entries.emplace(name, Names::Entry{onsets.period, names.order.size()});
    names.bits.emplace(name, bitsOf(onsets));
    names.order.push_back(Names::Met{name, 0});
    ++state_->built;
    state_->meet(names.order, names.order.size() - 1);
    return std::nullopt;
}

Result<std::vector<std::int64_t>> Evaluator::within(const Pattern& pattern, std::int64_t low, std::int64_t high, std::int64_t beyond) {
    Names& asked = state_->asked;
    const std::size_t before = asked.order.size();
    const Result<std::int64_t> right = periodOf(pattern, asked);
    state_->meet(asked.order, before);
    if (std::holds_alternative<Error>(right)) {
        return std::get<Error>(right);
    }
    return detail::numbersWithin(
        pattern, low, high, beyond,
        detail::Asking{asked.table, state_->names.limits, state_->moduli,
                       [&](const std::string& name, Under under) { return asked.entries.at(keyOf(name, under)).place; },
                       [&](std::int64_t work) { return spend(work, state_->names); }});
}

const std::vector<std::string>& Evaluator::evaluatedNames() const {
    return state_->met;
}

std::optional<Error> Evaluator::countWork(std::int64_t pulses) {
    return spend(pulses, state_->names);
}

Result<Hits> Evaluator::over(const Hits& lane, const std::vector<std::int64_t>& periods) {
    Names& names = state_->names;
    std::int64_t period = lane.onsets.period;
    for (const std::int64_t each : periods) {
        const Result<std::int64_t> l = lcmWithin(period, each, names.limits);
        if (std::holds_alternative<Error>(l)) {
            return std::get<Error>(l);
        }
        period = std::get<std::int64_t>(l);
    }
    if (std::optional<Error> e = spend(period, names)) {
        return *std::move(e);
    }
    Hits out;
    out.onsets.period = period;
    out.onsets.pulses = unrolled(lane.onsets, period);
    const std::size_t hits = lane.onsets.pulses.size();
    const auto repeated = [&](const auto& values, auto& to) {
        if (values.empty()) {
            return;
        }
        to.reserve(out.onsets.pulses.size());
        for (std::size_t i = 0; i < out.onsets.pulses.size(); ++i) {
            to.push_back(values[i % hits]);
        }
    };
    repeated(lane.levels, out.levels);
    repeated(lane.voices, out.voices);
    repeated(lane.steps, out.steps);
    repeated(lane.lengths, out.lengths);
    repeated(lane.dynamics, out.dynamics);
    return out;
}

Result<std::vector<std::int64_t>> Evaluator::weights(const std::vector<Onsets>& levels) {
    Names& names = state_->names;
    std::int64_t period = 1;
    for (const Onsets& level : levels) {
        const Result<std::int64_t> l = lcmWithin(period, level.period, names.limits);
        if (std::holds_alternative<Error>(l)) {
            return std::get<Error>(l);
        }
        period = std::get<std::int64_t>(l);
    }
    for (std::size_t i = 0; i < std::max<std::size_t>(levels.size(), 1); ++i) {
        if (std::optional<Error> e = spend(period, names)) {
            return *std::move(e);
        }
    }
    std::vector<std::int64_t> out(static_cast<std::size_t>(period), 0);
    for (const Onsets& level : levels) {
        for (const std::int64_t pulse : unrolled(level, period)) {
            ++out[static_cast<std::size_t>(pulse)];
        }
    }
    return out;
}

Result<Onsets> Evaluator::inLanePulses(const Onsets& level, Pulse meter, Pulse lane) {
    Names& names = state_->names;
    const detail::Steps steps(lane, meter);
    // One lane pulse is x/y meter pulses, so only every y-th falls on one, and they
    // come round to the same place in the level after period / gcd(period, x) of those.
    const std::int64_t x = steps.xModulo(level.period);
    const std::int64_t count = level.period / std::gcd(level.period, x);
    if (!steps.y || count > names.limits.maxPeriod / *steps.y) {
        if (!steps.y || count > std::numeric_limits<std::int64_t>::max() / *steps.y) {
            return tooLongBeyond64(names.limits);
        }
        return tooLong(count * *steps.y, names.limits);
    }
    Onsets out{count * *steps.y, {}};
    // The level is read whole, however few of its pulses the lane meets.
    for (const std::int64_t work : {level.period, out.period}) {
        if (std::optional<Error> e = spend(work, names)) {
            return *std::move(e);
        }
    }
    const std::vector<bool> in = bitsOf(level);
    std::int64_t at = 0;
    for (std::int64_t i = 0; i < count; ++i) {
        if (in[static_cast<std::size_t>(at)]) {
            out.pulses.push_back(i * *steps.y);
        }
        at = at >= level.period - x ? at - (level.period - x) : at + x;
    }
    return out;
}

std::int64_t weightAt(const EvaluatedMeter& meter, Pulse lane, std::int64_t p) {
    const detail::Steps steps(lane, meter.pulse);
    if (p == 0) {
        return meter.weights[0];
    }
    if (!steps.y || p % *steps.y != 0) {
        return 0;
    }
    const auto period = static_cast<std::int64_t>(meter.weights.size());
    const std::int64_t at =
        detail::mulModulo(p / *steps.y % period, steps.xModulo(period), period);
    return meter.weights[static_cast<std::size_t>(at)];
}

Result<Hits> Evaluator::lane(const Onsets& hits, const std::vector<Onsets>& accents) {
    Names& names = state_->names;
    std::int64_t period = hits.period;
    for (const Onsets& accent : accents) {
        const Result<std::int64_t> l = lcmWithin(period, accent.period, names.limits);
        if (std::holds_alternative<Error>(l)) {
            return std::get<Error>(l);
        }
        period = std::get<std::int64_t>(l);
    }
    // Once for the hits and the first accent, and once for each accent after it.
    for (std::size_t i = 0; i < std::max<std::size_t>(accents.size(), 1); ++i) {
        if (std::optional<Error> e = spend(period, names)) {
            return *std::move(e);
        }
    }
    Hits out;
    out.onsets.period = period;
    out.onsets.pulses = unrolled(hits, period);
    out.levels.assign(out.onsets.pulses.size(), 0);
    std::int32_t level = 0;
    for (const Onsets& accent : accents) {
        ++level;
        const std::vector<bool> stressed = bitsOf(accent);
        for (std::size_t i = 0; i < out.levels.size(); ++i) {
            if (out.levels[i] == 0 &&
                stressed[static_cast<std::size_t>(out.onsets.pulses[i] % accent.period)]) {
                out.levels[i] = level;
            }
        }
    }
    return out;
}

Result<Onsets> evaluate(const Pattern& pattern, const PatternTable& table, Limits limits) {
    return Evaluator(table, limits).evaluate(pattern);
}

Result<Hits> evaluateLane(const Pattern& hits, const std::optional<Pattern>& accent,
                          const PatternTable& table, Limits limits) {
    Evaluator evaluator(table, limits);
    const Result<Onsets> h = evaluator.evaluate(hits);
    if (std::holds_alternative<Error>(h)) {
        return std::get<Error>(h);
    }
    std::vector<Onsets> accents;
    if (accent) {
        Result<Onsets> a = evaluator.evaluate(*accent);
        if (std::holds_alternative<Error>(a)) {
            return std::get<Error>(std::move(a));
        }
        accents.push_back(std::get<Onsets>(std::move(a)));
    }
    return evaluator.lane(std::get<Onsets>(h), accents);
}

Hits reduce(const Hits& hits) {
    const std::int64_t period = hits.onsets.period;
    const std::vector<std::int64_t>& pulses = hits.onsets.pulses;
    // A number for each hit, alike for two that have the same level, voice, step, length and dynamic.
    std::vector<std::int32_t> alike = hits.levels;
    if (!hits.voices.empty() || !hits.steps.empty() || !hits.lengths.empty() || !hits.dynamics.empty()) {
        std::map<std::array<std::int64_t, 5>, std::int32_t> numbers;
        for (std::size_t i = 0; i < alike.size(); ++i) {
            const auto of = [&](const auto& values) { return values.empty() ? std::int64_t{0} : std::int64_t{values[i]}; };
            alike[i] = numbers
                           .emplace(std::array<std::int64_t, 5>{of(hits.levels), of(hits.voices), of(hits.steps), of(hits.lengths), of(hits.dynamics)},
                                    static_cast<std::int32_t>(numbers.size()))
                           .first->second;
        }
    }
    // What each pulse holds: -1 for a rest, or its hit's number.
    std::vector<std::int32_t> at(static_cast<std::size_t>(period), -1);
    for (std::size_t i = 0; i < pulses.size(); ++i) {
        at[static_cast<std::size_t>(pulses[i])] = alike[i];
    }
    // Moving the hits onto hits, one to one, leaves the rests on rests.
    const std::int64_t shortest = detail::shortestPeriod(period, [&](std::int64_t d) {
        for (const std::int64_t p : pulses) {
            if (at[static_cast<std::size_t>((p + d) % period)] != at[static_cast<std::size_t>(p)]) {
                return false;
            }
        }
        return true;
    });
    Hits out;
    out.onsets.period = shortest;
    for (std::size_t i = 0; i < pulses.size() && pulses[i] < shortest; ++i) {
        out.onsets.pulses.push_back(pulses[i]);
        out.levels.push_back(hits.levels[i]);
        if (!hits.voices.empty()) {
            out.voices.push_back(hits.voices[i]);
        }
        if (!hits.steps.empty()) {
            out.steps.push_back(hits.steps[i]);
        }
        if (!hits.lengths.empty()) {
            out.lengths.push_back(hits.lengths[i]);
        }
        if (!hits.dynamics.empty()) {
            out.dynamics.push_back(hits.dynamics[i]);
        }
    }
    return out;
}

}  // namespace groovespec
