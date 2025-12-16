# 内窥镜检查病例预览器 (C++版本)

这是一个基于C++的内窥镜检查病例预览器生成程序，使用CMake进行项目管理。程序可以扫描指定目录下的病例数据，并生成分层的HTML网页界面，用于浏览内窥镜检查病例。

## 功能特点

- 模块化解析器设计，支持多种文件格式
- 分层结构：主页 → 日期导航 → 病例导航 → 病例详情
- HTML、CSS、JS代码分离，便于维护
- 每个病例独立页面，便于分享
- 支持本地文件访问
- 支持增量更新单个病例

## 项目结构

```
exam_viewer-c++/
├── CMakeLists.txt          # CMake构建配置
├── README.md               # 项目说明文档
├── src/                    # 源代码目录
│   ├── main.cpp            # 主程序入口
│   ├── viewer_generator.h  # 预览器生成器头文件
│   ├── viewer_generator.cpp # 预览器生成器实现
│   ├── case_parser.h       # 病例解析器头文件
│   ├── case_parser.cpp     # 病例解析器实现
│   ├── template_engine.h   # 模板引擎头文件
│   ├── template_engine.cpp # 模板引擎实现
│   ├── utils.h             # 工具函数头文件
│   └── utils.cpp           # 工具函数实现
├── templates/              # HTML模板文件
│   ├── main_template.html  # 主页模板
│   ├── navigation_template.html # 导航页面模板
│   └── case_template.html  # 病例详情模板
└── static/                 # 静态资源
    ├── styles.css          # 样式文件
    └── viewer_layered.js   # JavaScript文件
```

## 系统要求

- Linux操作系统
- C++17或更高版本
- CMake 3.16或更高版本
- Boost库 (文件系统和程序选项组件)
- JsonCpp库
- FFmpeg (可选，用于视频封面生成)

## 安装依赖

在Ubuntu/Debian系统上，可以使用以下命令安装依赖：

```bash
sudo apt update
sudo apt install build-essential cmake libboost-all-dev libjsoncpp-dev
# 可选：安装FFmpeg用于视频封面生成
sudo apt install ffmpeg
```

## 编译和安装

1. 创建构建目录并进入：
```bash
mkdir build
cd build
```

2. 运行CMake配置项目：
```bash
cmake ..
```

3. 编译项目：
```bash
make -j$(nproc)
```

4. 安装到系统（可选）：
```bash
sudo make install
```

## 使用方法

### 命令行模式

1. 生成完整预览器（遍历所有病例）：
```bash
./exam_viewer_generator /path/to/exam/data
```

2. 添加单个病例：
```bash
./exam_viewer_generator /path/to/exam/data/YYYYMMDD/case001
```

### 交互模式

直接运行程序，按照提示操作：
```bash
./exam_viewer_generator
```

程序会提供菜单选项：
1. 完整生成（遍历所有病例）
2. 增量添加（单个病例）
3. 退出

## 目录结构说明

程序期望的病例目录结构如下：

```
exam_data/
├── 20240101/               # 日期目录 (YYYYMMDD格式)
│   ├── case001/           # 病例目录
│   │   ├── info.txt       # 患者信息文件（可选）
│   │   ├── img001.jpg     # 图片文件
│   │   ├── img002.png
│   │   ├── video001.mp4   # 视频文件
│   │   └── report.pdf     # 报告文件（可选）
│   └── case002/
│       └── ...
├── 20240102/
│   └── case003/
│       └── ...
└── ...
```

### 支持的文件格式

- **图片**: .jpg, .jpeg, .png, .bmp, .gif, .webp
- **视频**: .mp4, .avi, .mov, .wmv, .flv, .webm, .mkv
- **报告**: .pdf, .doc, .docx, .txt, .html, .htm

### 患者信息文件格式

患者信息文件支持多种格式，推荐使用键值对格式：

```
患者姓名: 张三
性别: 男
年龄: 45
检查日期: 2024-01-01
检查时间: 09:30
检查医生: 李医生
检查设备: VET-2812R
```

## 技术实现

项目采用现代C++标准(C++17)实现，主要包含以下组件：

1. **ViewerGenerator**: 主控制器，负责协调各组件生成网页
2. **CaseParser**: 病例信息解析器，从文件系统读取病例数据
3. **TemplateEngine**: 模板引擎，负责生成HTML内容
4. **Utils**: 工具类，提供文件读写和字符串处理功能

## 开发计划

未来可能的扩展功能：

- 支持更多文件格式
- 添加病例搜索功能
- 实现病例数据加密
- 添加病例导入/导出功能
- 支持远程病例数据访问

## 许可证

本项目采用MIT许可证，详见LICENSE文件。

## 作者

内窥镜检查病例预览器开发团队