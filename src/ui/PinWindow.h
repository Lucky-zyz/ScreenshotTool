/**
 * PinWindow - 贴图窗口
 * 
 * 将截图固定在屏幕上，支持：
 * - 拖拽移动
 * - 滚轮缩放
 * - 双击关闭
 * - 右键菜单
 * - 半透明调节
 */

#pragma once

#include <QWidget>
#include <QImage>
#include <QMenu>
#include <QPoint>

class PinWindow : public QWidget {
    Q_OBJECT
public:
    explicit PinWindow(const QImage& image, QWidget* parent = nullptr);
    
    // 获取当前图片
    QImage currentImage() const { return m_image; }
    
    // 设置透明度
    void setOpacity(double opacity);
    double opacity() const { return m_opacity; }
    
    // 缩放
    void setScale(double scale);
    double scale() const { return m_scale; }

signals:
    void closed();
    void saveRequested(const QImage& image);
    void copyRequested(const QImage& image);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    void setupContextMenu();
    QPoint constrainedPos(const QPoint& pos) const;
    
    QImage m_image;
    double m_scale;
    double m_opacity;
    
    // 拖拽状态
    bool m_isDragging;
    QPoint m_dragOffset;
    
    // 右键菜单
    QMenu* m_contextMenu;
};