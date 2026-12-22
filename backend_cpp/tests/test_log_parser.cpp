#include <gtest/gtest.h>

#include "parsers/LogFileParser.hpp"

#include <string>
#include <vector>

using namespace searcher;

namespace {

struct Case {std::string text; std::vector<std::string> expectedResult;};

const std::vector<Case> cases = {
    {"[2026-12-19 20:30:00] INFO Server started on port 8080", {"server", "started", "on", "port", "8080"}},
    {"2026-12-19T20:30:00.123Z DEBUG cache miss user=42", {"cache", "miss", "user", "42"}},
    {"2026/12/19 20:30 WARN disk 91% full", {"disk", "91", "full"}},
    {"20:30:00,456 ERROR Cannot open raport_2024.txt", {"error", "cannot", "open", "raport_2024", "txt"}},
    {"2026-12-19T20:30:00+01:00 TRACE entering main", {"entering", "main"}},
    {"2026.12.19 20:30:00 WARNING low memory", {"low", "memory"}},
    {"version 1.2.3 released 2026-12-19", {"version", "1", "2", "3", "released"}},
    // multiple lines
    {"[2026-12-19 20:30:00] INFO first\n[2026-12-19 20:30:01] ERROR second\n", {"first", "error", "second"}},
    {"[2026-12-19 20:30:00] INFO a\r\n[2026-12-19 20:30:01] DEBUG b\r\n", {"a", "b"}},
    // log levels: whole words only, upper case only
    {"INFORMATION about DEBUGGER", {"information", "about", "debugger"}},
    {"info debug warn", {"info", "debug", "warn"}},
    // numbers that are NOT timestamps must survive
    {"build 20261219 finished", {"build", "20261219", "finished"}},
    {"12:30 meeting", {"12", "30", "meeting"}},
    // no timestamps / empty
    {"Jan;Kowalski called C++ module", {"jan", "kowalski", "called", "c++", "module"}},
    {"no timestamp here", {"no", "timestamp", "here"}},
    {"[2026-12-19 20:30:00] INFO", {}},
    {"", {}},
};
}
TEST(LogFileParserTest,GeneralCasesResult){
    std::vector<std::string> words;
    for (const auto& c : cases){
        words = LogFileParser::tokenizeText(c.text);
        EXPECT_EQ(words,c.expectedResult) << "input: " << c.text;
    }
}

TEST(LogFileParserTest,ExtractReturnEmptyForMissingFiles){
    std::string path = "/no/such/file.log";
    LogFileParser parser;
    std::vector<std::string> result = parser.extractWords(path);
    EXPECT_TRUE(result.empty());
}
