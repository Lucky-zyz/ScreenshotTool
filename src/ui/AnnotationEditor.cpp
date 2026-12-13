/**
 * AnnotationEditor - 截图标注编辑器实现
 */

#include "AnnotationEditor.h"
#include "Toolbar.h"
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QApplication>
#include <QClipboard>
#include <QMessageBox>
#include <QInputDialog>
#include <QScrollArea>
#include <QDebug>
#include <cmath>

// ========== AnnotationShape 实现 ==========

void LineShape::draw(QPainter& painter) const {
    QPen pen(m_color, m_lineWidth);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    painter.setPen(pen);
    
    if (m_type == Arrow) {
        // 绘制箭头
        painter.drawLine(start, end);
        
        // 箭头头部
        int arrowSize = m_lineWidth * 4;
        QPointF direction = end - start;
        double angle = std::atan2(direction.y(), direction.x());
        double arrowAngle = M_PI / 6; // 30度
        
        QPointF arrowPoint1 = end - QPointF(
            arrowSize * std::cos(angle - arrowAngle),
            arrowSize * std::sin(angle - arrowAngle));
        QPointF arrowPoint2 = end - QPointF(
            arrowSize * std::cos(angle + arrowAngle),
            arrowSize * std::sin(angle + arrowAngle));
        
        QPolygonF arrowHead;
        arrowHead << end << arrowPoint1 << arrowPoint2;
        painter.setBrush(m_color);
        painter.setPen(Qt::NoPen);
        painter.drawPolygon(arrowHead);
    } else {
        painter.drawLine(start, end);
    }
}

bool LineShape::contains(const QPoint& point) const {
    QRect bounds = boundingRect().adjusted(-5, -5, 5, 5);
    return bounds.contains(point);
}

QRect LineShape::boundingRect() const {
    return QRect(start, end).normalized();
}

std::unique_ptr<AnnotationShape> LineShape::clone() const {
    return std::make_unique<LineShape>(*this);
}

