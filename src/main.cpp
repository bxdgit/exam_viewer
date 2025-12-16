#include <iostream>
#include <string>
#include <memory>
#include <filesystem>
#include <algorithm>
#include <unistd.h>
#include "viewer_generator.h"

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
        std::cout << "3. 退出" << std::endl;
        std::cout << "请输入选择 (1, 2 或 3): ";
        
        std::string choice;
        std::getline(std::cin, choice);
        
        // 检查输入流是否正常
        if (std::cin.eof() || std::cin.fail()) {
            std::cout << "\n检测到输入流结束，程序退出。" << std::endl;
            break;
        }
        
        if (choice == "1") {
            std::string examRootDir;
            std::cout << "请输入病例根目录路径: ";
            std::getline(std::cin, examRootDir);
            
            if (examRootDir.empty()) {
                std::cout << "错误: 路径不能为空" << std::endl;
                continue;
            }
            
            generator->generateViewer(examRootDir);
        }
        else if (choice == "2") {
            std::string caseDirPath;
            std::cout << "请输入病例目录路径: ";
            std::getline(std::cin, caseDirPath);
            
            if (caseDirPath.empty()) {
                std::cout << "错误: 路径不能为空" << std::endl;
                continue;
            }
            
            generator->addSingleCase(caseDirPath);
        }
        else if (choice == "3") {
            break;
        }
        else {
            std::cout << "请输入有效选择: 1, 2 或 3" << std::endl;
            // 如果输入无效，且不是从终端获取输入（例如来自管道），则退出
            if (!isatty(STDIN_FILENO)) {
                std::cout << "检测到非交互模式，程序退出。" << std::endl;
                break;
            }
        }
    }
    
    return 0;
}