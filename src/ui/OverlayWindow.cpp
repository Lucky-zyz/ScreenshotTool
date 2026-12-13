/**
 * OverlayWindow - 全屏截图遮罩实现
 */

#include "OverlayWindow.h"
#include "core/ScreenCapture.h"
#include <QPainter>
#include <QApplication>
#include <QScreen>
#include <QGuiApplication>
#include <QWindow>
#include <QDebug>

OverlayWindow::OverlayWindow(QWidget* parent)
    : QWidget(parent)
    , m_isSelecting(false)
    , m_hasSelection(false)
    , m_mode(CaptureMode::Region)
{
    // 窗口属性：全屏、置顶、无边框
    setWindowFlags(Qt::FramelessWindowHint | 
                   Qt::WindowStaysOnTopHint | 
                   Qt::Tool |
                   Qt::BypassWindowManagerHint);
    
    setAttribute(Qt::WA_TranslucentBackground, false);
    setAttribute(Qt::WA_NoSystemBackground, false);
    setCursor(Qt::CrossCursor);
    
    // 捕获屏幕截图作为背景
    m_screenCapture = ScreenCapture::captureVirtualDesktop();
    
    // 设置窗口几何为虚拟桌面大小
    if (!m_screenCapture.isNull()) {
        setGeometry(m_screenCapture.rect());
    }
    
    // 获取鼠标位置用于初始显示
    QPoint globalPos = QCursor::pos();
    m_startPoint = mapFromGlobal(globalPos);
    m_currentPoint = m_startPoint;
}

void OverlayWindow::setCaptureMode(CaptureMode mode) {
    m_mode = mode;
}

void OverlayWindow::paintEvent(QPaintEvent* event) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    
    // 1. 绘制屏幕截图作为背景
    if (!m_screenCapture.isNull()) {
        painter.drawImage(rect(), m_screenCapture);
    } else {
        // 回退：绘制深色背景
        painter.fillRect(rect(), QColor(30, 30, 30));
    }
    
    // 2. 绘制半透明遮罩（覆盖整个屏幕）
    painter.fillRect(rect(), QColor(0, 0, 0, kOverlayAlpha));
    
    // 3. 如果有选区，高亮显示选区
    if (m_hasSelection || m_isSelecting) {
        QRect selection = normalizedSelection();
        
        if (selection.isValid() && !selection.isEmpty()) {
            // 清除选区内的遮罩（显示原始截图）
            painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
            painter.drawImage(selection, m_screenCapture, 
                            QRect(selection.topLeft() - m_screenCapture.rect().topLeft(), 
                                  selection.size()));
            
            // 绘制选区边框
            QPen borderPen(QColor(0, 120, 215), kSelectionBorderWidth);
            painter.setPen(borderPen);
            painter.setBrush(Qt::NoBrush);
            painter.drawRect(selection.adjusted(0, 0, -1, -1));
            
            // 绘制尺寸标签
            drawSizeLabel(painter, selection);
            
            // 绘制工具栏提示
            drawToolbar(painter, selection);
        }
    }
    
    // 4. 绘制放大镜（仅在拖拽选择时）
    if (m_isSelecting && !m_screenCapture.isNull()) {
        drawMagnifier(painter, m_currentPoint);
    }
    
    // 5. 绘制操作提示（无选区时）
    if (!m_hasSelection && !m_isSelecting) {
        painter.setPen(QColor(255, 255, 255, 200));
        painter.setFont(QFont("Microsoft YaHei", 14));
        
        QString hint = "拖拽鼠标选择截图区域  |  双击截取全屏  |  ESC 取消";
        QRect textRect = painter.boundingRect(rect(), Qt::AlignCenter, hint);
        painter.drawText(rect(), Qt::AlignCenter, hint);
    }
}

void OverlayWindow::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        m_isSelecting = true;
        m_hasSelection = false;
        m_startPoint = event->pos();
        m_currentPoint = m_startPoint;
        update();
    } else if (event->button() == Qt::RightButton) {
        // 右键取消
        emit cancelled();
        close();
    }
}

void OverlayWindow::mouseMoveEvent(QMouseEvent* event) {
    if (m_isSelecting) {
        m_currentPoint = event->pos();
        update();
    } else {
        updateCursor(event->pos());
        update(); // 重绘放大镜位置
    }
}

void OverlayWindow::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && m_isSelecting) {
        m_isSelecting = false;
        m_currentPoint = event->pos();
        
        QRect selection = normalizedSelection();
        
        if (selection.isValid() && 
            selection.width() >= kMinSelectionSize && 
            selection.height() >= kMinSelectionSize) {
            // 选区有效，截取图片
            QImage captured = captureSelection();
            
            if (!captured.isNull()) {
                m_hasSelection = true;
                emit regionSelected(selection, captured);
                close();
                return;
            }
        }
        
        // 选区无效，重置
        m_hasSelection = false;
        update();
    }
}

void OverlayWindow::mouseDoubleClickEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        // 双击截取全屏
        QImage fullCapture = ScreenCapture::captureVirtualDesktop();
        if (!fullCapture.isNull()) {
            QRect fullRect(0, 0, fullCapture.width(), fullCapture.height());
            emit regionSelected(fullRect, fullCapture);
        }
        close();
    }
}

void OverlayWindow::keyPressEvent(QKeyEvent* event) {
    switch (event->key()) {
        case Qt::Key_Escape:
            emit cancelled();
            close();
            break;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            // 回车键：如果有选区则确认
            if (m_hasSelection) {
                QImage captured = captureSelection();
                if (!captured.isNull()) {
                    QRect selection = normalizedSelection();
                    emit regionSelected(selection, captured);
                }
                close();
            }
            break;
        default:
            QWidget::keyPressEvent(event);
    }
}

