"""
pin.py - 贴图窗口（微信式：截图钉在桌面，置顶、可拖拽、缩放）
"""
import tkinter as tk
from PIL import Image, ImageTk


class PinWindow:
    """贴图窗口"""

    def __init__(self, root, pil_image):
        self.root = root
        self.image = pil_image
        self.scale = 1.0

        self.win = tk.Toplevel(root)
        self.win.overrideredirect(True)
        self.win.attributes('-topmost', True)
        self.win.configure(bg="black")

        # 显示图片
        self._update_image()

        # 初始位置：屏幕中央偏右
        sw = self.win.winfo_screenwidth()
        sh = self.win.winfo_screenheight()
        self.win.geometry(f"+{sw - pil_image.width - 50}+{max(50, (sh - pil_image.height) // 2)}")

        # 事件绑定
        self.label.bind("<B1-Motion>", self._on_drag)
        self.label.bind("<Double-Button-1>", lambda e: self._close())
        self.label.bind("<MouseWheel>", self._on_wheel)
        self.label.bind("<Button-3>", self._on_right_click)
        self.win.bind("<Escape>", lambda e: self._close())

        # 拖拽偏移
        self._drag_offset_x = 0
        self._drag_offset_y = 0

        # 右键菜单
        self._create_menu()

    def _update_image(self):
        """更新显示的图片（按缩放比例）"""
        w = max(1, int(self.image.width * self.scale))
        h = max(1, int(self.image.height * self.scale))
        display_img = self.image.resize((w, h), Image.LANCZOS)
        self.photo = ImageTk.PhotoImage(display_img)

        if not hasattr(self, 'label'):
            self.label = tk.Label(self.win, image=self.photo, bg="black",
                                cursor="fleur")
            self.label.pack()
        else:
            self.label.configure(image=self.photo)

        self.win.geometry(f"{w}x{h}")

    def _on_drag(self, event):
        """拖拽移动"""
        x = event.x_root - self._drag_offset_x
        y = event.y_root - self._drag_offset_y
        self.win.geometry(f"+{x}+{y}")

    def _on_wheel(self, event):
        """滚轮缩放"""
        if event.delta > 0:
            self.scale = min(5.0, self.scale * 1.1)
        else:
            self.scale = max(0.2, self.scale * 0.9)
        self._update_image()

    def _on_right_click(self, event):
        """右键菜单"""
        try:
            self.menu.tk_popup(event.x_root, event.y_root)
        finally:
            self.menu.grab_release()

    def _create_menu(self):
        """创建右键菜单"""
        self.menu = tk.Menu(self.win, tearoff=0, bg="#2B2B2B", fg="white")
        self.menu.add_command(label="复制到剪贴板", command=self._copy)
        self.menu.add_command(label="保存", command=self._save)
        self.menu.add_separator()
        self.menu.add_command(label="重置缩放", command=lambda: self._set_scale(1.0))
        self.menu.add_command(label="关闭", command=self._close)

    def _set_scale(self, scale):
        self.scale = scale
        self._update_image()

    def _copy(self):
        from clipboard import ClipboardHelper
        ClipboardHelper.copy_image(self.image)

    def _save(self):
        from config import load_config
        from save import FileSaveService
        config = load_config()
        saver = FileSaveService(config)
        saver.save(self.image, "贴图")

    def _close(self):
        self.win.destroy()