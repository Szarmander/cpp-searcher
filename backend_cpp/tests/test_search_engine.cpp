#include <gtest/gtest.h>

#include "SearchEngineApp.hpp"

#include <filesystem>
#include <fstream>
#include <string>

namespace fs = std::filesystem;
using namespace searcher;

namespace
{
    class TempTestDir
    {
    public:
        TempTestDir()
        {
            path_ = fs::temp_directory_path() / "searcher_engine_test_dir";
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

TEST(SearchEngineAppTest, IndexesDirectoryAndSearchesAllModes)
{
    TempTestDir tempDir;
    tempDir.writeFile("raport_projekt.txt", "To jest raport z projektu C++ i Java Swing.");
    tempDir.writeFile("notatki.txt", "Zwykle notatki bez slowa kluczowego.");
    tempDir.writeFile("raport_wykres.png", "fake binary image bytes");
    tempDir.writeFile("db_backup_01.zip", "fake zip bytes");

    SearchEngineApp engine("");
    engine.indexDirectories({tempDir.path()}, 2);
    
    EXPECT_EQ(engine.getStatus(), EngineStatus::READY);
    EXPECT_EQ(engine.getIndexedFileCount(), 4u);

    auto pathResults = engine.search("raport", SearchMode::PATH);
    EXPECT_EQ(pathResults.size(), 2u);

    auto contentResults = engine.search("Java Swing", SearchMode::CONTENT);
    ASSERT_EQ(contentResults.size(), 1u);
    EXPECT_NE(contentResults[0].filePath.find("raport_projekt.txt"), std::string::npos);

    auto bothResults = engine.search("raport", SearchMode::BOTH);
    ASSERT_EQ(bothResults.size(), 2u);
    EXPECT_EQ(bothResults[0].score, 5);
    EXPECT_EQ(bothResults[1].score, 3);

    auto regexResults = engine.search(R"(.*_backup_\d+\.zip)", SearchMode::REGEX);
    ASSERT_EQ(regexResults.size(), 1u);
    EXPECT_NE(regexResults[0].filePath.find("db_backup_01.zip"), std::string::npos);
}