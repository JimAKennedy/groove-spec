// SPDX-License-Identifier: Apache-2.0
#include "groovespec/pattern.h"

#include <utility>

namespace groovespec {

struct Pattern::Node {
    Op op;
    std::vector<std::int64_t> ints;
    std::vector<std::int64_t> list;
    std::vector<Pattern> operands;
    std::string name;
};

Pattern::Pattern(std::shared_ptr<const Node> node) : node_(std::move(node)) {}

Pattern Pattern::euclid(std::int64_t k, std::int64_t n) {
    return Pattern(std::make_shared<const Node>(Node{Op::Euclid, {k, n}, {}, {}, {}}));
}

Pattern Pattern::residue(std::int64_t modulus, std::vector<std::int64_t> residues) {
    return Pattern(
        std::make_shared<const Node>(Node{Op::Residue, {modulus}, std::move(residues), {}, {}}));
}

Pattern Pattern::cells(std::vector<std::int64_t> lengths) {
    return Pattern(std::make_shared<const Node>(Node{Op::Cells, {}, std::move(lengths), {}, {}}));
}

Pattern Pattern::fixed(std::vector<std::int64_t> pulses, std::int64_t period) {
    return Pattern(
        std::make_shared<const Node>(Node{Op::Fixed, {period}, std::move(pulses), {}, {}}));
}

Pattern Pattern::unite(std::vector<Pattern> operands) {
    return Pattern(
        std::make_shared<const Node>(Node{Op::Union, {}, {}, std::move(operands), {}}));
}

Pattern Pattern::intersect(std::vector<Pattern> operands) {
    return Pattern(
        std::make_shared<const Node>(Node{Op::Intersect, {}, {}, std::move(operands), {}}));
}

Pattern Pattern::complement(Pattern operand) {
    std::vector<Pattern> operands;
    operands.push_back(std::move(operand));
    return Pattern(
        std::make_shared<const Node>(Node{Op::Complement, {}, {}, std::move(operands), {}}));
}

Pattern Pattern::rotate(Pattern operand, std::int64_t by) {
    std::vector<Pattern> operands;
    operands.push_back(std::move(operand));
    return Pattern(
        std::make_shared<const Node>(Node{Op::Rotate, {by}, {}, std::move(operands), {}}));
}

Pattern Pattern::ref(std::string name) {
    return Pattern(std::make_shared<const Node>(Node{Op::Ref, {}, {}, {}, std::move(name)}));
}

Pattern Pattern::moduli(Pattern operand, const std::vector<std::pair<std::int64_t, std::int64_t>>& changes, Room room) {
    std::vector<Pattern> operands;
    operands.push_back(std::move(operand));
    std::vector<std::int64_t> list;
    for (const auto& [from, to] : changes) {
        list.push_back(from);
        list.push_back(to);
    }
    return Pattern(std::make_shared<const Node>(
        Node{Op::Moduli, {room == Room::Drop ? 1 : 0}, std::move(list), std::move(operands), {}}));
}

Pattern::Op Pattern::op() const { return node_->op; }
const std::vector<std::int64_t>& Pattern::ints() const { return node_->ints; }
const std::vector<std::int64_t>& Pattern::list() const { return node_->list; }
const std::vector<Pattern>& Pattern::operands() const { return node_->operands; }
const std::string& Pattern::name() const { return node_->name; }

bool operator==(const Pattern& a, const Pattern& b) {
    return a.op() == b.op() && a.ints() == b.ints() && a.list() == b.list() &&
           a.name() == b.name() && a.operands() == b.operands();
}

bool operator!=(const Pattern& a, const Pattern& b) { return !(a == b); }

}  // namespace groovespec
