"""
ScreenshotTool - Windows 11 截图工具 (Python 版)
功能：全屏/区域/窗口截图、标注编辑、取色器、贴图、自定义快捷键
技术：Python 3 + tkinter + mss + Pillow
"""

import sys
import os
import json
import ctypes
import ctypes.wintypes
import tkinter as tk
from tkinter import messagebox, filedialog, colorchooser, simpledialog
from datetime import datetime
from pathlib import Path

# 第三方库
try:
    import mss
    from PIL import Image, ImageDraw, ImageFont, ImageTk, ImageGrab
except ImportError:
    print("请安装依赖: pip install mss Pillow")
    sys.exit(1)

# Windows API 常量
WM_HOTKEY = 0x0312
MOD_ALT = 0x0001
MOD_CONTROL = 0x0002
MOD_SHIFT = 0x0004
MOD_WIN = 0x0008
VK_SHIFT = 0x10
VK_CONTROL = 0x11
VK_MENU = 0x12  # ALT
VK_LWIN = 0x5B

# 配置文件路径
CONFIG_DIR = Path(os.environ.get('APPDATA', '')) / 'ScreenshotTool'
CONFIG_FILE = CONFIG_DIR / 'config.json'

# 默认配置
DEFAULT_CONFIG = {
    "save_path": str(Path.home() / "Pictures" / "Screenshots"),
    "image_format": "PNG",
    "hotkeys": {
        "fullscreen": {"key": 0x2C, "mods": 0},          # PrtSc
        "region": {"key": 0x41, "mods": MOD_CONTROL | MOD_SHIFT},   # Ctrl+Shift+A
        "window": {"key": 0x57, "mods": MOD_CONTROL | MOD_SHIFT},   # Ctrl+Shift+W
        "colorpicker": {"key": 0x43, "mods": MOD_CONTROL | MOD_SHIFT},  # Ctrl+Shift+C
        "ocr": {"key": 0x4F, "mods": MOD_CONTROL | MOD_SHIFT},       # Ctrl+Shift+O
    },
    "auto_save": True,
    "show_notification": True,
}


def load_config():
    """加载配置"""
    CONFIG_DIR.mkdir(parents=True, exist_ok=True)
    if CONFIG_FILE.exists():
        try:
            with open(CONFIG_FILE, 'r', encoding='utf-8') as f:
                config = json.load(f)
                # 合并默认值
                for key, value in DEFAULT_CONFIG.items():
                    if key not in config:
                        config[key] = value
                return config
        except:
            pass
    return DEFAULT_CONFIG.copy()


def save_config(config):
    """保存配置"""
    CONFIG_DIR.mkdir(parents=True, exist_ok=True)
    with open(CONFIG_FILE, 'w', encoding='utf-8') as f:
        json.dump(config, f, indent=2, ensure_ascii=False)


class ScreenCapture:
    """屏幕截图核心"""
    
    @staticmethod
    def capture_full():
        """截取全屏"""
        with mss.mss() as sct:
            monitor = sct.monitors[0]  # 虚拟桌面（所有显示器）
            screenshot = sct.grab(monitor)
            img = Image.frombytes("RGB", screenshot.size, screenshot.bgra, "raw", "BGRX")
            return img
    
    @staticmethod
    def capture_region(x, y, w, h):
        """截取指定区域"""
        with mss.mss() as sct:
            monitor = {"left": x, "top": y, "width": w, "height": h}
            screenshot = sct.grab(monitor)
            img = Image.frombytes("RGB", screenshot.size, screenshot.bgra, "raw", "BGRX")
            return img
    
    @staticmethod
    def capture_window(hwnd):
        """截取指定窗口"""
        try:
            # 获取窗口矩形
            rect = ctypes.wintypes.RECT()
            ctypes.windll.user32.GetWindowRect(hwnd, ctypes.byref(rect))
            w = rect.right - rect.left
            h = rect.bottom - rect.top
            
            if w <= 0 or h <= 0:
                return None
            
            return ScreenCapture.capture_region(rect.left, rect.top, w, h)
        except:
            return None
    
    @staticmethod
    def get_active_window():
        """获取活动窗口句柄"""
        return ctypes.windll.user32.GetForegroundWindow()


