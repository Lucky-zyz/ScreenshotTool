/**
 * ClipboardHelper - 剪贴板操作模块
 */

#pragma once

#include <QImage>
#include <QClipboard>
#include <QApplication>
#include <windows.h>

class ClipboardHelper {
public:
    /**
     * 将 QImage 复制到剪贴板
     */
    static bool copyImageToClipboard(const QImage& image);
    
    /**
     * 从剪贴板获取图片
     */
    static QImage getImageFromClipboard();
    
    /**
     * 检查剪贴板是否包含图片
     */
    static bool hasImage();
    
    /**
     * 将文本复制到剪贴板
     */
    static bool copyTextToClipboard(const QString& text);
    
    /**
     * 从剪贴板获取文本
     */
    static QString getTextFromClipboard();
    
private:
    /**
     * 使用 Win32 API 设置剪贴板图片（更可靠）
     */
    static bool setClipboardImageWin32(const QImage& image);
};