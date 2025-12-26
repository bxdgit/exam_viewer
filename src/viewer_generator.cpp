#include "viewer_generator.h"
#include "case_parser.h"
#include "template_engine.h"
#include "utils.h"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <algorithm>
#include <iomanip>

namespace fs = std::filesystem;

ViewerGenerator::ViewerGenerator() {
    m_parser = std::make_unique<CaseParser>();
    m_templateEngine = std::make_unique<TemplateEngine>();
    
    // 获取项目根目录
    std::string currentPath = fs::current_path().string();
    
    // 如果当前在build目录，则使用父目录
    if (currentPath.find("/build") != std::string::npos) {
        m_projectRoot = fs::path(currentPath).parent_path().string();
    } else {
        // 否则使用当前目录
        m_projectRoot = currentPath;
    }
    
    std::cout << "项目根目录: " << m_projectRoot << std::endl;
}

ViewerGenerator::~ViewerGenerator() = default;

void ViewerGenerator::generateViewer(const std::string& examRootDir) {
    std::cout << "正在扫描病例目录..." << std::endl;
    
    // 扫描目录结构
    DatesInfoMap datesInfo = scanCaseDirectories(examRootDir);
    int totalCases = 0;
    for (const auto& [dateDir, casesInfo] : datesInfo) {
        totalCases += casesInfo.size();
    }
    
    std::cout << "找到 " << datesInfo.size() << " 个日期，" << totalCases << " 个病例" << std::endl;
    
    if (datesInfo.empty()) {
        std::cout << "警告: 未找到病例数据" << std::endl;
        return;
    }
    
    // 生成主页面（日期导航）
    generateMainPage(examRootDir, datesInfo);
    std::cout << "已生成主页面 index.html" << std::endl;
    
    // 为每个日期生成导航页面和病例详情页面
    for (const auto& [dateDir, casesInfo] : datesInfo) {
        generateDateNavigation(examRootDir, dateDir, casesInfo);
        std::cout << "已生成 " << dateDir << " 导航页面" << std::endl;
        
        // 为每个病例生成详情页面
        for (const auto& caseInfo : casesInfo) {
            generateCaseDetailPage(examRootDir, dateDir, caseInfo);
            std::cout << "已生成病例 " << caseInfo.id << " 详情页面" << std::endl;
        }
    }
    
    // 复制静态文件
    copyStaticFiles(examRootDir);
    std::cout << "已复制 styles.css 和 viewer_layered.js" << std::endl;
    
    // 显示生成结果
    printGenerationSummary(examRootDir, datesInfo, totalCases);
}

void ViewerGenerator::addSingleCase(const std::string& caseDirPath) {
    if (!fs::exists(caseDirPath)) {
        std::cout << "错误: 病例目录不存在: " << caseDirPath << std::endl;
        return;
    }
    
    // 解析路径获取根目录、日期目录和病例目录
    std::string caseDir, dateDir, examRootDir;
    if (!parsePath(caseDirPath, caseDir, dateDir, examRootDir)) {
        std::cout << "错误: 无法解析病例路径: " << caseDirPath << std::endl;
        return;
    }
    
    std::cout << "正在添加病例: " << dateDir << "/" << caseDir << std::endl;
    
    // 验证日期目录格式
    if (!isValidDateDirectory(dateDir)) {
        std::cout << "错误: 无效的日期目录格式: " << dateDir << std::endl;
        return;
    }
    
    // 解析病例信息
    CaseInfo caseInfo = m_parser->parseCase(caseDir, dateDir, caseDirPath);
    if (caseInfo.id.empty()) {
        std::cout << "错误: 无法解析病例信息: " << caseDirPath << std::endl;
        return;
    }
    
    std::cout << "已解析病例信息: " << caseInfo.title << std::endl;
    std::cout << "已解析病例id:" << caseInfo.id << std::endl;
    
    // 生成病例详情页面
    generateCaseDetailPage(examRootDir, dateDir, caseInfo);
    std::cout << "已生成病例详情页面: " << dateDir << "/" << caseDir << "/index.html" << std::endl;
    
    // 更新日期导航页面
    updateDateNavigation(examRootDir, dateDir);
    std::cout << "已更新日期导航页面: " << dateDir << "/index.html" << std::endl;
    
    // 更新主页
    updateMainPage(examRootDir);
    std::cout << "已更新主页: index.html" << std::endl;
    
    // 复制静态文件（如果不存在）
    copyStaticFiles(examRootDir);
    
    std::cout << "病例 " << caseDir << " 添加完成！" << std::endl;
}

