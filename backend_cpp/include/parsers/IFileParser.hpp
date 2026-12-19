#pragma once

#include <string>
#include <vector>

namespace searcher {

class iFileParser {
public:
    virtual ~iFileParser() = default;
    virtual std::vector<std::string> extractWords(const std::string& filePath) const = 0;
};

}



