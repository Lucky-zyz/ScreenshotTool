"""
config.py - 配置管理
"""
import os
import json
from pathlib import Path

CONFIG_DIR = Path(os.environ.get('APPDATA', str(Path.home()))) / 'ScreenshotTool'
CONFIG_FILE = CONFIG_DIR / 'config.json'

# Win32 修饰键
MOD_ALT = 0x0001
MOD_CONTROL = 0x0002
MOD_SHIFT = 0x0004
MOD_WIN = 0x0008

DEFAULT_CONFIG = {
    "save_path": str(Path.home() / "Pictures" / "Screenshots"),
    "image_format": "PNG",
    "hotkeys": {
        "fullscreen": {"key": 0x2C, "mods": 0},                      # PrtSc
        "region": {"key": 0x41, "mods": MOD_CONTROL | MOD_SHIFT},    # Ctrl+Shift+A
        "window": {"key": 0x57, "mods": MOD_CONTROL | MOD_SHIFT},    # Ctrl+Shift+W
        "colorpicker": {"key": 0x43, "mods": MOD_CONTROL | MOD_SHIFT},  # Ctrl+Shift+C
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