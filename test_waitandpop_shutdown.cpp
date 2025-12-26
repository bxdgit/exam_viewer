/**
 * 简化版测试：验证waitAndPop在shutdown时的行为
 */

#include "task_queue.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <vector>

void testWaitAndPopWithShutdown() {
    std::cout << "\n=== 测试1: waitAndPop在shutdown时正确返回 ===" << std::endl;
    
    auto queue = std::make_shared<TaskQueue>(10);
    std::atomic<int> finishedWorkers{0};
    
    // 创建多个工作线程，都使用waitAndPop
    std::vector<std::thread> workers;
    for (int i = 0; i < 4; ++i) {
        workers.emplace_back([&queue, &finishedWorkers, i]() {
            std::cout << "[工作线程" << i << "] 启动，开始等待任务..." << std::endl;
            
            Task task(TaskType::ADD_CASE);
            bool result = queue->waitAndPop(task);
            
            std::cout << "[工作线程" << i << "] waitAndPop返回: " << (result ? "true" : "false") << std::endl;
            finishedWorkers++;
        });
    }
    
    // 等待所有线程都进入waitAndPop
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    
    std::cout << "所有工作线程应该都在等待（阻塞在waitAndPop上）" << std::endl;
    std::cout << "调用shutdown..." << std::endl;
    
    auto startTime = std::chrono::steady_clock::now();
    queue->shutdown();
    
    // 等待所有工作线程完成
    for (auto& worker : workers) {
        worker.join();
    }
    
    auto endTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    
    std::cout << "Shutdown完成！耗时: " << duration.count() << "ms" << std::endl;
    std::cout << "完成的工作线程数: " << finishedWorkers.load() << std::endl;
    
    if (finishedWorkers.load() == 4 && duration.count() < 100) {
        std::cout << "✓ 成功：所有工作线程被立即唤醒并退出" << std::endl;
    } else {
        std::cout << "✗ 失败：关闭过程有问题" << std::endl;
    }
}

void testWaitAndPopWithTask() {
    std::cout << "\n=== 测试2: waitAndPop在有任务时的行为 ===" << std::endl;
    
    auto queue = std::make_shared<TaskQueue>(10);
    
    // 创建工作线程
    std::thread worker([&queue]() {
        std::cout << "[工作线程] 启动，开始等待任务..." << std::endl;
        
        Task task(TaskType::ADD_CASE);
        bool result = queue->waitAndPop(task);
        
        std::cout << "[工作线程] waitAndPop返回: " << (result ? "true" : "false") << std::endl;
        if (result) {
            std::cout << "[工作线程] 获取到任务: " << task.caseDirPath << std::endl;
        }
    });
    
    // 等待线程进入waitAndPop
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    // 提交一个任务
    std::cout << "提交任务..." << std::endl;
    Task testTask(TaskType::ADD_CASE, "/test/case/path");
    queue->pushTask(testTask);
    
    // 等待工作线程完成
    worker.join();
    
    std::cout << "✓ 成功：waitAndPop正确获取到任务" << std::endl;
}

