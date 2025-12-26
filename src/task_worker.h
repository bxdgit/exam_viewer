#pragma once

#include "task_queue.h"
#include <thread>
#include <memory>
#include <atomic>
#include <vector>
#include <functional>

// 前向声明
class ViewerGenerator;

// 任务工作线程类
class TaskWorker {
public:
    // 任务处理函数类型
    using TaskHandler = std::function<TaskResult(const Task&)>;
    
    TaskWorker(std::shared_ptr<TaskQueue> queue, ViewerGenerator* generator, bool useTimeout = true);
    ~TaskWorker();
    
    // 启动工作线程
    void start();
    
    // 停止工作线程
    void stop();
    
    // 检查线程是否正在运行
    bool isRunning() const;
    
    // 等待线程完成
    void join();
    
    // 设置任务处理器
    void setTaskHandler(TaskHandler handler);
    
    // 设置是否使用超时版本（true: 使用popTask带超时, false: 使用waitAndPop无限期等待）
    void setUseTimeout(bool useTimeout);
    
    // 检查是否使用超时版本
    bool getUseTimeout() const;

private:
    std::shared_ptr<TaskQueue> m_taskQueue;
    ViewerGenerator* m_generator;
    std::unique_ptr<std::thread> m_thread;
    std::atomic<bool> m_running;
    std::atomic<bool> m_stopRequested;
    bool m_useTimeout;  // 是否使用带超时的pop方法
    
    // 线程主函数
    void workerLoop();
    
    // 处理单个任务
    TaskResult processTask(const Task& task);
    
    // 异常处理
    void handleException(const std::exception& e, const Task& task);
    
    // 重试逻辑
    void retryTask(const Task& task, int maxRetries = 3);
    
    // 默认任务处理器
    TaskResult defaultTaskHandler(const Task& task);
    
    // 日志记录
    void logTask(const std::string& message, const Task& task);
};