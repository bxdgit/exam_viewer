#include "case_parser.h"
#include "utils.h"
#include "patient_record.h"
#include <fstream>
#include <filesystem>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <iostream>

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
    info.equipment = "VET-6028R"; // 默认设备，根据实际病例目录名更新
    
    // 首先尝试读取新的pr.bin格式
    PatientRecord record;
    if (PatientRecord::fileExists(casePath)) {
        if (record.readFromFile(casePath)) {
            // 成功读取二进制文件，转换为PatientInfo结构
            info.name = record.getPatientName();
            info.gender = record.getPatientSex();
            info.age = std::to_string(record.getExamAge());
            
            // 解析exam_date，格式为YYYYMMDDHHMMSS
            std::string dateStr = record.getExamDate();
            if (dateStr.length() >= 8) {
                info.examDate = dateStr.substr(0, 4) + "-" + dateStr.substr(4, 2) + "-" + dateStr.substr(6, 2);
                if (dateStr.length() >= 14) {
                    info.examTime = dateStr.substr(8, 2) + ":" + dateStr.substr(10, 2) + ":" + dateStr.substr(12, 2);
                }
            }
            
            // 使用procedureStep_desc作为医生信息（如果没有其他来源）
            std::string procedureDesc = record.getProcedureDesc();
            if (!procedureDesc.empty()) {
                info.doctor = procedureDesc;
            }
            
            // 从病例目录名中提取设备信息
            fs::path caseDirPath(casePath);
            std::string caseDirName = caseDirPath.filename().string();
            size_t equipmentPos = caseDirName.find("VET-");
            if (equipmentPos != std::string::npos) {
                size_t nextUnderscore = caseDirName.find('_', equipmentPos);
                if (nextUnderscore != std::string::npos) {
                    info.equipment = caseDirName.substr(equipmentPos, nextUnderscore - equipmentPos);
                } else {
                    info.equipment = caseDirName.substr(equipmentPos);
                }
            }
            
            return info; // 成功读取二进制文件，直接返回
        } else {
            std::cout << "警告: 无法读取pr.bin文件" << std::endl;
        }
    }
    
    // 如果没有pr.bin文件，尝试查找旧的patient_info.json文件
    std::string infoFileName = casePath + "/patient_info.json";
    
    // 如果不存在，尝试生成一个
    if (!fs::exists(infoFileName)) {
        if (generatePatientInfoFile(casePath)) {
            std::cout << "已生成患者信息文件: " << infoFileName << std::endl;
        } else {
            std::cout << "警告: 无法生成患者信息文件" << std::endl;
        }
    }
    
    // 检查是否还存在
    if (!fs::exists(infoFileName)) {
        // 如果仍然没有找到，尝试查找其他可能的信息文件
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

std::vector<MediaItem> CaseParser::scanImageFilesRecursive(const std::string& casePath, const std::string& /*basePath*/) {
    std::vector<MediaItem> images;
    
    // 新的目录结构：图片文件放在特定格式的目录中（jpg, png, bmp）
    std::vector<std::string> imageDirs = {"jpg", "png", "bmp"};
    
    for (const auto& dirName : imageDirs) {
        std::string imageDirPath = casePath + "/" + dirName;
        
        // 检查目录是否存在
        if (fs::exists(imageDirPath) && fs::is_directory(imageDirPath)) {
            // 扫描目录中的所有图片文件
            for (const auto& entry : fs::directory_iterator(imageDirPath)) {
                if (entry.is_regular_file()) {
                    std::string filename = entry.path().filename().string();
                    std::string ext = getFileExtension(filename);
                    
                    // 检查是否为支持的图片格式
                    if (std::find(m_imageExtensions.begin(), m_imageExtensions.end(), ext) != m_imageExtensions.end()) {
                        MediaItem item;
                        // 计算相对路径
                        std::string relPath = dirName + "/" + filename;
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

std::vector<MediaItem> CaseParser::scanVideoFilesRecursive(const std::string& casePath, const std::string& /*basePath*/) {
    std::vector<MediaItem> videos;
    
    // 新的目录结构：视频文件放在video目录中
    std::string videoDirPath = casePath + "/video";
    
    // 检查目录是否存在
    if (fs::exists(videoDirPath) && fs::is_directory(videoDirPath)) {
        // 扫描目录中的所有视频文件
        for (const auto& entry : fs::directory_iterator(videoDirPath)) {
            if (entry.is_regular_file()) {
                std::string filename = entry.path().filename().string();
                std::string ext = getFileExtension(filename);
                
                // 检查是否为支持的视频格式
                if (std::find(m_videoExtensions.begin(), m_videoExtensions.end(), ext) != m_videoExtensions.end()) {
                    MediaItem item;
                    // 计算相对路径
                    std::string relPath = "video/" + filename;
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

bool CaseParser::generatePatientInfoFile(const std::string& casePath) {
    // 解析病例目录名，提取信息
    fs::path caseDirPath(casePath);
    std::string caseDirName = caseDirPath.filename().string();
    std::string dateDirPath = caseDirPath.parent_path().string();
    std::string dateDirName = caseDirPath.parent_path().filename().string();
    
    // 解析病例目录名
    std::string time, patientId, equipment, caseIndex;
    size_t pos1 = caseDirName.find('_');
    if (pos1 != std::string::npos) {
        time = caseDirName.substr(0, pos1);
        
        size_t pos2 = caseDirName.find('_', pos1 + 1);
        if (pos2 != std::string::npos) {
            patientId = caseDirName.substr(pos1 + 1, pos2 - pos1 - 1);
            
            size_t pos3 = caseDirName.find('_', pos2 + 1);
            if (pos3 != std::string::npos) {
                equipment = caseDirName.substr(pos2 + 1, pos3 - pos2 - 1);
                caseIndex = caseDirName.substr(pos3 + 1);
            }
        }
    }
    
    // 格式化日期
    std::string formattedDate = dateDirName;
    if (dateDirName.length() == 8) {
        formattedDate = dateDirName.substr(0, 4) + "-" + dateDirName.substr(4, 2) + "-" + dateDirName.substr(6, 2);
    }
    
    // 格式化时间
    std::string formattedTime;
    if (time.length() == 6) {
        formattedTime = time.substr(0, 2) + ":" + time.substr(2, 2) + ":" + time.substr(4, 2);
    }
    
    // 创建 JSON 内容
    std::string jsonContent = "{\n";
    jsonContent += "  \"病例编号\": \"" + caseDirName + "\",\n";
    jsonContent += "  \"检查日期\": \"" + formattedDate + "\",\n";
    jsonContent += "  \"检查时间\": \"" + formattedTime + "\",\n";
    jsonContent += "  \"患者姓名\": \"测试患者\",\n";
    jsonContent += "  \"性别\": \"未知\",\n";
    jsonContent += "  \"年龄\": \"未知\",\n";
    jsonContent += "  \"检查医生\": \"未知\",\n";
    jsonContent += "  \"检查设备\": \"" + equipment + "\"\n";
    jsonContent += "}\n";
    
    // 写入文件
    std::string filePath = casePath + "/patient_info.json";
    std::ofstream file(filePath);
    if (file.is_open()) {
        file << jsonContent;
        file.close();
        return true;
    }
    
    return false;
}