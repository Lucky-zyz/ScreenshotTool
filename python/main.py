"""
main.py - ScreenshotTool 主程序（微信式截图工具）
功能：全屏/区域/窗口截图、就地标注、贴图、取色器、全局快捷键
"""
import sys
import ctypes
import tkinter as tk
from tkinter import messagebox

# DPI 感知（确保坐标与屏幕像素一致）
try:
    ctypes.windll.shcore.SetProcessDpiAwareness(2)  # PER_MONITOR_AWARE_V2
except Exception:
    try:
        ctypes.windll.user32.SetProcessDPIAware()
    except Exception:
        pass

from config import load_config, save_config
from capture import ScreenCapture
from overlay import OverlayWindow
from hotkey import HotkeyManager
from clipboard import ClipboardHelper
from save import FileSaveService
from log import log, log_exception
from PIL import Image

# 全局异常处理：记录日志并提示
def global_excepthook(exc_type, exc_value, exc_tb):
    log_exception(exc_value)
    try:
        import tkinter.messagebox
        tkinter.messagebox.showerror(
            "ScreenshotTool 错误",
            f"发生错误:\n{exc_value}\n\n详情见日志:\n%APPDATA%\\ScreenshotTool\\app.log"
        )
    except:
        pass

sys.excepthook = global_excepthook


class ColorPickerWindow:
    """屏幕取色器（微信式：移动拾色、点击复制）"""

    def __init__(self, root, on_pick=None):
        self.root = root
        self.on_pick = on_pick

        self.win = tk.Toplevel(root)
        self.win.overrideredirect(True)
        self.win.attributes('-topmost', True)
        self.win.configure(bg="#3A3A3A", cursor="cross")

        lx, ty, vw, vh = ScreenCapture.get_virtual_desktop_rect()
        self.win.geometry(f"{vw}x{vh}+{lx}+{ty}")

        try:
            self.screenshot = ScreenCapture.capture_full()
            if self.screenshot is None:
                raise ValueError("截图失败")
        except Exception as e:
            log_exception(e)
            self.screenshot = Image.new("RGB", (max(vw,100), max(vh,100)), "#3A3A3A")
        self.bg_photo = None
        self._refresh()

        self.canvas.bind("<Motion>", self._on_move)
        self.canvas.bind("<ButtonPress-1>", self._on_click)
        self.canvas.bind("<ButtonPress-3>", lambda e: self._close())
        for target in (self.win, self.canvas):
            target.bind("<Escape>", lambda e: self._close())

        # 不锁定输入
        self.win.focus_force()
        self.win.lift()

    def _refresh(self):
        self.canvas = tk.Canvas(self.win, highlightthickness=0, bg="#3A3A3A")
        self.canvas.pack(fill=tk.BOTH, expand=True)
        from PIL import ImageTk
        try:
            self.bg_photo = ImageTk.PhotoImage(self.screenshot)
            self.canvas.create_image(0, 0, anchor=tk.NW, image=self.bg_photo)
            self.canvas.create_rectangle(0, 0, self.screenshot.width, self.screenshot.height,
                                         fill="black", stipple="gray25", outline="")
        except Exception as e:
            log_exception(e)
        self.canvas.create_text(self.screenshot.width // 2, 40,
                               text="移动鼠标拾取颜色 | 点击复制 | ESC/右键 取消",
                               fill="white", font=("Microsoft YaHei", 13))

    def _on_move(self, event):
        x, y = event.x, event.y
        self.canvas.delete("info")
        self.canvas.delete("cross")
        if 0 <= x < self.screenshot.width and 0 <= y < self.screenshot.height:
            color = self.screenshot.getpixel((x, y))
            hex_color = f"#{color[0]:02X}{color[1]:02X}{color[2]:02X}"
            rgb = f"RGB({color[0]}, {color[1]}, {color[2]})"
            # 十字准星
            self.canvas.create_line(x - 15, y, x + 15, y, fill="red", tags="cross")
            self.canvas.create_line(x, y - 15, x, y + 15, fill="red", tags="cross")
            # 颜色信息
            self.canvas.create_rectangle(x + 15, y - 40, x + 160, y,
                                        fill="black", outline="white", tags="info")
            self.canvas.create_text(x + 20, y - 32, anchor=tk.NW,
                                   text=f"{hex_color}\n{rgb}", fill="white",
                                   font=("Consolas", 10), tags="info")
            self._current_color = hex_color

    def _on_click(self, event):
        if hasattr(self, '_current_color'):
            ClipboardHelper.copy_text(self._current_color)
            self._close()

    def _close(self):
        self.win.destroy()
        if self.on_pick:
            self.on_pick()