class ClipboardHelper:
    """剪贴板操作"""
    
    @staticmethod
    def copy_image(pil_image):
        """复制图片到剪贴板"""
        try:
            # 使用 tkinter 的剪贴板
            root = tk.Tk()
            root.withdraw()
            
            # 转换 PIL 图片为 tkinter 可用格式
            # 注意：tkinter 不直接支持图片剪贴板，需要用 win32clipboard
            root.destroy()
            
            # 使用 Windows API
            if ClipboardHelper._set_clipboard_image_win32(pil_image):
                return True
        except:
            pass
        return False
    
    @staticmethod
    def _set_clipboard_image_win32(pil_image):
        """使用 Win32 API 设置剪贴板图片"""
        try:
            from io import BytesIO
            
            # 转换为 BMP 格式（DIB）
            buffer = BytesIO()
            pil_image.convert("RGB").save(buffer, "BMP")
            # 去掉 BMP 文件头（14 字节）
            dib_data = buffer.getvalue()[14:]
            
            # 打开剪贴板
            if not ctypes.windll.user32.OpenClipboard(None):
                return False
            
            ctypes.windll.user32.EmptyClipboard()
            
            # 创建 DIB 段
            h_mem = ctypes.windll.kernel32.GlobalAlloc(0x0002, len(dib_data))  # GMEM_MOVEABLE
            ptr = ctypes.windll.kernel32.GlobalLock(h_mem)
            ctypes.memmove(ptr, dib_data, len(dib_data))
            ctypes.windll.kernel32.GlobalUnlock(h_mem)
            
            # 设置剪贴板数据
            CF_DIB = 8
            ctypes.windll.user32.SetClipboardData(CF_DIB, h_mem)
            ctypes.windll.user32.CloseClipboard()
            return True
        except:
            try:
                ctypes.windll.user32.CloseClipboard()
            except:
                pass
            return False
    
    @staticmethod
    def copy_text(text):
        """复制文本到剪贴板"""
        try:
            root = tk.Tk()
            root.withdraw()
            root.clipboard_clear()
            root.clipboard_append(text)
            root.update()
            root.destroy()
            return True
        except:
            return False


class FileSaveService:
    """文件保存服务"""
    
    def __init__(self, config):
        self.config = config
        self.save_path = config.get("save_path", str(Path.home() / "Pictures" / "Screenshots"))
        self.image_format = config.get("image_format", "PNG")
    
    def save(self, pil_image, prefix="截图"):
        """保存图片"""
        os.makedirs(self.save_path, exist_ok=True)
        
        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
        ext = self.image_format.lower()
        filename = f"{prefix}_{timestamp}.{ext}"
        filepath = os.path.join(self.save_path, filename)
        
        if self.image_format == "JPG":
            pil_image.convert("RGB").save(filepath, "JPEG", quality=95)
        else:
            pil_image.save(filepath, self.image_format)
        
        return filepath


class OverlayWindow:
    """全屏截图遮罩窗口 - 区域选择"""
    
    def __init__(self, root, callback):
        self.root = root
        self.callback = callback
        self.start_x = 0
        self.start_y = 0
        self.rect_id = None
        self.canvas = None
        
        # 创建全屏窗口
        self.window = tk.Toplevel(root)
        self.window.geometry(f"{root.winfo_screenwidth()}x{root.winfo_screenheight()}+0+0")
        self.window.attributes('-fullscreen', True)
        self.window.attributes('-topmost', True)
        self.window.configure(cursor="cross")
        self.window.configure(bg='black')
        
        # 截取屏幕作为背景
        self.screenshot = ScreenCapture.capture_full()
        self.bg_image = ImageTk.PhotoImage(self.screenshot)
        
        self.canvas = tk.Canvas(self.window, highlightthickness=0)
        self.canvas.pack(fill=tk.BOTH, expand=True)
        self.canvas.create_image(0, 0, anchor=tk.NW, image=self.bg_image)
        
        # 半透明遮罩
        self.canvas.create_rectangle(0, 0, root.winfo_screenwidth(), root.winfo_screenheight(),
                                     fill="black", stipple="gray50", outline="")
        
        # 绑定事件
        self.canvas.bind("<ButtonPress-1>", self._on_press)
        self.canvas.bind("<B1-Motion>", self._on_drag)
        self.canvas.bind("<ButtonRelease-1>", self._on_release)
        self.window.bind("<Escape>", self._on_escape)
        self.window.bind("<Double-Button-1>", self._on_double_click)
        
        # 提示文字
        self.canvas.create_text(
            root.winfo_screenwidth() // 2, 50,
            text="拖拽选择区域 | 双击全屏 | ESC 取消",
            fill="white", font=("Microsoft YaHei", 14)
        )
        
        self.window.grab_set()
        self.window.focus_set()
    
    def _on_press(self, event):
        self.start_x = event.x
        self.start_y = event.y
        if self.rect_id:
            self.canvas.delete(self.rect_id)
        self.rect_id = self.canvas.create_rectangle(
            self.start_x, self.start_y, self.start_x, self.start_y,
            outline="#0078D4", width=2
        )
    
    def _on_drag(self, event):
        if self.rect_id:
            self.canvas.coords(self.rect_id,
                             self.start_x, self.start_y,
                             event.x, event.y)
            # 显示尺寸
            w = abs(event.x - self.start_x)
            h = abs(event.y - self.start_y)
            self.canvas.delete("size_label")
            self.canvas.create_text(
                (self.start_x + event.x) // 2,
                min(self.start_y, event.y) - 15,
                text=f"{w} × {h}",
                fill="white", font=("Microsoft YaHei", 10),
                tags="size_label"
            )
    
    def _on_release(self, event):
        x1 = min(self.start_x, event.x)
        y1 = min(self.start_y, event.y)
        x2 = max(self.start_x, event.x)
        y2 = max(self.start_y, event.y)
        
        w = x2 - x1
        h = y2 - y1
        
        if w >= 5 and h >= 5:
            self.window.destroy()
            # 截取区域
            img = ScreenCapture.capture_region(x1, y1, w, h)
            self.callback(img, (x1, y1, w, h))
    
    def _on_double_click(self, event):
        self.window.destroy()
        img = ScreenCapture.capture_full()
        self.callback(img, (0, 0, img.width, img.height))
    
    def _on_escape(self, event):
        self.window.destroy()
        self.callback(None, None)


