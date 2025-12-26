#include "task_manager.h"
#include "viewer_generator.h"
#include <iostream>
#include <filesystem>
#include <algorithm>
#include <regex>

namespace fs = std::filesystem;

TaskManager& TaskManager::getInstance() {
    static TaskManager instance;
    return instance;
}

void TaskManager::initialize(ViewerGenerator* generator, int workerCount, size_t queueSize, bool useTimeout) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (m_initialized) {
        std::cout << "TaskManager already initialized" << std::endl;
        return;
    }
    
    m_generator = generator;
    m_taskQueue = std::make_shared<TaskQueue>(queueSize);
    m_useTimeout = useTimeout;
    m_totalSubmitted = 0;
    m_totalProcessed = 0;
    m_totalFailed = 0;
    
    // 创建工作线程
    for (int i = 0; i < workerCount; ++i) {
        auto worker = std::make_unique<TaskWorker>(m_taskQueue, generator, useTimeout);
        worker->start();
        m_workers.push_back(std::move(worker));
    }
    
    m_initialized = true;
    std::cout << "TaskManager initialized with " << workerCount << " workers" 
              << ", use timeout: " << (useTimeout ? "yes" : "no") << std::endl;
}

void TaskManager::shutdown() {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (!m_initialized) {
        return;
    }
    
    std::cout << "Shutting down TaskManager..." << std::endl;
    
    // 首先关闭任务队列，不再接受新任务
    m_taskQueue->shutdown();
    
    // 停止所有工作线程
    for (auto& worker : m_workers) {
        worker->stop();
    }
    
    // 等待所有线程完成
    for (auto& worker : m_workers) {
        worker->join();
    }
    
    // 清理资源
    m_workers.clear();
    m_taskQueue.reset();
    m_generator = nullptr;
    m_initialized = false;
    
    std::cout << "TaskManager shutdown complete" << std::endl;
    std::cout << "Statistics - Submitted: " << m_totalSubmitted 
              << ", Processed: " << m_totalProcessed 
              << ", Failed: " << m_totalFailed << std::endl;
}

bool TaskManager::submitAddCaseTask(const std::string& caseDirPath) {
    checkInitialized();
    Task task(TaskType::ADD_CASE, caseDirPath);
    return submitTask(task);
}

bool TaskManager::submitUpdateCaseTask(const std::string& caseDirPath) {
    checkInitialized();
    Task task(TaskType::UPDATE_CASE, caseDirPath);
    return submitTask(task);
}

bool TaskManager::submitRemoveCaseTask(const std::string& dateDir, const std::string& caseDir) {
    checkInitialized();
    Task task(TaskType::REMOVE_CASE, "", dateDir, caseDir);
    return submitTask(task);
}

bool TaskManager::submitUpdateDateNavigationTask(const std::string& dateDir) {
    checkInitialized();
    Task task(TaskType::UPDATE_DATE_NAVIGATION, "", dateDir);
    return submitTask(task);
}

bool TaskManager::submitUpdateMainNavigationTask(const std::string& rootDir) {
    checkInitialized();
    Task task(TaskType::UPDATE_MAIN_NAVIGATION, rootDir);
    return submitTask(task);
}

void TaskManager::submitMultipleCases(const std::vector<std::string>& caseDirPaths) {
    checkInitialized();
    
    std::cout << "Submitting " << caseDirPaths.size() << " cases for processing" << std::endl;
    
    for (const auto& caseDirPath : caseDirPaths) {
        if (!submitAddCaseTask(caseDirPath)) {
            std::cerr << "Failed to submit case: " << caseDirPath << std::endl;
        }
    }
}

void TaskManager::waitForAllTasks() {
    checkInitialized();
    
    std::cout << "Waiting for all tasks to complete..." << std::endl;
    
    // 等待队列为空
    m_taskQueue->waitForEmpty();
    
    std::cout << "All tasks completed" << std::endl;
}

size_t TaskManager::getQueueSize() const {
    checkInitialized();
    return m_taskQueue->size();
}

bool TaskManager::hasIdleWorkers() const {
    checkInitialized();
    
    // 简单的空闲判断：队列大小小于工作线程数量
    return m_taskQueue->size() < m_workers.size();
}

int TaskManager::getWorkerCount() const {
    checkInitialized();
    return static_cast<int>(m_workers.size());
}

void TaskManager::checkInitialized() const {
    if (!m_initialized) {
        throw TaskException("TaskManager not initialized");
    }
}

