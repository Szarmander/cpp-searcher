#pragma once

#include "Types.hpp"
#include "parsers/IFileParser.hpp"

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <filesystem>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace searcher {

class SearchEngineApp {
public:
    explicit SearchEngineApp(std::string indexFilePath = "index.dat");
    ~SearchEngineApp();

    void indexDirectories(const std::vector<std::string> &directoryPaths, size_t workerCount = 4);

    std::vector<SearchResult> search(const std::string &query, SearchMode mode) const;

    std::string handleJsonRequest(const std::string &rawJson);

    void startAutoRefresh(std::chrono::milliseconds interval = std::chrono::seconds(5));
    void stopAutoRefresh();

    void clearIndex();
    EngineStatus getStatus() const;
    size_t getIndexedFileCount() const;

private:
    struct FileStamp
    {
        std::filesystem::file_time_type lastWrite;
        std::uintmax_t fileSize = 0;

        bool operator==(const FileStamp &other) const
        {
            return lastWrite == other.lastWrite && fileSize == other.fileSize;
        }
        bool operator!=(const FileStamp &other) const
        {
            return !(*this == other);
        }
    };

    using DiskSnapshot = std::unordered_map<std::string, FileStamp>;

    static std::unique_ptr<IFileParser> createParser(const std::string &filePath);
    static bool isTextFileExtension(const std::string &filePath);
    bool shouldIgnoreDirectory(const std::string &dirName) const;

    bool buildTemporaryIndex(const std::vector<std::string> &directoryPaths,
                             size_t workerCount,
                             std::vector<std::string> &outFilePaths,
                             std::unordered_map<std::string, std::vector<uint32_t>> &outInvertedIndex) const;

    DiskSnapshot buildDiskSnapshot(const std::vector<std::string> &directoryPaths) const;
    void autoRefreshLoop(std::chrono::milliseconds interval);

    void loadIndexFromDisk();
    void saveIndexToDisk() const;
    void loadWatcherMetaFromDisk();
    void saveWatcherMetaToDisk() const;

    std::string indexFilePath_;
    EngineStatus status_ = EngineStatus::IDLE;
    std::unordered_set<std::string> ignoredDirs_;

    mutable std::mutex dataMutex_;
    std::vector<std::string> filePaths_;
    std::unordered_map<std::string, std::vector<uint32_t>> invertedIndex_;

    mutable std::mutex watcherMutex_;
    std::condition_variable watcherCv_;
    std::thread watcherThread_;
    bool stopWatcher_ = false;
    std::vector<std::string> watchedDirs_;
    DiskSnapshot lastSnapshot_;
};


}
