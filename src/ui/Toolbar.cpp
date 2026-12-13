/**
 * Toolbar - 标注工具栏实现
 */

#include "Toolbar.h"
#include "ColorPicker.h"
#include <QToolButton>
#include <QMenu>
#include <QApplication>
#include <QStyle>
#include <QPainter>

Toolbar::Toolbar(QWidget* parent)
    : QToolBar(parent)
    , m_currentColor(QColor(255, 0, 0))
    , m_currentTool(AnnotationShape::Pen)
{
    setMovable(false);
    setFloatable(false);
    setAllowedAreas(Qt::TopToolBarArea);
    
    setupTools();
    addSeparator();
    setupColorPicker();
    addSeparator();
    setupActions();
    
    // 样式
    setStyleSheet(
        "QToolBar {"
        "  background-color: #3C3C3C;"
        "  border: none;"
        "  padding: 4px;"
        "}"
        "QToolButton {"
        "  color: #FFFFFF;"
        "  border: none;"
        "  padding: 6px;"
        "  margin: 2px;"
        "  border-radius: 4px;"
        "}"
        "QToolButton:hover {"
        "  background-color: #505050;"
        "}"
        "QToolButton:checked {"
        "  background-color: #0078D4;"
        "}"
        "QSpinBox {"
        "  color: #FFFFFF;"
        "  background-color: #505050;"
        "  border: 1px solid #606060;"
        "  border-radius: 4px;"
        "  padding: 2px 6px;"
        "}"
    );
}

void Toolbar::setupTools() {
    m_toolGroup = new QActionGroup(this);
    m_toolGroup->setExclusive(true);
    
    // 画笔工具
    QAction* penAction = new QAction(QStringLiteral("✏️ 画笔"), this);
    penAction->setCheckable(true);
    penAction->setChecked(true);
    penAction->setToolTip("画笔工具 (P)");
    m_toolGroup->addAction(penAction);
    m_toolMap[penAction] = AnnotationShape::Pen;
    addAction(penAction);
    
    // 箭头工具
    QAction* arrowAction = new QAction(QStringLiteral("↗ 箭头"), this);
    arrowAction->setCheckable(true);
    arrowAction->setToolTip("箭头工具 (A)");
    m_toolGroup->addAction(arrowAction);
    m_toolMap[arrowAction] = AnnotationShape::Arrow;
    addAction(arrowAction);
    
    // 矩形工具
    QAction* rectAction = new QAction(QStringLiteral("▭ 矩形"), this);
    rectAction->setCheckable(true);
    rectAction->setToolTip("矩形工具 (R)");
    m_toolGroup->addAction(rectAction);
    m_toolMap[rectAction] = AnnotationShape::Rectangle;
    addAction(rectAction);
    
    // 椭圆工具
    QAction* ellipseAction = new QAction(QStringLiteral("◯ 椭圆"), this);
    ellipseAction->setCheckable(true);
    ellipseAction->setToolTip("椭圆工具 (E)");
    m_toolGroup->addAction(ellipseAction);
    m_toolMap[ellipseAction] = AnnotationShape::Ellipse;
    addAction(ellipseAction);
    
    // 马赛克工具
    QAction* mosaicAction = new QAction(QStringLiteral("▦ 马赛克"), this);
    mosaicAction->setCheckable(true);
    mosaicAction->setToolTip("马赛克工具 (M)");
    m_toolGroup->addAction(mosaicAction);
    m_toolMap[mosaicAction] = AnnotationShape::Mosaic;
    addAction(mosaicAction);
    
    // 文字工具
    QAction* textAction = new QAction(QStringLiteral("T 文字"), this);
    textAction->setCheckable(true);
    textAction->setToolTip("文字工具 (T)");
    m_toolGroup->addAction(textAction);
    m_toolMap[textAction] = AnnotationShape::Text;
    addAction(textAction);
    
    // 连接信号
    connect(m_toolGroup, &QActionGroup::triggered, 
            this, &Toolbar::onToolTriggered);
}

