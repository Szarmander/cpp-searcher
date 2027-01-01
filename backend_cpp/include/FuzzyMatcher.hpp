#pragma once


#include <cstddef>
#include <string>


namespace searcher {

class FuzzyMatcher {
public:
    static int distance(const std::u32string& a, const std::u32string& b);
    
    static int maxTypos(size_t length);

    static std::u32string toU32(const std::string& text);

    static bool isSimilar(const std::string& typed, const std::string& word);
};

}