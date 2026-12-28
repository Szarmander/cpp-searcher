#include "parsers/TextFileParser.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <filesystem>

namespace searcher
{

    std::vector<std::string> TextFileParser::tokenizeText(const std::string &text)
    {
        std::string normalized = text;
        std::transform(normalized.begin(), normalized.end(), normalized.begin(),
                       [](unsigned char c)
                       {
                           if (std::isalnum(c) || c >= 0x80 || c == '+' || c == '_')
                           {
                               if (c >= 0x80)
                               {
                                   return static_cast<char>(c);
                               }
                               if (std::isalnum(c) || c == '+' || c == '_')
                               {
                                   return static_cast<char>(std::tolower(c));
                               }
                           }
                           return ' ';
                       });

        std::vector<std::string> words;
        std::istringstream iss(normalized);
        std::string word;
        while (iss >> word)
        {
            words.push_back(std::move(word));
        }
        return words;
    }

    std::vector<std::string> TextFileParser::extractWords(const std::string &filePath) const
    {
        std::ifstream file(std::filesystem::u8path(filePath));
        if (!file.is_open())
        {
            std::cerr << "[TextFileParser] Cannot open file: " << filePath << '\n';
            return {};
        }

        std::ostringstream buffer;
        buffer << file.rdbuf();
        return tokenizeText(buffer.str());
    }
}