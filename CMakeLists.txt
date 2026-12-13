cmake_minimum_required(VERSION 3.16)
project(ScreenshotTool VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# 查找 Qt6
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

# 源文件
set(SOURCES
    src/main.cpp
    src/core/ScreenCapture.cpp
    src/core/GlobalHotkey.cpp
    src/core/ClipboardHelper.cpp
    src/ui/OverlayWindow.cpp
    src/ui/AnnotationEditor.cpp
    src/ui/Toolbar.cpp
    src/ui/ColorPicker.cpp
    src/ui/PinWindow.cpp
    src/ui/SettingsDialog.cpp
    src/ui/TrayManager.cpp
    src/services/FileSaveService.cpp
    src/services/OcrService.cpp
    src/services/ConfigManager.cpp
)

set(HEADERS
    src/core/ScreenCapture.h
    src/core/GlobalHotkey.h
    src/core/ClipboardHelper.h
    src/ui/OverlayWindow.h
    src/ui/AnnotationEditor.h
    src/ui/Toolbar.h
    src/ui/ColorPicker.h
    src/ui/PinWindow.h
    src/ui/SettingsDialog.h
    src/ui/TrayManager.h
    src/services/FileSaveService.h
    src/services/OcrService.h
    src/services/ConfigManager.h
)

# 创建可执行文件（WIN32 = 无控制台窗口）
add_executable(ScreenshotTool WIN32 ${SOURCES} ${HEADERS})

# 链接 Qt6 库
target_link_libraries(ScreenshotTool PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
)

# Windows 特定配置
if(WIN32)
    target_link_libraries(ScreenshotTool PRIVATE
        gdi32
        user32
        shell32
        ole32
        windowsapp
        mtext
    )
    target_compile_definitions(ScreenshotTool PRIVATE
        UNICODE
        _UNICODE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
        _CRT_SECURE_NO_WARNINGS
    )
    # 设置应用图标（可选）
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/resources/app.rc")
        target_sources(ScreenshotTool PRIVATE src/resources/app.rc)
    endif()
endif()

# 安装规则
install(TARGETS ScreenshotTool RUNTIME DESTINATION bin)

# 打印构建信息
message(STATUS "=== ScreenshotTool Build Config ===")
message(STATUS "Qt6 version: ${Qt6_VERSION}")
message(STATUS "C++ standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")