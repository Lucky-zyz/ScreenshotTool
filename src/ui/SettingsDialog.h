/**
 * SettingsDialog - 设置对话框
 * 
 * 功能：
 * - 自定义快捷键
 * - 保存路径设置
 * - 图片格式选择
 * - 开机自启设置
 */

#pragma once

#include <QDialog>
#include <QKeySequenceEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QLineEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QHash>
#include <QLabel>

// 前向声明
#include "core/GlobalHotkey.h"

class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    explicit SettingsDialog(QWidget* parent = nullptr);
    
    // 获取设置后的快捷键配置
    QVector<HotkeyBinding> hotkeyBindings() const;
    
    // 应用设置
    void applySettings();

signals:
    void settingsChanged();

private slots:
    void onBrowseSavePath();
    void onResetHotkeys();
    void onOkClicked();
    void onHotkeyEdited();

private:
    void setupUi();
    void setupGeneralTab();
    void setupHotkeyTab();
    void loadCurrentSettings();
    void saveCurrentSettings();
    
    // UI 组件
    QTabWidget* m_tabWidget;
    
    // 常规设置
    QLineEdit* m_savePathEdit;
    QComboBox* m_formatCombo;
    QCheckBox* m_autoSaveCheck;
    QCheckBox* m_startWithWindowsCheck;
    QCheckBox* m_showNotificationCheck;
    
    // 快捷键设置
    QHash<int, QKeySequenceEdit*> m_hotkeyEdits;
    QHash<int, QLabel*> m_hotkeyLabels;
    
    // 当前设置
    QString m_savePath;
    QString m_imageFormat;
    bool m_autoSave;
    bool m_startWithWindows;
    bool m_showNotification;
};