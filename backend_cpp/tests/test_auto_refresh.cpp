#include <gtest/gtest.h>

#include "SearchEngineApp.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <string>
#include <thread>

namespace fs = std::filesystem;
using namespace searcher;

namespace
{

    bool waitUntil(const std::function<bool()> &condition, int timeoutMs = 2500)
    {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
        while (std::chrono::steady_clock::now() < deadline)
        {
            if (condition())
            {
                return true;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(40));
        }
        return condition();
    }

}

TEST(AutoRefreshTest, DetectsAddedModifiedAndDeletedFilesAutomatically)
{
    fs::path tempDir = fs::temp_directory_path() / "searcher_auto_refresh_test";
    fs::remove_all(tempDir);
    fs::create_directories(tempDir);

    {
        std::ofstream out(tempDir / "initial.txt");
        out << "pierwszy plik bazowy";
    }

    SearchEngineApp app("");
    app.indexDirectories({tempDir.string()}, 2);
    ASSERT_EQ(app.getIndexedFileCount(), 1u);

    app.startAutoRefresh(std::chrono::milliseconds(100));

    fs::path dynamicFile = tempDir / "nowy_raport.txt";
    {
        std::ofstream out(dynamicFile);
        out << "automatyczne odswiezanie dziala";
    }

    EXPECT_TRUE(waitUntil([&app]()
                          { return app.getIndexedFileCount() == 2u &&
                                   !app.search("odswiezanie", SearchMode::CONTENT).empty(); }));

    {
        std::ofstream out(dynamicFile);
        out << "zupelnie inna zmieniona tresc dokumentu po edycji";
    }

    EXPECT_TRUE(waitUntil([&app]()
                          { return !app.search("zmieniona", SearchMode::CONTENT).empty(); }));

    fs::remove(dynamicFile);

    EXPECT_TRUE(waitUntil([&app]()
                          { return app.getIndexedFileCount() == 1u &&
                                   app.search("zmieniona", SearchMode::CONTENT).empty(); }));

    app.stopAutoRefresh();
    fs::remove_all(tempDir);
}