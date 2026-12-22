// SPDX-License-Identifier: Apache-2.0
//
// The pattern value: a rhythm written as a formula.
//
// The formula is the pattern (design principle 9). A Pattern records how a
// rhythm was written, such as euclid(5, 16) or the complement of a named
// pattern, and never the onsets computed from it. Two patterns that produce the
// same onsets but are written differently are different formulas.
//
// Evaluating a pattern allocates and may take time proportional to its period.
// Evaluation must not run on an audio thread: evaluate on a control thread and
// hand the audio thread the result.
//
// Factories do not validate. Whether a pattern is legal is decided in one place,
// when it is evaluated.
#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace groovespec {

// A moved-from Pattern may only be assigned to or destroyed.
class Pattern {
public:
    enum class Op { Euclid, Residue, Cells, Fixed, Union, Intersect, Complement, Rotate, Ref };

    // euclid(k, n): ints() = {k, n}.
    static Pattern euclid(std::int64_t k, std::int64_t n);
    // residue(modulus, residues): ints() = {modulus}, list() = residues.
    static Pattern residue(std::int64_t modulus, std::vector<std::int64_t> residues);
    // cells(lengths): list() = the cell lengths, in order.
    static Pattern cells(std::vector<std::int64_t> lengths);
    // fixed(pulses, period): ints() = {period}, list() = pulses.
    static Pattern fixed(std::vector<std::int64_t> pulses, std::int64_t period);
    // union: operands() = the patterns united, in the order written.
    static Pattern unite(std::vector<Pattern> operands);
    // intersect: operands() = the patterns intersected, in the order written.
    static Pattern intersect(std::vector<Pattern> operands);
    // complement: operands() = {the pattern complemented}.
    static Pattern complement(Pattern operand);
    // rotate(p, by): operands() = {p}, ints() = {by}.
    static Pattern rotate(Pattern operand, std::int64_t by);
    // ref(name): name() = the referenced pattern's name.
    static Pattern ref(std::string name);

    Op op() const;
    // Integer arguments; their meaning per operator is documented on the factories.
    // Empty for operators that take none.
    const std::vector<std::int64_t>& ints() const;
    // List argument: residues, cell lengths or fixed pulses. Empty otherwise.
    const std::vector<std::int64_t>& list() const;
    // Sub-patterns of union, intersect, complement and rotate. Empty otherwise.
    const std::vector<Pattern>& operands() const;
    // The referenced name for Ref. Empty otherwise.
    const std::string& name() const;

private:
    struct Node;
    explicit Pattern(std::shared_ptr<const Node> node);
    std::shared_ptr<const Node> node_;
};

// Structural equality: the same operator written with the same arguments. It
// compares formulas, not rhythms; equality in the language (design §3.1) is
// sameRhythm on the evaluated onsets, so euclid(2, 4) and residue(2, {0}) differ
// here and are the same rhythm there.
bool operator==(const Pattern& a, const Pattern& b);
bool operator!=(const Pattern& a, const Pattern& b);

using PatternTable = std::map<std::string, Pattern>;

}  // namespace groovespec
