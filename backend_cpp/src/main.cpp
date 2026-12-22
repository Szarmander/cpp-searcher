#include "SearchEngineApp.hpp"

#include <iostream>
#include <nlohmann/json.hpp>
#include <vector>

int main(int argc, char* argv[]) {
    const std::string targetDir = (argc > 1) ? argv[1] : "..";
    const std::string sampleQuery = (argc > 2) ? argv[2] : "searcher";

    searcher::SearchEngineApp app("");
    app.indexDirectory(targetDir, 4);

    auto results = app.search(sampleQuery, searcher::SearchMode::BOTH);

    nlohmann::json resultsJson = nlohmann::json::array();
    for(const auto &r : results) {
        resultsJson.push_back({{"file", r.filePath},
                               {"matchType", r.matchedType},
                               {"score", r.score}});
    };

    nlohmann::json output = {
        {"app", "Searcher Backend (C++)"},
        {"engineState", searcher::toString(app.getStatus())},
        {"indexedDir", targetDir},
        {"indexedFiles", app.getIndexedFileCount()},
        {"query", sampleQuery},
        {"matchCount", results.size()},
        {"results", resultsJson}};

#ifdef _WIN32
    output["platform"] = "Windows";
#elif defined(__APPLE__)
    output["platform"] = "macOS";
#else
    output["platform"] = "Linux/POSIX";
#endif

    std::cout << output.dump(2) << '\n';
    return 0;
}