class ControlPanel:
    """控制面板（替代系统托盘，提供按钮入口）"""

    def __init__(self, root, app):
        self.root = root
        self.app = app

        self.win = tk.Toplevel(root)
        self.win.title("ScreenshotTool")
        self.win.geometry("220x300")
        self.win.attributes('-topmost', True)
        self.win.configure(bg="#2B2B2B")
        self.win.resizable(False, False)

        # 标题
        tk.Label(self.win, text="ScreenshotTool 截图", fg="white", bg="#2B2B2B",
                font=("Microsoft YaHei", 13, "bold")).pack(pady=12)

        buttons = [
            ("区域截图", "Ctrl+Shift+A", app.capture_region),
            ("全屏截图", "PrtSc", app.capture_fullscreen),
            ("窗口截图", "Ctrl+Shift+W", app.capture_window),
            ("取色器", "Ctrl+Shift+C", app.capture_colorpicker),
            ("设置", "", app.show_settings),
            ("退出", "", app.exit),
        ]

        for text, shortcut, cmd in buttons:
            frame = tk.Frame(self.win, bg="#2B2B2B")
            frame.pack(fill=tk.X, padx=12, pady=3)

            is_exit = (text == "退出")
            btn = tk.Button(frame, text=text, command=cmd,
                          bg="#3D3D3D" if not is_exit else "#5A3D3D",
                          fg="white", relief=tk.FLAT,
                          font=("Microsoft YaHei", 10), anchor="w",
                          activebackground="#094771", cursor="hand2")
            btn.pack(side=tk.LEFT, fill=tk.X, expand=True, ipady=4)

            if shortcut:
                tk.Label(frame, text=shortcut, fg="#888", bg="#2B2B2B",
                        font=("Consolas", 8)).pack(side=tk.RIGHT, padx=4)

        # 底部提示
        tk.Label(self.win, text="截图后选区下方出现工具栏", fg="#888", bg="#2B2B2B",
                font=("Microsoft YaHei", 8)).pack(side=tk.BOTTOM, pady=8)

        # 确保窗口可见置顶
        self.win.lift()
        self.win.focus_force()
        self.win.attributes('-topmost', True)

    def hide(self):
        self.win.withdraw()

    def show(self):
        self.win.deiconify()
        self.win.lift()


class SettingsWindow:
    """设置窗口"""

    def __init__(self, root, app):
        self.root = root
        self.app = app
        self.config = load_config()

        self.win = tk.Toplevel(root)
        self.win.title("设置")
        self.win.geometry("420x320")
        self.win.attributes('-topmost', True)
        self.win.configure(bg="#2B2B2B")
        self.win.resizable(False, False)

        # 保存路径
        tk.Label(self.win, text="保存路径:", fg="white", bg="#2B2B2B").pack(anchor="w", padx=20, pady=(15, 2))
        path_frame = tk.Frame(self.win, bg="#2B2B2B")
        path_frame.pack(fill=tk.X, padx=20)
        self.path_var = tk.StringVar(value=self.config.get("save_path", ""))
        tk.Entry(path_frame, textvariable=self.path_var, bg="#3D3D3D", fg="white",
                insertbackground="white").pack(side=tk.LEFT, fill=tk.X, expand=True)
        tk.Button(path_frame, text="浏览", command=self._browse,
                 bg="#3D3D3D", fg="white", relief=tk.FLAT).pack(side=tk.LEFT, padx=4)

        # 图片格式
        tk.Label(self.win, text="图片格式:", fg="white", bg="#2B2B2B").pack(anchor="w", padx=20, pady=(10, 2))
        self.format_var = tk.StringVar(value=self.config.get("image_format", "PNG"))
        fmt_frame = tk.Frame(self.win, bg="#2B2B2B")
        fmt_frame.pack(anchor="w", padx=20)
        for fmt in ["PNG", "JPG"]:
            tk.Radiobutton(fmt_frame, text=fmt, variable=self.format_var, value=fmt,
                          bg="#2B2B2B", fg="white", selectcolor="#3D3D3D",
                          activebackground="#2B2B2B").pack(side=tk.LEFT, padx=5)

        # 按钮
        btn_frame = tk.Frame(self.win, bg="#2B2B2B")
        btn_frame.pack(pady=20)
        tk.Button(btn_frame, text="保存", command=self._save,
                 bg="#0078D4", fg="white", relief=tk.FLAT, padx=20, pady=5).pack(side=tk.LEFT, padx=5)
        tk.Button(btn_frame, text="取消", command=self.win.destroy,
                 bg="#3D3D3D", fg="white", relief=tk.FLAT, padx=20, pady=5).pack(side=tk.LEFT, padx=5)

    def _browse(self):
        from tkinter import filedialog
        path = filedialog.askdirectory(initialdir=self.path_var.get())
        if path:
            self.path_var.set(path)

    def _save(self):
        self.config["save_path"] = self.path_var.get()
        self.config["image_format"] = self.format_var.get()
        save_config(self.config)
        self.app.reload_config()
        self.win.destroy()


