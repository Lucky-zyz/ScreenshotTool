"""
overlay.py - 微信式截图遮罩：选区 + 窗口吸附 + 就地标注 + 浮动工具栏
"""
import tkinter as tk
from tkinter import colorchooser
from PIL import Image, ImageDraw, ImageTk, ImageFont

from capture import ScreenCapture, snap_to_window, get_all_windows
from log import log, log_exception

# 工具类型
TOOLS = ["rect", "ellipse", "arrow", "line", "pen", "text", "mosaic", "highlight"]

# 微信风格配色
COLOR_BG_DIM = (0, 0, 0)
COLOR_ACCENT = "#0078D4"
COLOR_TOOLBAR_BG = "#2B2B2B"
COLOR_TOOLBAR_FG = "#E0E0E0"
COLOR_HOVER = "#3D3D3D"
COLOR_ACTIVE = "#094771"

# 默认标注颜色（微信常用红）
DEFAULT_COLORS = ["#FF0000", "#FF7C00", "#FFD800", "#00B42A", "#0078D4", "#7B5CFF", "#FF5C8D", "#FFFFFF", "#000000"]


class Toolbar:
    """选区下方浮现的工具栏（微信式）"""

    def __init__(self, overlay, x, y, width):
        self.overlay = overlay
        self.x = x
        self.y = y
        self.width = width

        self.win = tk.Toplevel(overlay.root)
        self.win.overrideredirect(True)  # 无边框
        self.win.configure(bg=COLOR_TOOLBAR_BG)
        self.win.attributes('-topmost', True)

        # 工具按钮配置：(图标文字, tool_id, 提示)
        # 使用 Segoe UI 几何符号，确保 Windows 可靠渲染
        self.tool_buttons = {}
        tools_config = [
            ("□", "rect", "矩形(R)"),
            ("○", "ellipse", "椭圆(E)"),
            ("↗", "arrow", "箭头(A)"),
            ("╱", "line", "直线(L)"),
            ("✎", "pen", "画笔(P)"),
            ("T", "text", "文字(T)"),
            ("▦", "mosaic", "马赛克(M)"),
            ("H", "highlight", "荧光笔(H)"),
        ]

        frame = tk.Frame(self.win, bg=COLOR_TOOLBAR_BG)
        frame.pack(padx=4, pady=3)

        # 工具按钮
        for icon, tool_id, tip in tools_config:
            btn = tk.Button(frame, text=icon, width=2,
                          command=lambda t=tool_id: self.overlay.set_tool(t),
                          bg=COLOR_TOOLBAR_BG, fg=COLOR_TOOLBAR_FG,
                          relief=tk.FLAT, font=("Segoe UI", 12),
                          activebackground=COLOR_HOVER, activeforeground="white",
                          highlightthickness=0, cursor="hand2")
            btn.pack(side=tk.LEFT, padx=1)
            self.tool_buttons[tool_id] = btn

        # 分隔
        tk.Frame(frame, width=1, bg="#555", height=24).pack(side=tk.LEFT, padx=4)

        # 颜色按钮
        self.color_btn = tk.Button(frame, text="  ", width=2,
                                   command=self._pick_color,
                                   bg="#FF0000", fg="#FF0000",
                                   relief=tk.FLAT, highlightthickness=1,
                                   highlightbackground="#666", cursor="hand2")
        self.color_btn.pack(side=tk.LEFT, padx=2)

        # 线宽按钮
        self.width_btn = tk.Button(frame, text="3", width=2,
                                   command=self._cycle_width,
                                   bg=COLOR_TOOLBAR_BG, fg=COLOR_TOOLBAR_FG,
                                   relief=tk.FLAT, font=("Segoe UI", 10),
                                   activebackground=COLOR_HOVER, cursor="hand2")
        self.width_btn.pack(side=tk.LEFT, padx=2)

        # 分隔
        tk.Frame(frame, width=1, bg="#555", height=24).pack(side=tk.LEFT, padx=4)

        # 操作按钮（使用安全符号 + 中文提示）
        actions = [
            ("↶", "撤销", self.overlay.undo, COLOR_TOOLBAR_FG),
            ("钉", "贴图", self.overlay.pin, "#FFD800"),
            ("存", "保存", self.overlay.save, COLOR_TOOLBAR_FG),
            ("复", "复制", self.overlay.copy, COLOR_TOOLBAR_FG),
            ("✓", "完成", self.overlay.complete, "#4CAF50"),
            ("✕", "取消", self.overlay.cancel, "#FF5C5C"),
        ]
        for icon, tip, cmd, fg in actions:
            btn = tk.Button(frame, text=icon, width=2, command=cmd,
                          bg=COLOR_TOOLBAR_BG, fg=fg, relief=tk.FLAT,
                          font=("Microsoft YaHei", 10), activebackground=COLOR_HOVER,
                          highlightthickness=0, cursor="hand2")
            btn.pack(side=tk.LEFT, padx=1)

        self._position()
        self._update_tool_highlight()

    def _position(self):
        """定位工具栏：选区下方，超出屏幕则放上方"""
        sw = self.win.winfo_screenwidth()
        sh = self.win.winfo_screenheight()
        self.win.update_idletasks()
        tb_w = self.win.winfo_reqwidth()
        tb_h = self.win.winfo_reqheight()

        # 水平居中于选区
        tx = self.x + (self.width - tb_w) // 2
        tx = max(5, min(tx, sw - tb_w - 5))

        # 垂直：选区下方 8px，放不下则上方
        ty = self.y + 8
        if ty + tb_h > sh - 5:
            ty = self.y - tb_h - 8
        ty = max(5, ty)

        self.win.geometry(f"+{tx}+{ty}")

    def _pick_color(self):
        color = colorchooser.askcolor(color=self.overlay.color, title="选择颜色")
        if color[1]:
            self.overlay.color = color[1]
            self.color_btn.configure(bg=color[1], fg=color[1])

    def _cycle_width(self):
        widths = [2, 3, 5, 8, 12]
        idx = widths.index(self.overlay.line_width) if self.overlay.line_width in widths else 1
        self.overlay.line_width = widths[(idx + 1) % len(widths)]
        self.width_btn.configure(text=str(self.overlay.line_width))

    def _update_tool_highlight(self):
        for tool_id, btn in self.tool_buttons.items():
            if tool_id == self.overlay.tool:
                btn.configure(bg=COLOR_ACTIVE, fg="white")
            else:
                btn.configure(bg=COLOR_TOOLBAR_BG, fg=COLOR_TOOLBAR_FG)


