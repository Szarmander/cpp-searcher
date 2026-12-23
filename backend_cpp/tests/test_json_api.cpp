#include <gtest/gtest.h>

#include "SearchEngineApp.hpp"

#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <string>

namespace fs = std::filesystem;
using json = nlohmann::json;
using namespace searcher;

TEST(JsonApiTest, HandlesStatusIndexSearchAndErrors)
{
    fs::path tempDir = fs::temp_directory_path() / "searcher_json_api_test";
    fs::remove_all(tempDir);
    fs::create_directories(tempDir);
    {
        std::ofstream out(tempDir / "raport_cpp.txt");
        out << "Projekt Searcher w C++ i Java Swing";
    }

    SearchEngineApp app("");

    json statusResp = json::parse(app.handleJsonRequest(R"({"action":"status"})"));
    EXPECT_EQ(statusResp["status"], "ok");
    EXPECT_EQ(statusResp["engineState"], "READY");
    EXPECT_EQ(statusResp["indexedFiles"], 0);

    json indexReq = {{"action", "index"}, {"paths", {tempDir.string()}}};
    json indexResp = json::parse(app.handleJsonRequest(indexReq.dump()));
    EXPECT_EQ(indexResp["status"], "ok");
    EXPECT_EQ(indexResp["indexedFiles"], 1);

    json searchReq = {{"action", "search"}, {"query", "java swing"}, {"mode", "CONTENT"}};
    json searchResp = json::parse(app.handleJsonRequest(searchReq.dump()));
    EXPECT_EQ(searchResp["status"], "ok");
    ASSERT_EQ(searchResp["results"].size(), 1u);
    EXPECT_EQ(searchResp["results"][0]["matchedType"], "CONTENT");

    json badJsonResp = json::parse(app.handleJsonRequest("{niepoprawny json"));
    EXPECT_EQ(badJsonResp["status"], "error");

    json unknownResp = json::parse(app.handleJsonRequest(R"({"action":"delete_all"})"));
    EXPECT_EQ(unknownResp["status"], "error");

    fs::remove_all(tempDir);
}
