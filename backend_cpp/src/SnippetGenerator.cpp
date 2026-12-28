#include "SnippetGenerator.hpp"
#include "Utf8Utils.hpp"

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
        if (!file.is_open()) {
            std::cerr << "[SnippetGenerator] Cannot open file: " << filePath << '\n';
            return {0, ""};
        }
        const std::string lowerQuery = toLowerUtf8(query);
        std::string l;
        int linecounter = 1;
        while (getline(file, l)) {

            if (!l.empty() && l.back() == '\r') l.pop_back();

            const std::string normLine = normalizePolishNfc(l);
            const std::string lowerLine = toLowerUtf8(normLine);
            const size_t pos = lowerLine.find(lowerQuery);

            if (pos != std::string::npos) {
                searcher::Snippet snippet;
                snippet.line = linecounter;
                constexpr size_t kBefore = 40;
                constexpr size_t kWindow = 100;
                size_t start = pos > kBefore ? pos - kBefore : 0;
                size_t end = std::min(start + kWindow, normLine.size());
                auto isCont = [&](size_t i)
                { return i < normLine.size() && (static_cast<unsigned char>(normLine[i]) & 0xC0) == 0x80; };
                while (start > 0 && isCont(start))
                    --start;
                while (end < normLine.size() && isCont(end))
                    ++end;
                std::string preview = normLine.substr(start, end - start);
                if (start > 0)
                    preview = "..." + preview;
                if (end < normLine.size())
                    preview += "...";

                snippet.preview = preview;

                return snippet;
            }

            linecounter++;
        }
        return {0,""};
    }

}
