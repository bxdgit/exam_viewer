#include "case_parser.h"
#include "utils.h"
#include <fstream>
#include <filesystem>
#include <algorithm>
#include <sstream>
#include <iomanip>

namespace fs = std::filesystem;

CaseParser::CaseParser() = default;

CaseParser::~CaseParser() = default;

CaseInfo CaseParser::parseCase(const std::string& caseDir, 
                              const std::string& dateDir, 
                              const std::string& casePath) {
    CaseInfo caseInfo;
    caseInfo.id = caseDir;
    caseInfo.date = dateDir;
    caseInfo.title = caseDir; // 默认使用目录名作为标题
    
    // 解析患者信息
    caseInfo.patientInfo = parsePatientInfo(casePath);
    
    // 扫描图片文件（递归）
    caseInfo.images = scanImageFilesRecursive(casePath, casePath);
    
    // 扫描视频文件（递归）
    caseInfo.videos = scanVideoFilesRecursive(casePath, casePath);
    
    // 查找报告文件
    caseInfo.reportFile = findReportFile(casePath);
    
    // 计算统计信息
    caseInfo.statistics = calculateStatistics(caseInfo.images, caseInfo.videos, caseInfo.reportFile);
    
    return caseInfo;
}

std::map<std::string, std::vector<std::string>> CaseParser::getSupportedFormats() const {
    std::map<std::string, std::vector<std::string>> formats;
    formats["图片"] = m_imageExtensions;
    formats["视频"] = m_videoExtensions;
    formats["报告"] = m_reportExtensions;
    return formats;
}

PatientInfo CaseParser::parsePatientInfo(const std::string& casePath) {
    PatientInfo info;
    
    // 默认值
    info.name = "未知";
    info.gender = "未知";
    info.age = "未知";
    info.examDate = "未知";
    info.examTime = "未知";
    info.doctor = "未知";
    info.equipment = "VET-2812R"; // 默认设备
    
    // 查找患者信息文件
    std::string infoFileName;
    for (const auto& entry : fs::directory_iterator(casePath)) {
        if (entry.is_regular_file()) {
            std::string filename = entry.path().filename().string();
            std::string lowerFilename = filename;
            std::transform(lowerFilename.begin(), lowerFilename.end(), lowerFilename.begin(), ::tolower);
            
            // 查找可能的患者信息文件
            if (lowerFilename.find("info") != std::string::npos || 
                lowerFilename.find("patient") != std::string::npos ||
                lowerFilename.find("病人") != std::string::npos ||
                lowerFilename.find("基本信息") != std::string::npos) {
                infoFileName = entry.path().string();
                break;
            }
        }
    }
    
    // 如果没有找到信息文件，尝试查找文本文件或JSON文件
    if (infoFileName.empty()) {
        for (const auto& entry : fs::directory_iterator(casePath)) {
            if (entry.is_regular_file()) {
                std::string filename = entry.path().filename().string();
                std::string ext = getFileExtension(filename);
                std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                
                if (ext == ".txt" || ext == ".json") {
                    infoFileName = entry.path().string();
                    break;
                }
            }
        }
    }
    
    // 解析信息文件
    if (!infoFileName.empty()) {
        std::ifstream file(infoFileName);
        if (file.is_open()) {
            std::string content((std::istreambuf_iterator<char>(file)),
                             std::istreambuf_iterator<char>());
            file.close();
            
            std::string ext = getFileExtension(infoFileName);
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
            
            if (ext == ".json") {
                // 简单的JSON解析（只处理基本键值对）
                size_t pos = 0;
                while (pos < content.length()) {
                    // 查找键
                    size_t keyStart = content.find("\"", pos);
                    if (keyStart == std::string::npos) break;
                    keyStart += 1;
                    
                    size_t keyEnd = content.find("\"", keyStart);
                    if (keyEnd == std::string::npos) break;
                    
                    std::string key = content.substr(keyStart, keyEnd - keyStart);
                    
                    // 查找值
                    size_t valueStart = content.find("\"", keyEnd + 1);
                    if (valueStart == std::string::npos) break;
                    valueStart += 1;
                    
                    size_t valueEnd = content.find("\"", valueStart);
                    if (valueEnd == std::string::npos) break;
                    
                    std::string value = content.substr(valueStart, valueEnd - valueStart);
                    
                    // 根据键设置相应的值
                    if (key.find("姓名") != std::string::npos || key.find("name") != std::string::npos) {
                        info.name = value;
                    } else if (key.find("性别") != std::string::npos || key.find("gender") != std::string::npos) {
                        info.gender = value;
                    } else if (key.find("年龄") != std::string::npos || key.find("age") != std::string::npos) {
                        info.age = value;
                    } else if (key.find("检查日期") != std::string::npos || key.find("exam_date") != std::string::npos) {
                        info.examDate = value;
                    } else if (key.find("检查时间") != std::string::npos || key.find("exam_time") != std::string::npos) {
                        info.examTime = value;
                    } else if (key.find("检查医生") != std::string::npos || key.find("doctor") != std::string::npos) {
                        info.doctor = value;
                    } else if (key.find("检查设备") != std::string::npos || key.find("equipment") != std::string::npos) {
                        info.equipment = value;
                    }
                    
                    pos = valueEnd + 1;
                }
            } else {
                // 处理简单的键值对格式
                std::istringstream iss(content);
                std::string line;
                while (std::getline(iss, line)) {
                    // 处理不同格式的键值对
                    size_t separatorPos = line.find(':');
                    if (separatorPos == std::string::npos) {
                        separatorPos = line.find('=');
                    }
                    
                    if (separatorPos != std::string::npos) {
                        std::string key = line.substr(0, separatorPos);
                        std::string value = line.substr(separatorPos + 1);
                        
                        // 去除前后空白
                        key.erase(0, key.find_first_not_of(" \t\r\n"));
                        if (key.find_last_not_of(" \t\r\n") != std::string::npos) {
                            key.erase(key.find_last_not_of(" \t\r\n") + 1);
                        }
                        value.erase(0, value.find_first_not_of(" \t\r\n"));
                        if (value.find_last_not_of(" \t\r\n") != std::string::npos) {
                            value.erase(value.find_last_not_of(" \t\r\n") + 1);
                        }
                        
                        // 去除可能存在的引号
                        if (value.front() == '"' && value.back() == '"') {
                            value = value.substr(1, value.length() - 2);
                        }
                        
                        // 根据键设置相应的值
                        std::transform(key.begin(), key.end(), key.begin(), ::tolower);
                        
                        if (key.find("姓名") != std::string::npos || key.find("name") != std::string::npos) {
                            info.name = value;
                        } else if (key.find("性别") != std::string::npos || key.find("gender") != std::string::npos) {
                            info.gender = value;
                        } else if (key.find("年龄") != std::string::npos || key.find("age") != std::string::npos) {
                            info.age = value;
                        } else if (key.find("检查日期") != std::string::npos || key.find("exam_date") != std::string::npos) {
                            info.examDate = value;
                        } else if (key.find("检查时间") != std::string::npos || key.find("exam_time") != std::string::npos) {
                            info.examTime = value;
                        } else if (key.find("检查医生") != std::string::npos || key.find("doctor") != std::string::npos) {
                            info.doctor = value;
                        } else if (key.find("设备") != std::string::npos || key.find("equipment") != std::string::npos) {
                            info.equipment = value;
                        }
                    }
                }
            }
        }
    }
    
    return info;
}

