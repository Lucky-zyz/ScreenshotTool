/**
 * ConfigManager - 配置管理器
 * 
 * 使用 QSettings 保存/加载应用配置
 * 支持快捷键、保存路径、图片格式等设置
 */

#pragma once

#include <QSettings>
#include <QVector>
#include <QString>
#include <QKeySequence>

// 前向声明
#include "core/GlobalHotkey.h"

class ConfigManager {
public:
    ConfigManager();
    
    // 保存路径
    QString savePath() const;
    void setSavePath(const QString& path);
    
    // 图片格式 (PNG/JPG/BMP/WEBP)
    QString imageFormat() const;
    void setImageFormat(const QString& format);
    
    // 自动保存
    bool autoSave() const;
    void setAutoSave(bool autoSave);
    
    // 开机自启
    bool startWithWindows() const;
    void setStartWithWindows(bool start);
    
    // 显示通知
    bool showNotification() const;
    void setShowNotification(bool show);
    
    // 快捷键配置
    QVector<HotkeyBinding> hotkeyBindings() const;
    void setHotkeyBindings(const QVector<HotkeyBinding>& bindings);
    
    // 默认快捷键
    static QVector<HotkeyBinding> defaultHotkeyBindings();
    
    // 保存到文件
    void save() const;
    
    // 重置为默认
    void resetToDefaults();
    
    // 获取默认保存路径（图片文件夹）
    static QString defaultSavePath();

private:
    mutable QSettings m_settings;
    
    // 配置键名常量
    static constexpr const char* kSavePathKey = "General/SavePath";
    static constexpr const char* kImageFormatKey = "General/ImageFormat";
    static constexpr const char* kAutoSaveKey = "General/AutoSave";
    static constexpr const char* kStartWithWindowsKey = "General/StartWithWindows";
    static constexpr const char* kShowNotificationKey = "General/ShowNotification";
    static constexpr const char* kHotkeysKey = "Hotkeys/Bindings";
};