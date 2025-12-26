#include "task_worker.h"
#include "viewer_generator.h"
#include <iostream>
#include <chrono>
#include <exception>

TaskWorker::TaskWorker(std::shared_ptr<TaskQueue> queue, ViewerGenerator* generator, bool useTimeout)
    : m_taskQueue(queue), m_generator(generator), m_running(false), m_stopRequested(false), m_useTimeout(useTimeout) {
}

TaskWorker::~TaskWorker() {
    stop();
}

void TaskWorker::start() {
    if (m_running.exchange(true)) {
        return; // 已经在运行
    }
    
    m_stopRequested = false;
    m_thread = std::make_unique<std::thread>(&TaskWorker::workerLoop, this);
}

void TaskWorker::stop() {
    if (!m_running.exchange(false)) {
        return; // 已经停止
    }
    
    m_stopRequested = true;
    
    // 注意：如果使用waitAndPop（不带超时），TaskManager::shutdown()会先关闭队列
    // 这会唤醒所有等待在waitAndPop()上的线程，使它们能够正常退出
    // 因此这里不需要额外的唤醒逻辑
    
    if (m_thread && m_thread->joinable()) {
        m_thread->join();
    }
    
    m_thread.reset();
}

bool TaskWorker::isRunning() const {
    return m_running.load();
}

void TaskWorker::join() {
    if (m_thread && m_thread->joinable()) {
        m_thread->join();
    }
}

void TaskWorker::setTaskHandler(TaskHandler handler) {
    // 在这里可以设置自定义任务处理器
    // 目前使用默认处理器
}

void TaskWorker::setUseTimeout(bool useTimeout) {
    m_useTimeout = useTimeout;
}

bool TaskWorker::getUseTimeout() const {
    return m_useTimeout;
}

void TaskWorker::workerLoop() {
    logTask("Worker thread started", Task(TaskType::ADD_CASE));
    
    while (!m_stopRequested.load()) {
        try {
            Task task(TaskType::ADD_CASE);
            
            // 从队列获取任务，根据配置选择带超时或不带超时的方法
            bool taskAvailable;
            if (m_useTimeout) {
                // 使用带超时的方法（默认1秒超时）
                taskAvailable = m_taskQueue->popTask(task, 1000);
            } else {
                // 使用不带超时的方法，无限期等待
                taskAvailable = m_taskQueue->waitAndPop(task);
                // 如果waitAndPop返回false，说明队列已关闭
                if (!taskAvailable) {
                    break;
                }
            }
            
            if (taskAvailable) {
                // 检查是否是关闭信号
                if (task.type == TaskType::SHUTDOWN) {
                    logTask("Received shutdown signal", task);
                    break;
                }
                
                // 处理任务
                TaskResult result = processTask(task);
                
                // 根据处理结果决定下一步操作
                switch (result) {
                    case TaskResult::SUCCESS:
                        logTask("Task completed successfully", task);
                        break;
                        
                    case TaskResult::RETRY_LATER:
                        logTask("Task failed, will retry later", task);
                        retryTask(task);
                        break;
                        
                    case TaskResult::FAILED_PERMANENTLY:
                        logTask("Task failed permanently", task);
                        break;
                }
            }
        } catch (const std::exception& e) {
            std::cerr << "Exception in worker thread: " << e.what() << std::endl;
            // 继续处理下一个任务
        }
    }
    
    logTask("Worker thread stopped", Task(TaskType::ADD_CASE));
}

TaskResult TaskWorker::processTask(const Task& task) {
    try {
        logTask("Processing task", task);
        
        // 使用默认任务处理器
        return defaultTaskHandler(task);
    } catch (const std::exception& e) {
        handleException(e, task);
        return TaskResult::FAILED_PERMANENTLY;
    } catch (...) {
        std::cerr << "Unknown exception in task processing" << std::endl;
        return TaskResult::FAILED_PERMANENTLY;
    }
}

void TaskWorker::handleException(const std::exception& e, const Task& task) {
    std::cerr << "Exception processing task: " << e.what() << std::endl;
    // 可以在这里记录异常到日志文件或监控系统
}

void TaskWorker::retryTask(const Task& task, int maxRetries) {
    // 简单的重试逻辑：延迟后将任务重新放入队列
    static int retryCount = 0;
    
    if (retryCount >= maxRetries) {
        logTask("Max retries exceeded, giving up", task);
        retryCount = 0;
        return;
    }
    
    // 增加重试计数
    retryCount++;
    
    // 延迟一段时间后重试
    std::this_thread::sleep_for(std::chrono::milliseconds(1000 * retryCount));
    
    // 将任务重新放入队列
    if (!m_taskQueue->pushTask(task)) {
        logTask("Failed to requeue task for retry", task);
    }
}

TaskResult TaskWorker::defaultTaskHandler(const Task& task) {
    if (!m_generator) {
        throw TaskException("Generator not available");
    }
    
    switch (task.type) {
        case TaskType::ADD_CASE:
        case TaskType::UPDATE_CASE:
            // 处理添加或更新病例任务
            if (!task.caseDirPath.empty()) {
                std::cout << "Processing case task: " << task.caseDirPath << std::endl;
                m_generator->updateCase(task.caseDirPath);
                return TaskResult::SUCCESS;
            }
            return TaskResult::FAILED_PERMANENTLY;
            
        case TaskType::REMOVE_CASE:
            // 处理删除病例任务
            if (!task.dateDir.empty() && !task.caseDir.empty()) {
                std::cout << "Processing remove case task: " << task.dateDir << "/" << task.caseDir << std::endl;
                // 这里可以实现删除逻辑
                return TaskResult::SUCCESS;
            }
            return TaskResult::FAILED_PERMANENTLY;
            
        case TaskType::UPDATE_DATE_NAVIGATION:
            // 处理更新日期导航任务
            if (!task.dateDir.empty()) {
                std::cout << "Processing update date navigation task: " << task.dateDir << std::endl;
                m_generator->updateDateNavigationPage(task.dateDir);
                return TaskResult::SUCCESS;
            }
            return TaskResult::FAILED_PERMANENTLY;
            
        case TaskType::UPDATE_MAIN_NAVIGATION:
            // 处理更新主页导航任务
            std::cout << "Processing update main navigation task" << std::endl;
            // 使用任务中的路径作为根目录，如果为空则使用默认的 "ExamImages"
            if (!task.caseDirPath.empty()) {
                m_generator->updateMainNavigationPage(task.caseDirPath);
            } else {
                m_generator->updateMainNavigationPage();
            }
            return TaskResult::SUCCESS;
            
        default:
            return TaskResult::FAILED_PERMANENTLY;
    }
}

void TaskWorker::logTask(const std::string& message, const Task& task) {
    std::string typeStr;
    switch (task.type) {
        case TaskType::ADD_CASE: typeStr = "ADD_CASE"; break;
        case TaskType::UPDATE_CASE: typeStr = "UPDATE_CASE"; break;
        case TaskType::REMOVE_CASE: typeStr = "REMOVE_CASE"; break;
        case TaskType::UPDATE_DATE_NAVIGATION: typeStr = "UPDATE_DATE_NAVIGATION"; break;
        case TaskType::UPDATE_MAIN_NAVIGATION: typeStr = "UPDATE_MAIN_NAVIGATION"; break;
        case TaskType::SHUTDOWN: typeStr = "SHUTDOWN"; break;
    }
    
    std::cout << "[Worker] " << message << " - Type: " << typeStr;
    if (!task.caseDirPath.empty()) {
        std::cout << ", Path: " << task.caseDirPath;
    }
    std::cout << std::endl;
}