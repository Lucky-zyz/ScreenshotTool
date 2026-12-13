"""
hotkey.py - 全局快捷键（Win32 RegisterHotKey + 消息循环线程）
"""
import ctypes
import ctypes.wintypes
import threading

user32 = ctypes.windll.user32
kernel32 = ctypes.windll.kernel32

WM_HOTKEY = 0x0312
WM_DESTROY = 0x0002

# 窗口类
HOTKEY_CLASS = "ScreenshotToolHotkeyWindow"


class HotkeyManager:
    """全局快捷键管理器"""

    def __init__(self, root, callbacks):
        """
        root: tkinter 主窗口（用于 after 调度）
        callbacks: {action_name: callable}
        """
        self.root = root
        self.callbacks = callbacks
        self.hwnd = None
        self.hotkey_ids = {}  # id -> action
        self.running = False
        self.thread = None
        self._wndproc = None  # 保持引用防止 GC

    def start(self, hotkey_config):
        """注册所有快捷键并启动消息循环"""
        self._create_window()
        if not self.hwnd:
            return False

        # 注册快捷键
        for action, binding in hotkey_config.items():
            key = binding.get("key", 0)
            mods = binding.get("mods", 0)
            if not key:
                continue
            hotkey_id = abs(hash(action)) % 0xBFFF  # 0x0000-0xBFFF
            if user32.RegisterHotKey(self.hwnd, hotkey_id, mods, key):
                self.hotkey_ids[hotkey_id] = action
            else:
                print(f"警告: 无法注册快捷键 {action} (可能冲突)")

        # 启动消息循环线程
        self.running = True
        self.thread = threading.Thread(target=self._message_loop, daemon=True)
        self.thread.start()
        return True

    def _create_window(self):
        """创建隐藏窗口用于接收 WM_HOTKEY"""
        # 注册窗口类
        wc = ctypes.windll.user32.WNDCLASSEXW()
        wc.cbSize = ctypes.sizeof(ctypes.windll.user32.WNDCLASSEXW)
        wc.style = 0
        wc.lpfnWndProc = self._make_wndproc()
        wc.hInstance = kernel32.GetModuleHandleW(None)
        wc.lpszClassName = HOTKEY_CLASS
        wc.hbrBackground = 0
        wc.hCursor = 0
        wc.hIcon = 0

        atom = user32.RegisterClassExW(ctypes.byref(wc))
        if atom == 0:
            # 可能已注册，忽略错误
            pass

        # 创建窗口（不可见）
        self.hwnd = user32.CreateWindowExW(
            0, HOTKEY_CLASS, "Hotkey", 0,
            0, 0, 0, 0,
            0, 0, 0, 0  # hInstance 用 None
        )
        if not self.hwnd:
            # 重试带 hInstance
            self.hwnd = user32.CreateWindowExW(
                0, HOTKEY_CLASS, "Hotkey", 0,
                0, 0, 0, 0,
                kernel32.GetModuleHandleW(None), 0, 0, 0
            )

    def _make_wndproc(self):
        """创建窗口过程回调"""
        WNDPROC = ctypes.WINFUNCTYPE(
            ctypes.c_long,
            ctypes.wintypes.HWND, ctypes.c_uint,
            ctypes.wintypes.WPARAM, ctypes.wintypes.LPARAM
        )

        def wndproc(hwnd, msg, wParam, lParam):
            if msg == WM_HOTKEY:
                self._handle_hotkey(wParam)
                return 0
            elif msg == WM_DESTROY:
                user32.PostQuitMessage(0)
                return 0
            return user32.DefWindowProcW(hwnd, msg, wParam, lParam)

        self._wndproc = WNDPROC(wndproc)  # 保持引用
        return self._wndproc

    def _handle_hotkey(self, hotkey_id):
        """处理快捷键触发"""
        action = self.hotkey_ids.get(hotkey_id)
        if action and action in self.callbacks:
            # 在主线程中执行回调（线程安全）
            self.root.after(0, self.callbacks[action])

    def _message_loop(self):
        """Windows 消息循环（在独立线程中运行）"""
        msg = ctypes.wintypes.MSG()
        while self.running:
            ret = user32.GetMessageW(ctypes.byref(msg), None, 0, 0)
            if ret == 0 or ret == -1:  # WM_QUIT 或错误
                break
            user32.TranslateMessage(ctypes.byref(msg))
            user32.DispatchMessageW(ctypes.byref(msg))

    def stop(self):
        """停止并注销所有快捷键"""
        self.running = False
        for hotkey_id in self.hotkey_ids:
            user32.UnregisterHotKey(self.hwnd, hotkey_id)
        self.hotkey_ids.clear()
        if self.hwnd:
            user32.DestroyWindow(self.hwnd)
            self.hwnd = None
        if self.thread:
            self.thread.join(timeout=1)