void Toolbar::setupColorPicker() {
    // 颜色按钮
    m_colorButton = new QPushButton(this);
    m_colorButton->setFixedSize(32, 32);
    m_colorButton->setToolTip("选择颜色");
    m_colorButton->setCursor(Qt::PointingHandCursor);
    
    // 设置初始颜色
    updateColorButton();
    
    connect(m_colorButton, &QPushButton::clicked, 
            this, &Toolbar::onColorButtonClicked);
    
    // 添加到工具栏
    addWidget(m_colorButton);
    
    // 线宽调节
    m_lineWidthSpin = new QSpinBox(this);
    m_lineWidthSpin->setRange(1, 20);
    m_lineWidthSpin->setValue(3);
    m_lineWidthSpin->setToolTip("线条粗细");
    m_lineWidthSpin->setFixedWidth(60);
    
    connect(m_lineWidthSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &Toolbar::onLineWidthChanged);
    
    addWidget(m_lineWidthSpin);
}

void Toolbar::setupActions() {
    // 撤销
    QAction* undoAction = new QAction(QStringLiteral("↶ 撤销"), this);
    undoAction->setToolTip("撤销 (Ctrl+Z)");
    undoAction->setShortcut(QKeySequence::Undo);
    connect(undoAction, &QAction::triggered, this, &Toolbar::undoRequested);
    addAction(undoAction);
    
    // 重做
    QAction* redoAction = new QAction(QStringLiteral("↷ 重做"), this);
    redoAction->setToolTip("重做 (Ctrl+Y)");
    redoAction->setShortcut(QKeySequence::Redo);
    connect(redoAction, &QAction::triggered, this, &Toolbar::redoRequested);
    addAction(redoAction);
    
    // 清除
    QAction* clearAction = new QAction(QStringLiteral("🗑 清除"), this);
    clearAction->setToolTip("清除所有标注");
    connect(clearAction, &QAction::triggered, this, &Toolbar::clearRequested);
    addAction(clearAction);
    
    addSeparator();
    
    // 保存
    QAction* saveAction = new QAction(QStringLiteral("💾 保存"), this);
    saveAction->setToolTip("保存到文件 (Ctrl+S)");
    saveAction->setShortcut(QKeySequence::Save);
    connect(saveAction, &QAction::triggered, this, &Toolbar::saveRequested);
    addAction(saveAction);
    
    // 复制
    QAction* copyAction = new QAction(QStringLiteral("📋 复制"), this);
    copyAction->setToolTip("复制到剪贴板 (Ctrl+C)");
    copyAction->setShortcut(QKeySequence::Copy);
    connect(copyAction, &QAction::triggered, this, &Toolbar::copyRequested);
    addAction(copyAction);
    
    // 贴图
    QAction* pinAction = new QAction(QStringLiteral("📌 贴图"), this);
    pinAction->setToolTip("固定到屏幕");
    connect(pinAction, &QAction::triggered, this, &Toolbar::pinRequested);
    addAction(pinAction);
    
    addSeparator();
    
    // 关闭
    QAction* closeAction = new QAction(QStringLiteral("✕ 关闭"), this);
    closeAction->setToolTip("关闭编辑器 (ESC)");
    connect(closeAction, &QAction::triggered, this, &Toolbar::closeRequested);
    addAction(closeAction);
}

void Toolbar::onToolTriggered(QAction* action) {
    auto it = m_toolMap.find(action);
    if (it != m_toolMap.end()) {
        m_currentTool = it.value();
        emit toolChanged(m_currentTool);
    }
}

void Toolbar::onColorButtonClicked() {
    ColorPicker picker(this);
    if (picker.exec() == QDialog::Accepted) {
        m_currentColor = picker.selectedColor();
        updateColorButton();
        emit colorChanged(m_currentColor);
    }
}

void Toolbar::onLineWidthChanged(int value) {
    emit lineWidthChanged(value);
}

void Toolbar::updateColorButton() {
    QString style = QString(
        "QPushButton {"
        "  background-color: %1;"
        "  border: 2px solid #FFFFFF;"
        "  border-radius: 4px;"
        "}"
    ).arg(m_currentColor.name());
    
    m_colorButton->setStyleSheet(style);
}

AnnotationShape::ShapeType Toolbar::currentTool() const {
    return m_currentTool;
}

QColor Toolbar::currentColor() const {
    return m_currentColor;
}

int Toolbar::currentLineWidth() const {
    return m_lineWidthSpin ? m_lineWidthSpin->value() : 3;
}