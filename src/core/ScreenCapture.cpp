/**
 * ScreenCapture - 屏幕截图核心实现
 */

#include "ScreenCapture.h"
#include <QGuiApplication>
#include <QScreen>
#include <windows.h>
#include <shellscalingapi.h>
#include <dwmapi.h>

#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "shell32.lib")

QImage ScreenCapture::captureVirtualDesktop() {
    // 获取虚拟桌面边界
    int x = GetSystemMetrics(SM_XVIRTUALSCREEN);
    int y = GetSystemMetrics(SM_YVIRTUALSCREEN);
    int width = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    int height = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    
    if (width <= 0 || height <= 0) {
        return QImage();
    }
    
    return captureRegion(QRect(x, y, width, height));
}

QImage ScreenCapture::capturePrimaryScreen() {
    int width = GetSystemMetrics(SM_CXSCREEN);
    int height = GetSystemMetrics(SM_CYSCREEN);
    
    if (width <= 0 || height <= 0) {
        return QImage();
    }
    
    return captureRegion(QRect(0, 0, width, height));
}

QImage ScreenCapture::captureRegion(const QRect& screenRect) {
    if (screenRect.isEmpty()) {
        return QImage();
    }
    
    // 创建兼容 DC
    HDC hScreenDC = GetDC(nullptr);
    if (!hScreenDC) {
        return QImage();
    }
    
    HDC hMemDC = CreateCompatibleDC(hScreenDC);
    if (!hMemDC) {
        ReleaseDC(nullptr, hScreenDC);
        return QImage();
    }
    
    int width = screenRect.width();
    int height = screenRect.height();
    
    HBITMAP hBitmap = CreateCompatibleBitmap(hScreenDC, width, height);
    if (!hBitmap) {
        cleanupGdi(hScreenDC, nullptr, hMemDC);
        return QImage();
    }
    
    HGDIOBJ oldBitmap = SelectObject(hMemDC, hBitmap);
    
    // 执行 BitBlt 截图
    BOOL success = BitBlt(hMemDC, 0, 0, width, height, 
                          hScreenDC, screenRect.x(), screenRect.y(), 
                          SRCCOPY);
    
    if (!success) {
        SelectObject(hMemDC, oldBitmap);
        cleanupGdi(hScreenDC, hBitmap, hMemDC);
        return QImage();
    }
    
    // 转换为 QImage
    QImage result = bitmapToImage(hBitmap, width, height);
    
    // 清理资源
    SelectObject(hMemDC, oldBitmap);
    cleanupGdi(hScreenDC, hBitmap, hMemDC);
    
    return result;
}

QImage ScreenCapture::captureWindow(HWND hwnd) {
    if (!hwnd || !IsWindow(hwnd)) {
        return QImage();
    }
    
    // 获取窗口矩形（含非客户区）
    RECT windowRect;
    if (!GetWindowRect(hwnd, &windowRect)) {
        return QImage();
    }
    
    int width = windowRect.right - windowRect.left;
    int height = windowRect.bottom - windowRect.top;
    
    if (width <= 0 || height <= 0) {
        return QImage();
    }
    
    // 尝试使用 DwmGetWindowAttribute 获取扩展框架（含阴影）
    RECT extendedRect = windowRect;
    DWORD extendedFrame;
    if (SUCCEEDED(DwmGetWindowAttribute(hwnd, 
            DWMWA_EXTENDED_FRAME_BOUNDS, 
            &extendedRect, 
            sizeof(extendedRect)))) {
        width = extendedRect.right - extendedRect.left;
        height = extendedRect.bottom - extendedRect.top;
    }
    
    // 使用 PrintWindow 截取窗口（支持被遮挡的窗口）
    HDC hScreenDC = GetDC(nullptr);
    HDC hMemDC = CreateCompatibleDC(hScreenDC);
    HBITMAP hBitmap = CreateCompatibleBitmap(hScreenDC, width, height);
    HGDIOBJ oldBitmap = SelectObject(hMemDC, hBitmap);
    
    // PW_RENDERFULLCONTENT = 2，可截取 DWM 渲染的内容
    BOOL success = PrintWindow(hwnd, hMemDC, PW_RENDERFULLCONTENT);
    
    QImage result;
    if (success) {
        result = bitmapToImage(hBitmap, width, height);
    } else {
        // 回退到 BitBlt（仅截取可见部分）
        success = BitBlt(hMemDC, 0, 0, width, height,
                        hScreenDC, windowRect.left, windowRect.top, SRCCOPY);
        if (success) {
            result = bitmapToImage(hBitmap, width, height);
        }
    }
    
    SelectObject(hMemDC, oldBitmap);
    cleanupGdi(hScreenDC, hBitmap, hMemDC);
    
    return result;
}