std::vector<MediaItem> CaseParser::scanImageFiles(const std::string& casePath) {
    std::vector<MediaItem> images;
    
    for (const auto& entry : fs::directory_iterator(casePath)) {
        if (entry.is_regular_file()) {
            std::string filename = entry.path().filename().string();
            std::string ext = getFileExtension(filename);
            
            // 检查是否为支持的图片格式
            if (std::find(m_imageExtensions.begin(), m_imageExtensions.end(), ext) != m_imageExtensions.end()) {
                MediaItem item;
                item.path = filename; // 相对路径
                item.name = filename;
                
                // 获取文件大小
                try {
                    uintmax_t fileSize = fs::file_size(entry.path());
                    item.size = formatFileSize(fileSize);
                } catch (...) {
                    item.size = "未知";
                }
                
                item.format = ext.substr(1); // 去掉点号
                images.push_back(item);
            }
        }
    }
    
    // 按文件名排序
    std::sort(images.begin(), images.end(), 
              [](const MediaItem& a, const MediaItem& b) {
                  return a.name < b.name;
              });
    
    return images;
}

std::vector<MediaItem> CaseParser::scanImageFilesRecursive(const std::string& casePath, const std::string& basePath) {
    std::vector<MediaItem> images;
    
    for (const auto& entry : fs::recursive_directory_iterator(casePath)) {
        if (entry.is_regular_file()) {
            std::string filename = entry.path().filename().string();
            std::string ext = getFileExtension(filename);
            
            // 检查是否为支持的图片格式
            if (std::find(m_imageExtensions.begin(), m_imageExtensions.end(), ext) != m_imageExtensions.end()) {
                std::string parentDir = entry.path().parent_path().filename().string();
                std::string fullPath = entry.path().string();
                std::string relativePath = fs::relative(entry.path(), fs::path(casePath)).string();
                
                // 排除根级别的JPG文件（这些可能是重复的视频封面）
                if (relativePath.find('/') == std::string::npos && (ext == ".jpg" || ext == ".jpeg")) {
                    // 检查是否有对应的视频文件
                    std::string baseName = filename.substr(0, filename.length() - ext.length());
                    std::string aviPath = casePath + "/AVI/" + filename;
                    if (fs::exists(aviPath)) {
                        continue; // 跳过根级别的视频封面图片
                    }
                }
                
                MediaItem item;
                // 计算相对路径
                std::string relPath = fs::relative(entry.path(), fs::path(basePath)).string();
                item.path = relPath;
                item.name = filename;
                
                // 获取文件大小
                try {
                    uintmax_t fileSize = fs::file_size(entry.path());
                    item.size = formatFileSize(fileSize);
                } catch (...) {
                    item.size = "未知";
                }
                
                item.format = ext.substr(1); // 去掉点号
                images.push_back(item);
            }
        }
    }
    
    // 按文件名排序
    std::sort(images.begin(), images.end(), 
              [](const MediaItem& a, const MediaItem& b) {
                  return a.name < b.name;
              });
    
    return images;
}

