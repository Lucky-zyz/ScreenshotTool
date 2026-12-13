/**
 * PinWindow - 贴图窗口实现
 */

#include "PinWindow.h"
#include <QPainter>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QContextMenuEvent>
#include <QKeyEvent>
#include <QApplication>
#include <QScreen>
#include <QGuiApplication>
#include <QDebug>

PinWindow::PinWindow(const QImage& image, QWidget* parent)
    : QWidget(parent)
    , m_image(image)
    , m_scale(1.0)
    , m_opacity(1.0)
    , m_isDragging(false)
{
    // 窗口属性：置顶、无边框、半透明支持
    setWindowFlags(Qt::FramelessWindowHint | 
                   Qt::WindowStaysOnTopHint | 
                   Qt::Tool);
    
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAttribute(Qt::WA_NoSystemBackground, true);
    
    // 设置窗口大小为图片大小
    if (!m_image.isNull()) {
        resize(m_image.size());
        
        // 居中显示
        QScreen* screen = QGuiApplication::primaryScreen();
        if (screen) {
            QRect screenGeo = screen->availableGeometry();
            move(screenGeo.center() - rect().center());
        }
    }
    
    setupContextMenu();
    
    setWindowTitle("贴图");
    setCursor(Qt::SizeAllCursor);
}

void PinWindow::setupContextMenu() {
    m_contextMenu = new QMenu(this);
    
    // 保存
    QAction* saveAction = m_contextMenu->addAction("💾 保存");
    connect(saveAction, &QAction::triggered, this, [this]() {
        emit saveRequested(m_image);
    });
    
    // 复制
    QAction* copyAction = m_contextMenu->addAction("📋 复制");
    connect(copyAction, &QAction::triggered, this, [this]() {
        emit copyRequested(m_image);
    });
    
    m_contextMenu->addSeparator();
    
    // 透明度调节
    QMenu* opacityMenu = m_contextMenu->addMenu("🔆 透明度");
    for (int i = 100; i >= 30; i -= 10) {
        QAction* action = opacityMenu->addAction(QString("%1%").arg(i));
        connect(action, &QAction::triggered, this, [this, i]() {
            setOpacity(i / 100.0);
        });
    }
    
    m_contextMenu->addSeparator();
    
    // 重置缩放
    QAction* resetAction = m_contextMenu->addAction("🔄 重置缩放");
    connect(resetAction, &QAction::triggered, this, [this]() {
        setScale(1.0);
    });
    
    // 关闭
    QAction* closeAction = m_contextMenu->addAction("❌ 关闭");
    connect(closeAction, &QAction::triggered, this, [this]() {
        emit closed();
        close();
    });
}

void PinWindow::setOpacity(double opacity) {
    m_opacity = qMax(0.3, qMin(1.0, opacity));
    setWindowOpacity(m_opacity);
    update();
}

void PinWindow::setScale(double scale) {
    m_scale = qMax(0.1, qMin(5.0, scale));
    
    if (!m_image.isNull()) {
        QSize newSize = m_image.size() * m_scale;
        resize(newSize);
    }
    
    update();
}

void PinWindow::paintEvent(QPaintEvent* event) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
    
    // 绘制图片
    if (!m_image.isNull()) {
        painter.drawImage(rect(), m_image);
    }
    
    // 绘制边框（提示可拖拽）
    painter.setPen(QPen(QColor(255, 255, 255, 100), 1));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(rect().adjusted(0, 0, -1, -1));
    
    // 绘制缩放比例提示（仅在缩放时显示）
    if (qFuzzyCompare(m_scale, 1.0)) {
        painter.setPen(QColor(255, 255, 255, 150));
        painter.setFont(QFont("Microsoft YaHei", 8));
        painter.drawText(5, height() - 5, 
            QString("%1%").arg(static_cast<int>(m_scale * 100)));
    }
}

void PinWindow::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        m_isDragging = true;
        m_dragOffset = event->globalPos() - frameGeometry().topLeft();
        setCursor(Qt::ClosedHandCursor);
    }
}

void PinWindow::mouseMoveEvent(QMouseEvent* event) {
    if (m_isDragging && (event->buttons() & Qt::LeftButton)) {
        QPoint newPos = event->globalPos() - m_dragOffset;
        move(constrainedPos(newPos));
    }
}

void PinWindow::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        m_isDragging = false;
        setCursor(Qt::SizeAllCursor);
    }
}

void PinWindow::mouseDoubleClickEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        // 双击关闭
        emit closed();
        close();
    }
}

void PinWindow::wheelEvent(QWheelEvent* event) {
    // 滚轮缩放
    int delta = event->angleDelta().y();
    double factor = delta > 0 ? 1.1 : 0.9;
    setScale(m_scale * factor);
}

void PinWindow::contextMenuEvent(QContextMenuEvent* event) {
    m_contextMenu->exec(event->globalPos());
}

void PinWindow::keyPressEvent(QKeyEvent* event) {
    switch (event->key()) {
        case Qt::Key_Escape:
            emit closed();
            close();
            break;
        case Qt::Key_Plus:
        case Qt::Key_Equal:
            setScale(m_scale * 1.1);
            break;
        case Qt::Key_Minus:
            setScale(m_scale * 0.9);
            break;
        case Qt::Key_0:
            setScale(1.0);
            break;
        default:
            QWidget::keyPressEvent(event);
    }
}

QPoint PinWindow::constrainedPos(const QPoint& pos) const {
    // 确保窗口不会完全移出屏幕
    QScreen* screen = QGuiApplication::primaryScreen();
    if (!screen) return pos;
    
    QRect screenGeo = screen->availableGeometry();
    QRect windowGeo(pos, size());
    
    // 限制在屏幕范围内（至少保留 50px 可见）
    int minX = screenGeo.left() - width() + 50;
    int maxX = screenGeo.right() - 50;
    int minY = screenGeo.top() - height() + 50;
    int maxY = screenGeo.bottom() - 50;
    
    return QPoint(
        qMax(minX, qMin(maxX, pos.x())),
        qMax(minY, qMin(maxY, pos.y()))
    );
}