QVector<QRect> ScreenCapture::getMonitorRects() {
    QVector<QRect> monitors;
    
    // 使用 Qt 的屏幕信息（更可靠）
    const QList<QScreen*> screens = QGuiApplication::screens();
    for (QScreen* screen : screens) {
        QRect rect = screen->geometry();
        monitors.append(rect);
    }
    
    return monitors;
}

HWND ScreenCapture::getActiveWindow() {
    return GetForegroundWindow();
}

QString ScreenCapture::getWindowTitle(HWND hwnd) {
    if (!hwnd) return QString();
    
    int length = GetWindowTextLength(hwnd);
    if (length <= 0) return QString();
    
    QString title(length, Qt::Initialization);
    GetWindowText(hwnd, title.data(), length + 1);
    
    return title;
}

QImage ScreenCapture::bitmapToImage(HBITMAP hBitmap, int width, int height) {
    if (!hBitmap || width <= 0 || height <= 0) {
        return QImage();
    }
    
    // 获取位图信息
    BITMAP bitmapInfo;
    if (!GetObject(hBitmap, sizeof(BITMAP), &bitmapInfo)) {
        return QImage();
    }
    
    // 创建 DIB 段以访问像素数据
    HDC hMemDC = CreateCompatibleDC(nullptr);
    HGDIOBJ oldBitmap = SelectObject(hMemDC, hBitmap);
    
    BITMAPINFO bitmapInfo2 = {0};
    bitmapInfo2.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bitmapInfo2.bmiHeader.biWidth = width;
    bitmapInfo2.bmiHeader.biHeight = -height; // 负值表示自顶向下
    bitmapInfo2.bmiHeader.biPlanes = 1;
    bitmapInfo2.bmiHeader.biBitCount = 32;
    bitmapInfo2.bmiHeader.biCompression = BI_RGB;
    
    // 分配内存
    void* pixels = nullptr;
    HDC hDibSection = CreateDIBSection(hMemDC, &bitmapInfo2, DIB_RGB_COLORS, &pixels, nullptr, 0);
    
    QImage result;
    if (pixels && hDibSection) {
        HGDIOBJ oldDib = SelectObject(hMemDC, hDibSection);
        
        // 从源位图复制像素到 DIB
        BitBlt(hMemDC, 0, 0, width, height, hMemDC, 0, 0, SRCCOPY);
        
        // 创建 QImage（不复制数据，直接引用）
        result = QImage(pixels, width, height, QImage::Format_ARGB32);
        
        // 需要复制数据，因为 DIB 会在清理时释放
        result = result.copy();
        
        SelectObject(hMemDC, oldDib);
        DeleteDC(hDibSection);
    }
    
    SelectObject(hMemDC, oldBitmap);
    DeleteDC(hMemDC);
    
    return result;
}

void ScreenCapture::cleanupGdi(HDC hdc, HBITMAP hBitmap, HGDIOBJ oldObj) {
    if (hBitmap) DeleteObject(hBitmap);
    if (oldObj) DeleteObject(oldObj);
    if (hdc) {
        DeleteDC(hdc);
        ReleaseDC(nullptr, hdc);
    }
}