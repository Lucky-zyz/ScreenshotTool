/**
 * ConfigManager - 配置管理器实现
 */

#include "ConfigManager.h"
#include <QStandardPaths>
#include <QDir>
#include <QApplication>
#include <QKeySequence>
#include <QDebug>

ConfigManager::ConfigManager()
    : m_settings(QSettings::IniFormat, QSettings::UserScope,
                 "DeepSeek", "ScreenshotTool")
{
}

QString ConfigManager::savePath() const {
    QString path = m_settings.value(kSavePathKey).toString();
    if (path.isEmpty()) {
        path = defaultSavePath();
    }
    return path;
}

void ConfigManager::setSavePath(const QString& path) {
    m_settings.setValue(kSavePathKey, path);
}

QString ConfigManager::imageFormat() const {
    return m_settings.value(kImageFormatKey, "PNG").toString();
}

void ConfigManager::setImageFormat(const QString& format) {
    m_settings.setValue(kImageFormatKey, format);
}

bool ConfigManager::autoSave() const {
    return m_settings.value(kAutoSaveKey, true).toBool();
}

void ConfigManager::setAutoSave(bool autoSave) {
    m_settings.setValue(kAutoSaveKey, autoSave);
}

bool ConfigManager::startWithWindows() const {
    return m_settings.value(kStartWithWindowsKey, false).toBool();
}

void ConfigManager::setStartWithWindows(bool start) {
    m_settings.setValue(kStartWithWindowsKey, start);
    // TODO: 实际注册/取消开机自启（需要修改注册表或创建快捷方式）
}

bool ConfigManager::showNotification() const {
    return m_settings.value(kShowNotificationKey, true).toBool();
}

void ConfigManager::setShowNotification(bool show) {
    m_settings.setValue(kShowNotificationKey, show);
}

QVector<HotkeyBinding> ConfigManager::hotkeyBindings() const {
    // 如果配置中没有快捷键设置，返回默认值
    if (!m_settings.contains(kHotkeysKey)) {
        return defaultHotkeyBindings();
    }
    
    QVector<HotkeyBinding> bindings;
    
    // 从配置读取
    int count = m_settings.beginReadArray(kHotkeysKey);
    for (int i = 0; i < count; ++i) {
        m_settings.setArrayIndex(i);
        
        HotkeyBinding binding;
        binding.id = m_settings.value("id").toInt();
        binding.description = m_settings.value("description").toString();
        
        QString keyStr = m_settings.value("keySequence").toString();
        QKeySequence seq(keyStr);
        
        if (!seq.isEmpty()) {
            int key = seq[0];
            binding.key = static_cast<Qt::Key>(key & Qt::KeyboardModifierMask);
            binding.modifiers = static_cast<Qt::KeyboardModifiers>(key & ~Qt::KeyboardModifierMask);
            binding.defaultKeySequence = keyStr;
        }
        
        bindings.append(binding);
    }
    m_settings.endArray();
    
    // 如果读取失败，返回默认值
    if (bindings.isEmpty()) {
        return defaultHotkeyBindings();
    }
    
    return bindings;
}

void ConfigManager::setHotkeyBindings(const QVector<HotkeyBinding>& bindings) {
    m_settings.beginWriteArray(kHotkeysKey, bindings.size());
    
    for (int i = 0; i < bindings.size(); ++i) {
        m_settings.setArrayIndex(i);
        
        const auto& binding = bindings[i];
        m_settings.setValue("id", binding.id);
        m_settings.setValue("description", binding.description);
        m_settings.setValue("keySequence", binding.toKeySequence().toString());
    }
    
    m_settings.endArray();
}

QVector<HotkeyBinding> ConfigManager::defaultHotkeyBindings() {
    QVector<HotkeyBinding> bindings;
    
    // 全屏截图：PrtSc
    {
        HotkeyBinding binding;
        binding.id = static_cast<int>(HotkeyId::FullScreen);
        binding.key = Qt::Key_Print;
        binding.modifiers = Qt::NoModifier;
        binding.description = "全屏截图";
        binding.defaultKeySequence = "PrtSc";
        bindings.append(binding);
    }
    
    // 区域截图：Ctrl+Shift+A
    {
        HotkeyBinding binding;
        binding.id = static_cast<int>(HotkeyId::Region);
        binding.key = Qt::Key_A;
        binding.modifiers = Qt::ControlModifier | Qt::ShiftModifier;
        binding.description = "区域截图";
        binding.defaultKeySequence = "Ctrl+Shift+A";
        bindings.append(binding);
    }
    
    // 窗口截图：Ctrl+Shift+W
    {
        HotkeyBinding binding;
        binding.id = static_cast<int>(HotkeyId::Window);
        binding.key = Qt::Key_W;
        binding.modifiers = Qt::ControlModifier | Qt::ShiftModifier;
        binding.description = "窗口截图";
        binding.defaultKeySequence = "Ctrl+Shift+W";
        bindings.append(binding);
    }
    
    // 取色器：Ctrl+Shift+C
    {
        HotkeyBinding binding;
        binding.id = static_cast<int>(HotkeyId::ColorPicker);
        binding.key = Qt::Key_C;
        binding.modifiers = Qt::ControlModifier | Qt::ShiftModifier;
        binding.description = "取色器";
        binding.defaultKeySequence = "Ctrl+Shift+C";
        bindings.append(binding);
    }
    
    // OCR 识别：Ctrl+Shift+O
    {
        HotkeyBinding binding;
        binding.id = static_cast<int>(HotkeyId::Ocr);
        binding.key = Qt::Key_O;
        binding.modifiers = Qt::ControlModifier | Qt::ShiftModifier;
        binding.description = "OCR 识别";
        binding.defaultKeySequence = "Ctrl+Shift+O";
        bindings.append(binding);
    }
    
    return bindings;
}

void ConfigManager::save() const {
    m_settings.sync();
}

void ConfigManager::resetToDefaults() {
    m_settings.clear();
    m_settings.sync();
}

QString ConfigManager::defaultSavePath() {
    // 使用"图片"文件夹
    QString picturesPath = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    QString screenshotPath = picturesPath + "/Screenshots";
    
    // 确保目录存在
    QDir dir;
    if (!dir.exists(screenshotPath)) {
        dir.mkpath(screenshotPath);
    }
    
    return screenshotPath;
}