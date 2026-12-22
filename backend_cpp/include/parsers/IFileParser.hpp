#pragma once

#include <string>
#include <vector>

namespace searcher {

class IFileParser {
public:
    virtual ~IFileParser() = default;
    virtual std::vector<std::string> extractWords(const std::string& filePath) const = 0;
};

}



