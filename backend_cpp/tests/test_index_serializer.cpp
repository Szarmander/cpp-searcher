#include <gtest/gtest.h>

#include "IndexSerializer.hpp"
#include <fstream>
#include <cstdint>
#include <vector>
#include <filesystem>
#include <string>
#include <unordered_map>

using namespace searcher;
namespace fs = std::filesystem;

namespace {

using Paths = std::vector<std::string>;
using Index = std::unordered_map<std::string, std::vector<uint32_t>>;

struct RoundTripCase {
    std::string name;
    Paths paths;
    Index index;
};

const std::vector<RoundTripCase> roundTripCases = {
    {"empty index",        {}, {}},
    {"one file, one word", {"/home/adam/notes.txt"}, {{"hello", {0}}}},
    {"word in many files", {"/a.txt", "/b.txt", "/c.txt"}, {{"hello", {0, 1, 2}}, {"error", {1}}}},
    {"path with spaces",   {"/home/adam/my file.log", "/home/adam/a  b.txt"}, {{"error", {0, 1}}}},
    {"polish letters",     {"/home/zdjęcia/żółw.txt"}, {{"krak", {0}}}},
    {"windows path",       {"C:\\Users\\Adam\\notes.txt"}, {{"hello", {0}}}},
    {"paths but no words", {"/photo.png", "/music.mp3"}, {}},
    {"special tokens",     {"/main.cpp"}, {{"c++", {0}}, {"my_var", {0}}, {"+", {0}}}},
    {"words are numbers",  {"/a.txt", "/b.txt"}, {{"2024", {0, 1}}, {"1", {1}}}},
};

struct BadFileCase {
    std::string name;
    std::string content;
};

const std::vector<BadFileCase> badFileCases = {
    {"empty file",            ""},
    {"text instead of count", "hello\n"},
    {"fewer paths than said", "3\n/a.txt\n"},
    {"word count missing",    "1\n/a.txt\n"},
    {"fewer words than said", "1\n/a.txt\n2\nhello 1 0\n"},
    {"id count missing",      "1\n/a.txt\n1\nhello"},
    {"cut off in the ids",    "2\n/a.txt\n/b.txt\n1\nhello 2 0"},
    {"id is not a number",    "1\n/a.txt\n1\nhello 1 abc\n"},
    {"id out of range",       "1\n/a.txt\n1\nhello 1 7\n"},
    {"huge path count",       "99999999999999999\n/a.txt\n"},
    {"negative path count",   "-1\n/a.txt\n"},
    {"huge word count",       "1\n/a.txt\n99999999999999999\nhello 1 0\n"},
};

class TempTestDir
    {
    public:
        TempTestDir()
        {
            path_ = fs::temp_directory_path() / "searcher_serializer_test_dir";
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

TEST(IndexSerializerTest,GoodDataSatisfied){
    TempTestDir dir;
    for (const auto &c : roundTripCases){
        EXPECT_TRUE(IndexSerializer::save(dir.path() + "/index.dat",c.paths,c.index));
        Paths p;
        Index i;
        EXPECT_TRUE(IndexSerializer::load(dir.path() + "/index.dat", p, i));
        EXPECT_EQ(p,c.paths);
        EXPECT_EQ(i,c.index);
    }
}

TEST(IndexSerializerTest,BadDataDenied){
    TempTestDir dir;
    for (const auto &c : badFileCases){
        dir.writeFile(c.name, c.content);
        const Paths oldPaths = {"/old.txt"};
        const Index oldIndex = {{"old", {0}}};
        Paths p = oldPaths;
        Index i = oldIndex;
        EXPECT_FALSE(IndexSerializer::load(dir.path() + "/" + c.name, p, i)) << "case: " << c.name;
        EXPECT_EQ(p, oldPaths) << "case: " << c.name;
        EXPECT_EQ(i, oldIndex) << "case: " << c.name;
    }
}

TEST(IndexSerializerTest,MissingFile){
    Paths p;
    Index i;
    EXPECT_FALSE(IndexSerializer::load("/definitely/not/here.dat", p, i));
}