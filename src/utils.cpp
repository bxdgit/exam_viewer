#include "utils.h"
#include <fstream>
#include <sstream>

std::string Utils::readFile(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return "";
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    file.close();
    
    return buffer.str();
}

bool Utils::writeFile(const std::string& filePath, const std::string& content) {
    std::ofstream file(filePath);
    if (!file.is_open()) {
        return false;
    }
    
    file << content;
    file.close();
    
    return true;
}

std::string Utils::replaceString(const std::string& str, 
                               const std::string& from, 
                               const std::string& to) {
    if (from.empty()) {
        return str;
    }
    
    std::string result = str;
    size_t startPos = 0;
    
    while ((startPos = result.find(from, startPos)) != std::string::npos) {
        result.replace(startPos, from.length(), to);
        startPos += to.length();
    }
    
    return result;
}