void RectShape::draw(QPainter& painter) const {
    QPen pen(m_color, m_lineWidth);
    pen.setJoinStyle(Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(rect);
}

bool RectShape::contains(const QPoint& point) const {
    return boundingRect().adjusted(-5, -5, 5, 5).contains(point);
}

QRect RectShape::boundingRect() const {
    return rect;
}

std::unique_ptr<AnnotationShape> RectShape::clone() const {
    return std::make_unique<RectShape>(*this);
}

void EllipseShape::draw(QPainter& painter) const {
    QPen pen(m_color, m_lineWidth);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(rect);
}

bool EllipseShape::contains(const QPoint& point) const {
    return boundingRect().adjusted(-5, -5, 5, 5).contains(point);
}

QRect EllipseShape::boundingRect() const {
    return rect;
}

std::unique_ptr<AnnotationShape> EllipseShape::clone() const {
    return std::make_unique<EllipseShape>(*this);
}

void PenShape::draw(QPainter& painter) const {
    if (points.size() < 2) return;
    
    QPen pen(m_color, m_lineWidth);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    
    QPainterPath path;
    path.moveTo(points.first());
    for (int i = 1; i < points.size(); ++i) {
        path.lineTo(points[i]);
    }
    painter.drawPath(path);
}

bool PenShape::contains(const QPoint& point) const {
    return boundingRect().adjusted(-5, -5, 5, 5).contains(point);
}

QRect PenShape::boundingRect() const {
    if (points.isEmpty()) return QRect();
    
    QRect bounds(points.first(), points.first());
    for (const QPoint& p : points) {
        bounds |= QRect(p, p);
    }
    return bounds;
}

std::unique_ptr<AnnotationShape> PenShape::clone() const {
    auto clone = std::make_unique<PenShape>(*this);
    clone->points = points;
    return clone;
}

void TextShape::draw(QPainter& painter) const {
    painter.setFont(font);
    painter.setPen(m_color);
    painter.drawText(position, text);
}

bool TextShape::contains(const QPoint& point) const {
    return boundingRect().contains(point);
}

QRect TextShape::boundingRect() const {
    QFontMetrics fm(font);
    QRect textRect(position, fm.boundingRect(text));
    return textRect;
}

std::unique_ptr<AnnotationShape> TextShape::clone() const {
    return std::make_unique<TextShape>(*this);
}

void MosaicShape::draw(QPainter& painter) const {
    // 马赛克效果：将区域分割为小块，每块取平均色
    if (rect.isEmpty()) return;
    
    QImage mosaicImage = rect.size().isValid() ? 
        QImage(rect.width(), rect.height(), QImage::Format_ARGB32) : QImage();
    
    if (mosaicImage.isNull()) return;
    
    mosaicImage.fill(m_color);
    
    // 简化的马赛克：用棋盘格图案
    QPainter p(&mosaicImage);
    p.setPen(Qt::NoPen);
    
    for (int y = 0; y < rect.height(); y += blockSize) {
        for (int x = 0; x < rect.width(); x += blockSize) {
            bool isDark = ((x / blockSize) + (y / blockSize)) % 2 == 0;
            QColor color = isDark ? m_color.darker(120) : m_color.lighter(120);
            p.fillRect(x, y, blockSize, blockSize, color);
        }
    }
    p.end();
    
    painter.drawImage(rect.topLeft(), mosaicImage);
}

bool MosaicShape::contains(const QPoint& point) const {
    return rect.contains(point);
}

QRect MosaicShape::boundingRect() const {
    return rect;
}

std::unique_ptr<AnnotationShape> MosaicShape::clone() const {
    return std::make_unique<MosaicShape>(*this);
}

// ========== AnnotationEditor 实现 ==========

AnnotationEditor::AnnotationEditor(const QImage& image, QWidget* parent)
    : QWidget(parent)
    , m_originalImage(image)
    , m_currentTool(AnnotationShape::Pen)
    , m_currentColor(QColor(255, 0, 0))
    , m_currentLineWidth(3)
    , m_isDrawing(false)
    , m_scale(1.0)
{
    m_currentFont = QFont("Microsoft YaHei", 12);
    m_currentFont.setBold(true);
    
    setupUi();
    
    setWindowTitle(QString("截图标注 - %1 × %2").arg(image.width()).arg(image.height()));
    resize(qMin(image.width() + 200, 1200), qMin(image.height() + 150, 800));
}

void AnnotationEditor::setupUi() {
    // 创建工具栏
    m_toolbar = new Toolbar(this);
    
    // 连接工具栏信号
    connect(m_toolbar, &Toolbar::toolChanged, this, &AnnotationEditor::setTool);
    connect(m_toolbar, &Toolbar::colorChanged, this, &AnnotationEditor::setColor);
    connect(m_toolbar, &Toolbar::lineWidthChanged, this, &AnnotationEditor::setLineWidth);
    connect(m_toolbar, &Toolbar::undoRequested, this, &AnnotationEditor::undo);
    connect(m_toolbar, &Toolbar::redoRequested, this, &AnnotationEditor::redo);
    connect(m_toolbar, &Toolbar::clearRequested, this, &AnnotationEditor::clearAll);
    connect(m_toolbar, &Toolbar::saveRequested, this, [this]() {
        emit saveRequested(finalImage());
    });
    connect(m_toolbar, &Toolbar::copyRequested, this, [this]() {
        emit copyRequested(finalImage());
    });
    connect(m_toolbar, &Toolbar::pinRequested, this, [this]() {
        emit pinRequested(finalImage());
    });
    connect(m_toolbar, &Toolbar::closeRequested, this, [this]() {
        emit closed();
        close();
    });
    
    setCursor(Qt::CrossCursor);
}

void AnnotationEditor::setTool(AnnotationShape::ShapeType tool) {
    m_currentTool = tool;
    
    // 根据工具设置光标
    switch (tool) {
        case AnnotationShape::Pen:
            setCursor(Qt::CrossCursor);
            break;
        case AnnotationShape::Arrow:
        case AnnotationShape::Rectangle:
        case AnnotationShape::Ellipse:
        case AnnotationShape::Mosaic:
            setCursor(Qt::SizeAllCursor);
            break;
        case AnnotationShape::Text:
            setCursor(Qt::IBeamCursor);
            break;
    }
}

void AnnotationEditor::setColor(const QColor& color) {
    m_currentColor = color;
}

void AnnotationEditor::setLineWidth(int width) {
    m_currentLineWidth = qMax(1, qMin(20, width));
}

void AnnotationEditor::undo() {
    if (!m_shapes.isEmpty()) {
        m_shapes.removeLast();
        update();
    }
}

void AnnotationEditor::redo() {
    // 简化实现：不支持重做
    // 如需支持，需要维护一个 redo 栈
}

void AnnotationEditor::clearAll() {
    m_shapes.clear();
    m_currentShape.reset();
    update();
}

void AnnotationEditor::paintEvent(QPaintEvent* event) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    
    // 背景
    painter.fillRect(rect(), QColor(45, 45, 48));
    
    // 计算图片显示区域（居中）
    QRect imageRect;
    if (!m_originalImage.isNull()) {
        int imgW = m_originalImage.width();
        int imgH = m_originalImage.height();
        int availW = width() - 20;
        int availH = height() - 100; // 预留工具栏空间
        
        // 缩放以适应窗口
        double scaleW = static_cast<double>(availW) / imgW;
        double scaleH = static_cast<double>(availH) / imgH;
        m_scale = qMin(1.0, qMin(scaleW, scaleH));
        
        int displayW = static_cast<int>(imgW * m_scale);
        int displayH = static_cast<int>(imgH * m_scale);
        
        imageRect = QRect(
            (width() - displayW) / 2,
            50 + (availH - displayH) / 2,
            displayW, displayH
        );
        
        // 绘制图片
        painter.drawImage(imageRect, m_originalImage);
        
        // 绘制边框
        painter.setPen(QPen(QColor(100, 100, 100), 1));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(imageRect);
    }
    
    // 绘制所有标注形状
    painter.save();
    if (!imageRect.isNull()) {
        painter.translate(imageRect.topLeft());
        painter.scale(m_scale, m_scale);
    }
    
    for (const auto& shape : m_shapes) {
        shape->draw(painter);
    }
    
    // 绘制当前正在绘制的形状
    if (m_currentShape) {
        m_currentShape->draw(painter);
    }
    
    painter.restore();
    
    // 绘制提示信息
    painter.setPen(QColor(200, 200, 200));
    painter.setFont(QFont("Microsoft YaHei", 9));
    painter.drawText(10, height() - 10, 
        "Ctrl+Z 撤销  |  Ctrl+S 保存  |  Ctrl+C 复制  |  ESC 关闭");
}