std::vector<MediaItem> CaseParser::scanVideoFiles(const std::string& casePath) {
    std::vector<MediaItem> videos;
    
    for (const auto& entry : fs::directory_iterator(casePath)) {
        if (entry.is_regular_file()) {
            std::string filename = entry.path().filename().string();
            std::string ext = getFileExtension(filename);
            
            // 检查是否为支持的视频格式
            if (std::find(m_videoExtensions.begin(), m_videoExtensions.end(), ext) != m_videoExtensions.end()) {
                MediaItem item;
                item.path = filename; // 相对路径
                item.name = filename;
                
                // 获取文件大小
                try {
                    uintmax_t fileSize = fs::file_size(entry.path());
                    item.size = formatFileSize(fileSize);
                } catch (...) {
                    item.size = "未知";
                }
                
                item.format = ext.substr(1); // 去掉点号
                videos.push_back(item);
            }
        }
    }
    
    // 按文件名排序
    std::sort(videos.begin(), videos.end(), 
              [](const MediaItem& a, const MediaItem& b) {
                  return a.name < b.name;
              });
    
    return videos;
}

std::vector<MediaItem> CaseParser::scanVideoFilesRecursive(const std::string& casePath, const std::string& basePath) {
    std::vector<MediaItem> videos;
    
    for (const auto& entry : fs::recursive_directory_iterator(casePath)) {
        if (entry.is_regular_file()) {
            std::string filename = entry.path().filename().string();
            std::string ext = getFileExtension(filename);
            
            // 检查是否为支持的视频格式
            if (std::find(m_videoExtensions.begin(), m_videoExtensions.end(), ext) != m_videoExtensions.end()) {
                MediaItem item;
                // 计算相对路径
                std::string relPath = fs::relative(entry.path(), fs::path(basePath)).string();
                item.path = relPath;
                item.name = filename;
                
                // 获取文件大小
                try {
                    uintmax_t fileSize = fs::file_size(entry.path());
                    item.size = formatFileSize(fileSize);
                } catch (...) {
                    item.size = "未知";
                }
                
                item.format = ext.substr(1); // 去掉点号
                videos.push_back(item);
            }
        }
    }
    
    // 按文件名排序
    std::sort(videos.begin(), videos.end(), 
              [](const MediaItem& a, const MediaItem& b) {
                  return a.name < b.name;
              });
    
    return videos;
}

std::string CaseParser::findReportFile(const std::string& casePath) {
    for (const auto& entry : fs::directory_iterator(casePath)) {
        if (entry.is_regular_file()) {
            std::string filename = entry.path().filename().string();
            std::string ext = getFileExtension(filename);
            
            // 检查是否为支持的报告格式
            if (std::find(m_reportExtensions.begin(), m_reportExtensions.end(), ext) != m_reportExtensions.end()) {
                return filename; // 返回相对路径
            }
        }
    }
    
    return ""; // 未找到报告文件
}

CaseStatistics CaseParser::calculateStatistics(const std::vector<MediaItem>& images, 
                                        const std::vector<MediaItem>& videos, 
                                        const std::string& reportFile) {
    CaseStatistics stats;
    stats.imageCount = static_cast<int>(images.size());
    stats.videoCount = static_cast<int>(videos.size());
    stats.hasReport = !reportFile.empty();
    return stats;
}

std::string CaseParser::formatFileSize(uintmax_t size) const {
    if (size == 0) return "0 B";
    
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    int unitIndex = 0;
    double fileSize = static_cast<double>(size);
    
    while (fileSize >= 1024.0 && unitIndex < 4) {
        fileSize /= 1024.0;
        unitIndex++;
    }
    
    std::stringstream ss;
    ss << std::fixed << std::setprecision(2) << fileSize << " " << units[unitIndex];
    return ss.str();
}

std::string CaseParser::getFileExtension(const std::string& filename) const {
    size_t dotPos = filename.find_last_of('.');
    if (dotPos == std::string::npos) {
        return "";
    }
    
    std::string ext = filename.substr(dotPos);
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    return ext;
}