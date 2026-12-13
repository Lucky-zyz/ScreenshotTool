/**
 * FileSaveService - 文件保存服务
 * 
 * 负责将截图保存到文件系统
 * 支持自动命名、格式转换、目录管理
 */

#pragma once

#include <QString>
#include <QImage>
#include <QDateTime>

class FileSaveService {
public:
    FileSaveService();
    
    /**
     * 保存截图到文件
     * @param image 要保存的图片
     * @param prefix 文件名前缀（如"全屏截图"、"区域截图"）
     * @return 保存的文件路径，失败返回空字符串
     */
    QString saveScreenshot(const QImage& image, const QString& prefix = "截图");
    
    /**
     * 保存截图到指定路径
     */
    bool saveToPath(const QImage& image, const QString& filePath);
    
    /**
     * 设置保存目录
     */
    void setSaveDirectory(const QString& dir);
    QString saveDirectory() const;
    
    /**
     * 设置图片格式
     */
    void setImageFormat(const QString& format);
    QString imageFormat() const;
    
    /**
     * 生成文件名（带时间戳）
     */
    static QString generateFileName(const QString& prefix, const QString& format = "png");
    
    /**
     * 获取文件扩展名（根据格式）
     */
    static QString formatToExtension(const QString& format);
    
    /**
     * 打开保存目录
     */
    static void openSaveDirectory(const QString& dir);

private:
    QString m_saveDirectory;
    QString m_imageFormat;
    int m_fileCounter;
    
    /**
     * 确保目录存在
     */
    void ensureDirectoryExists();
};