DatesInfoMap ViewerGenerator::scanCaseDirectories(const std::string& examRootDir) {
    DatesInfoMap datesInfo;
    
    // 遍历根目录下的日期文件夹
    for (const auto& entry : fs::directory_iterator(examRootDir)) {
        if (entry.is_directory()) {
            std::string dateDir = entry.path().filename().string();
            
            // 检查是否为有效的日期目录
            if (isValidDateDirectory(dateDir)) {
                CasesInfoList casesInfo;
                
                // 遍历日期目录下的病例文件夹
                for (const auto& caseEntry : fs::directory_iterator(entry.path())) {
                    if (caseEntry.is_directory()) {
                        std::string caseDir = caseEntry.path().filename().string();
                        std::string casePath = caseEntry.path().string();
                        
                        // 使用解析器解析病例信息
                        CaseInfo caseInfo = m_parser->parseCase(caseDir, dateDir, casePath);
                        
                        if (!caseInfo.id.empty()) {
                            casesInfo.push_back(caseInfo);
                            std::cout << "已处理病例: " << dateDir << "/" << caseDir << std::endl;
                        }
                    }
                }
                
                if (!casesInfo.empty()) {
                    datesInfo[dateDir] = casesInfo;
                }
            }
        }
    }
    
    return datesInfo;
}

bool ViewerGenerator::isValidDateDirectory(const std::string& dateDir) const {
    // 支持8位数字格式 (YYYYMMDD)
    if (dateDir.length() == 8 && std::all_of(dateDir.begin(), dateDir.end(), ::isdigit)) {
        return true;
    }
    
    // 其他日期格式检查可以在这里添加
    
    return false;
}

std::string ViewerGenerator::formatDate(const std::string& dateStr) const {
    // 支持8位数字格式
    if (dateStr.length() == 8 && std::all_of(dateStr.begin(), dateStr.end(), ::isdigit)) {
        return dateStr.substr(0, 4) + "-" + dateStr.substr(4, 2) + "-" + dateStr.substr(6, 2);
    }
    
    // 其他格式处理可以在这里添加
    
    return dateStr;
}

void ViewerGenerator::generateMainPage(const std::string& outputDir, const DatesInfoMap& datesInfo) {
    std::string templatePath = m_projectRoot + "/templates/main_template.html";
    std::string htmlTemplate = Utils::readFile(templatePath);
    
    if (htmlTemplate.empty()) {
        std::cout << "错误: 无法读取模板文件: " << templatePath << std::endl;
        return;
    }
    
    // 生成日期项目
    std::string dateItems;
    for (const auto& [dateDir, casesInfo] : datesInfo) {
        std::string formattedDate = formatDate(dateDir);
        int caseCount = casesInfo.size();
        
        // 计算统计信息
        int totalImages = 0;
        int totalVideos = 0;
        for (const auto& caseInfo : casesInfo) {
            totalImages += caseInfo.statistics.imageCount;
            totalVideos += caseInfo.statistics.videoCount;
        }
        
        dateItems += "<a href=\"" + dateDir + "/index.html\" class=\"date-item\">\n";
        dateItems += "    <h3>" + formattedDate + "</h3>\n";
        dateItems += "    <p>" + std::to_string(caseCount) + " 个病例</p>\n";
        dateItems += "    <div class=\"date-stats\">\n";
        dateItems += "        <span>📷 " + std::to_string(totalImages) + " 张图片</span>\n";
        dateItems += "        <span>🎥 " + std::to_string(totalVideos) + " 个视频</span>\n";
        dateItems += "    </div>\n";
        dateItems += "</a>\n";
    }
    
    // 替换模板中的占位符
    std::string htmlContent = Utils::replaceString(htmlTemplate, "{{DATE_ITEMS}}", dateItems);
    
    std::string outputPath = outputDir + "/index.html";
    Utils::writeFile(outputPath, htmlContent);
}

