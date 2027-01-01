#include <gtest/gtest.h>

#include "SnippetGenerator.hpp"

#include <string>
#include <vector>
#include <fstream>
#include <iostream>
#include <cstdio>
#include <filesystem>

using namespace searcher;
namespace fs = std::filesystem;

namespace {

struct Case {
    std::string fileName;
    std::string content;
    std::string query;
    int expectedLine;
    std::string expectedPreview;
};

const std::string longBefore(200, 'a');
const std::string longAfter(200, 'b');

const std::vector<Case> cases = {
    // --- basic matching ---
    {"single_line.txt",    "hello world",                              "hello",     1, "hello world"},
    {"match_in_middle.txt","the quick brown fox",                      "brown",     1, "the quick brown fox"},
    {"match_at_end.txt",   "the quick brown fox",                      "fox",       1, "the quick brown fox"},
    {"third_line.txt",     "first line\nsecond line\nfound it here\n", "found",     3, "second line\nfound it here"},
    {"last_line_no_nl.txt","one\ntwo\nthree",                          "three",     3, "two\nthree"},
    // --- case-insensitivity ---
    {"upper_in_file.txt",  "ERROR: disk full",                         "error",     1, "ERROR: disk full"},
    {"upper_in_query.txt", "error: disk full",                         "ERROR",     1, "error: disk full"},
    {"mixed_case.txt",     "SearchEngineApp started",                  "sEaRcHeNgInE", 1, "SearchEngineApp started"},
    // --- first match wins ---
    {"multiple_matches.txt","no\nfoo first\nfoo second\n",             "foo",       2, "no\nfoo first\nfoo second"},
    {"same_line_twice.txt","foo and foo again",                        "foo",       1, "foo and foo again"},
    // --- partial words / phrases ---
    {"substring.txt",      "configuration loaded",                     "config",    1, "configuration loaded"},
    {"phrase.txt",         "line one\nhello big world\n",              "big world", 2, "line one\nhello big world"},
    // --- multi-word queries ---
    {"words_apart.txt",    "intro\nI like Java\nx\ny\nSwing here\n",   "java swing", 2, "intro\nI like Java\nx"},
    {"phrase_first.txt",   "java only\nx\ny\njava swing\nend\n",       "java swing", 4, "y\njava swing\nend"},
    {"whole_word.txt",     "javascript\nx\njava\n",                    "swing java", 3, "x\njava"},
    {"no_word_found.txt",  "a\nb\n",                                   "java swing", 0, ""},
    // --- line endings / whitespace ---
    {"crlf.txt",           "alpha\r\nbeta\r\ngamma\r\n",               "beta",      2, "alpha\nbeta\ngamma"},
    {"empty_lines.txt",    "\n\n\ntarget\n",                           "target",    4, "target"},
    {"tabs.txt",           "key\tvalue\tmatch",                        "value",     1, "key\tvalue\tmatch"},
    // --- not found / empty ---
    {"not_found.txt",      "nothing interesting here",                 "missing",   0, ""},
    {"empty_file.txt",     "",                                         "foo",       0, ""},
    {"empty_query.txt",    "some text",                                "",          0, ""},
    {"query_longer.txt",   "abc",                                      "abcdef",    0, ""},
    // --- long lines: window + "..." ---
    {"long_middle.txt",    longBefore + "needle" + longAfter,          "needle",    1,
        "..." + std::string(40, 'a') + "needle" + std::string(54, 'b') + "..."},
    {"long_start.txt",     "needle" + longAfter,                       "needle",    1,
        "needle" + std::string(94, 'b') + "..."},
    {"long_end.txt",       longBefore + "needle",                      "needle",    1,
        "..." + std::string(40, 'a') + "needle"},
    {"exactly_100.txt",    "needle" + std::string(94, 'x'),            "needle",    1,
        "needle" + std::string(94, 'x')},
    {"just_over_100.txt",  "needle" + std::string(95, 'x'),            "needle",    1,
        "needle" + std::string(94, 'x') + "..."},
    // --- UTF-8: Polish letters must not be cut in half ---
    {"polish_short.txt",   "Kraków to piękne miasto",                  "piękne",    1, "Kraków to piękne miasto"},
    {"polish_cut.txt",     std::string(99, 'a') + "ó" + "zzz",         "aaa",       1,
        std::string(99, 'a') + "ó" + "..."},
    {"stop_word_skipped.txt", "pies i kura\nx\nkot\n", "ala i kot", 3, "x\nkot"},
    // --- typos ---
    {"typo.txt", "ala\nmam psa\nDuży Pies tu\nkoniec\n", "piez", 3, "mam psa\nDuży Pies tu\nkoniec"},
    {"exact_beats_typo.txt", "piec\nx\npies\n", "pies", 3, "x\npies"},

};
class TempTestDir
    {
    public:
        TempTestDir()
        {
            path_ = fs::temp_directory_path() / "searcher_snippet_test_dir";
            fs::remove_all(path_);
            fs::create_directories(path_);
        }

        ~TempTestDir()
        {
            fs::remove_all(path_);
        }

        void writeFile(const std::string &name, const std::string &content) const
        {
            std::ofstream out(path_ / name);
            out << content;
        }

        std::string path() const
        {
            return path_.string();
        }

    private:
        fs::path path_;
    };
}

TEST(SnippetGeneratorTest, MissingFileReturnsEmpty) {
    Snippet s = SnippetGenerator::generate("/definitely/not/here.txt", "foo");
    EXPECT_EQ(s.line, 0);
    EXPECT_EQ(s.preview, "");
}

TEST(SnippetGenerateTest, GeneratesForAllCases) {
    Snippet s;
    TempTestDir dir;
    for (const auto& c : cases){
        dir.writeFile(c.fileName,c.content);
        s = SnippetGenerator::generate(dir.path() + "/" + c.fileName,c.query);
        EXPECT_EQ(s.line,c.expectedLine) << "file: " << c.fileName << '\n';
        EXPECT_EQ(s.preview,c.expectedPreview) << "file: " << c.fileName << '\n';
    }

}


