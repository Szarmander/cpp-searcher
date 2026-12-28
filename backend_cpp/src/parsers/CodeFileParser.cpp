#include "parsers/CodeFileParser.hpp"
#include "parsers/TextFileParser.hpp"

#include <fstream>
#include <iostream>
#include <filesystem>
#include <algorithm>
#include <sstream>
#include <unordered_set>

namespace searcher {

    std::vector<std::string> CodeFileParser::tokenizeText(const std::string& text) {

        std::vector<std::string> words = TextFileParser::tokenizeText(text);
        
        static const std::unordered_set<std::string> keywords = {
            // types (C/C++/Java)
            "int", "void", "char", "bool", "boolean", "float", "double", "long", "short",
            "unsigned", "signed", "auto", "byte", "size_t",
            "uint8_t", "uint16_t", "uint32_t", "uint64_t", "int8_t", "int16_t", "int32_t", "int64_t",

            // control flow (shared by most languages)
            "if", "else", "for", "while", "do", "switch", "case", "default", "break",
            "continue", "return", "goto", "try", "catch", "throw", "throws", "finally",

            // declarations and modifiers (C/C++/Java)
            "class", "struct", "enum", "union", "namespace", "using", "typedef", "typename",
            "template", "public", "private", "protected", "static", "const", "constexpr",
            "virtual", "override", "final", "explicit", "inline", "extern", "volatile",
            "mutable", "friend", "operator", "abstract", "interface", "extends", "implements",
            "package", "import", "synchronized", "transient", "native",

            // values and objects
            "true", "false", "null", "nullptr", "this", "new", "delete", "sizeof",
            "instanceof", "super",

            // preprocessor (the # is removed by the tokenizer, so only the word stays)
            "include", "define", "ifdef", "ifndef", "endif", "pragma", "once",

            // Python
            "def", "elif", "pass", "lambda", "self", "none", "in", "is", "not", "and", "or",
            "from", "as", "with", "yield", "global", "nonlocal", "assert", "del", "raise",
            "except", "async", "await",
        };

        words.erase(
            std::remove_if(words.begin(), words.end(),
                        [](const std::string& w) { return keywords.find(w)!=keywords.end(); }),
            words.end());


        return words;
        }
    
    std::vector<std::string> CodeFileParser::extractWords(const std::string &filePath) const {
        std::ifstream file(std::filesystem::u8path(filePath));
        if (!file.is_open()) {
            std::cerr << "[CodeFileParser] Cannot open file: " << filePath << '\n';
            return {};
        }

        std::ostringstream buffer;
        buffer << file.rdbuf();
        return tokenizeText(buffer.str());
    }

}

