/**
 * AnnotationEditor - 截图标注编辑器
 * 
 * 功能：
 * - 显示截图
 * - 绘制工具：箭头、矩形、椭圆、画笔、文字、马赛克
 * - 颜色选择、线条粗细调整
 * - 撤销/重做
 * - 保存/复制/贴图
 */

#pragma once

#include <QWidget>
#include <QImage>
#include <QVector>
#include <QUndoStack>
#include <QColor>
#include <QPoint>
#include <QFont>

// 前向声明
class Toolbar;

/**
 * 标注形状基类
 */
class AnnotationShape {
public:
    enum ShapeType {
        Arrow,
        Rectangle,
        Ellipse,
        Pen,
        Text,
        Mosaic
    };
    
    AnnotationShape(ShapeType type, const QColor& color, int lineWidth)
        : m_type(type), m_color(color), m_lineWidth(lineWidth) {}
    
    virtual ~AnnotationShape() = default;
    
    ShapeType type() const { return m_type; }
    QColor color() const { return m_color; }
    int lineWidth() const { return m_lineWidth; }
    
    virtual void draw(QPainter& painter) const = 0;
    virtual bool contains(const QPoint& point) const = 0;
    virtual QRect boundingRect() const = 0;
    virtual std::unique_ptr<AnnotationShape> clone() const = 0;
    
protected:
    ShapeType m_type;
    QColor m_color;
    int m_lineWidth;
};

/**
 * 具体形状类
 */
class LineShape : public AnnotationShape {
public:
    QPoint start, end;
    
    LineShape(const QPoint& s, const QPoint& e, ShapeType type, 
              const QColor& color, int lineWidth)
        : AnnotationShape(type, color, lineWidth), start(s), end(e) {}
    
    void draw(QPainter& painter) const override;
    bool contains(const QPoint& point) const override;
    QRect boundingRect() const override;
    std::unique_ptr<AnnotationShape> clone() const override;
};

class RectShape : public AnnotationShape {
public:
    QRect rect;
    
    RectShape(const QRect& r, const QColor& color, int lineWidth)
        : AnnotationShape(Rectangle, color, lineWidth), rect(r) {}
    
    void draw(QPainter& painter) const override;
    bool contains(const QPoint& point) const override;
    QRect boundingRect() const override;
    std::unique_ptr<AnnotationShape> clone() const override;
};

class EllipseShape : public AnnotationShape {
public:
    QRect rect;
    
    EllipseShape(const QRect& r, const QColor& color, int lineWidth)
        : AnnotationShape(Ellipse, color, lineWidth), rect(r) {}
    
    void draw(QPainter& painter) const override;
    bool contains(const QPoint& point) const override;
    QRect boundingRect() const override;
    std::unique_ptr<AnnotationShape> clone() const override;
};

class PenShape : public AnnotationShape {
public:
    QVector<QPoint> points;
    
    PenShape(const QColor& color, int lineWidth)
        : AnnotationShape(Pen, color, lineWidth) {}
    
    void addPoint(const QPoint& p) { points.append(p); }
    
    void draw(QPainter& painter) const override;
    bool contains(const QPoint& point) const override;
    QRect boundingRect() const override;
    std::unique_ptr<AnnotationShape> clone() const override;
};

class TextShape : public AnnotationShape {
public:
    QPoint position;
    QString text;
    QFont font;
    
    TextShape(const QPoint& pos, const QString& text, 
              const QColor& color, const QFont& font)
        : AnnotationShape(Text, color, 1), position(pos), text(text), font(font) {}
    
    void draw(QPainter& painter) const override;
    bool contains(const QPoint& point) const override;
    QRect boundingRect() const override;
    std::unique_ptr<AnnotationShape> clone() const override;
};

class MosaicShape : public AnnotationShape {
public:
    QRect rect;
    int blockSize;
    
    MosaicShape(const QRect& r, int blockSize = 8)
        : AnnotationShape(Mosaic, QColor(128, 128, 128), 1), 
          rect(r), blockSize(blockSize) {}
    
    void draw(QPainter& painter) const override;
    bool contains(const QPoint& point) const override;
    QRect boundingRect() const override;
    std::unique_ptr<AnnotationShape> clone() const override;
};

/**
 * 标注编辑器主窗口
 */
class AnnotationEditor : public QWidget {
    Q_OBJECT
public:
    explicit AnnotationEditor(const QImage& image, QWidget* parent = nullptr);
    
    // 获取最终图片（含标注）
    QImage finalImage() const;
    
    // 工具操作
    void setTool(AnnotationShape::ShapeType tool);
    void setColor(const QColor& color);
    void setLineWidth(int width);
    void undo();
    void redo();
    void clearAll();

signals:
    void saveRequested(const QImage& image);
    void copyRequested(const QImage& image);
    void pinRequested(const QImage& image);
    void closed();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void setupUi();
    void drawCurrentShape(QPainter& painter);
    QImage renderImage() const;
    
    QImage m_originalImage;       // 原始截图
    QVector<std::unique_ptr<AnnotationShape>> m_shapes;  // 已完成的标注
    std::unique_ptr<AnnotationShape> m_currentShape;     // 正在绘制的标注
    
    // 工具状态
    AnnotationShape::ShapeType m_currentTool;
    QColor m_currentColor;
    int m_currentLineWidth;
    QFont m_currentFont;
    
    // 绘制状态
    QPoint m_drawStart;
    QPoint m_drawEnd;
    bool m_isDrawing;
    
    // UI 组件
    Toolbar* m_toolbar;
    
    // 显示缩放
    double m_scale;
    QPoint m_scrollOffset;
};