# ScreenshotTool - Windows 11 截图工具

一款简洁高效的 Windows 11 截图软件，基于 C++17 + Qt6 + Win32 API 开发。

## ✨ 功能特性

### 核心功能
- 🖥 **全屏截图** - 一键截取整个屏幕（快捷键 `PrtSc`）
- ⬜ **区域截图** - 拖拽选择矩形区域（快捷键 `Ctrl+Shift+A`）
- 🪟 **窗口截图** - 自动识别并截取活动窗口（快捷键 `Ctrl+Shift+W`）
- 📋 **剪贴板** - 截图后自动复制到剪贴板
- 💾 **文件保存** - 支持 PNG/JPG/BMP/WEBP 格式
- ✏️ **标注编辑** - 箭头、矩形、椭圆、画笔、文字、马赛克
- ⌨️ **全局快捷键** - 支持自定义快捷键配置

### 进阶功能
- 📝 **OCR 文字识别** - 使用 Windows 内置 OCR，支持中英文（快捷键 `Ctrl+Shift+O`）
- 🎨 **取色器** - 拾取屏幕任意颜色（快捷键 `Ctrl+Shift+C`）
- 📌 **贴图** - 将截图固定在屏幕上，支持缩放和透明度调节
- 🔔 **系统托盘** - 后台运行，托盘快捷操作
- ⚙️ **自定义设置** - 快捷键、保存路径、图片格式均可配置

## 🚀 快速开始

### 环境要求
- Windows 10/11（64 位）
- Qt 6.4+（推荐 6.6+）
- CMake 3.16+
- Visual Studio 2022（MSVC 编译器）

### 构建步骤

#### 方法一：使用构建脚本（推荐）
```batch
# 在 Developer Command Prompt for VS 2022 中运行
build.bat
```

#### 方法二：手动构建
```batch
mkdir build
cd build
cmake .. -DCMAKE_PREFIX_PATH="C:\Qt\6.6.0\msvc2022_64" -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
```

### 运行
构建完成后，运行 `ScreenshotTool.exe` 即可启动。

## ⌨️ 快捷键说明

| 快捷键 | 功能 | 可自定义 |
|--------|------|----------|
| `PrtSc` | 全屏截图 | ✅ |
| `Ctrl+Shift+A` | 区域截图 | ✅ |
| `Ctrl+Shift+W` | 窗口截图 | ✅ |
| `Ctrl+Shift+C` | 取色器 | ✅ |
| `Ctrl+Shift+O` | OCR 识别 | ✅ |

### 标注编辑器快捷键
| 快捷键 | 功能 |
|--------|------|
| `Ctrl+Z` | 撤销 |
| `Ctrl+Y` | 重做 |
| `Ctrl+S` | 保存 |
| `Ctrl+C` | 复制 |
| `ESC` | 关闭编辑器 |

### 贴图窗口操作
| 操作 | 功能 |
|------|------|
| 左键拖拽 | 移动贴图 |
| 滚轮 | 缩放 |
| 双击 | 关闭 |
| 右键 | 菜单（保存/复制/透明度） |
| `+` / `-` | 缩放 |
| `0` | 重置缩放 |
| `ESC` | 关闭 |

## 📁 项目结构

```
ScreenshotTool/
├── CMakeLists.txt              # CMake 构建配置
├── build.bat                   # Windows 一键构建脚本
├── README.md                   # 本文档
└── src/
    ├── main.cpp                # 程序入口和应用控制器
    ├── core/
    │   ├── ScreenCapture.h/cpp # 屏幕截图（GDI/DXGI）
    │   ├── GlobalHotkey.h/cpp  # 全局快捷键管理
    │   └── ClipboardHelper.h/cpp # 剪贴板操作
    ├── ui/
    │   ├── OverlayWindow.h/cpp # 全屏遮罩 + 区域选择
    │   ├── AnnotationEditor.h/cpp # 标注编辑器
    │   ├── Toolbar.h/cpp       # 绘图工具栏
    │   ├── ColorPicker.h/cpp   # 取色器（对话框 + 屏幕）
    │   ├── PinWindow.h/cpp     # 贴图窗口
    │   ├── SettingsDialog.h/cpp # 设置对话框
    │   └── TrayManager.h/cpp   # 系统托盘
    └── services/
        ├── ConfigManager.h/cpp # 配置管理
        ├── FileSaveService.h/cpp # 文件保存
        └── OcrService.h/cpp    # OCR 文字识别
```

## 🔧 技术栈

| 组件 | 技术 | 说明 |
|------|------|------|
| 语言 | C++17 | 高性能，体积小 |
| UI 框架 | Qt6 | 跨平台 UI，快速开发 |
| 截图 API | Win32 GDI | `BitBlt`、`PrintWindow` |
| OCR | Windows.Media.Ocr | Win10/11 内置，无需额外依赖 |
| 快捷键 | Win32 RegisterHotKey | 系统级全局快捷键 |
| 构建 | CMake | 标准构建系统 |

## 📝 配置说明

配置文件位置：`%APPDATA%/DeepSeek/ScreenshotTool.ini`

默认保存路径：`图片/Screenshots/`

### 自定义配置
通过设置对话框（托盘图标右键 → 设置）可修改：
- 保存路径
- 图片格式（PNG/JPG/BMP/WEBP）
- 自动保存开关
- 开机自启
- 通知显示
- 所有快捷键

## ❓ 常见问题

### Q: OCR 识别不可用？
A: OCR 需要安装相应的语言包。打开 **设置 → 时间和语言 → 语言 → 中文（简体）→ 选项**，下载"光学字符识别"组件。

### Q: 快捷键冲突？
A: 在设置对话框中修改冲突的快捷键。如果快捷键被其他程序占用，请关闭冲突程序或更改快捷键。

### Q: 多显示器截图不完整？
A: 确保应用具有高 DPI 权限。右键 `ScreenshotTool.exe` → 属性 → 兼容性 → 更改高 DPI 设置 → 勾选"替代高 DPI 缩放行为"。

### Q: 构建失败？
A: 确保：
1. 已安装 Qt6 和 Visual Studio 2022
2. 在 "Developer Command Prompt for VS 2022" 中运行构建
3. 设置了正确的 `CMAKE_PREFIX_PATH` 指向 Qt6 目录

## 📄 许可证

本项目仅供个人使用，不得用于商业用途。

## 🤝 贡献

欢迎提交 Issue 和 Pull Request！

---

**版本**: 1.0.0  
**日期**: 2026-12-13  
**作者**: DeepSeek Harness