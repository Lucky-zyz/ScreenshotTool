/**
 * ColorPicker - 取色器
 * 
 * 两种模式：
 * 1. 对话框模式：用于标注工具栏选择颜色
 * 2. 屏幕模式：全屏取色，拾取屏幕任意位置的颜色
 */

#pragma once

#include <QDialog>
#include <QWidget>
#include <QColor>
#include <QPoint>
#include <QImage>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>

// 前向声明
class ColorGridWidget;

/**
 * 颜色选择对话框（用于工具栏）
 */
class ColorPicker : public QDialog {
    Q_OBJECT
public:
    explicit ColorPicker(QWidget* parent = nullptr);
    
    QColor selectedColor() const { return m_selectedColor; }
    void setSelectedColor(const QColor& color);

private:
    void setupUi();
    
    QColor m_selectedColor;
    ColorGridWidget* m_colorGrid;
    QLabel* m_previewLabel;
    QPushButton* m_okButton;
    QPushButton* m_cancelButton;
};

/**
 * 屏幕取色器（全屏模式）
 * 在屏幕上移动鼠标拾取颜色，点击确认
 */
class ScreenColorPicker : public QWidget {
    Q_OBJECT
public:
    explicit ScreenColorPicker(QWidget* parent = nullptr);
    
signals:
    void colorPicked(const QColor& color, const QPoint& screenPos);
    void cancelled();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    QColor colorAt(const QPoint& globalPos) const;
    void drawMagnifier(QPainter& painter, const QPoint& pos, const QColor& color);
    void drawColorInfo(QPainter& painter, const QPoint& pos, const QColor& color);
    
    QImage m_screenCapture;
    QPoint m_currentPos;
    QColor m_currentColor;
};

/**
 * 颜色网格控件
 */
class ColorGridWidget : public QWidget {
    Q_OBJECT
public:
    explicit ColorGridWidget(QWidget* parent = nullptr);
    
    QColor selectedColor() const { return m_selectedColor; }
    void setSelectedColor(const QColor& color);
    
    // 预设颜色
    static QVector<QColor> presetColors();

signals:
    void colorSelected(const QColor& color);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    void setupGrid();
    
    QVector<QColor> m_colors;
    QColor m_selectedColor;
    int m_cellSize;
    int m_columns;
    QPoint m_hoverCell;
};