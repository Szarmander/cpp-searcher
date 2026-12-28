#pragma once

#include <string>

namespace searcher {

    std::string normalizePolishNfc(const std::string &text);

    std::string toLowerUtf8(const std::string &test);
}