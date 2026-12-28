#include "parsers/LogFileParser.hpp"
#include "parsers/TextFileParser.hpp"

#include <iostream>
#include <sstream>
#include <algorithm>
#include <fstream>
#include <regex>
#include <filesystem>

namespace searcher {
    std::vector<std::string> LogFileParser::tokenizeText(const std::string& text){

        std::string normalized = text;
        static const std::regex timestampPattern(R"(\d{4}[-/.]\d{2}[-/.]\d{2}([ T]\d{2}:\d{2}(:\d{2})?([.,]\d+)?(Z|[+-]\d{2}:?\d{2})?)?|\d{2}:\d{2}:\d{2}([.,]\d+)?)");
        static const std::regex tagPattern(R"(\b(TRACE|DEBUG|INFO|WARN|WARNING)\b)");
        normalized = std::regex_replace(normalized,timestampPattern," ");
        normalized = std::regex_replace(normalized,tagPattern," ");

        return TextFileParser::tokenizeText(normalized);
    }
    std::vector<std::string> LogFileParser::extractWords(const std::string& filePath) const{
        std::ifstream file(std::filesystem::u8path(filePath));
        if (!file.is_open()) {
            std::cerr << "[LogFileParser] Cannot open file: " << filePath << '\n';
            return {};
        }

        std::ostringstream buffer;
        buffer << file.rdbuf();
        return tokenizeText(buffer.str());
    }
}