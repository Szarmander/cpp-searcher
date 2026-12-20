#pragma once

#include "strategies/ISearchStrategy.hpp"

#include <string>
#include <vector>

namespace searcher {

class RegexSearchStrategy : public ISearchStrategy
{
public:
    explicit RegexSearchStrategy(const std::vector<std::string> &filePaths);

    std::vector<uint32_t> search(const std::string &query) const override;
private:
    const std::vector<std::string> &filePaths_;

};
}