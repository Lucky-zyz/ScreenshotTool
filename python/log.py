"""
log.py - 全局日志（写入 %APPDATA%/ScreenshotTool/app.log）
"""
import os
import datetime
import traceback

LOG_DIR = os.path.join(os.environ.get('APPDATA', '.'), 'ScreenshotTool')
LOG_FILE = os.path.join(LOG_DIR, 'app.log')


def log(msg, level="INFO"):
    """写日志"""
    try:
        os.makedirs(LOG_DIR, exist_ok=True)
        with open(LOG_FILE, 'a', encoding='utf-8') as f:
            f.write(f"[{datetime.datetime.now().strftime('%H:%M:%S')}] [{level}] {msg}\n")
    except:
        pass


def log_exception(e):
    """记录异常堆栈"""
    log(f"EXCEPTION: {e}\n{traceback.format_exc()}", "ERROR")


def read_log(lines=50):
    """读取最近日志（用于诊断）"""
    try:
        with open(LOG_FILE, 'r', encoding='utf-8') as f:
            return f.readlines()[-lines:]
    except:
        return []