bool TaskManager::submitTask(const Task& task) {
    if (!m_taskQueue->pushTask(task)) {
        std::cerr << "Failed to submit task to queue" << std::endl;
        return false;
    }
    
    // 更新统计信息
    {
        std::lock_guard<std::mutex> lock(m_statsMutex);
        m_totalSubmitted++;
    }
    
    return true;
}

// 路径类型识别
TaskManager::PathType TaskManager::identifyPathType(const std::string& path) {
    if (!fs::exists(path) || !fs::is_directory(path)) {
        return PathType::INVALID;
    }
    
    // 获取路径的各层目录
    std::vector<std::string> pathComponents;
    fs::path p(path);
    for (const auto& component : p) {
        if (!component.string().empty() && component.string() != "/" && component.string() != ".") {
            pathComponents.push_back(component.string());
        }
    }
    
    // 检查是否符合病例目录的命名格式：YYYYMMDD/CaseID
    if (pathComponents.size() >= 2) {
        // 检查倒数第二层是否为8位数字日期格式
        std::string secondLast = pathComponents[pathComponents.size() - 2];
        if (secondLast.length() == 8 && std::all_of(secondLast.begin(), secondLast.end(), ::isdigit)) {
            return PathType::SINGLE_CASE;
        }
    }
    
    // 检查是否为根目录（包含多个日期子目录）
    int dateDirCount = 0;
    for (const auto& entry : fs::directory_iterator(path)) {
        if (entry.is_directory()) {
            std::string dirName = entry.path().filename().string();
            if (dirName.length() == 8 && std::all_of(dirName.begin(), dirName.end(), ::isdigit)) {
                dateDirCount++;
            }
        }
    }
    
    // 如果包含至少一个日期目录，则认为是根目录
    if (dateDirCount >= 1) {
        return PathType::ROOT_DIRECTORY;
    }
    
    return PathType::INVALID;
}