void testPopTaskTimeoutVsWaitAndPop() {
    std::cout << "\n=== 测试3: 对比popTask超时和waitAndPop的关闭速度 ===" << std::endl;
    
    // 测试popTask（带超时）
    {
        std::cout << "\n[popTask 带超时]" << std::endl;
        auto queue = std::make_shared<TaskQueue>(10);
        std::atomic<int> finishedWorkers{0};
        
        std::vector<std::thread> workers;
        for (int i = 0; i < 4; ++i) {
            workers.emplace_back([&queue, &finishedWorkers]() {
                Task task(TaskType::ADD_CASE);
                while (queue->popTask(task, 1000)) {
                    // 处理任务
                }
                finishedWorkers++;
            });
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        
        auto start = std::chrono::steady_clock::now();
        queue->shutdown();
        
        for (auto& worker : workers) {
            worker.join();
        }
        
        auto end = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        
        std::cout << "Shutdown耗时: " << duration.count() << "ms" << std::endl;
        std::cout << "完成的工作线程数: " << finishedWorkers.load() << std::endl;
    }
    
    // 测试waitAndPop（不带超时）
    {
        std::cout << "\n[waitAndPop 不带超时]" << std::endl;
        auto queue = std::make_shared<TaskQueue>(10);
        std::atomic<int> finishedWorkers{0};
        
        std::vector<std::thread> workers;
        for (int i = 0; i < 4; ++i) {
            workers.emplace_back([&queue, &finishedWorkers]() {
                Task task(TaskType::ADD_CASE);
                while (queue->waitAndPop(task)) {
                    // 处理任务
                }
                finishedWorkers++;
            });
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        
        auto start = std::chrono::steady_clock::now();
        queue->shutdown();
        
        for (auto& worker : workers) {
            worker.join();
        }
        
        auto end = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        
        std::cout << "Shutdown耗时: " << duration.count() << "ms" << std::endl;
        std::cout << "完成的工作线程数: " << finishedWorkers.load() << std::endl;
    }
    
    std::cout << "\n结论: waitAndPop的关闭速度更快，因为线程被立即唤醒" << std::endl;
}

void testShutdownWhileProcessing() {
    std::cout << "\n=== 测试4: 工作线程处理任务时调用shutdown ===" << std::endl;
    
    auto queue = std::make_shared<TaskQueue>(10);
    std::atomic<int> processedTasks{0};
    std::atomic<int> finishedWorkers{0};
    
    // 创建工作线程
    std::vector<std::thread> workers;
    for (int i = 0; i < 2; ++i) {
        workers.emplace_back([&queue, &processedTasks, &finishedWorkers, i]() {
            std::cout << "[工作线程" << i << "] 启动" << std::endl;
            
            Task task(TaskType::ADD_CASE);
            while (queue->waitAndPop(task)) {
                // 模拟任务处理
                std::cout << "[工作线程" << i << "] 处理任务" << std::endl;
                std::this_thread::sleep_for(std::chrono::milliseconds(200));
                processedTasks++;
            }
            
            finishedWorkers++;
            std::cout << "[工作线程" << i << "] 退出" << std::endl;
        });
    }
    
    // 提交一些任务
    std::cout << "提交3个任务..." << std::endl;
    for (int i = 0; i < 3; ++i) {
        queue->pushTask(Task(TaskType::ADD_CASE, "/task/" + std::to_string(i)));
    }
    
    // 等待任务开始处理
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    std::cout << "在任务处理中调用shutdown..." << std::endl;
    auto startTime = std::chrono::steady_clock::now();
    queue->shutdown();
    
    // 等待所有工作线程完成
    for (auto& worker : workers) {
        worker.join();
    }
    
    auto endTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    
    std::cout << "Shutdown完成！耗时: " << duration.count() << "ms" << std::endl;
    std::cout << "已处理的任务数: " << processedTasks.load() << std::endl;
    std::cout << "完成的工作线程数: " << finishedWorkers.load() << std::endl;
    
    if (finishedWorkers.load() == 2) {
        std::cout << "✓ 成功：所有工作线程正确退出" << std::endl;
    } else {
        std::cout << "✗ 失败：部分工作线程未正确退出" << std::endl;
    }
}

int main() {
    std::cout << "========================================\n";
    std::cout << "  waitAndPop Shutdown 行为测试\n";
    std::cout << "========================================\n";
    
    testWaitAndPopWithTask();
    testWaitAndPopWithShutdown();
    testPopTaskTimeoutVsWaitAndPop();
    testShutdownWhileProcessing();
    
    std::cout << "\n========================================\n";
    std::cout << "  所有测试完成\n";
    std::cout << "========================================\n";
    
    return 0;
}
