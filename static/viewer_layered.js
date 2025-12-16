// 内窥镜检查病例预览器 - 分层结构版本
// 专门用于分层结构的独立页面

let currentModal = null;

// 打开图片模态框
function openImageModal(imageSrc) {
    const modal = document.getElementById('modal');
    const modalImage = document.getElementById('modalImage');
    const modalVideo = document.getElementById('modalVideo');
    
    // 完全重置模态框状态
    modalImage.src = imageSrc;
    modalImage.style.display = 'block';
    modalVideo.style.display = 'none';
    modalVideo.src = ''; // 清空视频源
    modalVideo.pause(); // 暂停视频
    modalVideo.currentTime = 0; // 重置播放位置
    modal.style.display = 'block';
    currentModal = 'image';
    
    // 清除所有错误信息
    const existingError = modal.querySelector('.video-error-container');
    if (existingError) {
        existingError.remove();
    }
    
    // 移除视频的所有事件监听器（通过克隆元素来重置）
    const newVideo = modalVideo.cloneNode(true);
    modalVideo.parentNode.replaceChild(newVideo, modalVideo);
    
    // 重新获取视频元素引用
    const newModalVideo = document.getElementById('modalVideo');
    
    // 添加键盘事件监听
    document.addEventListener('keydown', handleKeyPress);
}

// 打开视频模态框
function openVideoModal(videoSrc) {
    const modal = document.getElementById('modal');
    const modalImage = document.getElementById('modalImage');
    const modalVideo = document.getElementById('modalVideo');
    
    // 完全重置模态框状态
    modalImage.src = '';
    modalImage.style.display = 'none';
    modalVideo.style.display = 'block';
    modalVideo.src = videoSrc;
    modalVideo.pause(); // 确保视频暂停
    modalVideo.currentTime = 0; // 重置播放位置
    modal.style.display = 'block';
    currentModal = 'video';
    
    // 清除所有错误信息
    const existingError = modal.querySelector('.video-error-container');
    if (existingError) {
        existingError.remove();
    }
    
    // 移除视频的所有事件监听器（通过克隆元素来重置）
    const newVideo = modalVideo.cloneNode(true);
    modalVideo.parentNode.replaceChild(newVideo, modalVideo);
    
    // 重新获取视频元素引用
    const newModalVideo = document.getElementById('modalVideo');
    
    // 添加视频错误处理 - 只有真正无法播放时才显示错误
    let hasShownError = false;
    
    newModalVideo.addEventListener('error', function() {
        if (!hasShownError) {
            console.warn('视频加载失败，可能是格式不支持或文件损坏');
            showVideoError();
            hasShownError = true;
        }
    });
    
    // 监听视频加载状态
    newModalVideo.addEventListener('loadeddata', function() {
        console.log('视频数据加载成功');
        hasShownError = false; // 重置错误状态
    });
    
    // 监听视频播放状态
    newModalVideo.addEventListener('play', function() {
        console.log('视频开始播放');
        // 清除可能存在的错误信息
        const existingError = document.querySelector('.video-error-container');
        if (existingError) {
            existingError.remove();
        }
    });
    
    // 尝试播放视频，但不自动显示错误
    newModalVideo.play().catch(function(error) {
        console.warn('视频自动播放失败:', error);
        // 不显示错误，让用户手动点击播放
        // 只有用户点击播放按钮后仍然失败才显示错误
    });
    
    // 添加键盘事件监听
    document.addEventListener('keydown', handleKeyPress);
}

// 关闭模态框
function closeModal() {
    const modal = document.getElementById('modal');
    const modalImage = document.getElementById('modalImage');
    const modalVideo = document.getElementById('modalVideo');
    
    modal.style.display = 'none';
    modalImage.src = '';
    modalVideo.src = '';
    currentModal = null;
    
    // 移除错误信息容器
    const errorContainer = modal.querySelector('.video-error-container');
    if (errorContainer) {
        errorContainer.remove();
    }
    
    // 移除键盘事件监听
    document.removeEventListener('keydown', handleKeyPress);
}

// 仅关闭错误信息，不停止视频播放
function closeVideoError() {
    const modal = document.getElementById('modal');
    const errorContainer = modal.querySelector('.video-error-container');
    if (errorContainer) {
        errorContainer.remove();
    }
    
    // 尝试重新播放视频
    const modalVideo = document.getElementById('modalVideo');
    if (modalVideo.src && currentModal === 'video') {
        modalVideo.play().catch(function(error) {
            console.warn('视频播放失败:', error);
            // 如果重新播放仍然失败，不再次显示错误，避免循环
        });
    }
}

// 处理键盘事件
function handleKeyPress(event) {
    if (event.key === 'Escape') {
        closeModal();
    }
}

// 点击模态框外部关闭
window.onclick = function(event) {
    const modal = document.getElementById('modal');
    if (event.target === modal) {
        closeModal();
    }
}

