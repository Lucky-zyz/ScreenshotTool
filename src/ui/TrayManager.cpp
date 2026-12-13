/**
 * TrayManager - 系统托盘管理器实现
 */

#include "TrayManager.h"
#include <QApplication>
#include <QPainter>
#include <QPixmap>
#include <QTimer>

TrayManager::TrayManager(QObject* parent)
    : QObject(parent)
    , m_trayIcon(nullptr)
    , m_menu(nullptr)
{
    setupIcons();
    setupTray();
    setupMenu();
}

TrayManager::~TrayManager() {
    if (m_trayIcon) {
        m_trayIcon->hide();
    }
}

void TrayManager::setupIcons() {
    // 创建简单图标（蓝色相机图标）
    auto createCameraIcon = [](const QColor& bgColor) -> QIcon {
        QPixmap pixmap(32, 32);
        pixmap.fill(Qt::transparent);
        
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing, true);
        
        // 背景圆
        painter.setPen(Qt::NoPen);
        painter.setBrush(bgColor);
        painter.drawEllipse(2, 2, 28, 28);
        
        // 相机 body
        painter.setBrush(QColor(255, 255, 255, 220));
        painter.drawRoundedRect(6, 10, 20, 14, 3, 3);
        
        // 镜头
        painter.setBrush(bgColor);
        painter.drawEllipse(12, 13, 8, 8);
        
        // 闪光灯
        painter.setBrush(QColor(255, 255, 255, 220));
        painter.drawRoundedRect(10, 7, 12, 4, 2, 2);
        
        return QIcon(pixmap);
    };
    
    m_iconNormal = createCameraIcon(QColor(0, 120, 215));
    m_iconActive = createCameraIcon(QColor(16, 110, 190));
}

void TrayManager::setupTray() {
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        qWarning() << "System tray is not available";
        return;
    }
    
    m_trayIcon = new QSystemTrayIcon(this);
    m_trayIcon->setIcon(m_iconNormal);
    m_trayIcon->setToolTip("ScreenshotTool - 截图工具\n双击打开设置");
}

void TrayManager::setupMenu() {
    m_menu = new QMenu();
    
    // 截图操作
    m_fullScreenAction = m_menu->addAction("🖥 全屏截图 (PrtSc)");
    connect(m_fullScreenAction, &QAction::triggered, 
            this, &TrayManager::fullScreenCaptureRequested);
    
    m_regionAction = m_menu->addAction("⬜ 区域截图 (Ctrl+Shift+A)");
    connect(m_regionAction, &QAction::triggered, 
            this, &TrayManager::regionCaptureRequested);
    
    m_windowAction = m_menu->addAction("🪟 窗口截图 (Ctrl+Shift+W)");
    connect(m_windowAction, &QAction::triggered, 
            this, &TrayManager::windowCaptureRequested);
    
    m_menu->addSeparator();
    
    m_colorPickerAction = m_menu->addAction("🎨 取色器 (Ctrl+Shift+C)");
    connect(m_colorPickerAction, &QAction::triggered, 
            this, &TrayManager::colorPickerRequested);
    
    m_ocrAction = m_menu->addAction("📝 OCR 识别 (Ctrl+Shift+O)");
    connect(m_ocrAction, &QAction::triggered, 
            this, &TrayManager::ocrRequested);
    
    m_menu->addSeparator();
    
    m_settingsAction = m_menu->addAction("⚙ 设置...");
    connect(m_settingsAction, &QAction::triggered, 
            this, &TrayManager::settingsRequested);
    
    m_exitAction = m_menu->addAction("❌ 退出");
    connect(m_exitAction, &QAction::triggered, 
            this, &TrayManager::exitRequested);
    
    if (m_trayIcon) {
        m_trayIcon->setContextMenu(m_menu);
        
        // 双击打开设置
        connect(m_trayIcon, &QSystemTrayIcon::activated, 
                this, [this](QSystemTrayIcon::ActivationReason reason) {
            if (reason == QSystemTrayIcon::DoubleClick) {
                emit settingsRequested();
            }
        });
    }
}

void TrayManager::show() {
    if (m_trayIcon) {
        m_trayIcon->show();
    }
}

void TrayManager::hide() {
    if (m_trayIcon) {
        m_trayIcon->hide();
    }
}

void TrayManager::showNotification(const QString& title, const QString& message) {
    if (m_trayIcon && m_trayIcon->isVisible()) {
        m_trayIcon->showMessage(title, message, m_iconNormal, 3000);
    }
}

void TrayManager::setIconState(bool active) {
    if (m_trayIcon) {
        m_trayIcon->setIcon(active ? m_iconActive : m_iconNormal);
    }
}