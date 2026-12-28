#pragma once

#include <vector>
#include <string>

namespace searcher {

class StopWordsFilter{
public:
    static std::vector<std::string> filter(std::vector<std::string> words);

    static std::vector<std::string> filterQuery(const std::vector<std::string>& words);

};
}