/**
 * OverlayWindow - 全屏截图遮罩窗口
 * 
 * 功能：
 * - 全屏半透明遮罩
 * - 鼠标拖拽选择矩形区域
 * - 实时显示选区大小
 * - 支持放大镜预览
 * - ESC 取消
 */

#pragma once

#include <QWidget>
#include <QImage>
#include <QRect>
#include <QPoint>
#include <QCursor>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPaintEvent>

class OverlayWindow : public QWidget {
    Q_OBJECT
public:
    explicit OverlayWindow(QWidget* parent = nullptr);
    
    // 设置截图模式
    enum class CaptureMode {
        Region,     // 矩形区域
        Window,     // 窗口选择
        Freehand    // 自由形状（预留）
    };
    void setCaptureMode(CaptureMode mode);

signals:
    /**
     * 区域选择完成
     * @param screenRect 屏幕坐标下的选区
     * @param image 截取的图片
     */
    void regionSelected(const QRect& screenRect, const QImage& image);
    
    /**
     * 用户取消选择
     */
    void cancelled();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;

private:
    void updateCursor(const QPoint& pos);
    QRect normalizedSelection() const;
    QImage captureSelection() const;
    void drawMagnifier(QPainter& painter, const QPoint& pos);
    void drawSizeLabel(QPainter& painter, const QRect& rect);
    void drawToolbar(QPainter& painter, const QRect& rect);
    
    // 截图缓存
    QImage m_screenCapture;
    
    // 选择状态
    QPoint m_startPoint;
    QPoint m_currentPoint;
    bool m_isSelecting;
    bool m_hasSelection;
    
    // 模式
    CaptureMode m_mode;
    
    // 样式常量
    static constexpr int kOverlayAlpha = 120;        // 遮罩透明度
    static constexpr int kSelectionBorderWidth = 2;   // 选区边框宽度
    static constexpr int kMagnifierSize = 150;        // 放大镜大小
    static constexpr int kMagnifierZoom = 3;          // 放大镜缩放倍数
    static constexpr int kMinSelectionSize = 5;       // 最小选区尺寸
};