void AnnotationEditor::mousePressEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) return;
    
    // 将鼠标坐标转换为图片坐标
    QPoint imgPos = event->pos();
    QRect imageRect;
    if (!m_originalImage.isNull()) {
        int imgW = m_originalImage.width();
        int imgH = m_originalImage.height();
        int availW = width() - 20;
        int availH = height() - 100;
        
        double scaleW = static_cast<double>(availW) / imgW;
        double scaleH = static_cast<double>(availH) / imgH;
        m_scale = qMin(1.0, qMin(scaleW, scaleH));
        
        int displayW = static_cast<int>(imgW * m_scale);
        int displayH = static_cast<int>(imgH * m_scale);
        
        imageRect = QRect(
            (width() - displayW) / 2,
            50 + (availH - displayH) / 2,
            displayW, displayH
        );
    }
    
    if (!imageRect.contains(event->pos())) return;
    
    // 转换为图片坐标
    QPoint imgPoint = (event->pos() - imageRect.topLeft()) / m_scale;
    
    m_isDrawing = true;
    m_drawStart = imgPoint;
    m_drawEnd = imgPoint;
    
    // 创建当前形状
    switch (m_currentTool) {
        case AnnotationShape::Arrow:
        case AnnotationShape::Rectangle:
        case AnnotationShape::Ellipse:
        case AnnotationShape::Mosaic:
            // 这些形状在 mouseMoveEvent 中更新
            break;
            
        case AnnotationShape::Pen: {
            auto pen = std::make_unique<PenShape>(m_currentColor, m_currentLineWidth);
            pen->addPoint(imgPoint);
            m_currentShape = std::move(pen);
            break;
        }
            
        case AnnotationShape::Text: {
            // 文字工具：弹出输入框
            bool ok;
            QString text = QInputDialog::getText(this, "输入文字", "文字内容：",
                QLineEdit::Normal, "", &ok);
            if (ok && !text.isEmpty()) {
                auto textShape = std::make_unique<TextShape>(imgPoint, text, 
                    m_currentColor, m_currentFont);
                m_shapes.push_back(std::move(textShape));
                update();
            }
            m_isDrawing = false;
            break;
        }
    }
    
    update();
}

