#pragma once

#include <string>

class Utils {
public:
    // 读取文件内容
    static std::string readFile(const std::string& filePath);
    
    // 写入文件内容
    static bool writeFile(const std::string& filePath, const std::string& content);
    
    // 替换字符串中的所有匹配项
    static std::string replaceString(const std::string& str, 
                                   const std::string& from, 
                                   const std::string& to);
};