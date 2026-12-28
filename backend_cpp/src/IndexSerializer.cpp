#include "IndexSerializer.hpp"

#include <fstream>
#include <iostream>
#include <unordered_map>
#include <utility>

namespace searcher {

    bool IndexSerializer::save(const std::string& filePath,const std::vector<std::string>& filePaths,
                                const std::unordered_map<std::string, std::vector<uint32_t>>& index){
        std::ofstream file(filePath);
        if (!file.is_open()){
            std::cerr << "[IndexSerializer] Cannot open file: " << filePath << '\n';
            return false; 
        }
        file << filePaths.size() << '\n';
        for (const std::string &line : filePaths) {
            file << line << '\n';
        }
        file << index.size() << '\n';
        for (const auto &it : index){
            file << it.first << ' ' << it.second.size() << ' ';
            for (auto &x : it.second){
                file << x << ' ';
            }
            file << '\n';
        }
        file.close();
        return !file.fail();
    }

    bool IndexSerializer::load(const std::string& filePath,std::vector<std::string>& filePaths,
                                std::unordered_map<std::string, std::vector<uint32_t>>& index){
        std::ifstream file(filePath);
        if (!file.is_open()){
            return false;
        }
        size_t numberOfPaths = 0;
        if (!(file >> numberOfPaths)) return false;
        file.ignore();
        std::vector<std::string> lines;
        std::string line;
        for (size_t i=0;i<numberOfPaths;++i){
            if (!(std::getline(file,line))) return false;
            lines.push_back(line);
        }
        size_t numOfWords = 0;
        if (!(file >> numOfWords)) return false;
        std::string word;
        size_t numOfFiles = 0;
        std::unordered_map<std::string, std:: vector<uint32_t>> loadIndex;
        for (size_t i=0;i<numOfWords;++i){
            if (!(file >> word >> numOfFiles)) return false;
            uint32_t idx;
            for (size_t j=0;j<numOfFiles;++j){
                if (!(file >> idx)) return false;
                if (idx>=numberOfPaths) return false;
                loadIndex[word].push_back(idx);
            }
        }
        filePaths = std::move(lines);
        index = std::move(loadIndex);

        return true;
    }

}