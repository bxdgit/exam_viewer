cmake_minimum_required(VERSION 3.16)
project(exam_viewer_cpp VERSION 1.0.0 LANGUAGES CXX)

#cmake build type
set(CMAKE_BUILD_TYPE Debug)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 设置编译选项
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# 包含目录
include_directories(${CMAKE_SOURCE_DIR}/src)

# 添加可执行文件
add_executable(exam_viewer_generator
    src/types.h
    src/main.cpp
    src/viewer_generator.cpp
    src/case_parser.cpp
    src/template_engine.cpp
    src/utils.cpp
    src/task_queue.cpp
    src/task_worker.cpp
    src/task_manager.cpp
    src/patient_record.cpp
)

# 链接系统库（如果使用std::filesystem）
target_link_libraries(exam_viewer_generator)

# 复制模板和静态文件到构建目录
file(COPY ${CMAKE_SOURCE_DIR}/templates DESTINATION ${CMAKE_BINARY_DIR})
file(COPY ${CMAKE_SOURCE_DIR}/static DESTINATION ${CMAKE_BINARY_DIR})

# 安装目标
install(TARGETS exam_viewer_generator DESTINATION bin)
install(DIRECTORY templates DESTINATION share/exam_viewer_cpp)
install(DIRECTORY static DESTINATION share/exam_viewer_cpp)

# 设置输出目录
set_target_properties(exam_viewer_generator PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)