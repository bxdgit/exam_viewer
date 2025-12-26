/**
 * 测试文件：演示带超时和不带超时的pop方法使用
 * 
 * 这个测试展示了两种不同的任务处理模式：
 * 1. 带超时模式（默认）：适合短期任务处理，可以快速响应关闭信号
 * 2. 不带超时模式：适合长期守护进程，CPU消耗更低
 */

#include "task_queue.h"
#include <iostream>
#include <thread>
#include <chrono>

void testTimeoutMode() {
    std::cout << "\n=== 测试带超时模式 ===" << std::endl;
    
    // 创建测试任务队列
    auto queue = std::make_shared<TaskQueue>(10);
    
    // 使用带超时的方法
    std::cout << "尝试获取任务（超时500ms）..." << std::endl;
    Task task(TaskType::ADD_CASE);
    
    auto start = std::chrono::steady_clock::now();
    bool result = queue->popTask(task, 500);
    auto end = std::chrono::steady_clock::now();
    
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    std::cout << "popTask返回: " << (result ? "true" : "false") 
              << ", 实际等待时间: " << duration.count() << "ms" << std::endl;
    
    // 添加一个任务
    Task testTask(TaskType::ADD_CASE, "/test/path");
    queue->pushTask(testTask);
    std::cout << "已添加测试任务到队列" << std::endl;
    
    // 再次尝试获取任务
    start = std::chrono::steady_clock::now();
    result = queue->popTask(task, 500);
    end = std::chrono::steady_clock::now();
    duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    std::cout << "popTask返回: " << (result ? "true" : "false") 
              << ", 实际等待时间: " << duration.count() << "ms" << std::endl;
    
    queue->shutdown();
}

void testNoTimeoutMode() {
    std::cout << "\n=== 测试不带超时模式 ===" << std::endl;
    
    // 创建测试任务队列
    auto queue = std::make_shared<TaskQueue>(10);
    
    // 在另一个线程中添加任务
    std::thread producer([&queue]() {
        std::cout << "[生产者线程] 等待2秒后添加任务..." << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(2));
        Task testTask(TaskType::ADD_CASE, "/test/path2");
        queue->pushTask(testTask);
        std::cout << "[生产者线程] 任务已添加" << std::endl;
    });
    
    // 使用不带超时的方法
    std::cout << "等待任务（无限期）..." << std::endl;
    Task task(TaskType::ADD_CASE);
    
    auto start = std::chrono::steady_clock::now();
    bool result = queue->waitAndPop(task);
    auto end = std::chrono::steady_clock::now();
    
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    std::cout << "waitAndPop返回: " << (result ? "true" : "false") 
              << ", 实际等待时间: " << duration.count() << "ms" << std::endl;
    
    producer.join();
    queue->shutdown();
}

void testTaskManagerModes() {
    std::cout << "\n=== 测试TaskManager两种模式（已简化为示例代码）===" << std::endl;
    std::cout << "\n1. 短期任务处理（如当前病例预览器生成程序）:\n";
    std::cout << "   auto& tm = TaskManager::getInstance();\n";
    std::cout << "   tm.initialize(&generator, 4, 100, true);  // useTimeout = true\n";
    std::cout << "   // ... 处理任务 ...\n";
    std::cout << "   tm.shutdown();\n\n";
    
    std::cout << "2. 长期守护进程（如持续监听文件变化）:\n";
    std::cout << "   auto& tm = TaskManager::getInstance();\n";
    std::cout << "   tm.initialize(&generator, 4, 100, false); // useTimeout = false\n";
    std::cout << "   while (running) {\n";
    std::cout << "       // 处理任务...\n";
    std::cout << "   }\n";
    std::cout << "   tm.shutdown();\n\n";
    
    std::cout << "3. 运行时切换模式:\n";
    std::cout << "   tm.setUseTimeout(true);   // 切换到带超时模式\n";
    std::cout << "   tm.setUseTimeout(false);  // 切换到不带超时模式\n";
    std::cout << "   bool current = tm.getUseTimeout(); // 查询当前模式\n";
}

void performanceComparison() {
    std::cout << "\n=== 性能对比测试 ===" << std::endl;
    
    // 带超时模式 - CPU消耗较高
    {
        auto queue = std::make_shared<TaskQueue>(10);
        std::cout << "带超时模式：空闲等待3秒..." << std::endl;
        auto start = std::chrono::steady_clock::now();
        
        for (int i = 0; i < 3; ++i) {
            Task task(TaskType::ADD_CASE);
            queue->popTask(task, 1000);  // 每秒唤醒一次
        }
        
        auto end = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        std::cout << "总时间: " << duration.count() << "ms" << std::endl;
        std::cout << "说明: 线程每1秒唤醒一次检查队列状态" << std::endl;
        
        queue->shutdown();
    }
    
    // 不带超时模式 - CPU消耗极低
    {
        auto queue = std::make_shared<TaskQueue>(10);
        
        // 启动生产者线程
        std::thread producer([&queue]() {
            std::this_thread::sleep_for(std::chrono::seconds(3));
            Task testTask(TaskType::ADD_CASE, "/test");
            queue->pushTask(testTask);
        });
        
        std::cout << "不带超时模式：无限期等待3秒..." << std::endl;
        auto start = std::chrono::steady_clock::now();
        
        Task task(TaskType::ADD_CASE);
        queue->waitAndPop(task);  // 完全阻塞，不消耗CPU
        
        auto end = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        std::cout << "总时间: " << duration.count() << "ms" << std::endl;
        std::cout << "说明: 线程完全阻塞，几乎不消耗CPU" << std::endl;
        
        producer.join();
        queue->shutdown();
    }
}

void usageExample() {
    std::cout << "\n=== 使用示例 ===" << std::endl;
    std::cout << "\n1. 短期任务处理（如当前病例预览器生成程序）:\n";
    std::cout << "   auto& tm = TaskManager::getInstance();\n";
    std::cout << "   tm.initialize(&generator, 4, 100, true);  // useTimeout = true\n";
    std::cout << "   // ... 处理任务 ...\n";
    std::cout << "   tm.shutdown();\n\n";
    
    std::cout << "2. 长期守护进程（如持续监听文件变化）:\n";
    std::cout << "   auto& tm = TaskManager::getInstance();\n";
    std::cout << "   tm.initialize(&generator, 4, 100, false); // useTimeout = false\n";
    std::cout << "   while (running) {\n";
    std::cout << "       // 处理任务...\n";
    std::cout << "   }\n";
    std::cout << "   tm.shutdown();\n\n";
    
    std::cout << "3. 运行时切换模式:\n";
    std::cout << "   tm.setUseTimeout(true);   // 切换到带超时模式\n";
    std::cout << "   tm.setUseTimeout(false);  // 切换到不带超时模式\n";
    std::cout << "   bool current = tm.getUseTimeout(); // 查询当前模式\n";
}

int main() {
    std::cout << "========================================\n";
    std::cout << "  任务队列pop方法测试\n";
    std::cout << "========================================\n";
    
    // 运行所有测试
    testTimeoutMode();
    testNoTimeoutMode();
    testTaskManagerModes();
    performanceComparison();
    
    std::cout << "\n========================================\n";
    std::cout << "  所有测试完成\n";
    std::cout << "========================================\n";
    
    return 0;
}
