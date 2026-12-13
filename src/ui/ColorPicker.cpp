/**
 * ColorPicker - 取色器实现
 */

#include "ColorPicker.h"
#include "core/ScreenCapture.h"
#include <QPainter>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QApplication>
#include <QScreen>
#include <QGuiApplication>
#include <QClipboard>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDebug>

// ========== ColorGridWidget 实现 ==========

QVector<QColor> ColorGridWidget::presetColors() {
    return {
        // 红色系
        QColor(255, 0, 0), QColor(255, 100, 100), QColor(200, 0, 0),
        QColor(139, 0, 0), QColor(255, 60, 60), QColor(255, 150, 150),
        // 橙色系
        QColor(255, 128, 0), QColor(255, 165, 0), QColor(255, 200, 0),
        QColor(255, 215, 0), QColor(255, 140, 0),
        // 黄色系
        QColor(255, 255, 0), QColor(255, 255, 100), QColor(200, 200, 0),
        // 绿色系
        QColor(0, 255, 0), QColor(100, 255, 100), QColor(0, 200, 0),
        QColor(0, 128, 0), QColor(50, 205, 50), QColor(144, 238, 144),
        // 青色系
        QColor(0, 255, 255), QColor(0, 200, 200), QColor(64, 224, 208),
        // 蓝色系
        QColor(0, 0, 255), QColor(100, 100, 255), QColor(0, 0, 200),
        QColor(0, 0, 139), QColor(30, 144, 255), QColor(135, 206, 235),
        // 紫色系
        QColor(128, 0, 128), QColor(160, 32, 240), QColor(200, 100, 255),
        QColor(255, 0, 255), QColor(186, 85, 211),
        // 粉色系
        QColor(255, 105, 180), QColor(255, 182, 193), QColor(255, 20, 147),
        // 黑白灰
        QColor(0, 0, 0), QColor(50, 50, 50), QColor(100, 100, 100),
        QColor(150, 150, 150), QColor(200, 200, 200), QColor(255, 255, 255),
        // 棕色系
        QColor(139, 69, 19), QColor(160, 82, 45), QColor(210, 180, 140),
    };
}

ColorGridWidget::ColorGridWidget(QWidget* parent)
    : QWidget(parent)
    , m_cellSize(28)
    , m_columns(8)
{
    m_colors = presetColors();
    m_selectedColor = QColor(255, 0, 0);
    m_hoverCell = QPoint(-1, -1);
    
    setMinimumSize(m_columns * m_cellSize + 20, 
                   ((m_colors.size() + m_columns - 1) / m_columns) * m_cellSize + 20);
    setCursor(Qt::PointingHandCursor);
}

void ColorGridWidget::setSelectedColor(const QColor& color) {
    m_selectedColor = color;
    update();
}

void ColorGridWidget::paintEvent(QPaintEvent* event) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    
    // 背景
    painter.fillRect(rect(), QColor(60, 60, 60));
    
    // 绘制颜色网格
    for (int i = 0; i < m_colors.size(); ++i) {
        int row = i / m_columns;
        int col = i % m_columns;
        
        QRect cellRect(10 + col * m_cellSize, 10 + row * m_cellSize,
                      m_cellSize - 4, m_cellSize - 4);
        
        // 绘制颜色块
        painter.setPen(QPen(QColor(80, 80, 80), 1));
        painter.setBrush(m_colors[i]);
        painter.drawRoundedRect(cellRect, 4, 4);
        
        // 高亮选中项
        if (m_colors[i] == m_selectedColor) {
            painter.setPen(QPen(QColor(255, 255, 255), 2));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(cellRect, 4, 4);
        }
        
        // 高亮悬停项
        if (QPoint(col, row) == m_hoverCell) {
            painter.setPen(QPen(QColor(200, 200, 200), 1));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(cellRect.adjusted(-2, -2, 2, 2), 6, 6);
        }
    }
}

void ColorGridWidget::mousePressEvent(QMouseEvent* event) {
    int col = (event->pos().x() - 10) / m_cellSize;
    int row = (event->pos().y() - 10) / m_cellSize;
    int index = row * m_columns + col;
    
    if (index >= 0 && index < m_colors.size()) {
        m_selectedColor = m_colors[index];
        emit colorSelected(m_selectedColor);
        update();
    }
}

// ========== ColorPicker 对话框实现 ==========

