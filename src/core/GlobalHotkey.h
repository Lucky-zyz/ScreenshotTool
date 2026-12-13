/**
 * GlobalHotkey - 全局快捷键管理模块
 * 
 * 使用 Win32 RegisterHotKey API 注册全局快捷键
 * 支持自定义快捷键配置
 */

#pragma once

#include <QObject>
#include <QHash>
#include <QKeySequence>
#include <functional>
#include <windows.h>

/**
 * 快捷键 ID 枚举
 */
enum class HotkeyId {
    FullScreen = 1,    // 全屏截图
    Region = 2,        // 区域截图
    Window = 3,        // 窗口截图
    ColorPicker = 4,   // 取色器
    Ocr = 5,           // OCR 识别
    Pin = 6,           // 贴图
    Custom = 100       // 自定义快捷键起始 ID
};

/**
 * 快捷键绑定信息
 */
struct HotkeyBinding {
    int id;
    Qt::Key key;
    Qt::KeyboardModifiers modifiers;
    QString description;
    QString defaultKeySequence;  // 如 "Ctrl+Shift+A"
    
    // 转换为 QKeySequence
    QKeySequence toKeySequence() const {
        return QKeySequence(key, modifiers);
    }
    
    // 从 QKeySequence 解析
    static HotkeyBinding fromKeySequence(int id, const QKeySequence& seq, const QString& desc = "") {
        HotkeyBinding binding;
        binding.id = id;
        binding.description = desc;
        
        if (seq.isEmpty()) {
            binding.key = Qt::Key_NoKey;
            binding.modifiers = Qt::NoModifier;
            return binding;
        }
        
        int key = seq[0];
        binding.key = static_cast<Qt::Key>(key & Qt::KeyboardModifierMask);
        binding.modifiers = static_cast<Qt::KeyboardModifiers>(key & ~Qt::KeyboardModifierMask);
        binding.defaultKeySequence = seq.toString();
        
        return binding;
    }
};

/**
 * 全局快捷键管理器
 * 
 * 使用 Win32 RegisterHotKey 注册系统级快捷键
 * 通过消息窗口接收 WM_HOTKEY 消息
 */
class GlobalHotkey : public QObject {
    Q_OBJECT
public:
    explicit GlobalHotkey(QObject* parent = nullptr);
    ~GlobalHotkey();
    
    /**
     * 注册快捷键
     * @param id 快捷键 ID（HotkeyId 枚举值）
     * @param key 按键
     * @param modifiers 修饰键
     * @param callback 触发时的回调函数
     * @return 是否注册成功
     */
    bool registerHotkey(int id, Qt::Key key, Qt::KeyboardModifiers modifiers, 
                        std::function<void()> callback);
    
    /**
     * 注销指定快捷键
     */
    void unregisterHotkey(int id);
    
    /**
     * 注销所有快捷键
     */
    void unregisterAll();
    
    /**
     * 检查快捷键是否已注册
     */
    bool isRegistered(int id) const;
    
    /**
     * 获取已注册的快捷键数量
     */
    int registeredCount() const;
    
    /**
     * 将 Qt 修饰键转换为 Win32 修饰键
     */
    static UINT qtModifiersToWin32(Qt::KeyboardModifiers mods);
    
    /**
     * 将 Qt 按键转换为 Win32 虚拟键码
     */
    static UINT qtKeyToWin32(Qt::Key key);

signals:
    /**
     * 快捷键被触发
     */
    void hotkeyTriggered(int id);
    
    /**
     * 快捷键注册失败
     */
    void registrationFailed(int id, QString reason);

private:
    struct HotkeyEntry {
        int id;
        Qt::Key key;
        Qt::KeyboardModifiers modifiers;
        std::function<void()> callback;
        bool registered;
    };
    
    // Win32 窗口过程（静态回调）
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    
    // 创建消息窗口
    bool createMessageWindow();
    
    // 处理 WM_HOTKEY 消息
    void handleHotkeyMessage(WPARAM wParam);
    
    QHash<int, HotkeyEntry> m_hotkeys;
    HWND m_hwnd;
    bool m_windowCreated;
    
    // 用于在 WndProc 中访问实例
    static GlobalHotkey* s_instance;
};