#include "strategies/ContentSearchStrategy.hpp"
#include "parsers/TextFileParser.hpp"
#include "parsers/StopWordsFilter.hpp"

#include <algorithm>
#include <cctype>
#include <iterator>
#include <numeric>

namespace searcher
{

    ContentSearchStrategy::ContentSearchStrategy(const std::unordered_map<std::string, std::vector<uint32_t>> &invertedIndex)
        : invertedIndex_(invertedIndex) {}

    std::vector<uint32_t> ContentSearchStrategy::search(const std::string &query) const {
        const std::vector<std::string> words = StopWordsFilter::filterQuery(TextFileParser::tokenizeText(query));
        if (words.empty()) {
            return {};
        }

        std::vector<uint32_t> result;
        bool isFirstWord = true;

        for(const auto &word : words) {
            auto it = invertedIndex_.find(word);
            if (it == invertedIndex_.end()) {
                return {};
            }

            std::vector<uint32_t> currentIds = it->second;
            std::sort(currentIds.begin(), currentIds.end());
            currentIds.erase(std::unique(currentIds.begin(), currentIds.end()), currentIds.end());

            if (isFirstWord) {
                result = std::move(currentIds);
                isFirstWord = false;
            }
            else {
                std::vector<uint32_t> commonIds;
                std::set_intersection(result.begin(), result.end(),
                                      currentIds.begin(), currentIds.end(),
                                      std::back_inserter(commonIds));
                result = std::move(commonIds);

                if (result.empty()) {
                    return {};
                }
            }
        }

        return result;
    }
}