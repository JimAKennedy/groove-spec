// SPDX-License-Identifier: Apache-2.0
#include "sieve.h"

#include <algorithm>
#include <functional>
#include <limits>
#include <map>
#include <set>
#include <tuple>
#include <utility>

#include "steps.h"

namespace groovespec::detail {
namespace {

// A sum of turns, which may be beyond 64 bits: high * 2^64 + low.
struct Turn {
    std::int64_t high = 0;
    std::uint64_t low = 0;

    Turn plus(std::int64_t by) const {
        Turn out{high + (by < 0 ? -1 : 0), low + static_cast<std::uint64_t>(by)};
        if (out.low < low) {
            ++out.high;
        }
        return out;
    }

    // In [0, m).
    std::int64_t modulo(std::int64_t m) const {
        const auto n = static_cast<std::uint64_t>(m);
        const std::int64_t turned = high % m;
        const auto wrap = static_cast<std::int64_t>((std::numeric_limits<std::uint64_t>::max() % n + 1) % n);  // 2^64
        const auto upper = static_cast<std::uint64_t>(mulModulo(turned < 0 ? turned + m : turned, wrap, m));
        return static_cast<std::int64_t>((upper + low % n) % n);
    }

    bool operator<(const Turn& other) const { return std::tie(high, low) < std::tie(other.high, other.low); }
};

// One bit for each number of the range.
using Bits = std::vector<bool>;

class Window {
public:
    Window(std::int64_t low, std::size_t width, const Asking& asking) : low_(low), width_(width), asking_(asking) {}

    // Counts what `make` will do for `p` turned by `by` and `under` changes of moduli, and notes the
    // names it will need.
    std::optional<Error> visit(const Pattern& p, Turn by, Moduli::Id under) {
        if (auto e = asking_.spend(static_cast<std::int64_t>(width_ + p.list().size()))) {
            return e;
        }
        if (p.op() == Pattern::Op::Euclid) {  // the one leaf whose period is listed
            const std::int64_t n = p.ints()[1];
            if (n > asking_.limits.maxPeriod) {
                Error e;
                e.kind = Error::Kind::PeriodTooLong;
                e.message = "period " + std::to_string(n) + " is longer than the limit " + std::to_string(asking_.limits.maxPeriod);
                e.needs = n;
                e.limit = asking_.limits.maxPeriod;
                return e;
            }
            return asking_.spend(n);
        }
        if (p.op() == Pattern::Op::Ref) {
            const std::size_t place = asking_.place(p.name(), under);
            names_[place] = Name{&p.name(), under};
            needed_[place].insert(by);
            return std::nullopt;
        }
        if (p.op() == Pattern::Op::Moduli) {
            under = asking_.moduli.under(p, under);
        }
        for (const Pattern& part : p.operands()) {
            if (auto e = visit(part, p.op() == Pattern::Op::Rotate ? by.plus(p.ints()[0]) : by, under)) {
                return e;
            }
        }
        return std::nullopt;
    }

    // Every name reached, from those that refer to others down, and then their bits from those
    // referred to up.
    std::optional<Error> names() {
        for (auto next = needed_.rbegin(); next != needed_.rend(); ++next) {
            // Visiting adds names that come later in this order alone.
            for (const Turn& by : next->second) {
                const Name name = names_.at(next->first);
                if (auto e = visit(asking_.table.at(*name.name), by, name.under)) {
                    return e;
                }
            }
        }
        for (const auto& [place, turns] : needed_) {
            for (const Turn& by : turns) {
                made_.emplace(std::pair(place, by), make(asking_.table.at(*names_.at(place).name), by, names_.at(place).under));
            }
        }
        return std::nullopt;
    }

