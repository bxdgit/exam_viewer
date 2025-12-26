#pragma once

#include "task_queue.h"
#include "task_worker.h"
#include <memory>
#include <vector>
#include <string>
#include <mutex>

// 前向声明
class ViewerGenerator;

// 任务管理器类 - 管理多个工作线程和任务队列
class TaskManager {
public:
    // 单例模式
    static TaskManager& getInstance();
    
    // 初始化任务管理器
    void initialize(ViewerGenerator* generator, int workerCount = 2, size_t queueSize = 100, bool useTimeout = true);
    
    // 关闭任务管理器
    void shutdown();
    
    // 提交添加病例任务
    bool submitAddCaseTask(const std::string& caseDirPath);
    
    // 提交更新病例任务
    bool submitUpdateCaseTask(const std::string& caseDirPath);
    
    // 提交删除病例任务
    bool submitRemoveCaseTask(const std::string& dateDir, const std::string& caseDir);
    
    // 提交更新日期导航任务
    bool submitUpdateDateNavigationTask(const std::string& dateDir);
    
    // 提交更新主页导航任务
    bool submitUpdateMainNavigationTask(const std::string& rootDir = "");
    
    // 批量提交多个病例任务
    void submitMultipleCases(const std::vector<std::string>& caseDirPaths);
    
    // 完整生成模式：处理根目录下的所有病例
    void fullGenerationMode(const std::string& rootPath);
    
    // 增量添加模式：处理指定路径的病例
    void incrementalAddMode(const std::string& path);
    
    // 批量处理模式：支持多个路径并发提交
    void batchProcessMode(const std::vector<std::string>& paths);
    
    // 路径识别：判断是单个病例目录还是根目录
    enum class PathType { SINGLE_CASE, ROOT_DIRECTORY, INVALID };
    static PathType identifyPathType(const std::string& path);
    
    // 提取病例目录列表
    static std::vector<std::string> extractCaseDirectories(const std::string& rootPath);
    
    // 等待所有任务完成
    void waitForAllTasks();
    
    // 获取队列状态
    size_t getQueueSize() const;
    
    // 检查是否有空闲工作线程
    bool hasIdleWorkers() const;
    
    // 获取工作线程数量
    int getWorkerCount() const;
    
    // 获取处理统计信息
    struct ProcessingStats {
        size_t totalSubmitted;
        size_t totalProcessed;
        size_t totalFailed;
        size_t averageProcessingTimeMs;
    };
    ProcessingStats getProcessingStats() const;
    
    // 设置高并发模式参数
    void setHighConcurrencyMode(int workerCount, size_t queueSize);
    
    // 设置是否使用超时版本的pop方法
    void setUseTimeout(bool useTimeout);
    
    // 获取当前是否使用超时版本
    bool getUseTimeout() const;

private:
    TaskManager() = default;
    ~TaskManager() = default;
    
    // 禁止拷贝和赋值
    TaskManager(const TaskManager&) = delete;
    TaskManager& operator=(const TaskManager&) = delete;
    
    std::shared_ptr<TaskQueue> m_taskQueue;
    std::vector<std::unique_ptr<TaskWorker>> m_workers;
    ViewerGenerator* m_generator;
    bool m_initialized;
    mutable std::mutex m_mutex;
    bool m_useTimeout;  // 是否使用带超时的pop方法
    
    // 统计信息
    size_t m_totalSubmitted;
    size_t m_totalProcessed;
    size_t m_totalFailed;
    mutable std::mutex m_statsMutex;
    
    // 初始化检查
    void checkInitialized() const;
    
    // 内部提交任务方法
    bool submitTask(const Task& task);
};