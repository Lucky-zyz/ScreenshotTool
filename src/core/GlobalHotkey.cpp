/**
 * GlobalHotkey - 全局快捷键管理实现
 */

#include "GlobalHotkey.h"
#include <QDebug>
#include <QApplication>

// 静态实例指针（用于 WndProc 回调）
GlobalHotkey* GlobalHotkey::s_instance = nullptr;

GlobalHotkey::GlobalHotkey(QObject* parent)
    : QObject(parent)
    , m_hwnd(nullptr)
    , m_windowCreated(false)
{
    s_instance = this;
    createMessageWindow();
}

GlobalHotkey::~GlobalHotkey() {
    unregisterAll();
    
    if (m_hwnd) {
        DestroyWindow(m_hwnd);
        m_hwnd = nullptr;
    }
    
    s_instance = nullptr;
}

bool GlobalHotkey::createMessageWindow() {
    // 注册窗口类
    WNDCLASSEXW wc = {0};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.lpszClassName = L"ScreenshotTool_HotkeyWindow";
    
    if (!RegisterClassExW(&wc)) {
        qWarning() << "Failed to register hotkey window class:" << GetLastError();
        return false;
    }
    
    // 创建消息窗口（不需要可见）
    m_hwnd = CreateWindowExW(
        0,
        L"ScreenshotTool_HotkeyWindow",
        L"ScreenshotTool Hotkey Handler",
        WS_MSGFILTER,
        0, 0, 0, 0,
        HWND_MESSAGE,  // 消息专用窗口
        nullptr,
        GetModuleHandle(nullptr),
        nullptr
    );
    
    if (!m_hwnd) {
        qWarning() << "Failed to create hotkey message window:" << GetLastError();
        return false;
    }
    
    // 存储实例指针
    SetWindowLongPtr(m_hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    
    m_windowCreated = true;
    return true;
}

LRESULT CALLBACK GlobalHotkey::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    // 获取实例指针
    GlobalHotkey* self = reinterpret_cast<GlobalHotkey*>(
        GetWindowLongPtr(hwnd, GWLP_USERDATA)
    );
    
    if (self && msg == WM_HOTKEY) {
        self->handleHotkeyMessage(wParam);
        return 0;
    }
    
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

void GlobalHotkey::handleHotkeyMessage(WPARAM wParam) {
    int id = static_cast<int>(wParam);
    
    auto it = m_hotkeys.find(id);
    if (it != m_hotkeys.end() && it->callback) {
        emit hotkeyTriggered(id);
        it->callback();
    }
}

bool GlobalHotkey::registerHotkey(int id, Qt::Key key, Qt::KeyboardModifiers modifiers,
                                   std::function<void()> callback) {
    if (!m_windowCreated) {
        emit registrationFailed(id, "消息窗口未创建");
        return false;
    }
    
    if (key == Qt::Key_NoKey) {
        return false; // 无按键绑定
    }
    
    // 如果已注册，先注销
    if (isRegistered(id)) {
        unregisterHotkey(id);
    }
    
    UINT win32Mods = qtModifiersToWin32(modifiers);
    UINT win32Key = qtKeyToWin32(key);
    
    if (win32Key == 0) {
        emit registrationFailed(id, "无效的按键");
        return false;
    }
    
    // 注册全局快捷键
    BOOL success = RegisterHotKey(m_hwnd, id, win32Mods, win32Key);
    
    HotkeyEntry entry;
    entry.id = id;
    entry.key = key;
    entry.modifiers = modifiers;
    entry.callback = callback;
    entry.registered = success;
    
    m_hotkeys[id] = entry;
    
    if (!success) {
        DWORD error = GetLastError();
        QString reason = (error == 1409) ? "快捷键已被其他程序占用" : 
                         QString("注册失败 (错误码: %1)").arg(error);
        emit registrationFailed(id, reason);
        qWarning() << "Failed to register hotkey" << id << ":" << reason;
    }
    
    return success;
}

void GlobalHotkey::unregisterHotkey(int id) {
    auto it = m_hotkeys.find(id);
    if (it != m_hotkeys.end()) {
        if (it->registered && m_hwnd) {
            UnregisterHotKey(m_hwnd, id);
        }
        m_hotkeys.erase(it);
    }
}

void GlobalHotkey::unregisterAll() {
    for (auto& pair : m_hotkeys) {
        if (pair.second.registered && m_hwnd) {
            UnregisterHotKey(m_hwnd, pair.first);
        }
    }
    m_hotkeys.clear();
}

bool GlobalHotkey::isRegistered(int id) const {
    auto it = m_hotkeys.find(id);
    return it != m_hotkeys.end() && it->registered;
}

int GlobalHotkey::registeredCount() const {
    int count = 0;
    for (const auto& pair : m_hotkeys) {
        if (pair.second.registered) count++;
    }
    return count;
}

UINT GlobalHotkey::qtModifiersToWin32(Qt::KeyboardModifiers mods) {
    UINT win32Mods = 0;
    
    if (mods & Qt::ShiftModifier)    win32Mods |= MOD_SHIFT;
    if (mods & Qt::ControlModifier)  win32Mods |= MOD_CONTROL;
    if (mods & Qt::AltModifier)      win32Mods |= MOD_ALT;
    if (mods & Qt::MetaModifier)     win32Mods |= MOD_WIN;
    
    return win32Mods;
}

UINT GlobalHotkey::qtKeyToWin32(Qt::Key key) {
    // 字母键 A-Z
    if (key >= Qt::Key_A && key <= Qt::Key_Z) {
        return static_cast<UINT>(key);
    }
    
    // 数字键 0-9
    if (key >= Qt::Key_0 && key <= Qt::Key_9) {
        return static_cast<UINT>(key);
    }
    
    // 功能键 F1-F24
    if (key >= Qt::Key_F1 && key <= Qt::Key_F24) {
        return VK_F1 + (key - Qt::Key_F1);
    }
    
    // 特殊键映射
    switch (key) {
        case Qt::Key_Print:      return VK_SNAPSHOT;
        case Qt::Key_Insert:     return VK_INSERT;
        case Qt::Key_Delete:     return VK_DELETE;
        case Qt::Key_Home:       return VK_HOME;
        case Qt::Key_End:        return VK_END;
        case Qt::Key_PageUp:     return VK_PRIOR;
        case Qt::Key_PageDown:   return VK_NEXT;
        case Qt::Key_Up:         return VK_UP;
        case Qt::Key_Down:       return VK_DOWN;
        case Qt::Key_Left:       return VK_LEFT;
        case Qt::Key_Right:      return VK_RIGHT;
        case Qt::Key_Space:      return VK_SPACE;
        case Qt::Key_Escape:     return VK_ESCAPE;
        case Qt::Key_Tab:        return VK_TAB;
        case Qt::Key_Enter:      return VK_RETURN;
        case Qt::Key_Return:     return VK_RETURN;
        case Qt::Key_Backspace:  return VK_BACK;
        case Qt::Key_CapsLock:   return VK_CAPITAL;
        case Qt::Key_NumLock:    return VK_NUMLOCK;
        case Qt::Key_ScrollLock: return VK_SCROLL;
        
        // 小键盘
        case Qt::Key_Multiply:   return VK_MULTIPLY;
        case Qt::Key_Add:        return VK_ADD;
        case Qt::Key_Subtract:   return VK_SUBTRACT;
        case Qt::Key_Divide:     return VK_DIVIDE;
        
        // 媒体键（需要 Windows 8+）
        case Qt::Key_MediaPrevious:  return VK_MEDIA_PREV_TRACK;
        case Qt::Key_MediaNext:      return VK_MEDIA_NEXT_TRACK;
        case Qt::Key_MediaPlay:      return VK_MEDIA_PLAY_PAUSE;
        case Qt::Key_MediaStop:      return VK_MEDIA_STOP;
        
        default:
            return 0;
    }
}