#include "SearchEngineApp.hpp"

#include "ThreadSafeQueue.hpp"
#include "strategies/ContentSearchStrategy.hpp"
#include "strategies/PathSearchStrategy.hpp"
#include "strategies/RegexSearchStrategy.hpp"
#include "parsers/ParserFactory.hpp"
#include "SnippetGenerator.hpp"
#include "IndexSerializer.hpp"
#include "parsers/StopWordsFilter.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <nlohmann/json.hpp>
#include <iterator>
#include <thread>
#include <fstream>

namespace fs = std::filesystem;

namespace searcher
{

    SearchEngineApp::SearchEngineApp(std::string indexFilePath)
        : indexFilePath_(std::move(indexFilePath)),
          ignoredDirs_({".git", "build", "node_modules", "__pycache__", "target", ".idea", ".vscode"})
    {
        loadIndexFromDisk();
        status_ = EngineStatus::READY;
    }

    SearchEngineApp::~SearchEngineApp()
    {
        stopAutoRefresh();
        saveIndexToDisk();
    }

    std::unique_ptr<IFileParser> SearchEngineApp::createParser(const std::string &filePath)
    {
        return ParserFactory::createParserForFile(filePath);
    }

    bool SearchEngineApp::isTextFileExtension(const std::string &filePath)
    {
        std::string extension = fs::u8path(filePath).extension().u8string();
        std::transform(extension.begin(), extension.end(), extension.begin(),
                       [](unsigned char c)
                       { return static_cast<char>(std::tolower(c)); });

        static const std::unordered_set<std::string> kTextExtensions = {
            ".txt", ".md", ".csv", ".log", ".json", ".xml",
            ".cpp", ".hpp", ".h", ".c", ".java", ".py", ".js", ".ts", ".cmake"};

        return kTextExtensions.count(extension) > 0;
    }

    bool SearchEngineApp::shouldIgnoreDirectory(const std::string &dirName) const
    {
        return ignoredDirs_.count(dirName) > 0;
    }

    void SearchEngineApp::loadIndexFromDisk()
    {
        if (indexFilePath_.empty()) {
            return;
        }
        bool indexLoaded = false; {
            std::lock_guard<std::mutex> lock(dataMutex_);
            indexLoaded = IndexSerializer::load(indexFilePath_, filePaths_, invertedIndex_);
        }
        loadWatcherMetaFromDisk();
        if (!indexLoaded) {
            std::lock_guard<std::mutex> lock(watcherMutex_);
            lastSnapshot_.clear();
        }
    }

    void SearchEngineApp::saveIndexToDisk() const
    {
        if (indexFilePath_.empty()) {
            return;
        }
        {
            std::lock_guard<std::mutex> lock(dataMutex_);
            IndexSerializer::save(indexFilePath_, filePaths_, invertedIndex_);
        }
        saveWatcherMetaToDisk();
    }

    void SearchEngineApp::loadWatcherMetaFromDisk()
    {
        if (indexFilePath_.empty()) {
            return;
        }

        const std::string metaPath = indexFilePath_ + ".meta";
        std::ifstream file(fs::u8path(metaPath), std::ios::binary);
        if (!file.is_open()) {
            return;
        }

        auto skipLineEnding = [&file]()
        {
            if (file.peek() == '\r')
                file.get();
            if (file.peek() == '\n')
                file.get();
        };

        size_t dirCount = 0;
        if (!(file >> dirCount)) {
            return;
        }
        skipLineEnding();

        std::vector<std::string> loadedDirs;
        loadedDirs.reserve(dirCount);
        std::string line;
        for (size_t i = 0; i < dirCount; ++i) {
            if (!std::getline(file, line)) {
                return;
            }
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            loadedDirs.push_back(std::move(line));
        }

        size_t snapshotCount = 0;
        if (!(file >> snapshotCount)) {
            return;
        }
        skipLineEnding();

        DiskSnapshot loadedSnapshot;
        loadedSnapshot.reserve(snapshotCount);
        for (size_t i = 0; i < snapshotCount; ++i) {
            int64_t ticks = 0;
            uintmax_t fileSize = 0;
            if (!(file >> ticks >> fileSize)) {
                return;
            }
            skipLineEnding();

            if (!std::getline(file, line)) {
                return;
            }
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }

            FileStamp stamp;
            stamp.lastWrite = fs::file_time_type(fs::file_time_type::duration(ticks));
            stamp.fileSize = fileSize;
            loadedSnapshot[std::move(line)] = stamp;
        }

