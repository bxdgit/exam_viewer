#pragma once

#include <queue>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <chrono>
#include <string>
#include <functional>
#include <exception>

// 任务类型枚举
enum class TaskType {
    ADD_CASE,
    UPDATE_CASE,
    REMOVE_CASE,
    UPDATE_DATE_NAVIGATION,
    UPDATE_MAIN_NAVIGATION,
    SHUTDOWN
};

// 任务结构体
struct Task {
    TaskType type;
    std::string caseDirPath;
    std::string dateDir;
    std::string caseDir;
    
    Task(TaskType t, const std::string& path = "", const std::string& date = "", const std::string& caseName = "")
        : type(t), caseDirPath(path), dateDir(date), caseDir(caseName) {}
};

// 线程安全的任务队列类
class TaskQueue {
public:
    TaskQueue(size_t maxSize = 100);
    ~TaskQueue();
    
    // 添加任务到队列（生产者接口）
    bool pushTask(const Task& task);
    
    // 从队列获取任务（消费者接口）
    bool popTask(Task& task, int timeoutMs = 1000);
    
    // 从队列获取任务（消费者接口，不带超时，无限期等待）
    bool waitAndPop(Task& task);
    
    // 获取队列大小
    size_t size() const;
    
    // 检查队列是否为空
    bool empty() const;
    
    // 检查队列是否已满
    bool full() const;
    
    // 关闭队列，唤醒所有等待的线程
    void shutdown();
    
    // 检查队列是否已关闭
    bool isShutdown() const;
    
    // 获取队列的最大容量
    size_t getMaxSize() const;
    
    // 等待队列为空
    void waitForEmpty();

private:
    mutable std::mutex m_mutex;
    std::condition_variable m_notEmpty;
    std::condition_variable m_notFull;
    std::condition_variable m_empty;
    
    std::queue<Task> m_tasks;
    size_t m_maxSize;
    std::atomic<bool> m_shutdown;
    
    // 私有辅助方法
    bool isFullInternal() const;
};

// 任务处理结果
enum class TaskResult {
    SUCCESS,
    RETRY_LATER,
    FAILED_PERMANENTLY
};

// 异常类
class TaskException : public std::exception {
public:
    TaskException(const std::string& message) : m_message(message) {}
    virtual const char* what() const noexcept override {
        return m_message.c_str();
    }

private:
    std::string m_message;
};