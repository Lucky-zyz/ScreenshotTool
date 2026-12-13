"""
clipboard.py - 剪贴板操作（Win32 API）
"""
import ctypes
import ctypes.wintypes
from io import BytesIO


class ClipboardHelper:
    """剪贴板操作"""

    @staticmethod
    def copy_image(pil_image):
        """复制 PIL 图片到剪贴板"""
        try:
            return ClipboardHelper._set_clipboard_image_win32(pil_image)
        except Exception as e:
            print(f"剪贴板复制失败: {e}")
            return False

    @staticmethod
    def _set_clipboard_image_win32(pil_image):
        """使用 Win32 API 设置剪贴板图片（CF_DIB 格式）"""
        user32 = ctypes.windll.user32
        kernel32 = ctypes.windll.kernel32

        # 转换为 BMP，去掉 14 字节文件头得到 DIB
        buffer = BytesIO()
        pil_image.convert("RGB").save(buffer, "BMP")
        dib_data = buffer.getvalue()[14:]

        if not user32.OpenClipboard(None):
            return False

        try:
            user32.EmptyClipboard()

            # 分配可移动内存
            h_mem = kernel32.GlobalAlloc(0x0002, len(dib_data))  # GMEM_MOVEABLE
            if not h_mem:
                return False

            ptr = kernel32.GlobalLock(h_mem)
            if not ptr:
                kernel32.GlobalFree(h_mem)
                return False

            ctypes.memmove(ptr, dib_data, len(dib_data))
            kernel32.GlobalUnlock(h_mem)

            CF_DIB = 8
            user32.SetClipboardData(CF_DIB, h_mem)
            return True
        finally:
            user32.CloseClipboard()

    @staticmethod
    def copy_text(text):
        """复制文本到剪贴板"""
        try:
            import tkinter as tk
            root = tk.Tk()
            root.withdraw()
            root.clipboard_clear()
            root.clipboard_append(text)
            root.update()
            root.destroy()
            return True
        except:
            return False