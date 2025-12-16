#pragma once

#include <string>
#include <vector>
#include "types.h"

class TemplateEngine {
public:
    TemplateEngine();
    ~TemplateEngine();
    
    // 生成图片展示部分
    std::string generateImagesSection(const std::vector<MediaItem>& images);
    
    // 生成视频展示部分
    std::string generateVideosSection(const std::vector<MediaItem>& videos, 
                                    const std::string& caseDirPath);
    
    // 生成报告部分
    std::string generateReportSection(const std::string& reportFile);
    
    // 生成视频封面
    void generateVideoPosters(const std::vector<MediaItem>& videos, 
                             const std::string& caseDirPath);

private:
    // 生成SVG视频封面
    std::string generateSvgPoster(const std::string& posterPath);
    
    // 获取视频MIME类型
    std::string getVideoMimeType(const std::string& fileName) const;
    
    // 执行外部命令（例如ffmpeg）
    bool executeCommand(const std::string& command);
};