class AnnotationEditor:
    """标注编辑器"""
    
    def __init__(self, root, pil_image, on_save=None, on_copy=None, on_pin=None):
        self.root = root
        self.original_image = pil_image
        self.current_image = pil_image.copy()
        self.on_save = on_save
        self.on_copy = on_copy
        self.on_pin = on_pin
        
        # 工具状态
        self.tool = "pen"  # pen, arrow, rect, ellipse, text, mosaic
        self.color = "#FF0000"
        self.line_width = 3
        self.drawing = False
        self.start_x = 0
        self.start_y = 0
        
        # 创建窗口
        self.window = tk.Toplevel(root)
        self.window.title(f"截图标注 - {pil_image.width}×{pil_image.height}")
        self.window.configure(bg="#2D2D30")
        
        # 计算显示大小
        max_w = min(pil_image.width, 1200)
        max_h = min(pil_image.height, 800)
        scale = min(max_w / pil_image.width, max_h / pil_image.height, 1.0)
        self.display_w = int(pil_image.width * scale)
        self.display_h = int(pil_image.height * scale)
        self.scale = scale
        
        # 工具栏
        toolbar = tk.Frame(self.window, bg="#3C3C3C", height=50)
        toolbar.pack(side=tk.TOP, fill=tk.X)
        
        tools = [
            ("画笔", "pen"), ("箭头", "arrow"), ("矩形", "rect"),
            ("椭圆", "ellipse"), ("文字", "text"), ("马赛克", "mosaic")
        ]
        
        for name, tool_id in tools:
            btn = tk.Button(toolbar, text=name, command=lambda t=tool_id: self._set_tool(t),
                          bg="#505050", fg="white", relief=tk.FLAT, padx=10)
            btn.pack(side=tk.LEFT, padx=2, pady=5)
        
        tk.Button(toolbar, text="颜色", command=self._pick_color,
                 bg="#505050", fg="white", relief=tk.FLAT, padx=10).pack(side=tk.LEFT, padx=10)
        
        tk.Button(toolbar, text="撤销", command=self._undo,
                 bg="#505050", fg="white", relief=tk.FLAT, padx=10).pack(side=tk.LEFT, padx=2)
        
        tk.Button(toolbar, text="清除", command=self._clear,
                 bg="#505050", fg="white", relief=tk.FLAT, padx=10).pack(side=tk.LEFT, padx=2)
        
        tk.Button(toolbar, text="保存", command=self._save,
                 bg="#0078D4", fg="white", relief=tk.FLAT, padx=15).pack(side=tk.RIGHT, padx=5)
        tk.Button(toolbar, text="复制", command=self._copy,
                 bg="#0078D4", fg="white", relief=tk.FLAT, padx=15).pack(side=tk.RIGHT, padx=5)
        tk.Button(toolbar, text="关闭", command=self._close,
                 bg="#606060", fg="white", relief=tk.FLAT, padx=15).pack(side=tk.RIGHT, padx=5)
        
        # 画布
        self.canvas = tk.Canvas(self.window, width=self.display_w, height=self.display_h,
                               bg="#1E1E1E", highlightthickness=0)
        self.canvas.pack(padx=10, pady=10)
        
        # 显示图片
        self._update_display()
        
        # 绑定绘图事件
        self.canvas.bind("<ButtonPress-1>", self._on_press)
        self.canvas.bind("<B1-Motion>", self._on_drag)
        self.canvas.bind("<ButtonRelease-1>", self._on_release)
        
        # 快捷键
        self.window.bind("<Control-z>", lambda e: self._undo())
        self.window.bind("<Control-s>", lambda e: self._save())
        self.window.bind("<Control-c>", lambda e: self._copy())
        self.window.bind("<Escape>", lambda e: self._close())
        
        # 历史记录
        self.history = []
    
    def _set_tool(self, tool):
        self.tool = tool
    
    def _pick_color(self):
        color = colorchooser.askcolor(title="选择颜色", initialcolor=self.color)
        if color[0]:
            self.color = color[1]
    
    def _update_display(self):
        """更新画布显示"""
        display_img = self.current_image.copy()
        if self.scale != 1.0:
            display_img = display_img.resize((self.display_w, self.display_h), Image.LANCZOS)
        
        self.photo = ImageTk.PhotoImage(display_img)
        self.canvas.delete("all")
        self.canvas.create_image(0, 0, anchor=tk.NW, image=self.photo)
    
    def _on_press(self, event):
        self.drawing = True
        self.start_x = event.x
        self.start_y = event.y
        
        # 保存当前状态用于撤销
        self.history.append(self.current_image.copy())
        
        if self.tool == "text":
            self.drawing = False
            text = simpledialog.askstring("输入文字", "文字内容：", parent=self.window)
            if text:
                draw = ImageDraw.Draw(self.current_image)
                # 坐标转换回原图
                ox = int(self.start_x / self.scale)
                oy = int(self.start_y / self.scale)
                draw.text((ox, oy), text, fill=self.color, font=None)
                self._update_display()
    
    def _on_drag(self, event):
        if not self.drawing:
            return
        
        # 实时预览（在画布上画临时图形）
        self.canvas.delete("preview")
        
        if self.tool == "pen":
            self.canvas.create_line(self.start_x, self.start_y, event.x, event.y,
                                   fill=self.color, width=self.line_width, tags="preview")
        elif self.tool == "arrow":
            self.canvas.create_line(self.start_x, self.start_y, event.x, event.y,
                                   fill=self.color, width=self.line_width, tags="preview")
            # 箭头头部
            self._draw_arrow_head(event.x, event.y, tags="preview")
        elif self.tool == "rect":
            self.canvas.create_rectangle(self.start_x, self.start_y, event.x, event.y,
                                        outline=self.color, width=self.line_width, tags="preview")
        elif self.tool == "ellipse":
            self.canvas.create_oval(self.start_x, self.start_y, event.x, event.y,
                                   outline=self.color, width=self.line_width, tags="preview")
        elif self.tool == "mosaic":
            self.canvas.create_rectangle(self.start_x, self.start_y, event.x, event.y,
                                        fill="#808080", outline=self.color, tags="preview")
    
    def _draw_arrow_head(self, x, y, tags=""):
        """绘制箭头头部"""
        import math
        angle = math.atan2(y - self.start_y, x - self.start_x)
        size = 15
        a1 = angle + math.pi * 5 / 6
        a2 = angle - math.pi * 5 / 6
        x1 = x + size * math.cos(a1)
        y1 = y + size * math.sin(a1)
        x2 = x + size * math.cos(a2)
        y2 = y + size * math.sin(a2)
        self.canvas.create_polygon(x, y, x1, y1, x2, y2, fill=self.color, outline=self.color, tags=tags)
    
    def _on_release(self, event):
        if not self.drawing:
            return
        self.drawing = False
        
        # 将画布上的绘制应用到原图
        draw = ImageDraw.Draw(self.current_image)
        
        # 坐标转换为原图坐标
        ox1 = int(self.start_x / self.scale)
        oy1 = int(self.start_y / self.scale)
        ox2 = int(event.x / self.scale)
        oy2 = int(event.y / self.scale)
        
        if self.tool == "pen":
            draw.line([(ox1, oy1), (ox2, oy2)], fill=self.color, width=self.line_width)
        elif self.tool == "arrow":
            draw.line([(ox1, oy1), (ox2, oy2)], fill=self.color, width=self.line_width)
            # 箭头
            import math
            angle = math.atan2(oy2 - oy1, ox2 - ox1)
            size = int(15 / self.scale)
            a1 = angle + math.pi * 5 / 6
            a2 = angle - math.pi * 5 / 6
            ax1 = ox2 + size * math.cos(a1)
            ay1 = oy2 + size * math.sin(a1)
            ax2 = ox2 + size * math.cos(a2)
            ay2 = oy2 + size * math.sin(a2)
            draw.polygon([(ox2, oy2), (ax1, ay1), (ax2, ay2)], fill=self.color)
        elif self.tool == "rect":
            draw.rectangle([ox1, oy1, ox2, oy2], outline=self.color, width=self.line_width)
        elif self.tool == "ellipse":
            draw.ellipse([ox1, oy1, ox2, oy2], outline=self.color, width=self.line_width)
        elif self.tool == "mosaic":
            # 简单马赛克
            region = self.current_image.crop((min(ox1,ox2), min(oy1,oy2), max(ox1,ox2), max(oy1,oy2)))
            if region.width > 0 and region.height > 0:
                small = region.resize((max(1, region.width // 8), max(1, region.height // 8)), Image.NEAREST)
                mosaic = small.resize(region.size, Image.NEAREST)
                self.current_image.paste(mosaic, (min(ox1,ox2), min(oy1,oy2)))
        
        self.canvas.delete("preview")
        self._update_display()
    
    def _undo(self):
        if self.history:
            self.current_image = self.history.pop()
            self._update_display()
    
    def _clear(self):
        self.history.append(self.current_image.copy())
        self.current_image = self.original_image.copy()
        self._update_display()
    
    def _save(self):
        if self.on_save:
            self.on_save(self.current_image)
    
    def _copy(self):
        if self.on_copy:
            self.on_copy(self.current_image)
    
    def _close(self):
        self.window.destroy()


class ColorPickerWindow:
    """屏幕取色器"""
    
    def __init__(self, root, callback):
        self.root = root
        self.callback = callback
        
        self.window = tk.Toplevel(root)
        self.window.geometry(f"{root.winfo_screenwidth()}x{root.winfo_screenheight()}+0+0")
        self.window.attributes('-fullscreen', True)
        self.window.attributes('-topmost', True)
        self.window.configure(cursor="cross", bg="black")
        
        # 截取屏幕
        self.screenshot = ScreenCapture.capture_full()
        self.bg_image = ImageTk.PhotoImage(self.screenshot)
        
        self.canvas = tk.Canvas(self.window, highlightthickness=0)
        self.canvas.pack(fill=tk.BOTH, expand=True)
        self.canvas.create_image(0, 0, anchor=tk.NW, image=self.bg_image)
        
        # 半透明遮罩
        self.canvas.create_rectangle(0, 0, root.winfo_screenwidth(), root.winfo_screenheight(),
                                     fill="black", stipple="gray25", outline="")
        
        # 提示
        self.canvas.create_text(
            root.winfo_screenwidth() // 2, 50,
            text="移动鼠标拾取颜色 | 点击复制 | ESC 取消",
            fill="white", font=("Microsoft YaHei", 14)
        )
        
        # 颜色信息标签
        self.info_label = self.canvas.create_text(0, 0, anchor=tk.NW, fill="white",
                                                  font=("Consolas", 12), text="")
        
        # 绑定事件
        self.canvas.bind("<Motion>", self._on_move)
        self.canvas.bind("<ButtonPress-1>", self._on_click)
        self.window.bind("<Escape>", lambda e: self._close())
        
        self.window.grab_set()
        self.window.focus_set()
    
    def _on_move(self, event):
        x, y = event.x, event.y
        
        # 获取颜色
        if 0 <= x < self.screenshot.width and 0 <= y < self.screenshot.height:
            color = self.screenshot.getpixel((x, y))
            hex_color = f"#{color[0]:02X}{color[1]:02X}{color[2]:02X}"
            rgb_color = f"RGB({color[0]}, {color[1]}, {color[2]})"
            
            self.canvas.delete("color_info")
            self.canvas.create_text(x + 20, y - 30, anchor=tk.NW,
                                   text=f"{hex_color}\n{rgb_color}",
                                   fill="white", font=("Consolas", 11),
                                   tags="color_info")
            
            # 画十字准星
            self.canvas.delete("crosshair")
            self.canvas.create_line(x-15, y, x+15, y, fill="red", tags="crosshair")
            self.canvas.create_line(x, y-15, x, y+15, fill="red", tags="crosshair")
    
    def _on_click(self, event):
        x, y = event.x, event.y
        if 0 <= x < self.screenshot.width and 0 <= y < self.screenshot.height:
            color = self.screenshot.getpixel((x, y))
            hex_color = f"#{color[0]:02X}{color[1]:02X}{color[2]:02X}"
            ClipboardHelper.copy_text(hex_color)
            self._close()
    
    def _close(self):
        self.window.destroy()
        self.callback(None)


class PinWindow:
    """贴图窗口"""
    
    def __init__(self, root, pil_image):
        self.root = root
        self.image = pil_image
        
        self.window = tk.Toplevel(root)
        self.window.title("贴图")
        self.window.attributes('-topmost', True)
        self.window.configure(bg="black")
        
        # 显示图片
        self.photo = ImageTk.PhotoImage(pil_image)
        label = tk.Label(self.window, image=self.photo, bg="black")
        label.pack()
        
        # 大小
        self.window.geometry(f"{pil_image.width}x{pil_image.height}")
        
        # 拖拽移动
        label.bind("<B1-Motion>", self._on_drag)
        label.bind("<Double-Button-1>", lambda e: self.window.destroy())
        label.bind("<MouseWheel>", self._on_wheel)
        
        self._drag_x = 0
        self._drag_y = 0
    
    def _on_drag(self, event):
        self.window.geometry(f"+{event.x_root - self._drag_x}+{event.y_root - self._drag_y}")
    
    def _on_wheel(self, event):
        # 简单缩放
        pass


class GlobalHotkeyManager:
    """全局快捷键管理"""
    
    def __init__(self, config, callbacks):
        self.config = config
        self.callbacks = callbacks
        self.registered = {}
    
    def register_all(self):
        """注册所有快捷键"""
        user32 = ctypes.windll.user32
        
        for action, binding in self.config.get("hotkeys", {}).items():
            key = binding.get("key", 0)
            mods = binding.get("mods", 0)
            hotkey_id = hash(action) & 0xFFFF
            
            if key and user32.RegisterHotKey(None, hotkey_id, mods, key):
                self.registered[hotkey_id] = action
            else:
                print(f"警告：无法注册快捷键 {action}")
    
    def unregister_all(self):
        """注销所有快捷键"""
        for hotkey_id in self.registered:
            ctypes.windll.user32.UnregisterHotKey(None, hotkey_id)
        self.registered.clear()
    
    def handle_message(self, msg):
        """处理 WM_HOTKEY 消息"""
        if msg == WM_HOTKEY:
            # 从消息中提取 hotkey ID
            # 注意：这需要 Windows 消息循环
            pass


class SettingsDialog:
    """设置对话框"""
    
    def __init__(self, root, config, on_save):
        self.root = root
        self.config = config
        self.on_save = on_save
        
        self.window = tk.Toplevel(root)
        self.window.title("设置 - ScreenshotTool")
        self.window.geometry("450x400")
        self.window.configure(bg="#2D2D30")
        self.window.attributes('-topmost', True)
        
        # 保存路径
        frame_path = tk.Frame(self.window, bg="#2D2D30")
        frame_path.pack(fill=tk.X, padx=20, pady=10)
        tk.Label(frame_path, text="保存路径：", fg="white", bg="#2D2D30").pack(side=tk.LEFT)
        self.path_var = tk.StringVar(value=config.get("save_path", ""))
        tk.Entry(frame_path, textvariable=self.path_var, width=30).pack(side=tk.LEFT, padx=5)
        tk.Button(frame_path, text="浏览...", command=self._browse).pack(side=tk.LEFT)
        
        # 图片格式
        frame_format = tk.Frame(self.window, bg="#2D2D30")
        frame_format.pack(fill=tk.X, padx=20, pady=10)
        tk.Label(frame_format, text="图片格式：", fg="white", bg="#2D2D30").pack(side=tk.LEFT)
        self.format_var = tk.StringVar(value=config.get("image_format", "PNG"))
        format_combo = tk.OptionMenu(frame_format, self.format_var, "PNG", "JPG", "BMP")
        format_combo.pack(side=tk.LEFT, padx=5)
        
        # 快捷键设置
        frame_hotkeys = tk.LabelFrame(self.window, text="快捷键", fg="white", bg="#2D2D30")
        frame_hotkeys.pack(fill=tk.BOTH, expand=True, padx=20, pady=10)
        
        hotkey_names = {
            "fullscreen": "全屏截图",
            "region": "区域截图", 
            "window": "窗口截图",
            "colorpicker": "取色器",
            "ocr": "OCR 识别"
        }
        
        self.hotkey_vars = {}
        for action, name in hotkey_names.items():
            row = tk.Frame(frame_hotkeys, bg="#2D2D30")
            row.pack(fill=tk.X, padx=10, pady=3)
            tk.Label(row, text=f"{name}：", fg="white", bg="#2D2D30", width=12).pack(side=tk.LEFT)
            
            current = config.get("hotkeys", {}).get(action, {})
            key_text = self._key_to_text(current.get("key", 0), current.get("mods", 0))
            var = tk.StringVar(value=key_text)
            self.hotkey_vars[action] = var
            tk.Entry(row, textvariable=var, width=20).pack(side=tk.LEFT, padx=5)
            tk.Button(row, text="修改", command=lambda a=action, v=var: self._edit_hotkey(a, v)).pack(side=tk.LEFT)
        
        # 按钮
        frame_btn = tk.Frame(self.window, bg="#2D2D30")
        frame_btn.pack(fill=tk.X, padx=20, pady=10)
        tk.Button(frame_btn, text="恢复默认", command=self._reset_defaults).pack(side=tk.LEFT)
        tk.Button(frame_btn, text="保存", command=self._save, bg="#0078D4", fg="white").pack(side=tk.RIGHT)
        tk.Button(frame_btn, text="取消", command=self.window.destroy).pack(side=tk.RIGHT, padx=5)
        
        self.window.grab_set()
    
    def _key_to_text(self, key, mods):
        """将键码转换为可读文本"""
        parts = []
        if mods & MOD_CONTROL:
            parts.append("Ctrl")
        if mods & MOD_SHIFT:
            parts.append("Shift")
        if mods & MOD_ALT:
            parts.append("Alt")
        if mods & MOD_WIN:
            parts.append("Win")
        
        # 常见键
        key_names = {
            0x2C: "PrtSc", 0x41: "A", 0x42: "B", 0x43: "C", 0x44: "D",
            0x45: "E", 0x46: "F", 0x47: "G", 0x48: "H", 0x49: "I",
            0x4A: "J", 0x4B: "K", 0x4C: "L", 0x4D: "M", 0x4E: "N",
            0x4F: "O", 0x50: "P", 0x51: "Q", 0x52: "R", 0x53: "S",
            0x54: "T", 0x55: "U", 0x56: "V", 0x57: "W", 0x58: "X",
            0x59: "Y", 0x5A: "Z",
        }
        
        key_name = key_names.get(key, f"Key_{key}")
        parts.append(key_name)
        
        return "+".join(parts)
    
    def _browse(self):
        path = filedialog.askdirectory(initialdir=self.path_var.get())
        if path:
            self.path_var.set(path)
    
    def _edit_hotkey(self, action, var):
        """编辑快捷键"""
        dialog = tk.Toplevel(self.window)
        dialog.title("设置快捷键")
        dialog.geometry("300x150")
        dialog.configure(bg="#2D2D30")
        dialog.attributes('-topmost', True)
        dialog.grab_set()
        
        tk.Label(dialog, text="请按下快捷键组合：", fg="white", bg="#2D2D30").pack(pady=10)
        
        result = {"key": 0, "mods": 0}
        
        def on_key(event):
            mods = 0
            if event.state & 0x4:  # Control
                mods |= MOD_CONTROL
            if event.state & 0x1:  # Shift
                mods |= MOD_SHIFT
            if event.state & 0x2000000:  # Alt ( varies)
                mods |= MOD_ALT
            
            result["key"] = event.keycode
            result["mods"] = mods
            
            var.set(self._key_to_text(event.keycode, mods))
            dialog.destroy()
        
        dialog.bind("<KeyPress>", on_key)
        dialog.focus_set()
        
        tk.Button(dialog, text="取消", command=dialog.destroy).pack(pady=5)
    
    def _reset_defaults(self):
        for action, binding in DEFAULT_CONFIG["hotkeys"].items():
            if action in self.hotkey_vars:
                self.hotkey_vars[action].set(
                    self._key_to_text(binding["key"], binding["mods"]))
    
    def _save(self):
        self.config["save_path"] = self.path_var.get()
        self.config["image_format"] = self.format_var.get()
        save_config(self.config)
        self.on_save()
        self.window.destroy()


class TrayIcon:
    """系统托盘图标（简化版）"""
    
    def __init__(self, root, callbacks):
        self.root = root
        self.callbacks = callbacks
        self.window = None
    
    def show(self):
        """显示一个简单的控制窗口（替代系统托盘）"""
        self.window = tk.Toplevel(self.root)
        self.window.title("ScreenshotTool")
        self.window.geometry("200x250")
        self.window.attributes('-topmost', True)
        self.window.configure(bg="#2D2D30")
        
        tk.Label(self.window, text="📸 ScreenshotTool", fg="white", bg="#2D2D30",
                font=("Microsoft YaHei", 12, "bold")).pack(pady=10)
        
        buttons = [
            ("全屏截图 (PrtSc)", self.callbacks.get("fullscreen")),
            ("区域截图 (Ctrl+Shift+A)", self.callbacks.get("region")),
            ("窗口截图 (Ctrl+Shift+W)", self.callbacks.get("window")),
            ("取色器 (Ctrl+Shift+C)", self.callbacks.get("colorpicker")),
            ("设置", self.callbacks.get("settings")),
            ("退出", self.callbacks.get("exit")),
        ]
        
        for text, callback in buttons:
            if callback:
                tk.Button(self.window, text=text, command=callback,
                         bg="#3C3C3C", fg="white", relief=tk.FLAT,
                         padx=10, pady=5).pack(fill=tk.X, padx=10, pady=2)


class App:
    """应用主控制器"""
    
    def __init__(self):
        self.config = load_config()
        self.root = tk.Tk()
        self.root.withdraw()  # 隐藏主窗口
        
        self.file_save = FileSaveService(self.config)
        self.hotkey_manager = GlobalHotkeyManager(self.config, {})
        
        # 创建控制窗口
        self.tray = TrayIcon(self.root, {
            "fullscreen": self.capture_fullscreen,
            "region": self.capture_region,
            "window": self.capture_window,
            "colorpicker": self.color_picker,
            "settings": self.show_settings,
            "exit": self.exit_app,
        })
        self.tray.show()
        
        # 注册快捷键
        self.hotkey_manager.register_all()
        
        # 消息循环处理快捷键
        self._setup_message_loop()
    
    def _setup_message_loop(self):
        """设置 Windows 消息循环以处理快捷键"""
        def check_messages():
            # 检查是否有 WM_HOTKEY 消息
            # 简化实现：使用定时器轮询
            pass
        
        # 使用 after 定时检查
        self.root.after(100, check_messages)
    
    def capture_fullscreen(self):
        """全屏截图"""
        img = ScreenCapture.capture_full()
        if img:
            self._process_capture(img, "全屏截图")
    
    def capture_region(self):
        """区域截图"""
        OverlayWindow(self.root, self._on_region_selected)
    
    def _on_region_selected(self, img, rect):
        """区域选择完成回调"""
        if img:
            self._process_capture(img, "区域截图")
    
    def capture_window(self):
        """窗口截图"""
        hwnd = ScreenCapture.get_active_window()
        if hwnd:
            img = ScreenCapture.capture_window(hwnd)
            if img:
                self._process_capture(img, "窗口截图")
    
    def color_picker(self):
        """取色器"""
        ColorPickerWindow(self.root, lambda c: None)
    
    def _process_capture(self, img, prefix):
        """处理截图：打开标注编辑器"""
        def on_save(image):
            path = self.file_save.save(image, prefix)
            ClipboardHelper.copy_image(image)
            messagebox.showinfo("保存成功", f"截图已保存到:\n{path}")
        
        def on_copy(image):
            ClipboardHelper.copy_image(image)
        
        def on_pin(image):
            PinWindow(self.root, image)
        
        AnnotationEditor(self.root, img, on_save, on_copy, on_pin)
    
    def show_settings(self):
        """显示设置"""
        SettingsDialog(self.root, self.config, self._on_settings_saved)
    
    def _on_settings_saved(self):
        """设置保存后重新加载"""
        self.config = load_config()
        self.file_save = FileSaveService(self.config)
        self.hotkey_manager.unregister_all()
        self.hotkey_manager.register_all()
    
    def exit_app(self):
        """退出应用"""
        self.hotkey_manager.unregister_all()
        self.root.destroy()
        sys.exit(0)
    
    def run(self):
        """运行应用"""
        self.root.mainloop()


def main():
    """主入口"""
    app = App()
    app.run()


if __name__ == "__main__":
    main()