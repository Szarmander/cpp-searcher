#include <gtest/gtest.h>

#include "strategies/RegexSearchStrategy.hpp"

#include <string>
#include <vector>

using namespace searcher;
namespace {
struct Case {std::string pattern; std::vector<uint32_t> expected;};

const std::vector<std::string> samplePaths = {
    "/home/jan/docs/raport.txt",            // 0
    "/home/jan/docs/notes.txt.bak",         // 1
    "/home/jan/backup/site_backup_12.zip",  // 2
    "/home/jan/backup/site_backup_old.zip", // 3
    "/home/jan/src/Main.CPP",               // 4
    "/home/jan/src/utils.hpp",              // 5
    "/home/jan/images/photo_2024.png",      // 6
    "/home/jan/images/Photo_2025.JPG",      // 7
    "/Volumes/Extreme Pro/README.md"        // 8
};

const std::vector<Case> cases = {
    
    {R"(.*_backup_\d+\.zip)", {2}},
    {R"(\.txt$)",             {0}},
    {R"(\.txt)",              {0, 1}},
    {R"(\.(png|jpg)$)",       {6, 7}},
    {R"(\.(c|h)pp$)",         {4, 5}},
    {R"(202[45])",            {6, 7}},
    {R"(photo_\d{4})",        {6, 7}},
    {R"(^/home/jan/src/)",    {4, 5}},
    {"backup",                {2, 3}},
    {R"(\d)",                 {2, 6, 7}},
    {".",                     {0, 1, 2, 3, 4, 5, 6, 7, 8}},
    {"Extreme Pro",           {8}},

    
    {R"(\.cpp$)",             {4}},
    {R"(^/volumes)",          {8}},
    {R"(_\D+\.zip)",          {3}},

    
    {R"(\.docx$)",            {}},
    {"",                      {}},

    
    {"[abc",                  {}},
    {"(abc",                  {}},
    {"*abc",                  {}},
    {"a{3,1}",                {}},
};
}
TEST(RegexSearchStrategyTest, MatchesBackupWithNumber){
    RegexSearchStrategy strategy(samplePaths);
    auto ids = strategy.search(R"(.*_backup_\d+\.zip)");
    EXPECT_EQ(ids, (std::vector<uint32_t>{2}));

}

TEST(RegexSearchStrategyTest, ReturnsExpectedIdsForEveryCase){
    RegexSearchStrategy strategy(samplePaths);

    for (const Case &c : cases) {
        std::vector<uint32_t> ids;
        EXPECT_NO_THROW(ids = strategy.search(c.pattern)) << "pattern: " << c.pattern;
        EXPECT_EQ(ids, c.expected) << "pattern: " << c.pattern;
    }
}
