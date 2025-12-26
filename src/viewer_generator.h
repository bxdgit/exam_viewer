#pragma once

#include <string>
#include <map>
#include <vector>
#include <memory>
#include "types.h"

// 类型别名
using CasesInfoList = std::vector<CaseInfo>;
using DatesInfoMap = std::map<std::string, CasesInfoList>;

class CaseParser;
class TemplateEngine;

class ViewerGenerator {
public:
    ViewerGenerator();
    ~ViewerGenerator();

    // 生成完整的病例预览器
    void generateViewer(const std::string& examRootDir);
    
    // 添加单个病例
    void addSingleCase(const std::string& caseDirPath);
    
    // 任务管理器接口 - 用于并发处理
    void updateCase(const std::string& caseDirPath);
    void updateDateNavigationPage(const std::string& dateDir);
    void updateMainNavigationPage(const std::string& outputDir = "ExamImages");

private:
    std::unique_ptr<CaseParser> m_parser;
    std::unique_ptr<TemplateEngine> m_templateEngine;
    std::string m_projectRoot;
    
    // 扫描病例目录结构
    DatesInfoMap scanCaseDirectories(const std::string& examRootDir);
    
    // 验证日期目录格式
    bool isValidDateDirectory(const std::string& dateDir) const;
    
    // 格式化日期显示
    std::string formatDate(const std::string& dateStr) const;
    
    // 生成主页（日期导航）
    void generateMainPage(const std::string& outputDir, const DatesInfoMap& datesInfo);
    
    // 生成日期导航页面
    void generateDateNavigation(const std::string& outputDir, 
                               const std::string& dateDir, 
                               const CasesInfoList& casesInfo);
    
    // 生成病例详情页面
    void generateCaseDetailPage(const std::string& outputDir, 
                                const std::string& dateDir, 
                                const CaseInfo& caseInfo);
    
    // 更新日期导航页面
    void updateDateNavigation(const std::string& outputDir, const std::string& dateDir);
    
    // 更新主页
    void updateMainPage(const std::string& outputDir);
    
    // 复制静态文件
    void copyStaticFiles(const std::string& outputDir);
    
    // 打印生成结果摘要
    void printGenerationSummary(const std::string& examRootDir, 
                               const DatesInfoMap& datesInfo, 
                               int totalCases);
    
    // 解析路径
    bool parsePath(const std::string& fullPath, 
                  std::string& caseDir, 
                  std::string& dateDir, 
                  std::string& rootDir) const;
};