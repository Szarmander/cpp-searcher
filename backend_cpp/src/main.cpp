#include "Types.hpp"
#include "parsers/TextFileParser.hpp"
#include "strategies/PathSearchStrategy.hpp"


#include <iostream>
#include <nlohmann/json.hpp>
#include <vector>

int main() {

    std::vector<std::string> samplePaths = {
        "src/main.cpp",
        "include/strategies/PathSearchStrategy.hpp",
        "include/strategies/ISearchStrategy.hpp",
        "src/strategies/PathSearchStrategy.cpp",
        "README.md"
    };

    searcher::PathSearchStrategy pathStrategy(samplePaths);
    auto matchedIds = pathStrategy.search("raport");

    nlohmann::json matchedPaths = nlohmann::json::array();
    for (uint32_t id : matchedIds)
    {
        matchedPaths.push_back(samplePaths[id]);
    }

    nlohmann::json info = {
        {"app", "Searcher Backend (C++)"},
        {"engineState", searcher::toString(searcher::EngineStatus::READY)},
        {"sampleQuery", "raport"},
        {"pathMatches", matchedPaths},
        {"sampleTokens", searcher::TextFileParser::tokenizeText("C++, Java & Swing!")}
    };

#ifdef _WIN32
    info["platform"] = "Windows";
#elif defined(__APPLE__)
    info["platform"] = "macOS";
#else
    info["platform"] = "Linux/POSIX";
#endif

    std::cout << info.dump(2) << '\n';
    return 0;
}
