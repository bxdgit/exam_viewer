#include <iostream>
#include <string>
#include <memory>
#include <filesystem>
#include <algorithm>
#include <unistd.h>
#include <thread>
#include <chrono>
#include <vector>
#include <set>
#include "viewer_generator.h"
#include "task_manager.h"

// 函数声明
void processConcurrentCases(const std::vector<std::string>& casePaths, ViewerGenerator* generator);

int main(int argc, char* argv[]) {
    std::cout << "内窥镜检查病例预览器生成程序 - C++版本" << std::endl;
    std::cout << "=======================================" << std::endl;
    std::cout << "特点:" << std::endl;
    std::cout << "- 模块化解析器设计，支持多种文件格式" << std::endl;
    std::cout << "- 分层结构：主页 → 日期导航 → 病例导航 → 病例详情" << std::endl;
    std::cout << "- HTML、CSS、JS代码分离，便于维护" << std::endl;
    std::cout << "- 每个病例独立页面，便于分享" << std::endl;
    std::cout << "- 支持本地文件访问" << std::endl;
    std::cout << "- 支持增量更新单个病例" << std::endl;
    std::cout << "=======================================" << std::endl;

    // 创建生成器实例
    auto generator = std::make_unique<ViewerGenerator>();

    if (argc > 1) {
        // 命令行模式：第一个参数是病例根目录或病例目录
        std::string path = argv[1];
        
        // 检查路径是否存在
        if (!std::filesystem::exists(path)) {
            std::cerr << "错误: 路径不存在: " << path << std::endl;
            return 1;
        }
        
        // 判断是根目录还是单个病例目录
        // 单个病例目录的格式应该是: /root/date/case
        // 根目录格式应该是: /root 或 /root/date
        size_t lastSlash = path.find_last_of('/');
        if (lastSlash != std::string::npos) {
            std::string lastDir = path.substr(lastSlash + 1);
            
            // 如果最后一层路径是8位数字，可能是日期目录，作为根目录处理
            if (lastDir.length() == 8 && std::all_of(lastDir.begin(), lastDir.end(), ::isdigit)) {
                std::cout << "生成完整预览器: " << path << std::endl;
                generator->generateViewer(path);
                return 0;
            }
            
            // 检查是否是单个病例目录（需要至少3层路径）
            size_t prevSlash = path.find_last_of('/', lastSlash - 1);
            if (prevSlash != std::string::npos) {
                std::string middleDir = path.substr(prevSlash + 1, lastSlash - prevSlash - 1);
                
                // 如果中间层路径是8位数字，格式为: /root/date/case
                if (middleDir.length() == 8 && std::all_of(middleDir.begin(), middleDir.end(), ::isdigit)) {
                    std::cout << "添加单个病例: " << path << std::endl;
                    generator->addSingleCase(path);
                    return 0;
                }
            }
        }
        
        // 否则作为根目录处理
        std::cout << "生成完整预览器: " << path << std::endl;
        generator->generateViewer(path);
        return 0;
    }

    // 交互模式
    while (true) {
        std::cout << "\n请选择操作模式:" << std::endl;
        std::cout << "1. 完整生成（遍历所有病例）" << std::endl;
        std::cout << "2. 增量添加（单个病例）" << std::endl;
        std::cout << "3. 并发处理（批量病例目录，生产者-消费者模式）" << std::endl;
        std::cout << "4. 退出" << std::endl;
        std::cout << "请输入选择 (1, 2, 3 或 4): ";
        
        std::string choice;
        std::getline(std::cin, choice);
        
        // 检查输入流是否正常
        if (std::cin.eof() || std::cin.fail()) {
            std::cout << "\n检测到输入流结束，程序退出。" << std::endl;
            break;
        }
        
        if (choice == "1") {
            // 完整生成模式（使用原有的非并发逻辑）
            std::string examRootDir;
            std::cout << "请输入病例根目录路径: ";
            std::getline(std::cin, examRootDir);
            
            if (examRootDir.empty()) {
                std::cout << "错误: 路径不能为空" << std::endl;
                continue;
            }
            
            // 使用原有的完整生成逻辑
            generator->generateViewer(examRootDir);
        }
        else if (choice == "2") {
            // 增量添加模式（使用原有的非并发逻辑）
            std::string caseDirPath;
            std::cout << "请输入病例目录路径: ";
            std::getline(std::cin, caseDirPath);
            
            if (caseDirPath.empty()) {
                std::cout << "错误: 路径不能为空" << std::endl;
                continue;
            }
            
            // 使用原有的单病例添加逻辑
            generator->addSingleCase(caseDirPath);
        }
        else if (choice == "3") {
            // 并发处理模式（生产者-消费者模式）
            std::cout << "\n并发处理模式 - 生产者-消费者模型" << std::endl;
            std::cout << "适合处理1秒内传入的大量病例目录" << std::endl;
            std::cout << "输入病例目录路径（每行一个），空行结束输入：" << std::endl;
            
            std::vector<std::string> casePaths;
            std::string path;
            
            while (true) {
                std::getline(std::cin, path);
                
                if (path.empty()) {
                    break;
                }
                
                if (std::filesystem::exists(path)) {
                    casePaths.push_back(path);
                    std::cout << "已添加: " << path << std::endl;
                } else {
                    std::cout << "路径不存在，跳过: " << path << std::endl;
                }
            }
            
            if (casePaths.empty()) {
                std::cout << "错误: 没有输入有效路径" << std::endl;
                continue;
            }
            
            // 使用并发处理
            processConcurrentCases(casePaths, generator.get());
        }
        else if (choice == "4") {
            break;
        }
        else {
            std::cout << "请输入有效选择: 1, 2, 3 或 4" << std::endl;
            // 如果输入无效，且不是从终端获取输入（例如来自管道），则退出
            if (!isatty(STDIN_FILENO)) {
                std::cout << "检测到非交互模式，程序退出。" << std::endl;
                break;
            }
        }
    }
    
    return 0;
}

