#include "parsers/CsvFileParser.hpp"
#include "parsers/TextFileParser.hpp"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>

namespace searcher {

    std::vector<std::string> CsvFileParser::tokenizeText(const std::string &text){
        std::string normalized = text;
        std::replace(normalized.begin(),normalized.end(),',',' ');
        std::replace(normalized.begin(),normalized.end(),';',' ');
        return TextFileParser::tokenizeText(normalized);
    }
    std::vector<std::string> CsvFileParser::extractWords(const std::string &filePath) const {
        std::ifstream file(filePath);
        if (!file.is_open()) {
            std::cerr << "[CsvFileParser] Cannot open file: " << filePath << '\n';
            return {};
        }

        std::ostringstream buffer;
        buffer << file.rdbuf();
        return tokenizeText(buffer.str());
    }
}