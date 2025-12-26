#pragma once

#include <string>
#include <vector>
#include <map>
#include "types.h"
#include "patient_record.h"

class CaseParser {
public:
    CaseParser();
    ~CaseParser();
    
    // 解析病例信息
    CaseInfo parseCase(const std::string& caseDir, 
                      const std::string& dateDir, 
                      const std::string& casePath);
    
    // 获取支持的文件格式
    std::map<std::string, std::vector<std::string>> getSupportedFormats() const;

private:
    // 解析患者信息文件
    PatientInfo parsePatientInfo(const std::string& casePath);
    
    // 生成患者信息文件
    bool generatePatientInfoFile(const std::string& casePath);
    
    // 扫描图片文件
    std::vector<MediaItem> scanImageFiles(const std::string& casePath);
    
    // 递归扫描图片文件
    std::vector<MediaItem> scanImageFilesRecursive(const std::string& casePath, const std::string& basePath);
    
    // 扫描视频文件
    std::vector<MediaItem> scanVideoFiles(const std::string& casePath);
    
    // 递归扫描视频文件
    std::vector<MediaItem> scanVideoFilesRecursive(const std::string& casePath, const std::string& basePath);
    
    // 查找报告文件
    std::string findReportFile(const std::string& casePath);
    
    // 计算统计信息
    CaseStatistics calculateStatistics(const std::vector<MediaItem>& images, 
                                      const std::vector<MediaItem>& videos, 
                                      const std::string& reportFile);
    
    // 格式化文件大小
    std::string formatFileSize(uintmax_t size) const;
    
    // 获取文件扩展名
    std::string getFileExtension(const std::string& filename) const;
    
    // 支持的图片格式
    std::vector<std::string> m_imageExtensions = {".jpg", ".jpeg", ".png", ".bmp", ".gif", ".webp"};
    
    // 支持的视频格式
    std::vector<std::string> m_videoExtensions = {".mp4", ".avi", ".mov", ".wmv", ".flv", ".webm", ".mkv"};
    
    // 支持的报告格式
    std::vector<std::string> m_reportExtensions = {".pdf", ".doc", ".docx", ".txt", ".html", ".htm"};
};