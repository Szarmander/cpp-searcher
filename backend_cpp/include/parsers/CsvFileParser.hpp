#pragma once

#include "parsers/IFileParser.hpp"

#include <string>
#include <vector>

namespace searcher {

class CsvFileParser : public iFileParser {
public:
    std::vector<std::string> extractWords(const std::string& filePath) const override;
    static std::vector<std::string> tokenizeText(const std::string& text);

};
}