        std::lock_guard<std::mutex> lock(watcherMutex_);
        watchedDirs_ = std::move(loadedDirs);
        lastSnapshot_ = std::move(loadedSnapshot);
    }

    void SearchEngineApp::saveWatcherMetaToDisk() const
    {
        if (indexFilePath_.empty()) {
            return;
        }

        std::vector<std::string> dirsCopy;
        DiskSnapshot snapshotCopy; {
            std::lock_guard<std::mutex> lock(watcherMutex_);
            dirsCopy = watchedDirs_;
            snapshotCopy = lastSnapshot_;
        }

        const fs::path targetPath = fs::u8path(indexFilePath_ + ".meta");
        const fs::path tmpPath = fs::u8path(indexFilePath_ + ".meta.tmp");

        {
            std::ofstream file(tmpPath, std::ios::binary | std::ios::trunc);
            if (!file.is_open()) {
                std::cerr << "[SearchEngineApp] Cannot open watcher meta file: "
                          << indexFilePath_ << ".meta.tmp\n";
                return;
            }

            file << dirsCopy.size() << '\n';
            for (const std::string &dir : dirsCopy) {
                file << dir << '\n';
            }

            file << snapshotCopy.size() << '\n';
            for (const auto &entry : snapshotCopy) {
                const int64_t ticks =
                    static_cast<int64_t>(entry.second.lastWrite.time_since_epoch().count());
                file << ticks << ' ' << entry.second.fileSize << '\n';
                file << entry.first << '\n';
            }

            file.flush();
            if (file.fail()) {
                file.close();
                std::error_code rmEc;
                fs::remove(tmpPath, rmEc);
                return;
            }
        }

        std::error_code ec;
        fs::rename(tmpPath, targetPath, ec);
        if (ec) {
            std::error_code rmEc;
            fs::remove(targetPath, rmEc);
            ec.clear();
            fs::rename(tmpPath, targetPath, ec);
            if (ec) {
                std::cerr << "[SearchEngineApp] Watcher meta rename failed: "
                          << ec.message() << '\n';
                fs::remove(tmpPath, rmEc);
            }
        }
    }

    void SearchEngineApp::clearIndex()
    {
        {
            std::lock_guard<std::mutex> lock(dataMutex_);
            filePaths_.clear();
            invertedIndex_.clear();
        }
        {
            std::lock_guard<std::mutex> lock(watcherMutex_);
            watchedDirs_.clear();
            lastSnapshot_.clear();
        }
    }

    EngineStatus SearchEngineApp::getStatus() const
    {
        std::lock_guard<std::mutex> lock(dataMutex_);
        return status_;
    }

    size_t SearchEngineApp::getIndexedFileCount() const
    {
        std::lock_guard<std::mutex> lock(dataMutex_);
        return filePaths_.size();
    }

    bool SearchEngineApp::buildTemporaryIndex(
        const std::vector<std::string> &directoryPaths,
        size_t workerCount,
        std::vector<std::string> &outFilePaths,
        std::unordered_map<std::string, std::vector<uint32_t>> &outInvertedIndex) const
    {

        bool hasValidDirectory = false;
        for (const std::string &dir : directoryPaths)
        {
            fs::path dirPath = fs::u8path(dir);
            if (fs::exists(dirPath) && fs::is_directory(dirPath))
            {
                hasValidDirectory = true;
            }
            else
            {
                std::cerr << "[SearchEngineApp] Invalid directory: " << dir << '\n';
            }
        }

        if (!hasValidDirectory)
        {
            return false;
        }
        if (workerCount == 0)
        {
            workerCount = 1;
        }

        ThreadSafeQueue<std::string> fileQueue;
        std::mutex localMutex;

        std::vector<std::thread> workers;
        workers.reserve(workerCount);

        for (size_t i = 0; i < workerCount; ++i)
        {
            workers.emplace_back([this, &fileQueue, &localMutex, &outFilePaths, &outInvertedIndex]()
                                 {
            while (auto filePath = fileQueue.pop()) {
                try {
                    uint32_t fileId = 0;
                    {
                        std::lock_guard<std::mutex> lock(localMutex);
                        fileId = static_cast<uint32_t>(outFilePaths.size());
                        outFilePaths.push_back(*filePath);
                    }

                    if (!isTextFileExtension(*filePath)) {
                        continue;
                    }

                    std::unique_ptr<IFileParser> parser = createParser(*filePath);
                    std::vector<std::string> words = StopWordsFilter::filter(parser->extractWords(*filePath));

                    if (words.empty()) {
                        continue;
                    }

                    std::sort(words.begin(), words.end());
                    words.erase(std::unique(words.begin(), words.end()), words.end());

                    std::lock_guard<std::mutex> lock(localMutex);
                    for (const auto& word : words) {
                        outInvertedIndex[word].push_back(fileId);
                    }
                } catch (const std::exception &ex) {
                    std::cerr << "[SearchEngineApp] Worker error on '" << *filePath
                              << "': " << ex.what() << '\n';
                }
            } });
        }

        for (const std::string &directoryPath : directoryPaths)
        {
            fs::path dirPath = fs::u8path(directoryPath);
            if (!fs::exists(dirPath) || !fs::is_directory(dirPath))
            {
                continue;
            }

            try
            {
                auto options = fs::directory_options::skip_permission_denied;
                std::error_code ec;
                for (fs::recursive_directory_iterator it(dirPath, options, ec), end;
                     !ec && it != end;
                     it.increment(ec))
                {
                    try
                    {
                        const std::string fileName = it->path().filename().u8string();

                        if (fileName.rfind("._", 0) == 0 || fileName.rfind("index.dat", 0) == 0)
                        {
                            continue;
                        }

                        std::error_code statusEc;
                        if (it->is_symlink(statusEc) || statusEc)
                        {
                            it.disable_recursion_pending();
                            continue;
                        }

                        if (it->is_directory(statusEc))
                        {
                            if (shouldIgnoreDirectory(fileName))
                            {
                                it.disable_recursion_pending();
                            }
                            else
                            {
                                std::lock_guard<std::mutex> lock(localMutex);
                                outFilePaths.push_back(it->path().u8string());
                            }
                            continue;
                        }

                        if (it->is_regular_file(statusEc))
                        {
                            fileQueue.push(it->path().u8string());
                        }
                    }
                    catch (const std::exception &ex)
                    {
                        std::cerr << "[SearchEngineApp] Entry error: " << ex.what() << '\n';
                    }
                }
            }
            catch (const std::exception &ex)
            {
                std::cerr << "[SearchEngineApp] Filesystem error: " << ex.what() << '\n';
            }
        }

        fileQueue.stop();
        for (std::thread &worker : workers)
        {
            if (worker.joinable())
            {
                worker.join();
            }
        }

        return true;
    }

    SearchEngineApp::DiskSnapshot SearchEngineApp::buildDiskSnapshot(
        const std::vector<std::string> &directoryPaths) const
    {

        DiskSnapshot snapshot;
        for (const std::string &directoryPath : directoryPaths)
        {
            fs::path dirPath = fs::u8path(directoryPath);
            if (!fs::exists(dirPath) || !fs::is_directory(dirPath))
            {
                continue;
            }

            try
            {
                auto options = fs::directory_options::skip_permission_denied;
                std::error_code ec;
                for (fs::recursive_directory_iterator it(dirPath, options, ec), end;
                     !ec && it != end;
                     it.increment(ec))
                {
                    try
                    {
                        const std::string fileName = it->path().filename().u8string();

                        if (fileName.rfind("._", 0) == 0 || fileName.rfind("index.dat", 0) == 0)
                        {
                            continue;
                        }

                        std::error_code statusEc;
                        if (it->is_symlink(statusEc) || statusEc)
                        {
                            it.disable_recursion_pending();
                            continue;
                        }

                        if (it->is_directory(statusEc))
                        {
                            if (shouldIgnoreDirectory(fileName))
                            {
                                it.disable_recursion_pending();
                            }
                            else
                            {
                                std::error_code ecTime;
                                FileStamp stamp;
                                stamp.lastWrite = fs::last_write_time(it->path(), ecTime);
                                stamp.fileSize = 0;
                                if (!ecTime)
                                {
                                    snapshot[it->path().u8string()] = stamp;
                                }
                            }
                            continue;
                        }

                        if (it->is_regular_file(statusEc))
                        {
                            std::error_code ecTime;
                            std::error_code ecSize;
                            FileStamp stamp;
                            stamp.lastWrite = fs::last_write_time(it->path(), ecTime);
                            stamp.fileSize = fs::file_size(it->path(), ecSize);
                            if (!ecTime && !ecSize)
                            {
                                snapshot[it->path().u8string()] = stamp;
                            }
                        }
                    }
                    catch (const std::exception &ex)
                    {
                        std::cerr << "[SearchEngineApp] Snapshot entry error: " << ex.what() << '\n';
                    }
                }
            }
            catch (const std::exception &ex)
            {
                std::cerr << "[SearchEngineApp] Snapshot error: " << ex.what() << '\n';
            }
        }

        return snapshot;
    }

    void SearchEngineApp::indexDirectories(const std::vector<std::string> &directoryPaths, size_t workerCount)
    {
        {
            std::lock_guard<std::mutex> lock(dataMutex_);
            status_ = EngineStatus::INDEXING;
        }

        std::vector<std::string> newFilePaths;
        std::unordered_map<std::string, std::vector<uint32_t>> newInvertedIndex;

        const bool ok = buildTemporaryIndex(directoryPaths, workerCount,
                                            newFilePaths, newInvertedIndex);
        if (!ok)
        {
            std::lock_guard<std::mutex> lock(dataMutex_);
            status_ = EngineStatus::ERROR_STATE;
            return;
        }

        DiskSnapshot snapshot = buildDiskSnapshot(directoryPaths);

        {
            std::lock_guard<std::mutex> lock(dataMutex_);
            filePaths_ = std::move(newFilePaths);
            invertedIndex_ = std::move(newInvertedIndex);
            status_ = EngineStatus::READY;
        }

        {
            std::lock_guard<std::mutex> lock(watcherMutex_);
            watchedDirs_ = directoryPaths;
            lastSnapshot_ = std::move(snapshot);
        }
    }

    void SearchEngineApp::startAutoRefresh(std::chrono::milliseconds interval)
    {
        stopAutoRefresh();

        if (interval.count() <= 0)
        {
            interval = std::chrono::seconds(5);
        }

        {
            std::lock_guard<std::mutex> lock(watcherMutex_);
            stopWatcher_ = false;
        }

        watcherThread_ = std::thread(&SearchEngineApp::autoRefreshLoop, this, interval);
    }

    void SearchEngineApp::stopAutoRefresh()
    {
        {
            std::lock_guard<std::mutex> lock(watcherMutex_);
            stopWatcher_ = true;
        }
        watcherCv_.notify_all();

        if (watcherThread_.joinable())
        {
            watcherThread_.join();
        }
    }

    void SearchEngineApp::autoRefreshLoop(std::chrono::milliseconds interval)
    {
        bool firstCheck = true;
        while (true)
        {
            std::vector<std::string> dirsToCheck;
            DiskSnapshot previousSnapshot;

            {
                std::unique_lock<std::mutex> lock(watcherMutex_);
                if (!firstCheck) {
                    watcherCv_.wait_for(lock, interval, [this]()
                                        { return stopWatcher_; });
                }
                firstCheck = false;
                if (stopWatcher_)
                {
                    break;
                }
                dirsToCheck = watchedDirs_;
                previousSnapshot = lastSnapshot_;
            }

            if (dirsToCheck.empty())
            {
                continue;
            }

            DiskSnapshot currentSnapshot = buildDiskSnapshot(dirsToCheck);
            if (currentSnapshot == previousSnapshot)
            {
                continue;
            }

            std::cout << "[SearchEngineApp] Detected disk changes — refreshing index...\n";

            std::vector<std::string> newFilePaths;
            std::unordered_map<std::string, std::vector<uint32_t>> newInvertedIndex;
            if (!buildTemporaryIndex(dirsToCheck, 4, newFilePaths, newInvertedIndex))
            {
                continue;
            }

            {
                std::lock_guard<std::mutex> lock(watcherMutex_);
                if (stopWatcher_ || watchedDirs_ != dirsToCheck)
                {
                    continue;
                }
                lastSnapshot_ = std::move(currentSnapshot);
            }

            {
                std::lock_guard<std::mutex> lock(dataMutex_);
                filePaths_ = std::move(newFilePaths);
                invertedIndex_ = std::move(newInvertedIndex);
                status_ = EngineStatus::READY;
            }

            saveIndexToDisk();
        }
    }

    std::vector<SearchResult> SearchEngineApp::search(const std::string &query, SearchMode mode) const
    {
        std::lock_guard<std::mutex> lock(dataMutex_);

        std::vector<uint32_t> pathHits;
        std::vector<uint32_t> contentHits;

        if (mode == SearchMode::PATH || mode == SearchMode::BOTH)
        {
            std::unique_ptr<ISearchStrategy> pathStrategy = std::make_unique<PathSearchStrategy>(filePaths_);
            pathHits = pathStrategy->search(query);
            std::sort(pathHits.begin(), pathHits.end());
        }

        if (mode == SearchMode::CONTENT || mode == SearchMode::BOTH)
        {
            std::unique_ptr<ISearchStrategy> contentStrategy = std::make_unique<ContentSearchStrategy>(invertedIndex_);
            contentHits = contentStrategy->search(query);
            std::sort(contentHits.begin(), contentHits.end());
        }

        if (mode == SearchMode::REGEX)
        {
            std::unique_ptr<ISearchStrategy> regexStrategy = std::make_unique<RegexSearchStrategy>(filePaths_);
            pathHits = regexStrategy->search(query);
            std::sort(pathHits.begin(), pathHits.end());
        }

        std::vector<uint32_t> combinedIds;
        std::set_union(pathHits.begin(), pathHits.end(),
                       contentHits.begin(), contentHits.end(),
                       std::back_inserter(combinedIds));

        std::vector<SearchResult> results;
        results.reserve(combinedIds.size());

        for (uint32_t id : combinedIds)
        {
            const bool matchedInPath = std::binary_search(pathHits.begin(), pathHits.end(), id);
            const bool matchedInContent = std::binary_search(contentHits.begin(), contentHits.end(), id);

            SearchResult item;
            item.fileId = id;
            item.filePath = filePaths_[id];
            item.matchedType = matchedInContent ? "CONTENT" : "PATH";
            item.score = (matchedInPath ? 3 : 0) + (matchedInContent ? 2 : 0);
            item.line = 0;
            item.preview = "";

            if (matchedInContent)
            {
                Snippet snippet = SnippetGenerator::generate(item.filePath, query);
                item.line = snippet.line;
                item.preview = snippet.preview;
            }

            results.push_back(std::move(item));
        }

        std::sort(results.begin(), results.end());
        return results;
    }

    std::string SearchEngineApp::handleJsonRequest(const std::string &rawJson)
    {
        using json = nlohmann::json;

        try
        {
            json req = json::parse(rawJson);
            const std::string action = req.value("action", "");

            if (action == "status")
            {
                json resp = {
                    {"status", "ok"},
                    {"engineState", toString(getStatus())},
                    {"indexedFiles", getIndexedFileCount()}};
                return resp.dump();
            }

            if (action == "search")
            {
                const std::string query = req.value("query", "");
                const SearchMode mode = parseSearchMode(req.value("mode", "BOTH"));
                const auto results = search(query, mode);

                json resultsJson = json::array();
                for (const auto &r : results)
                {
                    resultsJson.push_back({{"file", r.filePath},
                                           {"matchedType", r.matchedType},
                                           {"score", r.score},
                                           {"line", r.line},
                                           {"preview", r.preview}});
                }

                json resp = {
                    {"status", "ok"},
                    {"engineState", toString(getStatus())},
                    {"results", resultsJson}};
                return resp.dump();
            }

            if (action == "index")
            {
                std::vector<std::string> pathsToIndex;

                if (req.contains("paths") && req["paths"].is_array())
                {
                    for (const auto &item : req["paths"])
                    {
                        if (item.is_string())
                        {
                            pathsToIndex.push_back(item.get<std::string>());
                        }
                    }
                }
                else if (req.contains("path") && req["path"].is_string())
                {
                    pathsToIndex.push_back(req["path"].get<std::string>());
                }

                if (pathsToIndex.empty())
                {
                    return json{
                        {"status", "error"},
                        {"message", "Missing 'paths' or 'path' field"}}
                        .dump();
                }

                indexDirectories(pathsToIndex);
                saveIndexToDisk();

                json resp = {
                    {"status", "ok"},
                    {"engineState", toString(getStatus())},
                    {"indexedFiles", getIndexedFileCount()}};
                return resp.dump();
            }

            return json{{"status", "error"}, {"message", "Unknown action: " + action}}.dump();
        }
        catch (const std::exception &ex)
        {
            std::cerr << "[SearchEngineApp] JSON request error: " << ex.what() << '\n';
            return json{{"status", "error"}, {"message", ex.what()}}.dump();
        }
    }

}