void ViewerGenerator::generateDateNavigation(const std::string& outputDir, 
                                            const std::string& dateDir, 
                                            const CasesInfoList& casesInfo) {
    std::string templatePath = m_projectRoot + "/templates/navigation_template.html";
    std::string htmlTemplate = Utils::readFile(templatePath);
    
    if (htmlTemplate.empty()) {
        std::cout << "错误: 无法读取模板文件: " << templatePath << std::endl;
        return;
    }
    
    // 格式化日期
    std::string formattedDate = formatDate(dateDir);
    
    // 生成病例项目
    std::string caseItems;
    for (const auto& caseInfo : casesInfo) {
        std::string patientName = caseInfo.patientInfo.name.empty() ? "未知" : caseInfo.patientInfo.name;
        std::string patientGender = caseInfo.patientInfo.gender.empty() ? "未知" : caseInfo.patientInfo.gender;
        std::string patientAge = caseInfo.patientInfo.age.empty() ? "未知" : caseInfo.patientInfo.age;
        
        int imageCount = caseInfo.statistics.imageCount;
        int videoCount = caseInfo.statistics.videoCount;
        bool hasReport = caseInfo.statistics.hasReport;
        
        caseItems += "<a href=\"" + caseInfo.id + "/index.html\" class=\"case-card\">\n";
        caseItems += "    <h3>" + caseInfo.title + "</h3>\n";
        caseItems += "    <div class=\"patient-summary\">\n";
        caseItems += "        " + patientName + " | " + patientGender + " | " + patientAge + "\n";
        caseItems += "    </div>\n";
        caseItems += "    <div class=\"case-stats\">\n";
        caseItems += "        <span>📷 " + std::to_string(imageCount) + " 张图片</span>\n";
        caseItems += "        <span>🎥 " + std::to_string(videoCount) + " 个视频</span>\n";
        
        if (hasReport) { 
            caseItems += "        <span>📋 报告</span>\n";
        }
        
        caseItems += "    </div>\n";
        caseItems += "</a>\n";
    }
    
    // 替换模板中的占位符
    std::string htmlContent = Utils::replaceString(htmlTemplate, "{{DATE}}", formattedDate);
    htmlContent = Utils::replaceString(htmlContent, "{{CASE_ITEMS}}", caseItems);
    
    // 确保日期目录存在
    std::string datePath = outputDir + "/" + dateDir;
    fs::create_directories(datePath);
    
    std::string outputPath = datePath + "/index.html";
    Utils::writeFile(outputPath, htmlContent);
}

