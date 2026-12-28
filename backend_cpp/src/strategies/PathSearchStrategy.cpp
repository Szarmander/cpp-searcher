#include "strategies/PathSearchStrategy.hpp"
#include "Utf8Utils.hpp"

#include <algorithm>
#include <cctype>
#include <numeric>

namespace searcher {

PathSearchStrategy::PathSearchStrategy(const std::vector<std::string>& filePaths)
    : filePaths_(filePaths) {}

std::string PathSearchStrategy::toLower(std::string text) {
    return toLowerUtf8(text);
}

std::vector<uint32_t> PathSearchStrategy::search(const std::string &query) const {
    std::string needle = toLower(query);
    if (needle.empty()) {
        return {};
    }

    std::vector<uint32_t> matches;
    for (uint32_t i = 0; i < filePaths_.size(); ++i) {
        std::string lowerPath = toLower(filePaths_[i]);
        if (lowerPath.find(needle) != std::string::npos)
        {
            matches.push_back(i);
        }
    }
    return matches;
}
}