// 并发处理函数 - 简单的生产者-消费者模型
void processConcurrentCases(const std::vector<std::string>& casePaths, ViewerGenerator* generator) {
    std::cout << "\n=== 开始并发处理 ===" << std::endl;
    std::cout << "待处理病例数量: " << casePaths.size() << std::endl;
    
    try {
        // 收集所有涉及的日期目录
        std::set<std::string> dateDirs;
        std::string rootDir;
        
        for (const auto& casePath : casePaths) {
            std::filesystem::path p(casePath);
            if (p.has_parent_path()) {
                std::string dateDir = p.parent_path().string();
                dateDirs.insert(dateDir);
                
                if (rootDir.empty()) {
                    rootDir = p.parent_path().parent_path().string();
                }
            }
        }
        
        std::cout << "涉及日期目录数量: " << dateDirs.size() << std::endl;
        std::cout << "根目录: " << rootDir << std::endl;
        
        // 初始化任务管理器
        auto& taskManager = TaskManager::getInstance();
        
        // 配置参数：4个工作线程，队列容量50（支持1秒内快速传入大量病例）
        taskManager.initialize(generator, 4, 50);
        
        auto startTime = std::chrono::steady_clock::now();
        
        // 生产者：将所有病例目录快速放入队列
        std::cout << "生产者开始提交任务到队列..." << std::endl;
        for (const auto& path : casePaths) {
            taskManager.submitAddCaseTask(path);
        }
        std::cout << "生产者完成，所有任务已加入队列" << std::endl;
        
        // 消费者：任务管理器中的工作线程自动处理队列中的任务
        std::cout << "消费者开始处理任务..." << std::endl;
        
        // 等待所有任务完成
        taskManager.waitForAllTasks();
        
        // 后处理：更新所有涉及的日期导航页面
        std::cout << "更新日期导航页面..." << std::endl;
        for (const auto& dateDir : dateDirs) {
            std::string dateDirName = std::filesystem::path(dateDir).filename().string();
            taskManager.submitUpdateDateNavigationTask(dateDir);
        }
        
        // 等待日期导航更新完成
        taskManager.waitForAllTasks();
        
        // 更新主导航页面
        std::cout << "更新主导航页面..." << std::endl;
        taskManager.submitUpdateMainNavigationTask(rootDir);
        taskManager.waitForAllTasks();
        
        auto endTime = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
        
        std::cout << "=== 并发处理完成 ===" << std::endl;
        std::cout << "总耗时: " << duration.count() << " ms" << std::endl;
        
        // 关闭任务管理器
        taskManager.shutdown();
        
    } catch (const std::exception& e) {
        std::cerr << "并发处理发生错误: " << e.what() << std::endl;
        
        // 确保任务管理器被正确关闭
        try {
            TaskManager::getInstance().shutdown();
        } catch (...) {
            // 忽略关闭时的异常
        }
    }
}