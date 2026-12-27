#include "IndexSerializer.hpp"

#include <fstream>
#include <iostream>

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
    // TODO 
    return false;
    }

}