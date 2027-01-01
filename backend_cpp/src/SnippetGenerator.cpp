#include "SnippetGenerator.hpp"
#include "Utf8Utils.hpp"
#include "parsers/TextFileParser.hpp"
#include "parsers/StopWordsFilter.hpp"
#include "FuzzyMatcher.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>

namespace searcher {

namespace {

    constexpr size_t kBefore = 40;  
    constexpr size_t kWindow = 100;  

    struct Match {
        bool found = false;
        size_t lineIndex = 0;  
        size_t pos = 0;     
    };
    bool isWordChar(unsigned char c) {
        return c >= 0x80 || std::isalnum(c) || c == '+' || c == '_';
    }
    size_t findWholeWord(const std::string &line, const std::string &word) {
        size_t pos = line.find(word);
        while (pos != std::string::npos) {
            const size_t end = pos + word.size();
            const bool startsWord = pos == 0 || !isWordChar(line[pos - 1]);
            const bool endsWord = end == line.size() || !isWordChar(line[end]);
            if (startsWord && endsWord) {
                return pos;
            }
            pos = line.find(word, pos + 1);
        }
        return std::string::npos;
    }
    Match findPhrase(const std::vector<std::string> &lines, const std::string &lowerPhrase) {
        for (size_t i = 0; i < lines.size(); ++i) {
            const size_t pos = toLowerUtf8(lines[i]).find(lowerPhrase);
            if (pos != std::string::npos) {
                return {true, i, pos};
            }
        }
        return {};
    }
    Match findAnyWord(const std::vector<std::string> &lines, const std::vector<std::string> &words) {
        for (size_t i = 0; i < lines.size(); ++i) {
            const std::string lowerLine = toLowerUtf8(lines[i]);
            for (const std::string &word : words) {
                const size_t pos = findWholeWord(lowerLine, word);
                if (pos != std::string::npos) {
                    return {true, i, pos};
                }
            }
        }
        return {};
    }
    // First line containing a word similar to any of the typed words (for typos)
    Match findSimilarWord(const std::vector<std::string> &lines, const std::vector<std::string> &words) {
        for (size_t i = 0; i < lines.size(); ++i) {
            for (const std::string &lineWord : TextFileParser::tokenizeText(lines[i])) {
                for (const std::string &word : words) {
                    if (FuzzyMatcher::isSimilar(word, lineWord)) {
                        return {true, i, findWholeWord(toLowerUtf8(lines[i]), lineWord)};
                    }
                }
            }
        }
        return {};
    }

    std::string cutLine(const std::string &line, size_t pos) {
        size_t start = pos > kBefore ? pos - kBefore : 0;
        size_t end = std::min(start + kWindow, line.size());
        auto isCont = [&](size_t i) {
            return i < line.size() && (static_cast<unsigned char>(line[i]) & 0xC0) == 0x80;
        };
        while (start > 0 && isCont(start)) --start;
        while (isCont(end)) ++end;

        std::string result = line.substr(start, end - start);
        if (start > 0) result = "..." + result;
        if (end < line.size()) result += "...";
        return result;
    }
    std::string buildPreview(const std::vector<std::string> &lines, const Match &match) {
        const size_t i = match.lineIndex;
        std::string preview = cutLine(lines[i], match.pos);
        if (i > 0 && !lines[i - 1].empty()) {
            preview = cutLine(lines[i - 1], 0) + '\n' + preview;
        }
        if (i + 1 < lines.size() && !lines[i + 1].empty()) {
            preview += '\n' + cutLine(lines[i + 1], 0);
        }
        return preview;
    }

}

    Snippet SnippetGenerator::generate(const std::string &filePath, const std::string &query) {
        if (query.empty()) {
            return {0, ""};
        }

        std::ifstream file(std::filesystem::u8path(filePath));
        if (!file.is_open()) {
            std::cerr << "[SnippetGenerator] Cannot open file: " << filePath << '\n';
            return {0, ""};
        }

        std::vector<std::string> lines;
        std::string line;
        while (std::getline(file, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            lines.push_back(normalizePolishNfc(line));
        }
        Match match = findPhrase(lines, toLowerUtf8(query));
        if (!match.found) {
            const std::vector<std::string> words = StopWordsFilter::filterQuery(TextFileParser::tokenizeText(query));
            match = findAnyWord(lines, words);
            if (!match.found) {
                match = findSimilarWord(lines, words);
            }
        }
        if (!match.found) {
            return {0, ""};
        }

        return {static_cast<int>(match.lineIndex) + 1, buildPreview(lines, match)};
    }

}
