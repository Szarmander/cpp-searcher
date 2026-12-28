#include "strategies/RegexSearchStrategy.hpp"
#include "Utf8Utils.hpp"

#include <regex>
#include <iostream>

namespace searcher{

RegexSearchStrategy::RegexSearchStrategy(const std::vector<std::string>& filePaths)
    : filePaths_(filePaths) {}


std::vector<uint32_t> RegexSearchStrategy::search(const std::string &query) const {
    if (query.empty()){
        return {};
    }
    try{
        const std::string normalizedQuery = normalizePolishNfc(query);
        std::regex r(normalizedQuery, std::regex::icase);
        std::vector<uint32_t> matches;
        for (uint32_t i = 0; i < filePaths_.size(); i++) {
            const std::string normalizedPath = normalizePolishNfc(filePaths_[i]);
            if (std::regex_search(normalizedPath, r)) {
                matches.push_back(i);
            }
        }
        return matches;
    } catch(const std::regex_error& e) {
        std::cerr << "[RegexSearchStrategy] "<<"incorrect regex expression: "<<query<<" "<<e.what()<<'\n';
        return {};
    }
}

}