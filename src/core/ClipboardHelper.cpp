/**
 * ClipboardHelper - 剪贴板操作实现
 */

#include "ClipboardHelper.h"
#include <QDebug>
#include <QMutex>

bool ClipboardHelper::copyImageToClipboard(const QImage& image) {
    if (image.isNull()) {
        return false;
    }
    
    // 优先使用 Qt 的剪贴板接口
    QClipboard* clipboard = QApplication::clipboard();
    if (clipboard) {
        clipboard->setImage(image, QClipboard::Clipboard);
        
        // 验证是否成功
        if (clipboard->image().isNull()) {
            // Qt 方式失败，尝试 Win32 API
            return setClipboardImageWin32(image);
        }
        return true;
    }
    
    return setClipboardImageWin32(image);
}

bool ClipboardHelper::setClipboardImageWin32(const QImage& image) {
    // 转换为 32 位 ARGB 格式
    QImage argbImage = image.convertToFormat(QImage::Format_ARGB32);
    if (argbImage.isNull()) {
        return false;
    }
    
    // 创建 DIB（设备无关位图）
    BITMAPINFOHEADER bi = {0};
    bi.biSize = sizeof(BITMAPINFOHEADER);
    bi.biWidth = argbImage.width();
    bi.biHeight = -argbImage.height(); // 负值 = 自顶向下
    bi.biPlanes = 1;
    bi.biBitCount = 32;
    bi.biCompression = BI_RGB;
    
    // 打开剪贴板
    if (!OpenClipboard(nullptr)) {
        return false;
    }
    
    EmptyClipboard();
    
    // 创建 DIB 段
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, 
        sizeof(BITMAPINFOHEADER) + argbImage.sizeInBytes());
    
    if (!hMem) {
        CloseClipboard();
        return false;
    }
    
    // 写入位图数据
    BITMAPINFOHEADER* biPtr = static_cast<BITMAPINFOHEADER*>(GlobalLock(hMem));
    if (biPtr) {
        *biPtr = bi;
        
        // 复制像素数据
        BYTE* pixels = reinterpret_cast<BYTE*>(biPtr) + sizeof(BITMAPINFOHEADER);
        memcpy(pixels, argbImage.constBits(), argbImage.sizeInBytes());
        
        GlobalUnlock(hMem);
        
        // 设置剪贴板数据
        if (SetClipboardData(CF_DIB, hMem)) {
            CloseClipboard();
            return true;
        }
    }
    
    GlobalFree(hMem);
    CloseClipboard();
    return false;
}

QImage ClipboardHelper::getImageFromClipboard() {
    QClipboard* clipboard = QApplication::clipboard();
    if (clipboard) {
        QImage image = clipboard->image();
        if (!image.isNull()) {
            return image;
        }
    }
    
    // 尝试从 Win32 剪贴板获取
    if (!OpenClipboard(nullptr)) {
        return QImage();
    }
    
    HANDLE hData = GetClipboardData(CF_DIB);
    QImage result;
    
    if (hData) {
        BITMAPINFOHEADER* bi = static_cast<BITMAPINFOHEADER*>(GlobalLock(hData));
        if (bi) {
            int width = bi->biWidth;
            int height = abs(bi->biHeight);
            int stride = width * 4;
            
            BYTE* pixels = reinterpret_cast<BYTE*>(bi) + sizeof(BITMAPINFOHEADER);
            result = QImage(pixels, width, height, stride, QImage::Format_ARGB32);
            result = result.copy(); // 复制数据，因为剪贴板会释放
            
            GlobalUnlock(hData);
        }
    }
    
    CloseClipboard();
    return result;
}

bool ClipboardHelper::hasImage() {
    if (!OpenClipboard(nullptr)) {
        return false;
    }
    
    bool hasImage = IsClipboardFormatAvailable(CF_DIB) || 
                    IsClipboardFormatAvailable(CF_BITMAP);
    
    CloseClipboard();
    return hasImage;
}

bool ClipboardHelper::copyTextToClipboard(const QString& text) {
    QClipboard* clipboard = QApplication::clipboard();
    if (clipboard) {
        clipboard->setText(text, QClipboard::Clipboard);
        return true;
    }
    return false;
}

QString ClipboardHelper::getTextFromClipboard() {
    QClipboard* clipboard = QApplication::clipboard();
    if (clipboard) {
        return clipboard->text();
    }
    return QString();
}