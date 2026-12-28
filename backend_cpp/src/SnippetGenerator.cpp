#include "SnippetGenerator.hpp"

#include <fstream>
#include <iostream>
#include <cctype>
#include <algorithm>
#include <filesystem>

namespace searcher {

    Snippet SnippetGenerator::generate(const std::string &filePath,const std::string &query){

        if (query.empty()){
            return {0,""};
        }

        std::ifstream file(std::filesystem::u8path(filePath));
        if (!file.is_open()){
            std::cerr << "[SnippetGenerator] Cannot open file: " << filePath << '\n';
            return {0,""};
        }
        std::string l;
        int linecounter = 1;
        while (getline(file,l)){

            if (!l.empty() && l.back() == '\r') l.pop_back();

            auto it = std::search(
                l.begin(), l.end(),
                query.begin(), query.end(),
                [](unsigned char ch1, unsigned char ch2) {
                    return std::tolower(ch1) == std::tolower(ch2);
                }
            );

            if (it != l.end()){
                size_t pos = it - l.begin();

                searcher::Snippet snippet;
                snippet.line = linecounter;
                constexpr size_t kBefore = 40;   
                constexpr size_t kWindow = 100; 
                size_t start = pos > kBefore ? pos - kBefore : 0;  
                size_t end   = std::min(start + kWindow, l.size());
                auto isCont = [&](size_t i) { return i < l.size() && (static_cast<unsigned char>(l[i]) & 0xC0) == 0x80; };
                while (start > 0 && isCont(start)) --start;
                while (end < l.size() && isCont(end)) ++end;
                std::string preview = l.substr(start, end - start);
                if (start > 0)       preview = "..." + preview;
                if (end < l.size())  preview += "...";

                snippet.preview = preview;

                return snippet;
            }

            linecounter++;

        }
        return {0,""};
    }

}
