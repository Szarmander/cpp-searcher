#pragma once

#include "strategies/ISearchStrategy.hpp"

#include <string>
#include <vector>

namespace searcher {

class PathSearchStrategy : public ISearchStrategy
{
public:
    explicit PathSearchStrategy(const std::vector<std::string> &filePaths);

    std::vector<uint32_t> search(const std::string &query) const override;

private:
    static std::string toLower(std::string text);

    const std::vector<std::string> &filePaths_;
};
}