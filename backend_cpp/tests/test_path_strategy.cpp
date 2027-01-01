#include <gtest/gtest.h>

#include "strategies/PathSearchStrategy.hpp"

#include <cstdint>
#include <string>
#include <vector>

using namespace searcher;

namespace {

struct Case {
    std::string name;
    std::string query;
    std::vector<uint32_t> expected;
};

const std::vector<std::string> samplePaths = {
    "/home/adam/notes.txt",
    "/home/adam/Projects/main.cpp",
    "/home/adam/projects/parser.cpp",
    "/home/adam/my file.log",
    "/home/adam/żółty folder/ŁÓDŹ.txt",
    "C:\\Users\\Adam\\report.pdf",
};

const std::vector<Case> cases = {
    {"file name", "notes", {0}},
    {"extension", ".cpp", {1, 2}},
    {"directory name", "projects", {1, 2}},
    {"uppercase query", "NOTES", {0}},
    {"uppercase path", "adam\\report", {5}},
    {"part of a word", "pars", {2}},
    {"query with space", "my file", {3}},
    {"polish letters", "żółty", {4}},
    {"polish letters in different case", "łódź", {4}},
    {"matches every path", "adam", {0, 1, 2, 3, 4, 5}},
    {"dot is not a wildcard", "notes.t.t", {}},
    {"no match", "missing", {}},
    {"empty query", "", {}},
};

}

TEST(PathSearchStrategyTest, ReturnsExpectedIdsForEveryCase) {
    const PathSearchStrategy strategy(samplePaths);

    for (const auto& c : cases) {
        EXPECT_EQ(strategy.search(c.query), c.expected) << "case: " << c.name;
    }
}

TEST(PathSearchStrategyTest, ReturnsNothingWhenThereAreNoPaths) {
    const std::vector<std::string> noPaths;
    const PathSearchStrategy strategy(noPaths);

    EXPECT_TRUE(strategy.search("notes").empty());
}
