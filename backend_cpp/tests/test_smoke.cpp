#include <gtest/gtest.h>

#include "Types.hpp"
#include "parsers/TextFileParser.hpp"
#include "strategies/PathSearchStrategy.hpp"

#include <string>
#include <vector>

using namespace searcher;

TEST(TextFileParserTest, TokenizesLowercaseAndRemovesPunctuation)
{
    auto words = TextFileParser::tokenizeText("C++, to swietny (jezyk)!");

    ASSERT_EQ(words.size(), 4u);
    EXPECT_EQ(words[0], "c++");
    EXPECT_EQ(words[1], "to");
    EXPECT_EQ(words[2], "swietny");
    EXPECT_EQ(words[3], "jezyk");
}