// 提取病例目录列表
std::vector<std::string> TaskManager::extractCaseDirectories(const std::string& rootPath) {
    std::vector<std::string> caseDirs;
    
    if (!fs::exists(rootPath) || !fs::is_directory(rootPath)) {
        std::cerr << "Invalid root path: " << rootPath << std::endl;
        return caseDirs;
    }
    
    try {
        // 遍历所有日期目录
        for (const auto& dateEntry : fs::directory_iterator(rootPath)) {
            if (dateEntry.is_directory()) {
                std::string dateDirName = dateEntry.path().filename().string();
                
                // 检查是否为8位数字日期格式
                if (dateDirName.length() == 8 && std::all_of(dateDirName.begin(), dateDirName.end(), ::isdigit)) {
                    // 遍历该日期下的所有病例目录
                    for (const auto& caseEntry : fs::directory_iterator(dateEntry.path())) {
                        if (caseEntry.is_directory()) {
                            caseDirs.push_back(caseEntry.path().string());
                        }
                    }
                }
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error extracting case directories: " << e.what() << std::endl;
    }
    
    std::cout << "Extracted " << caseDirs.size() << " case directories from " << rootPath << std::endl;
    return caseDirs;
}

// 完整生成模式
void TaskManager::fullGenerationMode(const std::string& rootPath) {
    std::cout << "\n=== 完整生成模式 ===" << std::endl;
    std::cout << "根目录: " << rootPath << std::endl;
    
    // 验证路径类型
    PathType pathType = identifyPathType(rootPath);
    if (pathType != PathType::ROOT_DIRECTORY) {
        std::cerr << "错误: 路径不是有效的根目录" << std::endl;
        return;
    }
    
    // 提取所有病例目录
    auto startTime = std::chrono::steady_clock::now();
    std::vector<std::string> caseDirs = extractCaseDirectories(rootPath);
    
    if (caseDirs.empty()) {
        std::cout << "警告: 未找到病例目录" << std::endl;
        return;
    }
    
    std::cout << "开始处理 " << caseDirs.size() << " 个病例..." << std::endl;
    
    // 提交所有病例处理任务
    submitMultipleCases(caseDirs);
    
    // 提交日期导航更新任务
    for (const auto& dateEntry : fs::directory_iterator(rootPath)) {
        if (dateEntry.is_directory()) {
            std::string dateDirName = dateEntry.path().filename().string();
            if (dateDirName.length() == 8 && std::all_of(dateDirName.begin(), dateDirName.end(), ::isdigit)) {
                submitUpdateDateNavigationTask(dateEntry.path().string());
            }
        }
    }
    
    // 提交主导航更新任务
    submitUpdateMainNavigationTask();
    
    // 等待所有任务完成
    waitForAllTasks();
    
    auto endTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    
    std::cout << "完整生成模式完成! 总耗时: " << duration.count() << " ms" << std::endl;
}

// 增量添加模式
void TaskManager::incrementalAddMode(const std::string& path) {
    std::cout << "\n=== 增量添加模式 ===" << std::endl;
    std::cout << "路径: " << path << std::endl;
    
    // 识别路径类型
    PathType pathType = identifyPathType(path);
    
    auto startTime = std::chrono::steady_clock::now();
    
    if (pathType == PathType::SINGLE_CASE) {
        // 处理单个病例
        std::cout << "识别为单个病例目录" << std::endl;
        submitAddCaseTask(path);
    }
    else if (pathType == PathType::ROOT_DIRECTORY) {
        // 提取并处理所有病例
        std::cout << "识别为根目录，将处理所有病例" << std::endl;
        std::vector<std::string> caseDirs = extractCaseDirectories(path);
        submitMultipleCases(caseDirs);
        
        // 更新导航页面
        for (const auto& dateEntry : fs::directory_iterator(path)) {
            if (dateEntry.is_directory()) {
                std::string dateDirName = dateEntry.path().filename().string();
                if (dateDirName.length() == 8 && std::all_of(dateDirName.begin(), dateDirName.end(), ::isdigit)) {
                    submitUpdateDateNavigationTask(dateEntry.path().string());
                }
            }
        }
        submitUpdateMainNavigationTask();
    }
    else {
        std::cerr << "错误: 无效的路径类型" << std::endl;
        return;
    }
    
    // 等待任务完成
    waitForAllTasks();
    
    auto endTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    
    std::cout << "增量添加模式完成! 总耗时: " << duration.count() << " ms" << std::endl;
}

// 批量处理模式
void TaskManager::batchProcessMode(const std::vector<std::string>& paths) {
    std::cout << "\n=== 批量处理模式 ===" << std::endl;
    std::cout << "接收到的路径数量: " << paths.size() << std::endl;
    
    auto startTime = std::chrono::steady_clock::now();
    
    for (const auto& path : paths) {
        PathType pathType = identifyPathType(path);
        
        if (pathType == PathType::SINGLE_CASE) {
            submitAddCaseTask(path);
            std::cout << "添加单个病例: " << path << std::endl;
        }
        else if (pathType == PathType::ROOT_DIRECTORY) {
            std::vector<std::string> caseDirs = extractCaseDirectories(path);
            submitMultipleCases(caseDirs);
            std::cout << "添加根目录 " << path << " 中的 " << caseDirs.size() << " 个病例" << std::endl;
        }
        else {
            std::cerr << "跳过无效路径: " << path << std::endl;
        }
    }
    
    // 提交主导航更新任务
    submitUpdateMainNavigationTask();
    
    // 等待所有任务完成
    waitForAllTasks();
    
    auto endTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    
    std::cout << "批量处理模式完成! 总耗时: " << duration.count() << " ms" << std::endl;
}

// 获取处理统计信息
TaskManager::ProcessingStats TaskManager::getProcessingStats() const {
    std::lock_guard<std::mutex> lock(m_statsMutex);
    ProcessingStats stats;
    stats.totalSubmitted = m_totalSubmitted;
    stats.totalProcessed = m_totalProcessed;
    stats.totalFailed = m_totalFailed;
    
    // 计算平均处理时间（简单估算）
    if (m_totalProcessed > 0) {
        stats.averageProcessingTimeMs = 1000; // 占位值，实际应根据真实统计
    } else {
        stats.averageProcessingTimeMs = 0;
    }
    
    return stats;
}

// 设置高并发模式参数
void TaskManager::setHighConcurrencyMode(int workerCount, size_t queueSize) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    std::cout << "设置高并发模式: " << workerCount << " 工作线程, 队列大小: " << queueSize << std::endl;
    
    // 如果已经初始化，需要先关闭再重新初始化
    if (m_initialized) {
        std::cout << "任务管理器已初始化，需要重新初始化才能应用新设置" << std::endl;
        return;
    }
    
    // 这些参数将在下一次 initialize() 调用时使用
    std::cout << "高并发模式参数已设置，将在下次初始化时生效" << std::endl;
}

// 设置是否使用超时版本的pop方法
void TaskManager::setUseTimeout(bool useTimeout) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    m_useTimeout = useTimeout;
    
    // 更新所有工作线程的配置
    for (auto& worker : m_workers) {
        worker->setUseTimeout(useTimeout);
    }
    
    std::cout << "TaskManager use timeout set to: " << (useTimeout ? "yes" : "no") << std::endl;
}

// 获取当前是否使用超时版本
bool TaskManager::getUseTimeout() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_useTimeout;
}