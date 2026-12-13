/**
 * FileSaveService - 文件保存服务实现
 */

#include "FileSaveService.h"
#include "ConfigManager.h"
#include <QDir>
#include <QDateTime>
#include <QStandardPaths>
#include <QDesktopServices>
#include <QUrl>
#include <QDebug>
#include <QApplication>
#include <QRegularExpression>
#include <QFileInfo>

FileSaveService::FileSaveService()
    : m_fileCounter(0)
{
    ConfigManager config;
    m_saveDirectory = config.savePath();
    m_imageFormat = config.imageFormat();
    
    // 确保目录存在
    ensureDirectoryExists();
}

QString FileSaveService::saveScreenshot(const QImage& image, const QString& prefix) {
    if (image.isNull()) {
        qWarning() << "Cannot save null image";
        return QString();
    }
    
    // 生成文件名
    QString fileName = generateFileName(prefix, formatToExtension(m_imageFormat));
    QString filePath = m_saveDirectory + "/" + fileName;
    
    // 确保目录存在
    ensureDirectoryExists();
    
    // 保存图片
    bool success = image.save(filePath, m_imageFormat.toUtf8().constData());
    
    if (success) {
        qDebug() << "Screenshot saved:" << filePath;
        return filePath;
    } else {
        qWarning() << "Failed to save screenshot to:" << filePath;
        return QString();
    }
}

bool FileSaveService::saveToPath(const QImage& image, const QString& filePath) {
    if (image.isNull() || filePath.isEmpty()) {
        return false;
    }
    
    // 确保目录存在
    QDir dir = QFileInfo(filePath).absoluteDir();
    if (!dir.exists()) {
        dir.mkpath(".");
    }
    
    return image.save(filePath);
}

void FileSaveService::setSaveDirectory(const QString& dir) {
    m_saveDirectory = dir;
    ensureDirectoryExists();
}

QString FileSaveService::saveDirectory() const {
    return m_saveDirectory;
}

void FileSaveService::setImageFormat(const QString& format) {
    m_imageFormat = format.toUpper();
}

QString FileSaveService::imageFormat() const {
    return m_imageFormat;
}

QString FileSaveService::generateFileName(const QString& prefix, const QString& format) {
    QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
    QString safePrefix = prefix;
    
    // 移除文件名中的非法字符
    safePrefix.replace(QRegularExpression("[\\\\/:*?\"<>|]"), "_");
    
    return QString("%1_%2.%3").arg(safePrefix, timestamp, format);
}

QString FileSaveService::formatToExtension(const QString& format) {
    if (format.compare("JPG", Qt::CaseInsensitive) == 0 ||
        format.compare("JPEG", Qt::CaseInsensitive) == 0) {
        return "jpg";
    }
    if (format.compare("BMP", Qt::CaseInsensitive) == 0) {
        return "bmp";
    }
    if (format.compare("WEBP", Qt::CaseInsensitive) == 0) {
        return "webp";
    }
    return "png"; // 默认 PNG
}

void FileSaveService::openSaveDirectory(const QString& dir) {
    QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
}

void FileSaveService::ensureDirectoryExists() {
    QDir dir(m_saveDirectory);
    if (!dir.exists()) {
        bool created = dir.mkpath(".");
        if (!created) {
            qWarning() << "Failed to create save directory:" << m_saveDirectory;
        }
    }
}