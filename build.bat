@echo off
chcp 65001 >nul
setlocal enabledelayedexpansion

echo ============================================
echo   ScreenshotTool 构建脚本
echo   Windows 11 截图工具
echo ============================================
echo.

:: 检查 Qt6 是否安装
echo [1/4] 检查 Qt6 环境...

:: 尝试常见 Qt6 安装路径
set QT_DIR=
set QT_PATHS[0]=C:\Qt\6.6.0\msvc2022_64
set QT_PATHS[1]=C:\Qt\6.5.0\msvc2022_64
set QT_PATHS[2]=C:\Qt\6.4.0\msvc2022_64
set QT_PATHS[3]=C:\Qt\6.6.0\msvc2022_64\bin
set QT_PATHS[4]=C:\Qt\6.7.0\msvc2022_64
set QT_PATHS[5]=C:\Qt\6.8.0\msvc2022_64

for /L %%i in (0,1,5) do (
    if "!QT_PATHS[%%i]!" neq "" (
        if exist "!QT_PATHS[%%i]!\lib\cmake\Qt6\Qt6Config.cmake" (
            set QT_DIR=!QT_PATHS[%%i]!
            goto :found_qt
        )
    )
)

:: 尝试从环境变量查找
if defined QTDIR (
    if exist "%QTDIR%\lib\cmake\Qt6\Qt6Config.cmake" (
        set QT_DIR=%QTDIR%
        goto :found_qt
    )
)

:: 尝试从 PATH 查找 qmake
where qmake >nul 2>nul
if %errorlevel% equ 0 (
    for /f "tokens=*" %%i in ('where qmake') do (
        for %%j in (%%i) do (
            set QMAKE_PATH=%%~dpj
            set QT_DIR=!QMAKE_PATH:~0,-4!
            goto :found_qt
        )
    )
)

echo.
echo [错误] 未找到 Qt6！
echo.
echo 请安装 Qt6：
echo   1. 访问 https://www.qt.io/download-qt-installer
echo   2. 安装 Qt 6.x 和 MSVC 2022 组件
echo   3. 或设置环境变量 QTDIR 指向 Qt6 安装目录
echo.
echo 示例：set QTDIR=C:\Qt\6.6.0\msvc2022_64
echo.
pause
exit /b 1

:found_qt
echo [✓] 找到 Qt6: %QT_DIR%
echo.

:: 检查 CMake
echo [2/4] 检查 CMake...
where cmake >nul 2>nul
if %errorlevel% neq 0 (
    echo [错误] 未找到 CMake！
    echo 请安装 CMake 3.16 或更高版本：https://cmake.org/download/
    pause
    exit /b 1
)

for /f "tokens=*" %%i in ('cmake --version 2^>nul ^| findstr "version"') do (
    echo [✓] %%i
)
echo.

:: 检查 Visual Studio
echo [3/4] 检查 Visual Studio...
where cl >nul 2>nul
if %errorlevel% neq 0 (
    echo [警告] 未找到 MSVC 编译器 (cl.exe)
    echo 请确保在 "Developer Command Prompt for VS 2022" 中运行此脚本
    echo 或安装 Visual Studio 2022 的 "使用 C++ 的桌面开发" 工作负载
    echo.
    choice /C YN /M "是否继续构建（可能失败）"
    if errorlevel 2 exit /b 1
) else (
    echo [✓] 找到 MSVC 编译器
)
echo.

:: 创建构建目录
echo [4/4] 开始构建...
if not exist build mkdir build
cd build

:: 运行 CMake 配置
echo.
echo --- CMake 配置 ---
cmake .. -DCMAKE_PREFIX_PATH="%QT_DIR%" -DCMAKE_BUILD_TYPE=Release -G "Visual Studio 17 2022" -A x64
if %errorlevel% neq 0 (
    echo.
    echo [错误] CMake 配置失败！
    cd ..
    pause
    exit /b 1
)

:: 运行构建
echo.
echo --- 编译中 ---
cmake --build . --config Release --parallel %NUMBER_OF_PROCESSORS%
if %errorlevel% neq 0 (
    echo.
    echo [错误] 编译失败！
    cd ..
    pause
    exit /b 1
)

:: 复制可执行文件
echo.
echo --- 部署文件 ---
if exist Release\ScreenshotTool.exe (
    copy /Y Release\ScreenshotTool.exe ..\ScreenshotTool.exe >nul
    echo [✓] 可执行文件已复制到: ScreenshotTool.exe
)

:: 复制 Qt DLL（简化部署）
echo.
echo --- 复制 Qt 运行时 ---
if exist "%QT_DIR%\bin\Qt6Core.dll" (
    copy /Y "%QT_DIR%\bin\Qt6Core.dll" . >nul 2>nul
    copy /Y "%QT_DIR%\bin\Qt6Gui.dll" . >nul 2>nul
    copy /Y "%QT_DIR%\bin\Qt6Widgets.dll" . >nul 2>nul
    echo [✓] Qt DLL 已复制
)

cd ..

echo.
echo ============================================
echo   构建完成！
echo ============================================
echo.
echo 可执行文件位置: ScreenshotTool.exe
echo.
echo 使用方法:
echo   1. 双击 ScreenshotTool.exe 启动
echo   2. 使用快捷键触发截图：
echo      - PrtSc: 全屏截图
echo      - Ctrl+Shift+A: 区域截图
echo      - Ctrl+Shift+W: 窗口截图
echo      - Ctrl+Shift+C: 取色器
echo      - Ctrl+Shift+O: OCR 识别
echo.
echo 按任意键退出...
pause >nul