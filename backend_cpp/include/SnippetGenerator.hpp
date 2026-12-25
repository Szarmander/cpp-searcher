#pragma once

#include <string>


namespace searcher {

struct Snippet { int line = 0; std::string preview;};

class SnippetGenerator{
public:
    static searcher::Snippet generate(const std::string &filePath,const std::string &query);

};
}