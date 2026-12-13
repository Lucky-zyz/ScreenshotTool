# 🚀 GitHub Actions 自动构建指南

## 快速开始（3 步获得 exe）

### 第 1 步：创建 GitHub 仓库

1. 打开 https://github.com/new
2. 仓库名填 `ScreenshotTool`（或任意名称）
3. 选择 **Public**（免费用 Actions）
4. 点击 **Create repository**

### 第 2 步：上传代码

打开 PowerShell 或 CMD，执行：

```batch
cd 截图软件

git init
git add .
git commit -m "初始版本：截图工具 v1.0"
git branch -M main
git remote add origin https://github.com/你的用户名/ScreenshotTool.git
git push -u origin main
```

> ⚠️ 把 `你的用户名` 替换成你的 GitHub 用户名

### 第 3 步：等待自动构建

1. 推送后，打开仓库页面
2. 点击顶部的 **Actions** 标签
3. 你会看到 "Build Windows EXE" 工作流正在运行（约 5-10 分钟）
4. 完成后，点击该工作流运行记录
5. 在 **Artifacts** 区域下载 `ScreenshotTool-win64.zip`
6. 解压后双击 `ScreenshotTool.exe` 即可使用！

---

## 📥 下载 exe 的两种方式

### 方式 A：从 Artifacts 下载（每次推送后）

1. 仓库页面 → **Actions** → 点击最新运行
2. 页面底部 **Artifacts** → 下载 `ScreenshotTool-win64.zip`

### 方式 B：创建 Release（推荐，有版本号）

```batch
git tag v1.0.0
git push origin v1.0.0
```

推送 tag 后，GitHub 会自动：
1. 触发构建
2. 创建 Release 页面
3. 把 zip 作为 Release 附件

之后每次发新版本：
```batch
git tag v1.1.0
git push origin v1.1.0
```

---

## 🔧 如果构建失败？

### 常见问题 1：Qt 安装失败
- 检查 `.github/workflows/build.yml` 中的 `QT_VERSION` 是否正确
- 尝试改为 `6.5.0` 或 `6.7.0`

### 常见问题 2：CMake 找不到 Qt
- 在 workflow 中添加 `-DCMAKE_PREFIX_PATH` 指向 Qt 路径
- 检查 `jurajmichna/qt-action` 是否正确设置了环境变量

### 常见问题 3：编译错误
- 查看 Actions 日志中的具体错误信息
- 确保所有源文件都在 `src/` 目录下

---

## 📁 项目文件清单

```
ScreenshotTool/
├── .github/
│   └── workflows/
│       └── build.yml          # GitHub Actions 构建配置
├── .gitignore                 # Git 忽略规则
├── CMakeLists.txt             # CMake 构建配置
├── build.bat                  # 本地构建脚本（备用）
├── README.md                  # 项目说明
└── src/
    ├── main.cpp
    ├── core/
    │   ├── ScreenCapture.h/cpp
    │   ├── GlobalHotkey.h/cpp
    │   └── ClipboardHelper.h/cpp
    ├── ui/
    │   ├── OverlayWindow.h/cpp
    │   ├── AnnotationEditor.h/cpp
    │   ├── Toolbar.h/cpp
    │   ├── ColorPicker.h/cpp
    │   ├── PinWindow.h/cpp
    │   ├── SettingsDialog.h/cpp
    │   └── TrayManager.h/cpp
    └── services/
        ├── ConfigManager.h/cpp
        ├── FileSaveService.h/cpp
        └── OcrService.h/cpp
```

---

## 💡 提示

- GitHub Actions 每月免费 2000 分钟（公开仓库无限）
- 每次构建约消耗 10-15 分钟
- 构建产物保留 30 天
- 如果国内访问 GitHub 慢，可以用 https://gitclone.com 或 https://github.com.cnpmjs.org 镜像加速克隆

---

构建完成后你就有了 `ScreenshotTool.exe`，双击即可运行！🎉