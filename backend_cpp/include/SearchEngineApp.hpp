#pragma once

#include "Types.hpp"
#include "parsers/IFileParser.hpp"

#include <cstddef>
#include <memory>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace searcher {

class SearchEngineApp {
public:
    explicit SearchEngineApp(std::string indexFilePath = "index.dat");
    ~SearchEngineApp();

    void indexDirectory(const std::string &directoryPath, size_t workerCount = 4);

    std::vector<SearchResult> search(const std::string &query, SearchMode mode) const;

    std::string handleJsonRequest(const std::string &rawJson);

    void clearIndex();
    EngineStatus getStatus() const;
    size_t getIndexedFileCount() const;

private:
    static std::unique_ptr<IFileParser> createParser(const std::string &filePath);
    static bool isTextFileExtension(const std::string &filePath);
    bool shouldIgnoreDirectory(const std::string &dirName) const;

    void loadIndexFromDisk();
    void saveIndexToDisk() const;

    std::string indexFilePath_;
    EngineStatus status_ = EngineStatus::IDLE;
    std::unordered_set<std::string> ignoredDirs_;

    mutable std::mutex dataMutex_;
    std::vector<std::string> filePaths_;
    std::unordered_map<std::string, std::vector<uint32_t>> invertedIndex_;

};


}
