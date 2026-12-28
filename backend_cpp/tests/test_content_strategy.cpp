#include <gtest/gtest.h>

#include "strategies/ContentSearchStrategy.hpp"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

using namespace searcher;

TEST(ContentSearchStrategyTest, FindsFilesContainingAllQueryWords)
{
    std::unordered_map<std::string, std::vector<uint32_t>> index = {
        {"projekt", {5, 2, 5, 8}},
        {"c++", {8, 1, 2}},
        {"java", {0, 2}}
    };

    ContentSearchStrategy strategy(index);

    auto matches = strategy.search("Projekt, C++!");

    ASSERT_EQ(matches.size(), 2u);
    EXPECT_EQ(matches[0], 2u);
    EXPECT_EQ(matches[1], 8u);

    auto singleWord = strategy.search("projekt");
    ASSERT_EQ(singleWord.size(), 3u);
    EXPECT_EQ(singleWord[0], 2u);
    EXPECT_EQ(singleWord[1], 5u);
    EXPECT_EQ(singleWord[2], 8u);

    auto missing = strategy.search("projekt python");
    EXPECT_TRUE(missing.empty());
}

TEST(ContentSearchStrategyTest, IgnoresStopWordsInQuery)
{
    std::unordered_map<std::string, std::vector<uint32_t>> index = {
        {"ala", {0, 1}},
        {"kot", {1}}
    };
    ContentSearchStrategy strategy(index);

    EXPECT_EQ(strategy.search("ala i kot"), (std::vector<uint32_t>{1}));
}