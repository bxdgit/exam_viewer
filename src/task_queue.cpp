#include "task_queue.h"
#include <iostream>

TaskQueue::TaskQueue(size_t maxSize) 
    : m_maxSize(maxSize), m_shutdown(false) {
}

TaskQueue::~TaskQueue() {
    shutdown();
}

bool TaskQueue::pushTask(const Task& task) {
    std::unique_lock<std::mutex> lock(m_mutex);
    
    // 等待队列非满或关闭信号
    while (!m_shutdown && isFullInternal()) {
        m_notFull.wait(lock);
    }
    
    // 如果队列已关闭，返回false
    if (m_shutdown) {
        return false;
    }
    
    // 添加任务到队列
    m_tasks.push(task);
    
    // 通知消费者有新任务
    m_notEmpty.notify_one();
    
    return true;
}

bool TaskQueue::popTask(Task& task, int timeoutMs) {
    std::unique_lock<std::mutex> lock(m_mutex);
    
    // 等待队列非空或关闭信号，支持超时
    auto timeout = std::chrono::milliseconds(timeoutMs);
    while (!m_shutdown && m_tasks.empty()) {
        if (m_notEmpty.wait_for(lock, timeout) == std::cv_status::timeout) {
            return false; // 超时返回
        }
    }
    
    // 如果队列已关闭且为空，返回false
    if (m_shutdown && m_tasks.empty()) {
        return false;
    }
    
    // 获取任务
    task = m_tasks.front();
    m_tasks.pop();
    
    // 通知生产者队列非满
    m_notFull.notify_one();
    
    // 如果队列变空，通知可能在等待的线程
    if (m_tasks.empty()) {
        m_empty.notify_all();
    }
    
    return true;
}

bool TaskQueue::waitAndPop(Task& task) {
    std::unique_lock<std::mutex> lock(m_mutex);
    
    // 无限期等待，直到队列非空或关闭
    m_notEmpty.wait(lock, [this] {
        return m_shutdown || !m_tasks.empty();
    });
    
    // 如果队列已关闭且为空，返回false
    if (m_shutdown && m_tasks.empty()) {
        return false;
    }
    
    // 获取任务
    task = m_tasks.front();
    m_tasks.pop();
    
    // 通知生产者队列非满
    m_notFull.notify_one();
    
    // 如果队列变空，通知可能在等待的线程
    if (m_tasks.empty()) {
        m_empty.notify_all();
    }
    
    return true;
}

size_t TaskQueue::size() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_tasks.size();
}

bool TaskQueue::empty() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_tasks.empty();
}

bool TaskQueue::full() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return isFullInternal();
}

void TaskQueue::shutdown() {
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_shutdown = true;
    }
    
    // 唤醒所有等待的线程
    m_notEmpty.notify_all();
    m_notFull.notify_all();
    m_empty.notify_all();
}

bool TaskQueue::isShutdown() const {
    return m_shutdown.load();
}

size_t TaskQueue::getMaxSize() const {
    return m_maxSize;
}

void TaskQueue::waitForEmpty() {
    std::unique_lock<std::mutex> lock(m_mutex);
    while (!m_shutdown && !m_tasks.empty()) {
        m_empty.wait(lock);
    }
}

bool TaskQueue::isFullInternal() const {
    return m_tasks.size() >= m_maxSize;
}