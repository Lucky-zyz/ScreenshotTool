"""
hotkey.py - 全局快捷键（Win32 RegisterHotKey）
修复：窗口在消息循环线程内创建；用队列安全分发到主线程
"""
import ctypes
import ctypes.wintypes
import threading
import queue
import traceback

from log import log, log_exception

user32 = ctypes.windll.user32
kernel32 = ctypes.windll.kernel32

WM_HOTKEY = 0x0312

# 键码常量
MOD_ALT = 0x0001
MOD_CONTROL = 0x0002
MOD_SHIFT = 0x0004
MOD_WIN = 0x0008


# 正确定义 WNDCLASSEXW 结构
class WNDCLASSEXW(ctypes.Structure):
    _fields_ = [
        ("cbSize", ctypes.c_uint),
        ("style", ctypes.c_uint),
        ("lpfnWndProc", ctypes.c_void_p),
        ("cbClsExtra", ctypes.c_int),
        ("cbWndExtra", ctypes.c_int),
        ("hInstance", ctypes.wintypes.HINSTANCE),
        ("hIcon", ctypes.wintypes.HANDLE),
        ("hCursor", ctypes.wintypes.HANDLE),
        ("hbrBackground", ctypes.wintypes.HANDLE),
        ("lpszMenuName", ctypes.c_wchar_p),
        ("lpszClassName", ctypes.c_wchar_p),
        ("hIconSm", ctypes.wintypes.HANDLE),
    ]


class HotkeyManager:
    """全局快捷键管理器"""

    def __init__(self, root, callbacks):
        self.root = root
        self.callbacks = callbacks
        self.event_queue = queue.Queue()  # 线程安全的事件队列
        self.hotkey_ids = {}  # id -> action
        self.running = False
        self.thread = None
        self.hwnd = None
        self._registered = False

    def start(self, hotkey_config):
        """注册快捷键并启动消息循环线程"""
        self.running = True
        self.thread = threading.Thread(target=self._run, args=(hotkey_config,), daemon=True)
        self.thread.start()

        # 主线程轮询队列（线程安全分发）
        self._poll_queue()

    def _run(self, hotkey_config):
        """在独立线程中：创建窗口 -> 注册快捷键 -> 消息循环"""
        try:
            self._create_window()
            if not self.hwnd:
                log("ERROR: 无法创建快捷键窗口")
                return

            self._register_hotkeys(hotkey_config)
            self._message_loop()
        except Exception as e:
            log(f"EXCEPTION in hotkey thread: {e}\n{traceback.format_exc()}")

    def _create_window(self):
        """创建隐藏窗口（在本线程内）"""
        h_instance = kernel32.GetModuleHandleW(None)

        # 窗口过程回调（保持引用防 GC）
        WNDPROC = ctypes.WINFUNCTYPE(
            ctypes.c_long,
            ctypes.wintypes.HWND, ctypes.c_uint,
            ctypes.wintypes.WPARAM, ctypes.wintypes.LPARAM
        )

        def wndproc(hwnd, msg, wParam, lParam):
            if msg == WM_HOTKEY:
                hotkey_id = int(wParam) & 0xFFFF
                action = self.hotkey_ids.get(hotkey_id)
                if action:
                    self.event_queue.put(action)  # 线程安全入队
                return 0
            return user32.DefWindowProcW(hwnd, msg, wParam, lParam)

        self._wndproc = WNDPROC(wndproc)

        # 注册窗口类
        wc = WNDCLASSEXW()
        wc.cbSize = ctypes.sizeof(WNDCLASSEXW)
        wc.lpfnWndProc = self._wndproc
        wc.hInstance = h_instance
        wc.lpszClassName = "ScreenshotToolHotkeyWnd"

        atom = user32.RegisterClassExW(ctypes.byref(wc))
        if atom == 0:
            err = kernel32.GetLastError()
            # 错误码 1407 = 类已存在，可忽略
            if err != 1407:
                log(f"RegisterClassEx failed: err={err}")

        # 创建窗口（WS_MSGFILTER 不需要可见）
        self.hwnd = user32.CreateWindowExW(
            0, "ScreenshotToolHotkeyWnd", "Hotkey", 0,
            0, 0, 0, 0,
            h_instance, None, None, None
        )

        if not self.hwnd:
            log(f"CreateWindowEx failed: err={kernel32.GetLastError()}")
        else:
            log(f"窗口创建成功 hwnd={self.hwnd}")

    def _register_hotkeys(self, hotkey_config):
        """注册所有快捷键"""
        for action, binding in hotkey_config.items():
            key = binding.get("key", 0)
            mods = binding.get("mods", 0)
            if not key:
                continue
            hotkey_id = abs(hash(action)) % 0xB000 + 0x1000  # 避免小 ID 冲突
            if user32.RegisterHotKey(self.hwnd, hotkey_id, mods, key):
                self.hotkey_ids[hotkey_id] = action
                log(f"注册快捷键: {action} (id={hotkey_id}, key=0x{key:X}, mods=0x{mods:X})")
            else:
                log(f"注册失败: {action} (可能冲突) err={kernel32.GetLastError()}")

    def _message_loop(self):
        """Windows 消息循环"""
        log("消息循环启动")
        msg = ctypes.wintypes.MSG()
        while self.running:
            ret = user32.GetMessageW(ctypes.byref(msg), None, 0, 0)
            if ret <= 0:  # WM_QUIT (0) 或错误 (-1)
                break
            user32.TranslateMessage(ctypes.byref(msg))
            user32.DispatchMessageW(ctypes.byref(msg))
        log("消息循环结束")

    def _poll_queue(self):
        """主线程轮询事件队列，安全调用回调"""
        try:
            while True:
                action = self.event_queue.get_nowait()
                cb = self.callbacks.get(action)
                if cb:
                    try:
                        cb()
                    except Exception as e:
                        log(f"回调异常 {action}: {e}\n{traceback.format_exc()}")
        except queue.Empty:
            pass
        finally:
            if self.running:
                self.root.after(50, self._poll_queue)

    def stop(self):
        """停止"""
        self.running = False
        for hotkey_id in self.hotkey_ids:
            if self.hwnd:
                user32.UnregisterHotKey(self.hwnd, hotkey_id)
        self.hotkey_ids.clear()
        if self.hwnd:
            user32.PostMessageW(self.hwnd, 0x0012, 0, 0)  # WM_CLOSE
            user32.DestroyWindow(self.hwnd)
            self.hwnd = None
        if self.thread:
            self.thread.join(timeout=2)
        log("快捷键已停止")