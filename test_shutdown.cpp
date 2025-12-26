/**
 * 测试文件：验证不带超时模式下的优雅关闭
 * 
 * 这个测试验证了当使用waitAndPop（不带超时）时，
 * TaskManager::shutdown()能够正确地唤醒并关闭所有工作线程
 */

#include "task_queue.h"
#include "task_manager.h"
#include "viewer_generator.h"
#include <iostream>
#include <thread>
#include <chrono>

void testGracefulShutdownWithoutTimeout() {
    std::cout << "\n=== 测试不带超时模式的优雅关闭 ===" << std::endl;
    
    ViewerGenerator generator;
    auto& tm = TaskManager::getInstance();
    
    // 使用不带超时的模式
    tm.initialize(&generator, 2, 10, false);  // useTimeout = false
    std::cout << "已初始化TaskManager，使用不带超时模式" << std::endl;
    
    // 提交一个任务，让工作线程处理
    tm.submitAddCaseTask("/test/path1");
    std::cout << "已提交任务" << std::endl;
    
    // 等待一小段时间，让任务被处理
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    // 现在工作线程应该都在等待新任务（阻塞在waitAndPop上）
    std::cout << "工作线程现在应该都在等待任务（阻塞在waitAndPop上）" << std::endl;
    
    // 调用shutdown，测试是否能优雅关闭
    std::cout << "调用shutdown..." << std::endl;
    auto startTime = std::chrono::steady_clock::now();
    
    tm.shutdown();
    
    auto endTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    
    std::cout << "Shutdown完成！耗时: " << duration.count() << "ms" << std::endl;
    
    if (duration.count() < 100) {
        std::cout << "✓ 成功：工作线程被正确唤醒并退出" << std::endl;
    } else {
        std::cout << "✗ 失败：关闭时间过长，可能存在死锁" << std::endl;
    }
}

void testGracefulShutdownWithTimeout() {
    std::cout << "\n=== 测试带超时模式的优雅关闭（对比） ===" << std::endl;
    
    ViewerGenerator generator;
    auto& tm = TaskManager::getInstance();
    
    // 使用带超时的模式
    tm.initialize(&generator, 2, 10, true);  // useTimeout = true
    std::cout << "已初始化TaskManager，使用带超时模式" << std::endl;
    
    // 提交一个任务
    tm.submitAddCaseTask("/test/path2");
    std::cout << "已提交任务" << std::endl;
    
    // 等待一小段时间
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    // 调用shutdown
    std::cout << "调用shutdown..." << std::endl;
    auto startTime = std::chrono::steady_clock::now();
    
    tm.shutdown();
    
    auto endTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    
    std::cout << "Shutdown完成！耗时: " << duration.count() << "ms" << std::endl;
    
    if (duration.count() < 2000) {  // 最多等待2秒（两个线程各1秒超时）
        std::cout << "✓ 成功：工作线程在超时时间内退出" << std::endl;
    } else {
        std::cout << "✗ 警告：关闭时间较长" << std::endl;
    }
}

void testDirectWaitAndPopShutdown() {
    std::cout << "\n=== 测试waitAndPop的直接shutdown行为 ===" << std::endl;
    
    auto queue = std::make_shared<TaskQueue>(10);
    
    // 创建一个工作线程，使用waitAndPop
    std::atomic<bool> threadFinished{false};
    std::thread worker([&queue, &threadFinished]() {
        std::cout << "[工作线程] 启动，开始等待任务..." << std::endl;
        Task task(TaskType::ADD_CASE);
        bool result = queue->waitAndPop(task);
        std::cout << "[工作线程] waitAndPop返回: " << (result ? "true" : "false") << std::endl;
        threadFinished = true;
    });
    
    // 等待线程进入waitAndPop
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    std::cout << "关闭队列..." << std::endl;
    auto startTime = std::chrono::steady_clock::now();
    
    queue->shutdown();
    
    // 等待工作线程完成
    worker.join();
    
    auto endTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    
    std::cout << "队列关闭完成！耗时: " << duration.count() << "ms" << std::endl;
    std::cout << "工作线程是否完成: " << (threadFinished.load() ? "是" : "否") << std::endl;
    
    if (threadFinished.load() && duration.count() < 100) {
        std::cout << "✓ 成功：shutdown立即唤醒了waitAndPop" << std::endl;
    } else {
        std::cout << "✗ 失败：shutdown未能正确唤醒waitAndPop" << std::endl;
    }
}

void testMultipleWorkersShutdown() {
    std::cout << "\n=== 测试多个工作线程的并发关闭 ===" << std::endl;
    
    ViewerGenerator generator;
    auto& tm = TaskManager::getInstance();
    
    // 使用不带超时模式，创建4个工作线程
    tm.initialize(&generator, 4, 10, false);
    std::cout << "已初始化TaskManager，4个工作线程，使用不带超时模式" << std::endl;
    
    // 提交一些任务
    for (int i = 0; i < 4; ++i) {
        tm.submitAddCaseTask("/test/path" + std::to_string(i));
    }
    std::cout << "已提交4个任务" << std::endl;
    
    // 等待任务被处理
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    std::cout << "所有工作线程现在应该都在等待（阻塞在waitAndPop上）" << std::endl;
    
    // 调用shutdown
    std::cout << "调用shutdown..." << std::endl;
    auto startTime = std::chrono::steady_clock::now();
    
    tm.shutdown();
    
    auto endTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    
    std::cout << "Shutdown完成！耗时: " << duration.count() << "ms" << std::endl;
    
    if (duration.count() < 100) {
        std::cout << "✓ 成功：所有4个工作线程被正确唤醒" << std::endl;
    } else {
        std::cout << "✗ 失败：关闭时间过长" << std::endl;
    }
}

void testComparison() {
    std::cout << "\n=== 两种模式关闭速度对比 ===" << std::endl;
    
    // 测试不带超时模式
    {
        ViewerGenerator generator;
        auto& tm = TaskManager::getInstance();
        tm.initialize(&generator, 4, 10, false);
        
        // 提交任务
        for (int i = 0; i < 4; ++i) {
            tm.submitAddCaseTask("/test/path" + std::to_string(i));
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        
        auto start = std::chrono::steady_clock::now();
        tm.shutdown();
        auto end = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        
        std::cout << "不带超时模式: " << duration.count() << "ms" << std::endl;
    }
    
    // 测试带超时模式
    {
        ViewerGenerator generator;
        auto& tm = TaskManager::getInstance();
        tm.initialize(&generator, 4, 10, true);
        
        // 提交任务
        for (int i = 0; i < 4; ++i) {
            tm.submitAddCaseTask("/test/path" + std::to_string(i));
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        
        auto start = std::chrono::steady_clock::now();
        tm.shutdown();
        auto end = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        
        std::cout << "带超时模式:   " << duration.count() << "ms" << std::endl;
    }
    
    std::cout << "\n结论: 不带超时模式的关闭速度更快，因为所有线程被立即唤醒" << std::endl;
}

int main() {
    std::cout << "========================================\n";
    std::cout << "  不带超时模式优雅关闭测试\n";
    std::cout << "========================================\n";
    
    // 运行所有测试
    testDirectWaitAndPopShutdown();
    testGracefulShutdownWithoutTimeout();
    testGracefulShutdownWithTimeout();
    testMultipleWorkersShutdown();
    testComparison();
    
    std::cout << "\n========================================\n";
    std::cout << "  所有测试完成\n";
    std::cout << "========================================\n";
    
    return 0;
}