void ViewerGenerator::generateCaseDetailPage(const std::string& outputDir, 
                                            const std::string& dateDir, 
                                            const CaseInfo& caseInfo) {
    std::string templatePath = m_projectRoot + "/templates/case_template.html";
    std::string htmlTemplate = Utils::readFile(templatePath);
    
    if (htmlTemplate.empty()) {
        std::cout << "错误: 无法读取模板文件: " << templatePath << std::endl;
        return;
    }
    
    // 生成图片部分
    std::string imagesSection = m_templateEngine->generateImagesSection(caseInfo.images);
    
    // 生成视频部分
    std::string videosSection = m_templateEngine->generateVideosSection(caseInfo.videos, 
                                                                        outputDir + "/" + dateDir + "/" + caseInfo.id);
    
    // 生成报告部分
    std::string reportSection = m_templateEngine->generateReportSection(caseInfo.reportFile);
    
    // 替换模板中的占位符
    std::string htmlContent = Utils::replaceString(htmlTemplate, "{{CASE_TITLE}}", caseInfo.title);
    htmlContent = Utils::replaceString(htmlContent, "{{PATIENT_NAME}}", 
                                      caseInfo.patientInfo.name.empty() ? "未知" : caseInfo.patientInfo.name);
    htmlContent = Utils::replaceString(htmlContent, "{{PATIENT_GENDER}}", 
                                      caseInfo.patientInfo.gender.empty() ? "未知" : caseInfo.patientInfo.gender);
    htmlContent = Utils::replaceString(htmlContent, "{{PATIENT_AGE}}", 
                                      caseInfo.patientInfo.age.empty() ? "未知" : caseInfo.patientInfo.age);
    htmlContent = Utils::replaceString(htmlContent, "{{EXAM_DATE}}", 
                                      caseInfo.patientInfo.examDate.empty() ? caseInfo.date : caseInfo.patientInfo.examDate);
    htmlContent = Utils::replaceString(htmlContent, "{{EXAM_TIME}}", 
                                      caseInfo.patientInfo.examTime.empty() ? "未知" : caseInfo.patientInfo.examTime);
    htmlContent = Utils::replaceString(htmlContent, "{{EXAM_DOCTOR}}", 
                                      caseInfo.patientInfo.doctor.empty() ? "未知" : caseInfo.patientInfo.doctor);
    htmlContent = Utils::replaceString(htmlContent, "{{EXAM_EQUIPMENT}}", 
                                      caseInfo.patientInfo.equipment.empty() ? "VET-2812R" : caseInfo.patientInfo.equipment);
    htmlContent = Utils::replaceString(htmlContent, "{{IMAGES_SECTION}}", imagesSection);
    htmlContent = Utils::replaceString(htmlContent, "{{VIDEOS_SECTION}}", videosSection);
    htmlContent = Utils::replaceString(htmlContent, "{{REPORT_SECTION}}", reportSection);
    
    // 确保病例目录存在
    std::string casePath = outputDir + "/" + dateDir + "/" + caseInfo.id;
    fs::create_directories(casePath);
    
    std::string outputPath = casePath + "/index.html";
    Utils::writeFile(outputPath, htmlContent);
    
    // 已禁用视频封面生成功能
}

void ViewerGenerator::updateDateNavigation(const std::string& outputDir, const std::string& dateDir) {
    // 扫描该日期目录下的所有病例
    std::string datePath = outputDir + "/" + dateDir;
    if (!fs::exists(datePath)) {
        std::cout << "警告: 日期目录不存在: " << datePath << std::endl;
        return;
    }
    
    CasesInfoList casesInfo;
    for (const auto& entry : fs::directory_iterator(datePath)) {
        if (entry.is_directory()) {
            std::string caseDir = entry.path().filename().string();
            std::string casePath = entry.path().string();
            
            CaseInfo caseInfo = m_parser->parseCase(caseDir, dateDir, casePath);
            if (!caseInfo.id.empty()) {
                casesInfo.push_back(caseInfo);
            }
        }
    }

    for(const auto& caseInfo : casesInfo){
        std::cout << "case id:" << caseInfo.id << std::endl;
    }
    
    if (casesInfo.empty()) {
        std::cout << "警告: 日期目录 " << dateDir << " 中没有找到有效病例" << std::endl;
        return;
    }
    
    // 生成导航页面
    generateDateNavigation(outputDir, dateDir, casesInfo);
}

