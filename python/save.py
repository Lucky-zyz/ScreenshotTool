"""
save.py - 文件保存服务
"""
import os
from datetime import datetime
from pathlib import Path


class FileSaveService:
    """文件保存"""

    def __init__(self, config):
        self.config = config
        self.save_path = config.get("save_path", str(Path.home() / "Pictures" / "Screenshots"))
        self.image_format = config.get("image_format", "PNG")

    def save(self, pil_image, prefix="截图"):
        """保存图片，返回路径"""
        os.makedirs(self.save_path, exist_ok=True)

        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
        ext = self.image_format.lower()
        filename = f"{prefix}_{timestamp}.{ext}"
        filepath = os.path.join(self.save_path, filename)

        try:
            if self.image_format.upper() in ("JPG", "JPEG"):
                pil_image.convert("RGB").save(filepath, "JPEG", quality=95)
            else:
                pil_image.save(filepath, self.image_format)
            return filepath
        except Exception as e:
            print(f"保存失败: {e}")
            return None

    def open_folder(self):
        """打开保存文件夹"""
        os.makedirs(self.save_path, exist_ok=True)
        os.startfile(self.save_path)