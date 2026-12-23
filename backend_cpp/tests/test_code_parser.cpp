#include <gtest/gtest.h>

#include "parsers/CodeFileParser.hpp"

#include <string>
#include <vector>

using namespace searcher;

namespace {

struct Case { std::string code; std::vector<std::string> expectedResult; };

const std::vector<Case> cases = {
    // keywords removed, identifiers containing them kept
    {"int printInterval = 0;", {"printinterval", "0"}},
    {"return returnValue;", {"returnvalue"}},
    {"int max_int = INT_MAX;", {"max_int", "int_max"}},
    {"uint32_t fileId = 0;", {"fileid", "0"}},
    {"bool ready = true; bool failed = false; void* p = nullptr;", {"ready", "failed", "p"}},
    {"int void return", {}},

    // preprocessor
    {"#include <vector>", {"vector"}},
    {"#pragma once", {}},
    {"#ifndef UTILS_H\n#define UTILS_H\n#endif", {"utils_h", "utils_h"}},

    // C++
    {"class Engine : public Base { private: int speed_; };", {"engine", "base", "speed_"}},
    {"std::vector<std::string> extractWords(const std::string& filePath) const override;", {"std", "vector", "std", "string", "extractwords", "std", "string", "filepath"}},
    {"auto ptr = std::make_unique<TextFileParser>();", {"ptr", "std", "make_unique", "textfileparser"}},
    {"try { parse(); } catch (const std::exception& e) { throw; }", {"parse", "std", "exception", "e"}},

    // Java
    {"public static void main(String[] args) { System.out.println(\"Hello\"); }", {"main", "string", "args", "system", "out", "println", "hello"}},

    // Python
    {"def calculate_sum(self): return None", {"calculate_sum"}},
    {"if x is not None and y in items: pass", {"x", "y", "items"}},

    // comments are normal text and stay searchable
    {"// TODO: fix the search bug", {"todo", "fix", "the", "search", "bug"}},
    {"/* calculates the score */", {"calculates", "the", "score"}},

    // c++ stays one word, "is" is removed
    {"c++ is fun", {"c++", "fun"}},

    // empty
    {"", {}},
};
}

TEST(CodeFileParserTest,TokenizesAllCases) {
    std::vector<std::string> words;
    for (const auto& c : cases){
        words = CodeFileParser::tokenizeText(c.code);
        EXPECT_EQ(words,c.expectedResult) << "input: " << c.code;
    }
}

TEST(CodeFileParserTest,ExtractReturnEmptyForMissingFiles) {
    std::string path = "/no/such/file.cpp";
    CodeFileParser parser;
    std::vector<std::string> result = parser.extractWords(path);
    EXPECT_TRUE(result.empty());
}


