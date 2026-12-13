/**
 * Toolbar - 标注工具栏
 * 
 * 提供绘图工具选择、颜色、线宽、撤销/重做、保存/复制等操作
 */

#pragma once

#include <QToolBar>
#include <QColor>
#include <QComboBox>
#include <QSpinBox>
#include <QPushButton>
#include <QActionGroup>

// 前向声明
#include "AnnotationEditor.h"

class Toolbar : public QToolBar {
    Q_OBJECT
public:
    explicit Toolbar(QWidget* parent = nullptr);
    
    // 获取当前工具
    AnnotationShape::ShapeType currentTool() const;
    QColor currentColor() const;
    int currentLineWidth() const;

signals:
    void toolChanged(AnnotationShape::ShapeType tool);
    void colorChanged(const QColor& color);
    void lineWidthChanged(int width);
    void undoRequested();
    void redoRequested();
    void clearRequested();
    void saveRequested();
    void copyRequested();
    void pinRequested();
    void closeRequested();

private slots:
    void onToolTriggered(QAction* action);
    void onColorButtonClicked();
    void onLineWidthChanged(int value);

private:
    void setupTools();
    void setupColorPicker();
    void setupActions();
    void updateColorButton();
    
    QActionGroup* m_toolGroup;
    QHash<QAction*, AnnotationShape::ShapeType> m_toolMap;
    
    QPushButton* m_colorButton;
    QSpinBox* m_lineWidthSpin;
    
    QColor m_currentColor;
    AnnotationShape::ShapeType m_currentTool;
};