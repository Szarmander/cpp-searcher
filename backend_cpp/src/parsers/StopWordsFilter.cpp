#include "parsers/StopWordsFilter.hpp"

#include <unordered_set>
#include <algorithm>

namespace searcher {

    std::vector<std::string> StopWordsFilter::filter(std::vector<std::string> words){

        static const std::unordered_set<std::string> stopWords = {"i", "w", "z", "na", "do", "the", "and", "of", "in",
                                                                    "a", "o", "u", "ze", "we", "to", "oraz"};

        words.erase(
            std::remove_if(words.begin(), words.end(),
                        [](const std::string& w) { return stopWords.find(w)!=stopWords.end(); }),
            words.end());
        return words;
    }
    std::vector<std::string> StopWordsFilter::filterQuery(const std::vector<std::string>& words){

        std::vector<std::string> filtered = StopWordsFilter::filter(words);
        if (filtered.empty()) return words;
        return filtered;
    }
}