void AnnotationEditor::mouseMoveEvent(QMouseEvent* event) {
    if (!m_isDrawing) return;
    
    // 转换为图片坐标（需要减去 imageRect 偏移并除以缩放比例）
    QPoint imgPoint = event->pos();
    if (!m_originalImage.isNull()) {
        int imgW = m_originalImage.width();
        int imgH = m_originalImage.height();
        int availW = width() - 20;
        int availH = height() - 100;
        
        double scaleW = static_cast<double>(availW) / imgW;
        double scaleH = static_cast<double>(availH) / imgH;
        m_scale = qMin(1.0, qMin(scaleW, scaleH));
        
        int displayW = static_cast<int>(imgW * m_scale);
        int displayH = static_cast<int>(imgH * m_scale);
        
        QRect imageRect(
            (width() - displayW) / 2,
            50 + (availH - displayH) / 2,
            displayW, displayH
        );
        
        imgPoint = (event->pos() - imageRect.topLeft()) / m_scale;
    }
    
    m_drawEnd = imgPoint;
    
    // 更新当前形状
    switch (m_currentTool) {
        case AnnotationShape::Arrow:
            m_currentShape = std::make_unique<LineShape>(m_drawStart, m_drawEnd,
                AnnotationShape::Arrow, m_currentColor, m_currentLineWidth);
            break;
            
        case AnnotationShape::Rectangle:
            m_currentShape = std::make_unique<RectShape>(
                QRect(m_drawStart, m_drawEnd).normalized(),
                m_currentColor, m_currentLineWidth);
            break;
            
        case AnnotationShape::Ellipse:
            m_currentShape = std::make_unique<EllipseShape>(
                QRect(m_drawStart, m_drawEnd).normalized(),
                m_currentColor, m_currentLineWidth);
            break;
            
        case AnnotationShape::Mosaic:
            m_currentShape = std::make_unique<MosaicShape>(
                QRect(m_drawStart, m_drawEnd).normalized());
            break;
            
        case AnnotationShape::Pen: {
            auto* penShape = dynamic_cast<PenShape*>(m_currentShape.get());
            if (penShape) {
                penShape->addPoint(imgPoint);
            }
            break;
        }
        
        default:
            break;
    }
    
    update();
}

void AnnotationEditor::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton || !m_isDrawing) return;
    
    m_isDrawing = false;
    
    // 将当前形状添加到列表
    if (m_currentShape) {
        // 检查形状是否有效（非空）
        QRect bounds = m_currentShape->boundingRect();
        if (bounds.isValid() && (bounds.width() > 2 || bounds.height() > 2)) {
            m_shapes.push_back(m_currentShape->clone());
        }
        m_currentShape.reset();
    }
    
    update();
}

void AnnotationEditor::keyPressEvent(QKeyEvent* event) {
    // Ctrl+Z: 撤销
    if (event->modifiers() & Qt::ControlModifier) {
        if (event->key() == Qt::Key_Z) {
            undo();
            return;
        }
        if (event->key() == Qt::Key_Y) {
            redo();
            return;
        }
        if (event->key() == Qt::Key_S) {
            emit saveRequested(finalImage());
            return;
        }
        if (event->key() == Qt::Key_C) {
            emit copyRequested(finalImage());
            return;
        }
    }
    
    // ESC: 关闭
    if (event->key() == Qt::Key_Escape) {
        emit closed();
        close();
        return;
    }
    
    QWidget::keyPressEvent(event);
}

void AnnotationEditor::resizeEvent(QResizeEvent* event) {
    update();
    QWidget::resizeEvent(event);
}

QImage AnnotationEditor::finalImage() const {
    return renderImage();
}

QImage AnnotationEditor::renderImage() const {
    if (m_originalImage.isNull()) {
        return QImage();
    }
    
    // 创建副本
    QImage result = m_originalImage.copy();
    
    // 绘制所有标注
    QPainter painter(&result);
    painter.setRenderHint(QPainter::Antialiasing, true);
    
    for (const auto& shape : m_shapes) {
        shape->draw(painter);
    }
    
    // 绘制当前形状（如果正在绘制）
    if (m_currentShape) {
        m_currentShape->draw(painter);
    }
    
    painter.end();
    
    return result;
}