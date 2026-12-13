/**
 * TrayManager - 系统托盘管理器
 * 
 * 功能：
 * - 系统托盘图标
 * - 右键菜单（快捷操作）
 * - 通知气泡
 * - 双击打开设置
 */

#pragma once

#include <QObject>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>

class TrayManager : public QObject {
    Q_OBJECT
public:
    explicit TrayManager(QObject* parent = nullptr);
    ~TrayManager();
    
    void show();
    void hide();
    void showNotification(const QString& title, const QString& message);
    
    // 更新托盘图标（可用于显示状态）
    void setIconState(bool active);

signals:
    void fullScreenCaptureRequested();
    void regionCaptureRequested();
    void windowCaptureRequested();
    void colorPickerRequested();
    void ocrRequested();
    void settingsRequested();
    void exitRequested();

private:
    void setupTray();
    void setupMenu();
    void setupIcons();
    QIcon createIcon(const QColor& color);
    
    QSystemTrayIcon* m_trayIcon;
    QMenu* m_menu;
    
    // 菜单动作
    QAction* m_fullScreenAction;
    QAction* m_regionAction;
    QAction* m_windowAction;
    QAction* m_colorPickerAction;
    QAction* m_ocrAction;
    QAction* m_settingsAction;
    QAction* m_exitAction;
    
    // 图标
    QIcon m_iconNormal;
    QIcon m_iconActive;
};