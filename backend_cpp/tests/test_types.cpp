#include <gtest/gtest.h>

#include "Types.hpp"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

using namespace searcher;

namespace {

SearchResult makeResult(int score, const std::string& filePath) {
    SearchResult result;
    result.score = score;
    result.filePath = filePath;
    return result;
}

}

TEST(TypesTest, HigherScoreComesFirst) {
    const SearchResult better = makeResult(5, "/z.txt");
    const SearchResult worse = makeResult(2, "/a.txt");

    EXPECT_TRUE(better < worse);
    EXPECT_FALSE(worse < better);
}

TEST(TypesTest, EqualScoresAreOrderedByPath) {
    const SearchResult first = makeResult(3, "/a.txt");
    const SearchResult second = makeResult(3, "/b.txt");

    EXPECT_TRUE(first < second);
    EXPECT_FALSE(second < first);
    EXPECT_FALSE(first < first);
}

TEST(TypesTest, SortsResultsFromBestToWorst) {
    std::vector<SearchResult> results = {
        makeResult(2, "/c.txt"),
        makeResult(5, "/d.txt"),
        makeResult(3, "/b.txt"),
        makeResult(3, "/a.txt"),
    };
    const std::vector<std::string> expected = {"/d.txt", "/a.txt", "/b.txt", "/c.txt"};

    std::sort(results.begin(), results.end());

    std::vector<std::string> paths;
    for (const auto& result : results) {
        paths.push_back(result.filePath);
    }
    EXPECT_EQ(paths, expected);
}

TEST(TypesTest, ParsesSearchModes) {
    const std::vector<std::pair<std::string, SearchMode>> cases = {
        {"PATH", SearchMode::PATH},
        {"PATH_ONLY", SearchMode::PATH},
        {"CONTENT", SearchMode::CONTENT},
        {"CONTENT_ONLY", SearchMode::CONTENT},
        {"REGEX", SearchMode::REGEX},
        {"BOTH", SearchMode::BOTH},
        {"", SearchMode::BOTH},
        {"unknown", SearchMode::BOTH},
        {"path", SearchMode::BOTH},
    };

    for (const auto& [text, expected] : cases) {
        EXPECT_TRUE(parseSearchMode(text) == expected) << "mode: " << text;
    }
}

TEST(TypesTest, ConvertsEngineStatusToString) {
    EXPECT_EQ(toString(EngineStatus::IDLE), "IDLE");
    EXPECT_EQ(toString(EngineStatus::INDEXING), "INDEXING");
    EXPECT_EQ(toString(EngineStatus::READY), "READY");
    EXPECT_EQ(toString(EngineStatus::ERROR_STATE), "ERROR_STATE");
}
