// SPDX-License-Identifier: Apache-2.0
#include <groovespec/evaluate.h>
#include <groovespec/pattern.h>

#include <gtest/gtest.h>

#include <cstdint>
#include <variant>
#include <vector>

using groovespec::Pattern;
using Ints = std::vector<std::int64_t>;

TEST(Pattern, FactoriesKeepArguments) {
    const Pattern e = Pattern::euclid(5, 16);
    EXPECT_EQ(e.op(), Pattern::Op::Euclid);
    EXPECT_EQ(e.ints(), (Ints{5, 16}));

    const Pattern r = Pattern::residue(8, {0, 1, 7});
    EXPECT_EQ(r.op(), Pattern::Op::Residue);
    EXPECT_EQ(r.ints(), (Ints{8}));
    EXPECT_EQ(r.list(), (Ints{0, 1, 7}));

    const Pattern f = Pattern::fixed({0, 3}, 16);
    EXPECT_EQ(f.op(), Pattern::Op::Fixed);
    EXPECT_EQ(f.ints(), (Ints{16}));
    EXPECT_EQ(f.list(), (Ints{0, 3}));

    const Pattern c = Pattern::cells({2, 2, 3});
    EXPECT_EQ(c.op(), Pattern::Op::Cells);
    EXPECT_EQ(c.list(), (Ints{2, 2, 3}));

    const Pattern t = Pattern::rotate(e, -3);
    EXPECT_EQ(t.op(), Pattern::Op::Rotate);
    EXPECT_EQ(t.ints(), (Ints{-3}));
    ASSERT_EQ(t.operands().size(), 1u);
    EXPECT_EQ(t.operands()[0], e);

    const Pattern n = Pattern::ref("x");
    EXPECT_EQ(n.op(), Pattern::Op::Ref);
    EXPECT_EQ(n.name(), "x");

    const Pattern u = Pattern::unite({e, n});
    EXPECT_EQ(u.op(), Pattern::Op::Union);
    EXPECT_EQ(u.operands().size(), 2u);
    EXPECT_EQ(Pattern::intersect({e, n}).op(), Pattern::Op::Intersect);
    EXPECT_EQ(Pattern::complement(e).op(), Pattern::Op::Complement);
    EXPECT_EQ(Pattern::complement(e).operands().size(), 1u);
}

TEST(Pattern, EqualityIsStructural) {
    EXPECT_NE(Pattern::euclid(2, 4), Pattern::residue(2, {0}));
    EXPECT_EQ(Pattern::unite({Pattern::euclid(3, 8), Pattern::ref("a")}),
              Pattern::unite({Pattern::euclid(3, 8), Pattern::ref("a")}));
    EXPECT_NE(Pattern::euclid(3, 8), Pattern::euclid(3, 9));
}

TEST(Pattern, SurvivesEvaluation) {
    const auto formula = [] {
        return Pattern::unite({Pattern::ref("kick"), Pattern::rotate(Pattern::euclid(3, 8), 2)});
    };
    groovespec::PatternTable table;
    table.emplace("kick", Pattern::residue(4, {0}));
    const Pattern pattern = formula();
    const auto result = groovespec::evaluate(pattern, table);
    ASSERT_TRUE(std::holds_alternative<groovespec::Onsets>(result));
    EXPECT_EQ(pattern, formula());
    ASSERT_EQ(pattern.operands().size(), 2u);
    EXPECT_EQ(pattern.operands()[0].op(), Pattern::Op::Ref);
    EXPECT_EQ(pattern.operands()[0].name(), "kick");
    EXPECT_EQ(pattern.operands()[1].op(), Pattern::Op::Rotate);
    EXPECT_EQ(table.at("kick"), Pattern::residue(4, {0}));
}
