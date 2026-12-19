#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace searcher {

class ISearchStrategy {
public:
    virtual ~ISearchStrategy() = default;
    // Returns a vector of fileId (from vector filePaths) that match the given query.
    virtual std::vector<uint32_t> search(const std::string &query) const = 0;
};
}