#pragma once

#include "parsers/IFileParser.hpp"
#include <string>
#include <memory>



namespace searcher {

class ParserFactory {
public:
    static std::unique_ptr<IFileParser> createParserForFile(const std::string& filePath);
};
}