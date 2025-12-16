#!/bin/bash

# 构建脚本 - 内窥镜检查病例预览器 (C++版本)

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${GREEN}内窥镜检查病例预览器 - C++版本构建脚本${NC}"
echo "=============================================="

# 检查依赖
echo -e "${YELLOW}检查系统依赖...${NC}"

# 检查CMake
if ! command -v cmake &> /dev/null; then
    echo -e "${RED}错误: CMake未安装，请先安装CMake${NC}"
    exit 1
fi

# 检查C++编译器
if ! command -v g++ &> /dev/null && ! command -v clang++ &> /dev/null; then
    echo -e "${RED}错误: C++编译器未安装，请先安装g++或clang++${NC}"
    exit 1
fi

# 检查Boost库
if ! pkg-config --exists boost; then
    echo -e "${YELLOW}警告: Boost库可能未安装，构建可能会失败${NC}"
fi

# 检查JsonCpp库
if ! pkg-config --exists jsoncpp; then
    echo -e "${YELLOW}警告: JsonCpp库可能未安装，构建可能会失败${NC}"
fi

# 创建构建目录
BUILD_DIR="build"
if [ -d "$BUILD_DIR" ]; then
    echo -e "${YELLOW}清理旧的构建目录...${NC}"
    rm -rf "$BUILD_DIR"
fi

mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

# 运行CMake配置
echo -e "${YELLOW}配置项目...${NC}"
cmake .. || {
    echo -e "${RED}CMake配置失败${NC}"
    exit 1
}

# 编译项目
echo -e "${YELLOW}编译项目...${NC}"
make -j$(nproc) || {
    echo -e "${RED}编译失败${NC}"
    exit 1
}

echo -e "${GREEN}构建成功！${NC}"
echo ""
echo -e "${YELLOW}可执行文件位置: $PWD/exam_viewer_generator${NC}"
echo ""
echo -e "${YELLOW}使用方法:${NC}"
echo "  完整生成: ./exam_viewer_generator /path/to/exam/data"
echo "  添加病例: ./exam_viewer_generator /path/to/exam/data/YYYYMMDD/case001"
echo "  交互模式: ./exam_viewer_generator"