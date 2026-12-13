"""
capture.py - 屏幕捕获与窗口检测
使用 mss 高速截图 + Win32 API 窗口枚举（用于窗口吸附）
"""
import ctypes
import ctypes.wintypes
from mss import mss
from PIL import Image

# Win32 常量
GW_CHILD = 5
GW_ENABLED = 0x00000800
WS_VISIBLE = 0x10000000
WS_EX_TOOLWINDOW = 0x00000080
WS_EX_APPWINDOW = 0x00040000


class RECT(ctypes.Structure):
    _fields_ = [("left", ctypes.c_long), ("top", ctypes.c_long),
                ("right", ctypes.c_long), ("bottom", ctypes.c_long)]


def get_all_windows():
    """枚举所有可见的顶层窗口，返回 [(left, top, right, bottom, title), ...]"""
    windows = []
    user32 = ctypes.windll.user32

    EnumWindows = user32.EnumWindows
    EnumWindowsProc = ctypes.WINFUNCTYPE(ctypes.c_bool, ctypes.wintypes.HWND, ctypes.wintypes.LPARAM)
    GetWindowRect = user32.GetWindowRect
    IsWindowVisible = user32.IsWindowVisible
    GetWindowTextLength = user32.GetWindowTextLengthW
    GetWindowText = user32.GetWindowTextW
    GetWindowLong = user32.GetWindowLongW

    my_pid = ctypes.windll.kernel32.GetCurrentProcessId()
    GetWindowThreadProcessId = user32.GetWindowThreadProcessId

    def enum_handler(hwnd, lParam):
        if not IsWindowVisible(hwnd):
            return True

        # 跳过无标题窗口（通常是工具窗口）
        length = GetWindowTextLength(hwnd)
        if length == 0:
            return True

        # 跳过自己的窗口
        pid = ctypes.wintypes.DWORD()
        GetWindowThreadProcessId(hwnd, ctypes.byref(pid))
        if pid.value == my_pid:
            return True

        # 跳过工具窗口（如任务栏某些元素）
        ex_style = GetWindowLong(hwnd, WS_EX_TOOLWINDOW)
        if ex_style & WS_EX_TOOLWINDOW:
            return True

        rect = RECT()
        if GetWindowRect(hwnd, ctypes.byref(rect)):
            w = rect.right - rect.left
            h = rect.bottom - rect.top
            # 跳过太小的窗口（图标等）和全屏遮罩
            if w < 50 or h < 50:
                return True
            # 跳过接近全屏的窗口（可能是其他遮罩）
            screen_w = user32.GetSystemMetrics(0)
            screen_h = user32.GetSystemMetrics(1)
            if w >= screen_w - 10 and h >= screen_h - 10:
                return True

            title = ctypes.create_unicode_buffer(length + 1)
            GetWindowText(hwnd, title, length + 1)
            windows.append((rect.left, rect.top, rect.right, rect.bottom, title.value))
        return True

    EnumWindows(EnumWindowsProc(enum_handler), 0)
    return windows


def snap_to_window(x, y, threshold=15, windows=None):
    """
    如果点 (x, y) 靠近某个窗口边缘，返回吸附后的窗口矩形 (l, t, r, b)，否则返回 None
    threshold: 吸附阈值（像素）
    """
    if windows is None:
        windows = get_all_windows()

    best = None
    best_dist = threshold

    for (l, t, r, b, title) in windows:
        # 计算点到窗口四条边的距离
        dist_left = abs(x - l) if t <= y <= b else float('inf')
        dist_right = abs(x - r) if t <= y <= b else float('inf')
        dist_top = abs(y - t) if l <= x <= r else float('inf')
        dist_bottom = abs(y - b) if l <= x <= r else float('inf')

        min_dist = min(dist_left, dist_right, dist_top, dist_bottom)
        if min_dist < best_dist:
            best_dist = min_dist
            best = (l, t, r, b)

    return best


class ScreenCapture:
    """屏幕截图"""

    @staticmethod
    def capture_full():
        """截取整个虚拟桌面"""
        with mss.mss() as sct:
            monitor = sct.monitors[0]
            shot = sct.grab(monitor)
            return Image.frombytes("RGB", shot.size, shot.bgra, "raw", "BGRX")

    @staticmethod
    def capture_region(x, y, w, h):
        """截取指定区域"""
        if w <= 0 or h <= 0:
            return None
        with mss.mss() as sct:
            monitor = {"left": int(x), "top": int(y), "width": int(w), "height": int(h)}
            shot = sct.grab(monitor)
            return Image.frombytes("RGB", shot.size, shot.bgra, "raw", "BGRX")

    @staticmethod
    def capture_active_window():
        """截取当前活动窗口"""
        user32 = ctypes.windll.user32
        hwnd = user32.GetForegroundWindow()
        if not hwnd:
            return None
        rect = RECT()
        if not user32.GetWindowRect(hwnd, ctypes.byref(rect)):
            return None
        w = rect.right - rect.left
        h = rect.bottom - rect.top
        if w <= 0 or h <= 0:
            return None
        return ScreenCapture.capture_region(rect.left, rect.top, w, h)

    @staticmethod
    def get_virtual_desktop_rect():
        """获取虚拟桌面矩形 (left, top, width, height)"""
        user32 = ctypes.windll.user32
        left = user32.GetSystemMetrics(76)   # SM_XVIRTUALSCREEN
        top = user32.GetSystemMetrics(77)    # SM_YVIRTUALSCREEN
        width = user32.GetSystemMetrics(78)  # SM_CXVIRTUALSCREEN
        height = user32.GetSystemMetrics(79) # SM_CYVIRTUALSCREEN
        return left, top, width, height