QRect OverlayWindow::normalizedSelection() const {
    if (!m_isSelecting && !m_hasSelection) {
        return QRect();
    }
    
    int x1 = qMin(m_startPoint.x(), m_currentPoint.x());
    int y1 = qMin(m_startPoint.y(), m_currentPoint.y());
    int x2 = qMax(m_startPoint.x(), m_currentPoint.x());
    int y2 = qMax(m_startPoint.y(), m_currentPoint.y());
    
    return QRect(x1, y1, x2 - x1 + 1, y2 - y1 + 1);
}

QImage OverlayWindow::captureSelection() const {
    QRect selection = normalizedSelection();
    if (selection.isEmpty()) {
        return QImage();
    }
    
    // 从缓存的屏幕截图中提取选区
    // 注意：selection 是窗口坐标，需要转换为屏幕坐标
    QPoint globalTopLeft = mapToGlobal(selection.topLeft());
    QRect screenRect(globalTopLeft, selection.size());
    
    // 从缓存截图中裁剪（缓存截图的坐标原点是虚拟桌面左上角）
    QRect cacheRect = screenRect.translated(-m_screenCapture.rect().topLeft());
    
    if (cacheRect.isValid() && 
        cacheRect.left() >= 0 && cacheRect.top() >= 0 &&
        cacheRect.right() < m_screenCapture.width() &&
        cacheRect.bottom() < m_screenCapture.height()) {
        return m_screenCapture.copy(cacheRect);
    }
    
    // 回退：重新截图
    return ScreenCapture::captureRegion(screenRect);
}

void OverlayWindow::drawMagnifier(QPainter& painter, const QPoint& pos) {
    if (m_screenCapture.isNull()) return;
    
    // 放大镜位置（避免超出屏幕）
    int magSize = kMagnifierSize;
    int magX = pos.x() + 20;
    int magY = pos.y() + 20;
    
    // 边界检查
    if (magX + magSize > width()) magX = pos.x() - magSize - 20;
    if (magY + magSize > height()) magY = pos.y() - magSize - 20;
    if (magX < 0) magX = 0;
    if (magY < 0) magY = 0;
    
    QRect magRect(magX, magY, magSize, magSize);
    
    // 绘制放大镜背景
    painter.setPen(QPen(QColor(255, 255, 255, 200), 2));
    painter.setBrush(QColor(0, 0, 0, 180));
    painter.drawRoundedRect(magRect, 4, 4);
    
    // 绘制放大内容
    int zoom = kMagnifierZoom;
    int srcSize = magSize / zoom;
    
    // 计算源区域（屏幕坐标）
    QPoint globalPos = mapToGlobal(pos);
    QRect srcRect(globalPos.x() - srcSize / 2, 
                  globalPos.y() - srcSize / 2, 
                  srcSize, srcSize);
    
    // 转换为缓存截图坐标
    QRect cacheSrcRect = srcRect.translated(-m_screenCapture.rect().topLeft());
    
    if (cacheSrcRect.isValid() &&
        cacheSrcRect.left() >= 0 && cacheSrcRect.top() >= 0 &&
        cacheSrcRect.right() < m_screenCapture.width() &&
        cacheSrcRect.bottom() < m_screenCapture.height()) {
        
        QImage magnified = m_screenCapture.copy(cacheSrcRect).scaled(
            magSize - 4, magSize - 4, 
            Qt::IgnoreAspectRatio, Qt::FastTransformation);
        
        painter.drawImage(QRect(magRect.left() + 2, magRect.top() + 2, 
                               magSize - 4, magSize - 4), magnified);
    }
    
    // 绘制十字准星
    painter.setPen(QPen(QColor(255, 0, 0, 200), 1));
    int centerX = magRect.center().x();
    int centerY = magRect.center().y();
    painter.drawLine(centerX - 10, centerY, centerX + 10, centerY);
    painter.drawLine(centerX, centerY - 10, centerX, centerY + 10);
}

void OverlayWindow::drawSizeLabel(QPainter& painter, const QRect& rect) {
    QString sizeText = QString("%1 × %2").arg(rect.width()).arg(rect.height());
    
    QFont font("Microsoft YaHei", 10, QFont::Bold);
    painter.setFont(font);
    
    QRect textRect = painter.boundingRect(rect, Qt::AlignCenter, sizeText);
    textRect.adjust(-8, -4, 8, 4);
    
    // 背景
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 120, 215, 220));
    painter.drawRoundedRect(textRect, 4, 4);
    
    // 文字
    painter.setPen(QColor(255, 255, 255));
    painter.drawText(textRect, Qt::AlignCenter, sizeText);
}

void OverlayWindow::drawToolbar(QPainter& painter, const QRect& rect) {
    // 在选区下方绘制简易工具提示
    QString toolbarText = "Enter 确认  |  ESC 取消  |  双击全屏";
    
    QFont font("Microsoft YaHei", 9);
    painter.setFont(font);
    
    QRect textRect = painter.boundingRect(
        QRect(rect.left(), rect.bottom() + 5, rect.width(), 25),
        Qt::AlignHCenter | Qt::AlignTop, toolbarText);
    
    // 确保不超出屏幕
    if (textRect.bottom() > height()) {
        textRect.moveTop(rect.top() - 30);
    }
    
    painter.setPen(QColor(255, 255, 255, 180));
    painter.drawText(textRect, Qt::AlignHCenter | Qt::AlignTop, toolbarText);
}

void OverlayWindow::updateCursor(const QPoint& pos) {
    // 根据位置更新光标样式
    Q_UNUSED(pos);
    setCursor(Qt::CrossCursor);
}