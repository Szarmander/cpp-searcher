#include <gtest/gtest.h>

#include "FuzzyMatcher.hpp"
#include <string>
#include <vector>

using namespace searcher;

namespace {

struct Case {
std::string name;
std::u32string a;
std::u32string b;
int expected;
};

const std::vector<Case> cases = {
    {"one letter replaced", U"piez",    U"pies",    1},
    {"identical",           U"kot",     U"kot",     0},
    {"one letter added",    U"kot",     U"koty",    1},
    {"first word empty",    U"",        U"kot",     3},
    {"both empty",          U"",        U"",        0},
    {"swapped letters",     U"projket", U"projekt", 2},
    {"polish letters",      U"zolty",   U"żółty",   3},
    {"nothing in common",   U"abc",     U"xyz",     3},
};
}

TEST(FuzzyMatcherTest,PassesGeneralCases){
    for (const auto& c : cases){
        int result = FuzzyMatcher::distance(c.a,c.b);
        EXPECT_EQ(result, c.expected) << "input: " << c.name << '\n';
    }
}

TEST(FuzzyMatcherTest, MaxTyposDependsOnLength){
    EXPECT_EQ(FuzzyMatcher::maxTypos(3), 0);
    EXPECT_EQ(FuzzyMatcher::maxTypos(4), 1);
    EXPECT_EQ(FuzzyMatcher::maxTypos(6), 1);
    EXPECT_EQ(FuzzyMatcher::maxTypos(7), 2);
}

TEST(FuzzyMatcherTest, ConvertsUtf8ToLetters){
    EXPECT_TRUE(FuzzyMatcher::toU32("") == U"");
    EXPECT_TRUE(FuzzyMatcher::toU32("kot") == U"kot");
    EXPECT_TRUE(FuzzyMatcher::toU32("żółty") == U"żółty");
}

TEST(FuzzyMatcherTest, IsSimilarAcceptsOnlySmallTypos){
    EXPECT_TRUE(FuzzyMatcher::isSimilar("piez", "pies"));
    EXPECT_TRUE(FuzzyMatcher::isSimilar("projket", "projekt"));
    EXPECT_TRUE(FuzzyMatcher::isSimilar("krakow", "kraków"));
    EXPECT_FALSE(FuzzyMatcher::isSimilar("kot", "kod"));
    EXPECT_FALSE(FuzzyMatcher::isSimilar("pies", "psa"));
    EXPECT_FALSE(FuzzyMatcher::isSimilar("java", "javascript"));
}
