#include "FuzzyMatcher.hpp"

#include <vector>
#include <algorithm>

namespace searcher {

    int FuzzyMatcher::distance(const std::u32string& a, const std::u32string& b){

        std::vector<std::vector<int>> table(a.size() + 1, std::vector<int>(b.size() + 1));
        for (int i=0;i<table.size();++i){
            table[i][0] = i;
        }
        for (int j=0;j<table[0].size();++j){
            table[0][j] = j;
        }

        for (int i=1;i<table.size();++i){
            for (int j=1;j<table[i].size();++j){
                int cost = (a[i - 1] == b[j - 1]) ? 0 : 1;
                table[i][j] = std::min({table[i - 1][j] + 1,  
                                        table[i][j - 1] + 1,           
                                        table[i - 1][j - 1] + cost});   
            }
        }

        return table[a.size()][b.size()];

    }

    int FuzzyMatcher::maxTypos(size_t length){
        if (length <= 3) return 0;
        if (length <= 6) return 1;
        return 2;
    }

    std::u32string FuzzyMatcher::toU32(const std::string& text){
        std::u32string result;
        for (size_t i = 0; i < text.size(); ++i) {
            const unsigned char c = static_cast<unsigned char>(text[i]);

            int extra = 0;
            if ((c & 0xE0) == 0xC0) extra = 1;
            else if ((c & 0xF0) == 0xE0) extra = 2;
            else if ((c & 0xF8) == 0xF0) extra = 3;

            char32_t letter = extra == 0 ? c : c & (0x3F >> extra);
            for (; extra > 0 && i + 1 < text.size(); --extra) {
                letter = (letter << 6) | (static_cast<unsigned char>(text[++i]) & 0x3F);
            }
            result.push_back(letter);
        }
        return result;
    }

    bool FuzzyMatcher::isSimilar(const std::string& typed, const std::string& word){
        const std::u32string a = toU32(typed);
        const std::u32string b = toU32(word);
        const int limit = maxTypos(a.size());
        const size_t lengthDifference = a.size() > b.size() ? a.size() - b.size() : b.size() - a.size();
        if (lengthDifference > static_cast<size_t>(limit)) {
            return false;
        }
        return distance(a, b) <= limit;
    }

}
