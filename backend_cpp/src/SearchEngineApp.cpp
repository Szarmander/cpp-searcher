#include "SearchEngineApp.hpp"

#include "ThreadSafeQueue.hpp"
#include "parsers/TextFileParser.hpp"
#include "strategies/ContentSearchStrategy.hpp"
#include "strategies/PathSearchStrategy.hpp"
#include "strategies/RegexSearchStrategy.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <nlohmann/json.hpp>
#include <iterator>
#include <thread>

namespace fs = std::filesystem;

namespace searcher {

SearchEngineApp::SearchEngineApp(std::string indexFilePath)
    : indexFilePath_(std::move(indexFilePath)),
    ignoredDirs_({".git", "build", "node_modules", "__pycache__", "target", ".idea", ".vscode"}) {
    loadIndexFromDisk();
    status_ = EngineStatus::READY;
}

SearchEngineApp::~SearchEngineApp() {
    saveIndexToDisk();
}

std::unique_ptr<IFileParser> SearchEngineApp::createParser(const std::string &filePath) {
    // TODO: Adam add ParserFactory and use it here to create the appropriate parser based on file extension
    (void)filePath; // Suppress unused parameter warning
    return std::make_unique<TextFileParser>();
}

bool SearchEngineApp::isTextFileExtension(const std::string &filePath) {
    std::string extension = fs::path(filePath).extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(), 
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    static const std::unordered_set<std::string> kTextExtensions = {
        ".txt", ".md", ".csv", ".log", ".json", ".xml",
        ".cpp", ".hpp", ".h", ".c", ".java", ".py", ".js", ".ts", ".cmake"
    };
    
    return kTextExtensions.count(extension) > 0;
}


bool SearchEngineApp::shouldIgnoreDirectory(const std::string &dirName) const {
    return ignoredDirs_.count(dirName) > 0;
}

void SearchEngineApp::loadIndexFromDisk() {
    if (indexFilePath_.empty()) {
        return;
    }
    // TODO Adam: Add IndexSerializer::load(indexFilePath_, filePaths_, invertedIndex_)
}

void SearchEngineApp::saveIndexToDisk() const {
    if (indexFilePath_.empty()) {
        return;
    }
    // TODO Adam: Add IndexSerializer::save(indexFilePath_, filePaths_, invertedIndex_)
}

void SearchEngineApp::clearIndex() {
    std::lock_guard<std::mutex> lock(dataMutex_);
    filePaths_.clear();
    invertedIndex_.clear();
}

EngineStatus SearchEngineApp::getStatus() const {
    std::lock_guard<std::mutex> lock(dataMutex_);
    return status_;
}

size_t SearchEngineApp::getIndexedFileCount() const {
    std::lock_guard<std::mutex> lock(dataMutex_);
    return filePaths_.size();
}

void SearchEngineApp::indexDirectory(const std::string &directoryPath, size_t workerCount) {
    if(!fs::exists(directoryPath) || !fs::is_directory(directoryPath)) {
        std::cerr << "[SearchEngineApp] Invalid directory: " << directoryPath << '\n';
        std::lock_guard<std::mutex> lock(dataMutex_);
        status_ = EngineStatus::ERROR_STATE;
        return;
    }

    if(workerCount == 0) {
        workerCount = 1;
    }

    {
        std::lock_guard<std::mutex> lock(dataMutex_);
        status_ = EngineStatus::INDEXING;
    }

    ThreadSafeQueue<std::string> fileQueue;

    std::vector<std::thread> workers;
    workers.reserve(workerCount);

    for(size_t i = 0; i < workerCount; i++) {
        workers.emplace_back([this, &fileQueue]() {
            while(auto filePath = fileQueue.pop()) {
                uint32_t fileId = 0;
                {
                    std::lock_guard<std::mutex> lock(dataMutex_);
                    fileId = static_cast<uint32_t>(filePaths_.size());
                    filePaths_.push_back(*filePath);
                }

                if(!isTextFileExtension(*filePath)) {
                    continue;
                }

                std::unique_ptr<IFileParser> parser = createParser(*filePath);
                std::vector<std::string> words = parser->extractWords(*filePath);

                if(words.empty()) {
                    continue;
                }

                std::lock_guard<std::mutex> lock(dataMutex_);
                for(const auto &word : words) {
                    invertedIndex_[word].push_back(fileId);
                }
            }
        });
    }

    try {
        auto options = fs::directory_options::skip_permission_denied;
        for(fs::recursive_directory_iterator it(directoryPath, options), end; it != end; it++) {
            const std::string fileName = it->path().filename().string();

            if(fileName.rfind("._", 0) == 0) {
                continue;
            }

            if(it->is_directory()) {
                if(shouldIgnoreDirectory(fileName)) {
                    it.disable_recursion_pending();
                }
                continue;
            }

            if(it->is_regular_file()) {
                fileQueue.push(it->path().string());
            }
        }
    } catch(const fs::filesystem_error &ex) {
        std::cerr << "[SearchEngineApp] Filesystem error: " << ex.what() << '\n';
    }

    fileQueue.stop();
    for(std::thread &worker : workers) {
        if(worker.joinable()) {
            worker.join();
        }
    }

    {
        std::lock_guard<std::mutex> lock(dataMutex_);
        status_ = EngineStatus::READY;
    }
}

std::vector<SearchResult> SearchEngineApp::search(const std::string &query, SearchMode mode) const {
    std::lock_guard<std::mutex> lock(dataMutex_);

    std::vector<uint32_t> pathHits;
    std::vector<uint32_t> contentHits;

    if(mode == SearchMode::PATH || mode == SearchMode::BOTH) {
        std::unique_ptr<ISearchStrategy> pathStrategy = std::make_unique<PathSearchStrategy>(filePaths_);
        pathHits = pathStrategy->search(query);
        std::sort(pathHits.begin(), pathHits.end());
    }

    if(mode == SearchMode::CONTENT || mode == SearchMode::BOTH) {
        std::unique_ptr<ISearchStrategy> contentStrategy = std::make_unique<ContentSearchStrategy>(invertedIndex_);
        contentHits = contentStrategy->search(query);
        std::sort(contentHits.begin(), contentHits.end());
    }

    if(mode == SearchMode::REGEX) {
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

    for(uint32_t id : combinedIds) {
        const bool matchedInPath = std::binary_search(pathHits.begin(), pathHits.end(), id);
        const bool matchedInContent = std::binary_search(contentHits.begin(), contentHits.end(), id);

        SearchResult item;
        item.fileId = id;
        item.filePath = filePaths_[id];
        item.matchedType = matchedInContent ? "CONTENT" : "PATH";
        item.score = (matchedInPath ? 3 : 0) + (matchedInContent ? 2 : 0);
        item.line = 0;
        item.preview = "";

        // TODO: Adam for matchedInContent evoke SnippetGenerator(item.filePath, query)
    
        results.push_back(std::move(item));
    }

    std::sort(results.begin(), results.end());
    return results;
}

std::string SearchEngineApp::handleJsonRequest(const std::string &rawJson) {
    using json = nlohmann::json;

    try {
        json req = json::parse(rawJson);
        const std::string action = req.value("action", "");

        if(action == "status") {
            json resp = {
                {"status",  "ok"},
                {"engineState",  toString(getStatus())},
                {"indexedFiles", getIndexedFileCount()}
            };
            return resp.dump();
        }

        if(action == "search") {
            const std::string query = req.value("query", "");
            const SearchMode mode = parseSearchMode(req.value("mode", "BOTH"));
            const auto results = search(query, mode);

            json resultsJson = json::array();
            for(const auto &r : results) {
                resultsJson.push_back({
                    {"file", r.filePath},
                    {"matchedType", r.matchedType},
                    {"score", r.score},
                    {"line", r.line},
                    {"preview", r.preview}
                });
            }

            json resp = {
                {"status", "ok"},
                {"engineState", toString(getStatus())},
                {"results", resultsJson}
            };
            return resp.dump();
        }

        if(action == "index") {
            std::vector<std::string> pathsToIndex;

            if(req.contains("paths") && req["paths"].is_array()) {
                for(const auto &item : req["paths"]) {
                    if(item.is_string()) {
                        pathsToIndex.push_back(item.get<std::string>());
                    }
                }
            }
            else if(req.contains("path") && req["path"].is_string()) {
                pathsToIndex.push_back(req["path"].get<std::string>());
            }

            if(pathsToIndex.empty()) {
                return json{
                    {"status", "error"}, 
                    {"message", "Missing 'paths' or 'path' field"}
                }.dump();
            }

            clearIndex();
            for(const std::string &dirPath : pathsToIndex) {
                indexDirectory(dirPath);
            }
            saveIndexToDisk();

            json resp = {
                {"status", "ok"},
                {"engineState", toString(getStatus())},
                {"indexedFiles", getIndexedFileCount()}};
            return resp.dump();
        }

        return json{{"status", "error"}, {"message", "Unknown action: " + action}}.dump();
    }
    catch (const std::exception &ex) {
        std::cerr << "[SearchEngineApp] JSON request error: " << ex.what() << '\n';
        return json{{"status", "error"}, {"message", ex.what()}}.dump();
    }
}

}



