#pragma once

#include <cstdint>
#include <string>

namespace searcher {

enum class SearchMode {
    PATH,
    CONTENT,
    REGEX,
    BOTH
};

enum class EngineStatus {
    IDLE,
    INDEXING,
    READY,
    ERROR_STATE
};

struct SearchResult {
    uint32_t fileId = 0;
    std::string filePath;
    std::string matchedType; // "path" or "content"

    int score = 0;
    int line = 0;
    std::string preview;

    bool operator<(const SearchResult& other) const {
        if (score != other.score) {
            return score > other.score;
        }
        return filePath < other.filePath; // If scores are equal, sort by file path
    }
};

inline std::string toString(EngineStatus status) {
    switch (status) {
    case EngineStatus::IDLE:
        return "IDLE";
    case EngineStatus::INDEXING:
        return "INDEXING";
    case EngineStatus::READY:
        return "READY";
    case EngineStatus::ERROR_STATE:
        return "ERROR_STATE";
    default:
        return "UNKNOWN";
    }
}

inline SearchMode parseSearchMode(const std::string& modeStr) {
    if (modeStr == "PATH" || modeStr == "PATH_ONLY") {
        return SearchMode::PATH;
    }
    if (modeStr == "CONTENT" || modeStr == "CONTENT_ONLY") {
        return SearchMode::CONTENT;
    }
    if (modeStr == "REGEX") {
        return SearchMode::REGEX;
    }
    return SearchMode::BOTH;

}
}