#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include <cstdint>

namespace searcher {

class IndexSerializer {
public:
    static bool save(const std::string& filePath,
                     const std::vector<std::string>& filePaths,
                     const std::unordered_map<std::string, std::vector<uint32_t>>& index);

    static bool load(const std::string& filePath,
                     std::vector<std::string>& filePaths,
                     std::unordered_map<std::string, std::vector<uint32_t>>& index);
};
}