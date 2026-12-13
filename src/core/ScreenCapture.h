/**
 * ScreenCapture - 屏幕截图核心模块
 * 
 * 使用 Win32 GDI API 实现屏幕、区域、窗口截图
 * 支持多显示器、高 DPI
 */

#pragma once

#include <QImage>
#include <QRect>
#include <QVector>
#include <windows.h>

class ScreenCapture {
public:
    /**
     * 截取整个虚拟桌面（所有显示器）
     */
    static QImage captureVirtualDesktop();
    
    /**
     * 截取主屏幕
     */
    static QImage capturePrimaryScreen();
    
    /**
     * 截取指定区域（屏幕坐标）
     */
    static QImage captureRegion(const QRect& screenRect);
    
    /**
     * 截取指定窗口（含窗口边框和阴影）
     */
    static QImage captureWindow(HWND hwnd);
    
    /**
     * 获取所有显示器信息
     */
    static QVector<QRect> getMonitorRects();
    
    /**
     * 获取活动窗口句柄
     */
    static HWND getActiveWindow();
    
    /**
     * 获取窗口标题
     */
    static QString getWindowTitle(HWND hwnd);
    
    /**
     * 将 HBITMAP 转换为 QImage
     */
    static QImage bitmapToImage(HBITMAP hBitmap, int width, int height);
    
    /**
     * 释放 GDI 资源
     */
    static void cleanupGdi(HDC hdc, HBITMAP hBitmap, HGDIOBJ oldBitmap);
};