void ViewerGenerator::updateMainPage(const std::string& outputDir) {
    // 扫描所有日期目录
    DatesInfoMap datesInfo;
    for (const auto& entry : fs::directory_iterator(outputDir)) {
        if (entry.is_directory()) {
            std::string dateDir = entry.path().filename().string();
            if (isValidDateDirectory(dateDir)) {
                // 检查是否有病例
                CasesInfoList casesInfo;
                for (const auto& caseEntry : fs::directory_iterator(entry.path())) {
                    if (caseEntry.is_directory()) {
                        std::string caseDir = caseEntry.path().filename().string();
                        std::string casePath = caseEntry.path().string();
                        
                        CaseInfo caseInfo = m_parser->parseCase(caseDir, dateDir, casePath);
                        if (!caseInfo.id.empty()) {
                            casesInfo.push_back(caseInfo);
                        }
                    }
                }
                
                if (!casesInfo.empty()) {
                    datesInfo[dateDir] = casesInfo;
                }
            }
        }
    }
    
    if (!datesInfo.empty()) {
        generateMainPage(outputDir, datesInfo);
    }
}

void ViewerGenerator::copyStaticFiles(const std::string& outputDir) {
    std::vector<std::pair<std::string, std::string>> staticFiles = {
        {"static/styles.css", "styles.css"},
        {"static/viewer_layered.js", "viewer_layered.js"}
    };
    
    for (const auto& [sourceFile, destFile] : staticFiles) {
        std::string sourcePath = m_projectRoot + "/" + sourceFile;
        std::string destPath = outputDir + "/" + destFile;
        
        // 如果目标文件不存在，则复制
        if (!fs::exists(destPath) && fs::exists(sourcePath)) {
            fs::copy_file(sourcePath, destPath);
        }
    }
}

void ViewerGenerator::printGenerationSummary(const std::string& examRootDir, 
                                           const DatesInfoMap& datesInfo, 
                                           int totalCases) {
    std::cout << "\n分层病例预览器已生成到: " << examRootDir << std::endl;
    std::cout << "==================================================" << std::endl;
    std::cout << "生成摘要:" << std::endl;
    std::cout << "  日期数量: " << datesInfo.size() << std::endl;
    std::cout << "  病例总数: " << totalCases << std::endl;
    
    // 统计文件数量
    int totalImages = 0;
    int totalVideos = 0;
    for (const auto& [dateDir, casesInfo] : datesInfo) {
        for (const auto& caseInfo : casesInfo) {
            totalImages += caseInfo.statistics.imageCount;
            totalVideos += caseInfo.statistics.videoCount;
        }
    }
    
    std::cout << "  图片总数: " << totalImages << std::endl;
    std::cout << "  视频总数: " << totalVideos << std::endl;
    
    std::cout << "\n使用方法:" << std::endl;
    std::cout << "1. 打开根目录的 index.html 查看日期导航" << std::endl;
    std::cout << "2. 进入具体日期目录查看病例列表" << std::endl;
    std::cout << "3. 进入具体病例目录查看病例详情" << std::endl;
    
    // 显示支持的格式
    auto supportedFormats = m_parser->getSupportedFormats();
    std::cout << "\n支持的文件格式:" << std::endl;
    for (const auto& [category, extensions] : supportedFormats) {
        std::cout << "  " << category << ": ";
        for (size_t i = 0; i < extensions.size(); ++i) {
            if (i > 0) std::cout << ", ";
            std::cout << extensions[i];
        }
        std::cout << std::endl;
    }
}

bool ViewerGenerator::parsePath(const std::string& fullPath, 
                              std::string& caseDir, 
                              std::string& dateDir, 
                              std::string& rootDir) const {
    fs::path path(fullPath);
    
    // 确保路径足够长，包含根目录/日期目录/病例目录
    if (!path.has_filename() || !path.has_parent_path()) {
        return false;
    }
    
    caseDir = path.filename().string();
    path = path.parent_path();
    
    if (!path.has_filename()) {
        return false;
    }
    
    dateDir = path.filename().string();
    path = path.parent_path();
    
    if (!path.has_filename()) {
        return false;
    }
    
    rootDir = path.string();
    
    return !caseDir.empty() && !dateDir.empty() && !rootDir.empty();
}