ColorPicker::ColorPicker(QWidget* parent)
    : QDialog(parent)
    , m_selectedColor(QColor(255, 0, 0))
{
    setupUi();
    
    setWindowTitle("选择颜色");
    setFixedSize(350, 300);
    setStyleSheet(
        "QDialog {"
        "  background-color: #3C3C3C;"
        "}"
        "QLabel {"
        "  color: #FFFFFF;"
        "}"
        "QPushButton {"
        "  background-color: #0078D4;"
        "  color: white;"
        "  border: none;"
        "  padding: 8px 16px;"
        "  border-radius: 4px;"
        "}"
        "QPushButton:hover {"
        "  background-color: #106EBE;"
        "}"
        "QPushButton#cancelButton {"
        "  background-color: #606060;"
        "}"
    );
}

void ColorPicker::setupUi() {
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    
    // 颜色预览
    m_previewLabel = new QLabel(this);
    m_previewLabel->setFixedSize(60, 30);
    m_previewLabel->setStyleSheet(
        QString("background-color: %1; border: 2px solid #FFFFFF; border-radius: 4px;")
        .arg(m_selectedColor.name())
    );
    
    QHBoxLayout* previewLayout = new QHBoxLayout();
    previewLayout->addWidget(m_previewLabel);
    previewLayout->addStretch();
    mainLayout->addLayout(previewLayout);
    
    // 颜色网格
    m_colorGrid = new ColorGridWidget(this);
    connect(m_colorGrid, &ColorGridWidget::colorSelected, this, [this](const QColor& color) {
        m_selectedColor = color;
        m_previewLabel->setStyleSheet(
            QString("background-color: %1; border: 2px solid #FFFFFF; border-radius: 4px;")
            .arg(color.name())
        );
    });
    mainLayout->addWidget(m_colorGrid);
    
    // 按钮
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    
    m_okButton = new QPushButton("确定", this);
    m_okButton->setDefault(true);
    connect(m_okButton, &QPushButton::clicked, this, &QDialog::accept);
    
    m_cancelButton = new QPushButton("取消", this);
    m_cancelButton->setObjectName("cancelButton");
    connect(m_cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_cancelButton);
    buttonLayout->addWidget(m_okButton);
    mainLayout->addLayout(buttonLayout);
}

void ColorPicker::setSelectedColor(const QColor& color) {
    m_selectedColor = color;
    if (m_colorGrid) {
        m_colorGrid->setSelectedColor(color);
    }
    if (m_previewLabel) {
        m_previewLabel->setStyleSheet(
            QString("background-color: %1; border: 2px solid #FFFFFF; border-radius: 4px;")
            .arg(color.name())
        );
    }
}

// ========== ScreenColorPicker 实现 ==========

ScreenColorPicker::ScreenColorPicker(QWidget* parent)
    : QWidget(parent)
{
    setWindowFlags(Qt::FramelessWindowHint | 
                   Qt::WindowStaysOnTopHint | 
                   Qt::Tool |
                   Qt::BypassWindowManagerHint);
    
    setAttribute(Qt::WA_TranslucentBackground, false);
    setCursor(Qt::CrossCursor);
    
    // 捕获屏幕
    m_screenCapture = ScreenCapture::captureVirtualDesktop();
    
    if (!m_screenCapture.isNull()) {
        setGeometry(m_screenCapture.rect());
    }
    
    m_currentPos = mapFromGlobal(QCursor::pos());
    m_currentColor = colorAt(m_currentPos);
}

QColor ScreenColorPicker::colorAt(const QPoint& globalPos) const {
    if (m_screenCapture.isNull()) {
        return QColor();
    }
    
    // 转换为截图坐标
    QPoint localPos = globalPos - m_screenCapture.rect().topLeft();
    
    if (localPos.x() >= 0 && localPos.x() < m_screenCapture.width() &&
        localPos.y() >= 0 && localPos.y() < m_screenCapture.height()) {
        return m_screenCapture.pixelColor(localPos);
    }
    
    return QColor();
}

void ScreenColorPicker::paintEvent(QPaintEvent* event) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    
    // 绘制屏幕截图
    if (!m_screenCapture.isNull()) {
        painter.drawImage(rect(), m_screenCapture);
    }
    
    // 半透明遮罩
    painter.fillRect(rect(), QColor(0, 0, 0, 80));
    
    // 绘制放大镜和颜色信息
    QPoint globalPos = mapToGlobal(m_currentPos);
    m_currentColor = colorAt(globalPos);
    
    drawMagnifier(painter, m_currentPos, m_currentColor);
    drawColorInfo(painter, m_currentPos, m_currentColor);
    
    // 操作提示
    painter.setPen(QColor(255, 255, 255, 200));
    painter.setFont(QFont("Microsoft YaHei", 12));
    painter.drawText(rect(), Qt::AlignTop | Qt::AlignHCenter,
                    "移动鼠标拾取颜色  |  点击复制  |  ESC 取消");
}

