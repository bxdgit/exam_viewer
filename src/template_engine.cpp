#include "template_engine.h"
#include "utils.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <map>
#include <iostream>

namespace fs = std::filesystem;

TemplateEngine::TemplateEngine() = default;

TemplateEngine::~TemplateEngine() = default;

std::string TemplateEngine::generateImagesSection(const std::vector<MediaItem>& images) {
    if (images.empty()) {
        return "<p>暂无检查图片</p>";
    }
    
    std::string imagesHtml;
    for (const auto& img : images) {
        std::string sizeInfo = img.size.empty() ? "" : " (" + img.size + ")";
        
        // 构建图片HTML
        imagesHtml += "<div class=\"image-item\" onclick=\"openImageModal('" + img.path + "')\">\n";
        imagesHtml += "    <img src=\"./" + img.path + "\" alt=\"" + img.name + "\" loading=\"lazy\">\n";
        imagesHtml += "    <span>" + img.name + sizeInfo + "</span>\n";
        imagesHtml += "</div>\n";
    }
    
    std::string sectionHtml = "<div class=\"media-section\">\n";
    sectionHtml += "    <h3>检查图片 (" + std::to_string(images.size()) + "张)</h3>\n";
    sectionHtml += "    <div class=\"image-gallery\">\n";
    sectionHtml += imagesHtml;
    sectionHtml += "    </div>\n";
    sectionHtml += "</div>\n";
    
    return sectionHtml;
}

std::string TemplateEngine::generateVideosSection(const std::vector<MediaItem>& videos, 
                                                 const std::string& caseDirPath) {
    if (videos.empty()) {
        return "<p>暂无检查视频</p>";
    }
    
    std::string videosHtml;
    for (const auto& video : videos) {
        std::string formatInfo = video.format.empty() ? "" : " [" + video.format + "]";
        std::string sizeInfo = video.size.empty() ? "" : " (" + video.size + ")";
        
        // 获取MIME类型
        std::string mimeType = getVideoMimeType(video.name);
        
        // 构建视频HTML，直接使用内联SVG作为封面
        videosHtml += "<div class=\"video-item\" onclick=\"openVideoModal('" + video.path + "')\">\n";
        videosHtml += "    <div class=\"video-thumbnail\">\n";
        videosHtml += "        <img src=\"data:image/svg+xml;base64,PHN2ZyB3aWR0aD0iMjAwIiBoZWlnaHQ9IjE1MCIgeG1sbnM9Imh0dHA6Ly93d3cudzMub3JnLzIwMDAvc3ZnIj48cmVjdCB3aWR0aD0iMjAwIiBoZWlnaHQ9IjE1MCIgZmlsbD0iIzMzMyIvPjx0ZXh0IHg9IjEwMCIgeT0iNzUiIGZvbnQtZmFtaWx5PSJBcmlhbCIgZm9udC1zaXplPSIxNCIgZmlsbD0iI2ZmZiIgdGV4dC1hbmNob3I9Im1pZGRsZSIgZHk9Ii4zZW0iPjwvdGV4dD48Y2lyY2xlIGN4PSIxMDAiIGN5PSI2NSIgcj0iMTUiIGZpbGw9IiNmZmYiLz48cG9seWdvbiBwb2ludHM9IjkwLDU1IDkwLDc1IDExNSw2NSIgZmlsbD0iIzMzMyIvPjwvc3ZnPg==\" alt=\"视频封面\">\n";
        videosHtml += "    </div>\n";
        videosHtml += "    <span>" + video.name + formatInfo + sizeInfo + "</span>\n";
        videosHtml += "    <div class=\"video-actions\">\n";
        videosHtml += "        <a href=\"./" + video.path + "\" download class=\"download-link\">下载</a>\n";
        videosHtml += "    </div>\n";
        videosHtml += "</div>\n";
    }
    
    std::string sectionHtml = "<div class=\"media-section\">\n";
    sectionHtml += "    <h3>检查视频 (" + std::to_string(videos.size()) + "个)</h3>\n";
    sectionHtml += "    <div class=\"video-info\">\n";
    sectionHtml += "        <p><strong>注意：</strong>视频格式可能无法在所有浏览器中直接播放。如果无法播放，请使用专业播放器打开视频文件。</p>\n";
    sectionHtml += "    </div>\n";
    sectionHtml += "    <div class=\"video-gallery\">\n";
    sectionHtml += videosHtml;
    sectionHtml += "    </div>\n";
    sectionHtml += "</div>\n";
    
    return sectionHtml;
}

std::string TemplateEngine::generateReportSection(const std::string& reportFile) {
    if (reportFile.empty()) {
        return "";
    }
    
    std::string sectionHtml = "<div class=\"report-section\">\n";
    sectionHtml += "    <h3>检查报告</h3>\n";
    sectionHtml += "    <a href=\"" + reportFile + "\" target=\"_blank\" class=\"report-link\">查看报告</a>\n";
    sectionHtml += "</div>\n";
    
    return sectionHtml;
}

void TemplateEngine::generateVideoPosters(const std::vector<MediaItem>& videos, 
                                         const std::string& caseDirPath) {
    // 已屏蔽生成缩略图的逻辑
    // 不再生成视频封面，直接返回
    std::cout << "已禁用视频封面生成功能" << std::endl;
}

std::string TemplateEngine::generateSvgPoster(const std::string& posterPath) {
    std::ofstream file(posterPath);
    if (file.is_open()) {
        file << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
        file << "<svg width=\"200\" height=\"150\" xmlns=\"http://www.w3.org/2000/svg\">\n";
        file << "    <rect width=\"200\" height=\"150\" fill=\"#333\"/>\n";
        file << "    <text x=\"100\" y=\"75\" font-family=\"Arial\" font-size=\"14\" fill=\"#fff\" text-anchor=\"middle\" dy=\".3em\">Video</text>\n";
        file << "    <circle cx=\"100\" cy=\"65\" r=\"15\" fill=\"#fff\"/>\n";
        file << "    <polygon points=\"90,55 90,75 115,65\" fill=\"#333\"/>\n";
        file << "</svg>\n";
        file.close();
        return posterPath;
    }
    
    return "";
}

std::string TemplateEngine::getVideoMimeType(const std::string& fileName) const {
    std::string ext = fs::path(fileName).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    
    static std::map<std::string, std::string> mimeTypes = {
        {".mp4", "video/mp4"},
        {".avi", "video/avi"},
        {".mov", "video/quicktime"},
        {".wmv", "video/x-ms-wmv"},
        {".flv", "video/x-flv"},
        {".webm", "video/webm"},
        {".mkv", "video/x-matroska"}
    };
    
    auto it = mimeTypes.find(ext);
    return (it != mimeTypes.end()) ? it->second : "video/*";
}

bool TemplateEngine::executeCommand(const std::string& command) {
    int result = system(command.c_str());
    return result == 0;
}