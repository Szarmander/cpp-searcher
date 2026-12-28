#include "IndexSerializer.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <unordered_map>
#include <utility>

namespace fs = std::filesystem;

namespace searcher {

    bool IndexSerializer::save(const std::string& filePath,const std::vector<std::string>& filePaths,
                                const std::unordered_map<std::string, std::vector<uint32_t>>& index){
        const fs::path targetPath = fs::u8path(filePath);
        const fs::path tmpPath = fs::u8path(filePath + ".tmp");

        {
            std::ofstream file(tmpPath, std::ios::binary | std::ios::trunc);
            if (!file.is_open()) {
                std::cerr << "[IndexSerializer] Cannot open temp file: " << filePath << ".tmp\n";
                return false;
            }

            file << filePaths.size() << '\n';
            for (const std::string &line : filePaths) {
                file << line << '\n';
            }

            file << index.size() << '\n';
            for (const auto &it : index) {
                file << it.first << ' ' << it.second.size() << ' ';
                for (auto &x : it.second) {
                    file << x << ' ';
                }
                file << '\n';
            }

            file.flush();
            if(file.fail()) {
                file.close();
                std::error_code rmEc;
                fs::remove(tmpPath, rmEc);
                return false;
            }
        }

        std::error_code ec;
        fs::rename(tmpPath, targetPath, ec);
        if(ec) {
            std::error_code rmEc;
            fs::remove(targetPath, rmEc);
            ec.clear();
            fs::rename(tmpPath, targetPath, ec);
            if (ec) {
                std::cerr << "[IndexSerializer] Atomic rename failed: " << ec.message() << '\n';
                fs::remove(tmpPath, rmEc);
                return false;
            }
        }

        return true;
    }

    bool IndexSerializer::load(const std::string& filePath,std::vector<std::string>& filePaths,
                                std::unordered_map<std::string, std::vector<uint32_t>>& index){
        std::ifstream file(fs::u8path(filePath), std::ios::binary);
        if (!file.is_open()) {
            return false;
        }

        size_t numberOfPaths = 0;
        if (!(file >> numberOfPaths)) {
            return false;
        }
        if (file.peek() == '\r') {
            file.get();
        }
        if (file.peek() == '\n') {
            file.get();
        }

        std::vector<std::string> lines;
        std::string line;
        for (size_t i = 0; i < numberOfPaths; ++i) {
            if (!std::getline(file, line)) {
                return false;
            }
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            lines.push_back(std::move(line));
        }

        size_t numOfWords = 0;
        if (!(file >> numOfWords)) {
            return false;
        }

        std::string word;
        size_t numOfFiles = 0;
        std::unordered_map<std::string, std::vector<uint32_t>> loadIndex;
        for (size_t i = 0; i < numOfWords; ++i) {
            if (!(file >> word >> numOfFiles)) {
                return false;
            }
            uint32_t idx = 0;
            for (size_t j = 0; j < numOfFiles; ++j) {
                if (!(file >> idx)) {
                    return false;
                }
                if (idx >= numberOfPaths) {
                    return false;
                }
                loadIndex[word].push_back(idx);
            }
        }

        filePaths = std::move(lines);
        index = std::move(loadIndex);
        return true;
    }

}