class App:
    """应用主控制器"""

    def __init__(self):
        log("=== ScreenshotTool 启动 ===")
        self.config = load_config()
        self.root = tk.Tk()
        self.root.withdraw()  # 隐藏主窗口

        self.saver = FileSaveService(self.config)
        self.hotkey_manager = None
        self.panel = None
        self.active_overlay = None

        # 创建控制面板
        self.panel = ControlPanel(self.root, self)
        log("控制面板已创建")

        # 注册快捷键
        self._register_hotkeys()
        log("初始化完成")

    def _register_hotkeys(self):
        """注册全局快捷键"""
        callbacks = {
            "fullscreen": self.capture_fullscreen,
            "region": self.capture_region,
            "window": self.capture_window,
            "colorpicker": self.capture_colorpicker,
        }
        self.hotkey_manager = HotkeyManager(self.root, callbacks)
        self.hotkey_manager.start(self.config.get("hotkeys", {}))

    def reload_config(self):
        """重新加载配置"""
        self.config = load_config()
        self.saver = FileSaveService(self.config)
        if self.hotkey_manager:
            self.hotkey_manager.stop()
        self._register_hotkeys()

    def _start_overlay(self):
        """启动截图遮罩"""
        if self.active_overlay is not None:
            log("已有遮罩活动，忽略重复触发")
            return

        log("启动区域截图遮罩")
        self.panel.hide()
        self.root.after(80, self._create_overlay)

    def _create_overlay(self):
        """实际创建遮罩窗口"""
        try:
            def on_complete(image):
                self.panel.show()
                self.active_overlay = None

            def on_cancel():
                self.panel.show()
                self.active_overlay = None

            self.active_overlay = OverlayWindow(self.root, on_complete, on_cancel)
            log("遮罩窗口已创建")
        except Exception as e:
            log_exception(e)
            self.panel.show()

    def capture_fullscreen(self):
        """全屏截图"""
        self._start_overlay()

    def capture_region(self):
        """区域截图"""
        self._start_overlay()

    def capture_window(self):
        """窗口截图：直接截取活动窗口"""
        if self.active_overlay is not None:
            return
        self.panel.hide()
        # 延迟一点让面板消失，并给用户时间切换窗口
        self.root.after(150, self._capture_window_impl)

    def _capture_window_impl(self):
        img = ScreenCapture.capture_active_window()
        if img:
            overlay = OverlayWindow(self.root,
                                   lambda i: self.panel.show(),
                                   lambda: self.panel.show())
            self.active_overlay = overlay
            # 直接设置为窗口截图结果并进入标注
            overlay.selection = (0, 0, img.width, img.height)
            overlay.selected_image = img
            overlay.state = "annotating"
            try:
                overlay.canvas.delete(overlay.hint_text)
            except:
                pass
            overlay._refresh_background()
            overlay._show_toolbar()
        else:
            self.panel.show()

    def capture_colorpicker(self):
        """取色器"""
        self.panel.hide()
        ColorPickerWindow(self.root, on_pick=self.panel.show)

    def show_settings(self):
        SettingsWindow(self.root, self)

    def exit(self):
        if self.hotkey_manager:
            self.hotkey_manager.stop()
        self.root.destroy()
        sys.exit(0)

    def run(self):
        self.root.mainloop()


def main():
    app = App()
    app.run()


if __name__ == "__main__":
    main()