    Bits make(const Pattern& p, Turn by, Moduli::Id under) const {
        switch (p.op()) {
        case Pattern::Op::Euclid: {
            const auto listed = evaluate(p, {}, asking_.limits);
            if (const auto* onsets = std::get_if<Onsets>(&listed)) {
                return every(onsets->period, onsets->pulses, by);
            }
            break;  // unreachable: its arguments are right and its period within the limit
        }
        case Pattern::Op::Residue:
            return every(asking_.moduli.modulus(p.ints()[0], under), asking_.moduli.remainders(p.ints()[0], p.list(), under), by);
        case Pattern::Op::Fixed:
            return every(p.ints()[0], p.list(), by);
        case Pattern::Op::Cells: {
            std::vector<std::int64_t> starts;
            std::int64_t at = 0;
            for (const std::int64_t size : p.list()) {
                starts.push_back(at);
                at += size;
            }
            return every(at, starts, by);
        }
        case Pattern::Op::Union:
        case Pattern::Op::Intersect: {
            Bits out = make(p.operands()[0], by, under);
            for (std::size_t k = 1; k < p.operands().size(); ++k) {
                const Bits part = make(p.operands()[k], by, under);
                for (std::size_t i = 0; i < width_; ++i) {
                    out[i] = p.op() == Pattern::Op::Union ? out[i] || part[i] : out[i] && part[i];
                }
            }
            return out;
        }
        case Pattern::Op::Complement: {
            Bits out = make(p.operands()[0], by, under);
            out.flip();
            return out;
        }
        case Pattern::Op::Rotate:
            return make(p.operands()[0], by.plus(p.ints()[0]), under);
        case Pattern::Op::Moduli:
            return make(p.operands()[0], by, asking_.moduli.under(p, under));
        case Pattern::Op::Ref:
            return made_.at(std::pair(asking_.place(p.name(), under), by));
        }
        return Bits(width_);
    }

private:
    // The numbers that are one of `held` modulo `period`, turned by `by`.
    Bits every(std::int64_t period, const std::vector<std::int64_t>& held, Turn by) const {
        Bits out(width_);
        const std::int64_t low = low_ % period;
        // What the range's first number is, turned back, in [0, period).
        std::int64_t first = (low < 0 ? low + period : low) - by.modulo(period);
        if (first < 0) {
            first += period;
        }
        const auto step = static_cast<std::uint64_t>(period);
        for (const std::int64_t n : held) {
            for (auto at = static_cast<std::uint64_t>(n >= first ? n - first : n - first + period); at < width_; at += step) {
                out[static_cast<std::size_t>(at)] = true;
            }
        }
        return out;
    }

    const std::int64_t low_;
    const std::size_t width_;  // below 2^31
    const Asking& asking_;
    struct Name {
        const std::string* name = nullptr;
        Moduli::Id under = 0;
    };
    std::map<std::size_t, Name> names_;             // by place
    std::map<std::size_t, std::set<Turn>> needed_;     // by place, how each is turned
    std::map<std::pair<std::size_t, Turn>, Bits> made_;
};

}  // namespace

Result<std::vector<std::int64_t>> numbersWithin(const Pattern& pattern, std::int64_t low, std::int64_t high,
                                                std::int64_t beyond, const Asking& asking) {
    std::vector<std::int64_t> out;
    if (high < low) {
        return out;
    }
    constexpr std::uint64_t kWidest = 2147483647;  // the most a law may draw among (§3.10)
    const std::uint64_t further = static_cast<std::uint64_t>(high) - static_cast<std::uint64_t>(low);
    if (further >= kWidest) {
        Error e;
        e.kind = Error::Kind::TooMuchWork;
        e.message = "a range of more than " + std::to_string(kWidest) + " steps is more than can be looked through";
        e.limit = static_cast<std::int64_t>(kWidest);
        return e;
    }
    Window window(low, static_cast<std::size_t>(further + 1), asking);
    const Turn back = beyond == std::numeric_limits<std::int64_t>::min()
                          ? Turn{}.plus(std::numeric_limits<std::int64_t>::max()).plus(1)  // it has no positive
                          : Turn{}.plus(-beyond);
    if (auto e = window.visit(pattern, back, 0)) {
        return *std::move(e);
    }
    if (auto e = window.names()) {
        return *std::move(e);
    }
    const Bits bits = window.make(pattern, back, 0);
    for (std::size_t i = 0; i < bits.size(); ++i) {
        if (bits[i]) {
            out.push_back(low + static_cast<std::int64_t>(i));
        }
    }
    return out;
}

}  // namespace groovespec::detail