void ScreenColorPicker::mouseMoveEvent(QMouseEvent* event) {
    m_currentPos = event->pos();
    update();
}

void ScreenColorPicker::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        QPoint globalPos = mapToGlobal(event->pos());
        QColor color = colorAt(globalPos);
        
        if (color.isValid()) {
            emit colorPicked(color, globalPos);
            
            // 复制颜色值到剪贴板
            QClipboard* clipboard = QApplication::clipboard();
            clipboard->setText(color.name().toUpper());
        }
        
        close();
    } else if (event->button() == Qt::RightButton) {
        emit cancelled();
        close();
    }
}

void ScreenColorPicker::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape) {
        emit cancelled();
        close();
    }
}

void ScreenColorPicker::drawMagnifier(QPainter& painter, const QPoint& pos, const QColor& color) {
    int magSize = 120;
    int magX = pos.x() + 20;
    int magY = pos.y() + 20;
    
    // 边界检查
    if (magX + magSize > width()) magX = pos.x() - magSize - 20;
    if (magY + magSize > height()) magY = pos.y() - magSize - 20;
    
    QRect magRect(magX, magY, magSize, magSize);
    
    // 背景
    painter.setPen(QPen(QColor(255, 255, 255), 2));
    painter.setBrush(QColor(0, 0, 0, 200));
    painter.drawRoundedRect(magRect, 8, 8);
    
    // 放大区域
    if (!m_screenCapture.isNull()) {
        int zoom = 4;
        int srcSize = magSize / zoom;
        QPoint globalPos = mapToGlobal(pos);
        QRect srcRect(globalPos.x() - srcSize / 2, globalPos.y() - srcSize / 2, srcSize, srcSize);
        QRect cacheRect = srcRect.translated(-m_screenCapture.rect().topLeft());
        
        if (cacheRect.isValid() &&
            cacheRect.left() >= 0 && cacheRect.top() >= 0 &&
            cacheRect.right() < m_screenCapture.width() &&
            cacheRect.bottom() < m_screenCapture.height()) {
            
            QImage magnified = m_screenCapture.copy(cacheRect).scaled(
                magSize - 8, magSize - 8, Qt::IgnoreAspectRatio, Qt::FastTransformation);
            painter.drawImage(QRect(magRect.left() + 4, magRect.top() + 4, 
                                   magSize - 8, magSize - 8), magnified);
        }
    }
    
    // 十字准星
    painter.setPen(QPen(QColor(255, 0, 0), 1));
    int cx = magRect.center().x();
    int cy = magRect.center().y();
    painter.drawLine(cx - 15, cy, cx + 15, cy);
    painter.drawLine(cx, cy - 15, cx, cy + 15);
}

void ScreenColorPicker::drawColorInfo(QPainter& painter, const QPoint& pos, const QColor& color) {
    if (!color.isValid()) return;
    
    // 颜色信息框
    QRect infoRect(pos.x() + 20, pos.y() - 60, 180, 50);
    if (infoRect.right() > width()) infoRect.moveRight(pos.x() - 20);
    if (infoRect.top() < 0) infoRect.moveTop(pos.y() + 20);
    
    painter.setPen(QPen(QColor(255, 255, 255), 1));
    painter.setBrush(QColor(0, 0, 0, 220));
    painter.drawRoundedRect(infoRect, 6, 6);
    
    // 颜色块
    QRect colorBlock(infoRect.left() + 8, infoRect.top() + 8, 34, 34);
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    painter.drawRoundedRect(colorBlock, 4, 4);
    
    // 颜色值文本
    painter.setPen(QColor(255, 255, 255));
    painter.setFont(QFont("Consolas", 10));
    
    QString hexStr = color.name().toUpper();
    QString rgbStr = QString("RGB(%1, %2, %3)").arg(color.red()).arg(color.green()).arg(color.blue());
    
    painter.drawText(QRect(infoRect.left() + 48, infoRect.top() + 6, 120, 18),
                    Qt::AlignLeft | Qt::AlignVCenter, hexStr);
    painter.drawText(QRect(infoRect.left() + 48, infoRect.top() + 24, 120, 18),
                    Qt::AlignLeft | Qt::AlignVCenter, rgbStr);
}