class OverlayWindow:
    """微信式截图遮罩"""

    def __init__(self, root, on_complete=None, on_cancel=None):
        self.root = root
        self.on_complete = on_complete
        self.on_cancel = on_cancel

        # 状态
        self.state = "selecting"  # selecting / annotating
        self.screenshot = None
        self.selection = None  # (x, y, w, h) 屏幕坐标
        self.selected_image = None  # 选区 PIL 图（含标注）
        self.annotated_image = None  # 最终图

        # 标注状态
        self.tool = "rect"
        self.color = "#FF0000"
        self.line_width = 3
        self.drawing = False
        self.start_x = 0
        self.start_y = 0
        self.history = []  # 撤销栈

        # 窗口吸附
        self.windows = get_all_windows()
        self.snap_threshold = 12

        # 创建全屏窗口
        self.win = tk.Toplevel(root)
        self.win.overrideredirect(True)
        self.win.attributes('-topmost', True)
        self.win.configure(bg="black", cursor="cross")

        lx, ty_, vw, vh = ScreenCapture.get_virtual_desktop_rect()
        self.win.geometry(f"{vw}x{vh}+{lx}+{ty_}")
        self.offset_x, self.offset_y = lx, ty_

        # 截取屏幕
        self.capture_ok = True
        try:
            self.screenshot = ScreenCapture.capture_full()
            if self.screenshot is None or self.screenshot.width < 10:
                raise ValueError("截图尺寸异常")
            log(f"屏幕截图成功: {self.screenshot.width}x{self.screenshot.height}")
        except Exception as e:
            log_exception(e)
            self.capture_ok = False
            # 用虚拟桌面尺寸创建灰色占位图，避免黑屏
            self.screenshot = Image.new("RGB", (max(vw, 100), max(vh, 100)), "#3A3A3A")

        # Canvas
        self.canvas = tk.Canvas(self.win, highlightthickness=0, bg="#3A3A3A")
        self.canvas.pack(fill=tk.BOTH, expand=True)

        # 显示截图
        self._refresh_background()

        # 绑定事件
        self.canvas.bind("<ButtonPress-1>", self._on_press)
        self.canvas.bind("<B1-Motion>", self._on_drag)
        self.canvas.bind("<ButtonRelease-1>", self._on_release)
        self.canvas.bind("<Double-Button-1>", self._on_double_click)
        self.canvas.bind("<ButtonPress-3>", self._on_escape)   # 右键取消
        # 键盘事件同时绑到 win 和 canvas（无论焦点在哪都能响应）
        for target in (self.win, self.canvas):
            target.bind("<Escape>", self._on_escape)
            target.bind("<Return>", self._on_enter)
            target.bind("<Control-c>", lambda e: self.copy())
            target.bind("<Control-s>", lambda e: self.save())

        # 提示文字
        hint = ("拖拽鼠标选择截图区域  |  双击截取全屏  |  ESC/右键 取消"
                if self.capture_ok else
                "⚠ 屏幕截图失败，请重试  |  ESC 取消")
        self.hint_text = self.canvas.create_text(
            vw // 2, 40, text=hint,
            fill="#FFD800" if not self.capture_ok else "white",
            font=("Microsoft YaHei", 13))

        # 不锁定输入（grab_set 会导致任务管理器无法调出）
        # 仅强制焦点，确保键盘事件被接收
        self.win.focus_force()
        self.win.lift()

        self.toolbar = None

    def _refresh_background(self):
        """重绘背景（暗色遮罩 + 选区高亮）"""
        self.canvas.delete("bg")
        self.canvas.delete("selection")
        self.canvas.delete("size")

        # 背景图
        self.bg_photo = ImageTk.PhotoImage(self.screenshot)
        self.canvas.create_image(0, 0, anchor=tk.NW, image=self.bg_photo, tags="bg")

        # 暗色遮罩（覆盖全屏）
        vw = self.screenshot.width
        vh = self.screenshot.height
        self.canvas.create_rectangle(0, 0, vw, vh, fill=COLOR_BG_DIM,
                                     stipple="gray50", outline="", tags="bg")

        # 选区高亮
        if self.selection:
            x, y, w, h = self.selection
            # clamp 防止越界
            sw, sh = self.screenshot.width, self.screenshot.height
            x2, y2 = min(x + w, sw), min(y + h, sh)
            x, y = max(0, x), max(0, y)
            # 选区内显示亮图
            sel_img = self.screenshot.crop((x, y, x2, y2))
            if self.selected_image:
                sel_img = self.selected_image
            try:
                sel_photo = ImageTk.PhotoImage(sel_img)
                self.canvas.create_image(x, y, anchor=tk.NW, image=sel_photo, tags="selection")
                self._sel_photo = sel_photo
            except Exception as e:
                log_exception(e)
            # 选区边框
            self.canvas.create_rectangle(x, y, x2, y2,
                                        outline=COLOR_ACCENT, width=2, tags="selection")

    def _on_press(self, event):
        if self.state == "selecting":
            self.sel_start = (event.x, event.y)
            self.canvas.delete("sel_preview")
            self.canvas.delete("size")
        elif self.state == "annotating":
            self._start_annotate(event)

    def _on_drag(self, event):
        if self.state == "selecting":
            self._update_selection_preview(event.x, event.y)
        elif self.state == "annotating":
            self._update_annotate_preview(event.x, event.y)

    def _on_release(self, event):
        if self.state == "selecting":
            self._finish_selection(event.x, event.y)
        elif self.state == "annotating":
            self._finish_annotate(event.x, event.y)

    def _on_double_click(self, event):
        if self.state == "selecting":
            # 双击截取全屏
            self._complete_fullscreen()

    def _on_escape(self, event):
        self.cancel()

    def _on_enter(self, event):
        if self.state == "annotating":
            self.complete()

    # ========== 选区阶段 ==========

    def _update_selection_preview(self, ex, ey):
        """拖拽时更新选区预览（含窗口吸附）"""
        sx, sy = self.sel_start

        # 窗口吸附：检查四个角和边
        snapped = self._apply_snap(sx, sy, ex, ey)
        x1, y1, x2, y2 = snapped

        rx, ry = min(x1, x2), min(y1, y2)
        rw, rh = abs(x2 - x1), abs(y2 - y1)

        self.canvas.delete("sel_preview")
        self.canvas.delete("size")

        # 选区外遮罩加深（用四个矩形围出选区）
        vw, vh = self.screenshot.width, self.screenshot.height
        # 上
        self.canvas.create_rectangle(0, 0, vw, ry, fill="black", stipple="gray75", outline="", tags="sel_preview")
        # 下
        self.canvas.create_rectangle(0, ry + rh, vw, vh, fill="black", stipple="gray75", outline="", tags="sel_preview")
        # 左
        self.canvas.create_rectangle(0, ry, rx, ry + rh, fill="black", stipple="gray75", outline="", tags="sel_preview")
        # 右
        self.canvas.create_rectangle(rx + rw, ry, vw, ry + rh, fill="black", stipple="gray75", outline="", tags="sel_preview")

        # 选区边框
        self.canvas.create_rectangle(rx, ry, rx + rw, ry + rh,
                                    outline=COLOR_ACCENT, width=2, tags="sel_preview")

        # 尺寸标签
        self.canvas.create_text(rx + rw // 2, ry - 12,
                               text=f"{rw} × {rh}", fill="white",
                               font=("Microsoft YaHei", 10), tags="size")

        self._current_rect = (rx, ry, rw, rh)

    def _apply_snap(self, sx, sy, ex, ey):
        """应用窗口吸附"""
        # 对每个坐标点尝试吸附到窗口边缘
        def snap_point(x, y):
            snapped = snap_to_window(x, y, self.snap_threshold, self.windows)
            if snapped:
                l, t, r, b = snapped
                # 如果靠近该窗口的某条边，吸附到最近的边
                candidates = [(abs(x - l), l, y), (abs(x - r), r, y),
                            (abs(y - t), x, t), (abs(y - b), x, b)]
                candidates.sort()
                dist, nx, ny = candidates[0]
                if dist <= self.snap_threshold:
                    return nx, ny
            return x, y

        nx1, ny1 = snap_point(sx, sy)
        nx2, ny2 = snap_point(ex, ey)
        return nx1, ny1, nx2, ny2

    def _finish_selection(self, ex, ey):
        """完成选区，进入标注阶段"""
        if not hasattr(self, '_current_rect'):
            return
        rx, ry, rw, rh = self._current_rect
        if rw < 5 or rh < 5:
            log("选区太小，忽略")
            return

        log(f"选区完成: ({rx},{ry}) {rw}x{rh}")
        self.selection = (rx, ry, rw, rh)
        self.state = "annotating"

        # 截取选区图像
        try:
            self.selected_image = ScreenCapture.capture_region(rx, ry, rw, rh)
        except Exception as e:
            log_exception(e)
            self.selected_image = None

        if self.selected_image is None:
            log("选区截图失败，取消")
            self.cancel()
            return

        # 清除提示和预览
        try:
            self.canvas.delete(self.hint_text)
        except:
            pass
        self.canvas.delete("sel_preview")
        self.canvas.delete("size")

        # 重绘背景（选区高亮）
        self._refresh_background()

        # 显示工具栏
        try:
            self._show_toolbar()
            log("工具栏已显示")
        except Exception as e:
            log_exception(e)

    def _complete_fullscreen(self):
        """双击截取全屏"""
        self.selection = (0, 0, self.screenshot.width, self.screenshot.height)
        self.selected_image = self.screenshot.copy()
        self.state = "annotating"
        self.canvas.delete(self.hint_text)
        self._refresh_background()
        self._show_toolbar()

    def _show_toolbar(self):
        """显示浮动工具栏"""
        x, y, w, h = self.selection
        self.toolbar = Toolbar(self, x, y + h, w)

    # ========== 标注阶段 ==========

    def set_tool(self, tool):
        self.tool = tool
        if self.toolbar:
            self.toolbar._update_tool_highlight()

    def _start_annotate(self, event):
        """开始标注绘制"""
        x, y, w, h = self.selection
        # 只在选区内绘制
        if not (x <= event.x <= x + w and y <= event.y <= y + h):
            return

        if self.tool == "text":
            self._add_text(event)
            return

        self.drawing = True
        self.start_x, self.start_y = event.x, event.y
        # 保存当前状态用于撤销
        self.history.append(self.selected_image.copy())
        self.canvas.delete("annotate_preview")

    def _update_annotate_preview(self, ex, ey):
        """实时预览标注"""
        if not self.drawing:
            return
        self.canvas.delete("annotate_preview")
        self._draw_shape(self.canvas, "annotate_preview",
                        self.start_x, self.start_y, ex, ey, preview=True)

    def _finish_annotate(self, ex, ey):
        """完成标注，烘焙到图像"""
        if not self.drawing:
            return
        self.drawing = False
        self.canvas.delete("annotate_preview")

        # 将形状画到选区图像上
        draw = ImageDraw.Draw(self.selected_image)
        self._draw_shape_pil(draw, self.start_x, self.start_y, ex, ey)
        self._refresh_background()

    def _draw_shape(self, canvas, tags, x1, y1, x2, y2, preview=False):
        """在 canvas 上绘制预览形状"""
        color = self.color
        width = self.line_width

        if self.tool == "rect":
            canvas.create_rectangle(x1, y1, x2, y2, outline=color, width=width, tags=tags)
        elif self.tool == "ellipse":
            canvas.create_oval(x1, y1, x2, y2, outline=color, width=width, tags=tags)
        elif self.tool == "line":
            canvas.create_line(x1, y1, x2, y2, fill=color, width=width, tags=tags)
        elif self.tool == "arrow":
            canvas.create_line(x1, y1, x2, y2, fill=color, width=width, tags=tags)
            self._draw_arrow_head(canvas, x1, y1, x2, y2, color, tags)
        elif self.tool == "pen":
            # 画笔用线段近似
            canvas.create_line(x1, y1, x2, y2, fill=color, width=width,
                             capstyle=tk.ROUND, tags=tags)
        elif self.tool == "mosaic":
            canvas.create_rectangle(x1, y1, x2, y2, fill="#808080",
                                   outline=color, tags=tags)
        elif self.tool == "highlight":
            canvas.create_line(x1, y1, x2, y2, fill=color, width=width * 4,
                             capstyle=tk.ROUND, tags=tags)

    def _draw_arrow_head(self, canvas, x1, y1, x2, y2, color, tags):
        """绘制箭头头部"""
        import math
        angle = math.atan2(y2 - y1, x2 - x1)
        size = 14
        a1 = angle + math.pi * 5 / 6
        a2 = angle - math.pi * 5 / 6
        px1 = x2 + size * math.cos(a1)
        py1 = y2 + size * math.sin(a1)
        px2 = x2 + size * math.cos(a2)
        py2 = y2 + size * math.sin(a2)
        canvas.create_polygon(x2, y2, px1, py1, px2, py2,
                            fill=color, outline=color, tags=tags)

    def _draw_shape_pil(self, draw, x1, y1, x2, y2):
        """将形状画到 PIL 图像（坐标转换为选区局部坐标）"""
        sx, sy, sw, sh = self.selection
        # 转换为选区局部坐标
        lx1, ly1 = x1 - sx, y1 - sy
        lx2, ly2 = x2 - sx, y2 - sy

        color = self._hex_to_rgb(self.color)
        width = self.line_width

        if self.tool == "rect":
            draw.rectangle([lx1, ly1, lx2, ly2], outline=color, width=width)
        elif self.tool == "ellipse":
            draw.ellipse([lx1, ly1, lx2, ly2], outline=color, width=width)
        elif self.tool == "line":
            draw.line([lx1, ly1, lx2, ly2], fill=color, width=width)
        elif self.tool == "arrow":
            draw.line([lx1, ly1, lx2, ly2], fill=color, width=width)
            self._draw_arrow_head_pil(draw, lx1, ly1, lx2, ly2, color)
        elif self.tool == "pen":
            draw.line([lx1, ly1, lx2, ly2], fill=color, width=width)
        elif self.tool == "mosaic":
            self._apply_mosaic(lx1, ly1, lx2, ly2)
        elif self.tool == "highlight":
            draw.line([lx1, ly1, lx2, ly2], fill=color, width=width * 4)

    def _draw_arrow_head_pil(self, draw, x1, y1, x2, y2, color):
        import math
        angle = math.atan2(y2 - y1, x2 - x1)
        size = 14
        a1 = angle + math.pi * 5 / 6
        a2 = angle - math.pi * 5 / 6
        px1 = x2 + size * math.cos(a1)
        py1 = y2 + size * math.sin(a1)
        px2 = x2 + size * math.cos(a2)
        py2 = y2 + size * math.sin(a2)
        draw.polygon([x2, y2, px1, py1, px2, py2], fill=color)

    def _apply_mosaic(self, lx1, ly1, lx2, ly2):
        """应用马赛克"""
        x_min, x_max = min(lx1, lx2), max(lx1, lx2)
        y_min, y_max = min(ly1, ly2), max(ly1, ly2)
        if x_max <= x_min or y_max <= y_min:
            return
        region = self.selected_image.crop((x_min, y_min, x_max, y_max))
        if region.width < 2 or region.height < 2:
            return
        block = 8
        small = region.resize((max(1, region.width // block),
                             max(1, region.height // block)), Image.NEAREST)
        mosaic = small.resize(region.size, Image.NEAREST)
        self.selected_image.paste(mosaic, (x_min, y_min))

    def _add_text(self, event):
        """添加文字标注"""
        from tkinter import simpledialog
        text = simpledialog.askstring("输入文字", "文字内容：", parent=self.win)
        if not text:
            return
        self.history.append(self.selected_image.copy())
        draw = ImageDraw.Draw(self.selected_image)
        sx, sy, sw, sh = self.selection
        try:
            font = ImageFont.truetype("msyh.ttc", 16)
        except:
            font = ImageFont.load_default()
        draw.text((event.x - sx, event.y - sy), text,
                 fill=self._hex_to_rgb(self.color), font=font)
        self._refresh_background()

    def _hex_to_rgb(self, hex_color):
        hex_color = hex_color.lstrip('#')
        return tuple(int(hex_color[i:i+2], 16) for i in (0, 2, 4))

    # ========== 操作 ==========

    def undo(self):
        if self.history:
            self.selected_image = self.history.pop()
            self._refresh_background()

    def get_final_image(self):
        """获取最终标注图"""
        return self.selected_image

    def copy(self):
        """复制到剪贴板"""
        from clipboard import ClipboardHelper
        ClipboardHelper.copy_image(self.selected_image)

    def save(self):
        """保存到文件"""
        from config import load_config
        from save import FileSaveService
        config = load_config()
        saver = FileSaveService(config)
        path = saver.save(self.selected_image, "截图")
        # 同时复制
        from clipboard import ClipboardHelper
        ClipboardHelper.copy_image(self.selected_image)
        return path

    def pin(self):
        """贴图到屏幕"""
        from pin import PinWindow
        PinWindow(self.root, self.selected_image)
        self._cleanup()
        if self.on_complete:
            self.on_complete(self.selected_image)

    def complete(self):
        """完成截图"""
        self._cleanup()
        if self.on_complete:
            self.on_complete(self.selected_image)

    def cancel(self):
        """取消"""
        self._cleanup()
        if self.on_cancel:
            self.on_cancel()

    def _cleanup(self):
        """清理窗口"""
        try:
            if self.toolbar:
                self.toolbar.win.destroy()
        except:
            pass
        try:
            self.win.destroy()
        except:
            pass