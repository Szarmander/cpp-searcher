#include <gtest/gtest.h>

#include "parsers/ParserFactory.hpp"
#include "parsers/CsvFileParser.hpp"
#include "parsers/LogFileParser.hpp"
#include "parsers/CodeFileParser.hpp"
#include "parsers/TextFileParser.hpp"

#include <string>

using namespace searcher;

const std::vector<std::string> csvPaths = {
    "/data/people.csv",
    "/data/PEOPLE.CSV",                       // upper-case extension
    "C:/Users/Jan/Documents/raport.Csv",      // mixed case, Windows-style path
    "/Volumes/Extreme Pro/dane osobowe.csv",  // spaces in folder and file name
    "data.csv",                               // no folder at all
};

const std::vector<std::string> logPaths = {
    "/var/log/server.log",
    "/var/log/APP.LOG",
    "error.log",
};

const std::vector<std::string> codePaths = {
    "/src/main.cpp",
    "/include/Types.hpp",
    "utils.h",
    "App.java",
    "script.py",
    "/src/MAIN.CPP",
    "/home/jan/My Project/engine.py",
    "main.c",
};

const std::vector<std::string> textPaths = {
    "/docs/notes.txt",
    "README.md",
    "/docs/NOTES.TXT",
    "config.json",
};

const std::vector<std::string> otherPaths = {
    "Makefile",               // no extension
    "/home/jan/.bashrc",      // hidden file: extension() is "" for a name starting with a dot
    "/folder.csv/notes.txt",  // .csv in a folder name doesn't count
    "/logs.log/readme.md",    // same for .log
    "archive.tar.gz",         // only the last extension counts (.gz)
    "backup.csv.bak",         // .bak, not .csv
    "data.log.1",             // rotated log: extension is ".1"
    "report.csv.txt",         // the last extension wins → Text
    "notes.cpp.txt",          // same for code
    "file.",                  // a dot but nothing after it
    "",                       // empty path must not crash
    "/home/jan/",             // a folder, not a file
    "photo.png",              // binary file, unknown to the factory                
    "app.js",                 // JavaScript: currently Text
};

TEST(ParserFactoryTest, CreatesCsvParserForCsvFiles) {
    for (const auto& path : csvPaths) {
        auto parser = ParserFactory::createParserForFile(path);
        ASSERT_NE(parser, nullptr);
        EXPECT_NE(dynamic_cast<CsvFileParser*>(parser.get()), nullptr) << "path: " << path;
    }
}

TEST(ParserFactoryTest, CreatesLogParserForLogFiles) {
    for (const auto& path : logPaths) {
        auto parser = ParserFactory::createParserForFile(path);
        ASSERT_NE(parser, nullptr);
        EXPECT_NE(dynamic_cast<LogFileParser*>(parser.get()), nullptr) << "path: " << path;
    }
}

TEST(ParserFactoryTest, CreatesCodeParserForCodeFiles) {
    for (const auto& path : codePaths) {
        auto parser = ParserFactory::createParserForFile(path);
        ASSERT_NE(parser, nullptr);
        EXPECT_NE(dynamic_cast<CodeFileParser*>(parser.get()), nullptr) << "path: " << path;
    }
}

TEST(ParserFactoryTest, CreatesTextParserForTextFiles) {
    for (const auto& path : textPaths) {
        auto parser = ParserFactory::createParserForFile(path);
        ASSERT_NE(parser, nullptr);
        EXPECT_NE(dynamic_cast<TextFileParser*>(parser.get()), nullptr) << "path: " << path;
    }
}

TEST(ParserFactoryTest, CreatesTextParserForOtherFiles) {
    for (const auto& path : otherPaths) {
        auto parser = ParserFactory::createParserForFile(path);
        ASSERT_NE(parser, nullptr);
        EXPECT_NE(dynamic_cast<TextFileParser*>(parser.get()), nullptr) << "path: " << path;
    }
}