// 页面加载完成后初始化
document.addEventListener('DOMContentLoaded', function() {
    console.log('分层结构病例预览器已加载');
    
    // 不再重复添加点击事件，因为HTML中已经有onclick属性
    // 移除重复的事件监听器，避免冲突
    
    // 添加导航链接的平滑滚动效果
    const navLinks = document.querySelectorAll('.nav-links a');
    navLinks.forEach(link => {
        link.addEventListener('click', function(e) {
            // 只是普通的页面跳转，不需要特殊处理
        });
    });
});

// 图片加载错误处理
function handleImageError(img) {
    img.onerror = null;
    img.src = 'data:image/svg+xml;base64,PHN2ZyB3aWR0aD0iMTAwIiBoZWlnaHQ9IjEwMCIgeG1sbnM9Imh0dHA6Ly93d3cudzMub3JnLzIwMDAvc3ZnIj48cmVjdCB3aWR0aD0iMTAwIiBoZWlnaHQ9IjEwMCIgZmlsbD0iI2VlZSIvPjx0ZXh0IHg9IjUwIiB5PSI1MCIgZm9udC1mYW1pbHk9IkFyaWFsIiBmb250LXNpemU9IjE0IiBmaWxsPSIjOTk5IiB0ZXh0LWFuY2hvcj0ibWlkZGxlIiBkeT0iLjNlbSI+5Zu+54mH5paH5Lu2PC90ZXh0Pjwvc3ZnPg==';
    img.alt = '图片加载失败';
    img.title = '图片加载失败';
}

// 视频加载错误处理
function handleVideoError(video) {
    video.onerror = null;
    const container = video.parentElement;
    container.innerHTML = '<div class="video-error">视频加载失败</div>';
}

// 显示视频播放错误信息
function showVideoError() {
    const modal = document.getElementById('modal');
    const modalVideo = document.getElementById('modalVideo');
    
    // 暂停视频但不隐藏，让用户能看到视频画面
    modalVideo.pause();
    
    // 创建错误信息容器，使用固定定位在模态框底部
    const errorContainer = document.createElement('div');
    errorContainer.className = 'video-error-container';
    errorContainer.innerHTML = `
        <div class="video-error-content">
            <h3>⚠️ 视频播放失败</h3>
            <div class="error-details">
                <p><strong>可能的原因：</strong></p>
                <ul>
                    <li>浏览器不支持AVI格式</li>
                    <li>视频文件损坏</li>
                    <li>网络连接问题</li>
                </ul>
                <p><strong>建议：</strong></p>
                <ul>
                    <li>使用VLC等专业播放器打开视频文件</li>
                    <li>下载视频后转换格式为MP4</li>
                    <li>检查视频文件是否完整</li>
                </ul>
            </div>
            <div class="error-actions">
                <button onclick="downloadCurrentVideo()" class="download-btn">📥 下载视频</button>
                <button onclick="closeVideoError()" class="close-btn">关闭错误信息</button>
                <button onclick="closeModal()" class="close-modal-btn">关闭播放器</button>
            </div>
        </div>
    `;
    
    // 将错误信息添加到模态框中
    const modalContent = modal.querySelector('.modal-content');
    modalContent.appendChild(errorContainer);
}

// 下载当前视频
function downloadCurrentVideo() {
    const modalVideo = document.getElementById('modalVideo');
    if (modalVideo.src) {
        const link = document.createElement('a');
        link.href = modalVideo.src;
        link.download = modalVideo.src.split('/').pop() || 'video.avi';
        link.style.display = 'none';
        document.body.appendChild(link);
        link.click();
        document.body.removeChild(link);
    }
}

// 工具函数：格式化文件大小
function formatFileSize(bytes) {
    if (bytes === 0) return '0 Bytes';
    const k = 1024;
    const sizes = ['Bytes', 'KB', 'MB', 'GB'];
    const i = Math.floor(Math.log(bytes) / Math.log(k));
    return parseFloat((bytes / Math.pow(k, i)).toFixed(2)) + ' ' + sizes[i];
}

// 工具函数：获取文件扩展名
function getFileExtension(filename) {
    return filename.slice((filename.lastIndexOf(".") - 1 >>> 0) + 2);
}

// 添加一些实用功能
function printCaseInfo() {
    window.print();
}

// 全屏查看功能
function toggleFullscreen(element) {
    if (!document.fullscreenElement) {
        element.requestFullscreen().catch(err => {
            console.log(`Error attempting to enable fullscreen: ${err.message}`);
        });
    } else {
        document.exitFullscreen();
    }
}

// 为图片添加全屏功能
document.addEventListener('DOMContentLoaded', function() {
    const images = document.querySelectorAll('.image-item img');
    images.forEach(img => {
        img.addEventListener('dblclick', function() {
            toggleFullscreen(this);
        });
    });
});