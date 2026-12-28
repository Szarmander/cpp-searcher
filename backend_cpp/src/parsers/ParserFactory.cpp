#include "parsers/ParserFactory.hpp"
#include "parsers/TextFileParser.hpp"
#include "parsers/CsvFileParser.hpp"
#include "parsers/LogFileParser.hpp"
#include "parsers/CodeFileParser.hpp"

#include <algorithm>
#include <filesystem>
#include <cctype>

namespace searcher {

    std::unique_ptr<IFileParser> ParserFactory::createParserForFile(const std::string& filePath){
        std::string extension = std::filesystem::u8path(filePath).extension().u8string();
        std::transform(extension.begin(), extension.end(), extension.begin(), 
                        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (extension == ".csv"){
            return std::make_unique<CsvFileParser>();
        }
        if (extension == ".log"){
            return std::make_unique<LogFileParser>();
        }
        if (extension == ".cpp" || extension == ".py" || extension == ".java" || extension == ".hpp" || extension == ".h" || extension == ".c"){
            return std::make_unique<CodeFileParser>();
        }
        return std::make_unique<TextFileParser>();
        
    }
}