void ViewerGenerator::updateCase(const std::string& caseDirPath) {
    std::cout << "更新病例: " << caseDirPath << std::endl;
    
    try {
        // 解析路径
        std::string caseDir, dateDir, rootDir;
        if (!parsePath(caseDirPath, caseDir, dateDir, rootDir)) {
            std::cerr << "错误: 无法解析路径: " << caseDirPath << std::endl;
            return;
        }
        
        // 解析病例信息
        CaseInfo caseInfo = m_parser->parseCase(caseDir, dateDir, caseDirPath);
        
        // 生成病例详情页面
        generateCaseDetailPage(rootDir, dateDir, caseInfo);
        
        std::cout << "病例更新成功: " << caseDirPath << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "更新病例失败: " << caseDirPath << " - " << e.what() << std::endl;
        throw; // 重新抛出异常以便任务管理器处理
    }
}

void ViewerGenerator::updateDateNavigationPage(const std::string& dateDir) {
    std::cout << "更新日期导航页面: " << dateDir << std::endl;
    
    try {
        // 解析路径
        std::string dateName = fs::path(dateDir).filename().string();
        std::string rootDir = fs::path(dateDir).parent_path().string();
        
        // 扫描该日期的所有病例
        CasesInfoList casesInfo;
        for (const auto& caseEntry : fs::directory_iterator(dateDir)) {
            if (caseEntry.is_directory()) {
                try {
                    std::string caseName = caseEntry.path().filename().string();
                    CaseInfo caseInfo = m_parser->parseCase(caseName, dateName, caseEntry.path().string());
                    casesInfo.push_back(caseInfo);
                } catch (const std::exception& e) {
                    std::cerr << "跳过无法解析的病例: " << caseEntry.path().string() 
                              << " - " << e.what() << std::endl;
                }
            }
        }
        
        // 生成日期导航页面
        generateDateNavigation(rootDir, dateName, casesInfo);
        
        std::cout << "日期导航页面更新成功: " << dateDir << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "更新日期导航页面失败: " << dateDir << " - " << e.what() << std::endl;
        throw; // 重新抛出异常以便任务管理器处理
    }
}

void ViewerGenerator::updateMainNavigationPage(const std::string& outputDir) {
    std::cout << "更新主导航页面" << std::endl;
    
    try {
        // 扫描根目录结构
        DatesInfoMap datesInfo;
        
        if (fs::exists(outputDir)) {
            for (const auto& dateEntry : fs::directory_iterator(outputDir)) {
                if (dateEntry.is_directory() && isValidDateDirectory(dateEntry.path().filename().string())) {
                    std::string dateDir = dateEntry.path().filename().string();
                    CasesInfoList casesInfo;
                    
                    // 扫描该日期的所有病例
                    for (const auto& caseEntry : fs::directory_iterator(dateEntry.path())) {
                        if (caseEntry.is_directory()) {
                            try {
                                std::string caseName = caseEntry.path().filename().string();
                                CaseInfo caseInfo = m_parser->parseCase(caseName, dateDir, caseEntry.path().string());
                                casesInfo.push_back(caseInfo);
                            } catch (const std::exception& e) {
                                std::cerr << "跳过无法解析的病例: " << caseEntry.path().string() 
                                          << " - " << e.what() << std::endl;
                            }
                        }
                    }
                    
                    datesInfo[dateDir] = casesInfo;
                }
            }
        }
        
        // 生成主页面
        generateMainPage(outputDir, datesInfo);
        
        // 复制静态文件（如果不存在）
        copyStaticFiles(outputDir);
        std::cout << "已复制静态文件" << std::endl;
        
        std::cout << "主导航页面更新成功" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "更新主导航页面失败: " << e.what() << std::endl;
        throw; // 重新抛出异常以便任务管理器处理
    }
}