#include "parsers/StopWordsFilter.hpp"

#include <gtest/gtest.h>

using namespace searcher;

namespace {

struct Case {
    std::string name;
    std::vector<std::string> words;
    std::vector<std::string> expectedFilter;
    std::vector<std::string> expectedQuery;
};

const std::vector<Case> cases = {
    {"stop word in the middle", {"ala", "i", "kot"},            {"ala", "kot"},           {"ala", "kot"}},
    {"no stop words",           {"ala", "ma", "kota"},          {"ala", "ma", "kota"},    {"ala", "ma", "kota"}},
    {"only stop words",         {"the", "and", "w"},            {},                       {"the", "and", "w"}},
    {"empty input",             {},                             {},                       {}},
    {"only whole words",        {"world", "input", "zebra"},    {"world", "input", "zebra"}, {"world", "input", "zebra"}},
    {"duplicates stay",         {"java", "the", "java"},        {"java", "java"},         {"java", "java"}},
};
}

TEST(StopWordsFilterTest,FiltersAllCases){
    for (const auto& c : cases) {
    EXPECT_EQ(StopWordsFilter::filter(c.words), c.expectedFilter) << "case: " << c.name;
    EXPECT_EQ(StopWordsFilter::filterQuery(c.words), c.expectedQuery) << "case: " << c.name;
    }   
}
