#pragma once

#include "strategies/ISearchStrategy.hpp"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace searcher
{

    class ContentSearchStrategy : public ISearchStrategy
    {
    public:
        explicit ContentSearchStrategy(
            const std::unordered_map<std::string, std::vector<uint32_t>> &invertedIndex
        );

        std::vector<uint32_t> search(const std::string &query) const override;

    private:
        std::unordered_map<std::string, std::vector<uint32_t>> invertedIndex_;
    };
}