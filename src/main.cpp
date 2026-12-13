/**
 * ScreenshotTool - Windows 11 截图工具
 * 
 * 功能：全屏/区域/窗口截图、标注编辑、OCR识别、取色器、贴图
 * 技术：C++17 + Qt6 + Win32 API
 * 作者：DeepSeek Harness
 * 日期：2026-12-13
 */

#include <QApplication>
#include <QCoreApplication>
#include <QSharedMemory>
#include <QMessageBox>
#include <QWindow>

#include "core/GlobalHotkey.h"
#include "core/ScreenCapture.h"
#include "core/ClipboardHelper.h"
#include "ui/OverlayWindow.h"
#include "ui/AnnotationEditor.h"
#include "ui/ColorPicker.h"
#include "ui/PinWindow.h"
#include "ui/SettingsDialog.h"
#include "ui/TrayManager.h"
#include "services/ConfigManager.h"
#include "services/FileSaveService.h"
#include "services/OcrService.h"

// 单实例检查：防止重复启动
class SingleInstanceChecker {
public:
    static bool isAnotherInstanceRunning() {
        QSharedMemory shared("ScreenshotTool_SingleInstance");
        if (shared.attach()) {
            return true; // 已有实例在运行
        }
        shared.create(1);
        return false;
    }
    
    static void release() {
        QSharedMemory shared("ScreenshotTool_SingleInstance");
        if (shared.attach()) {
            shared.detach();
        }
    }
};

/**
 * 应用主控制器：协调所有模块
 */
class AppController : public QObject {
    Q_OBJECT
public:
    explicit AppController(QObject* parent = nullptr) : QObject(parent) {
        m_config = std::make_unique<ConfigManager>();
        m_fileSave = std::make_unique<FileSaveService>();
        m_ocr = std::make_unique<OcrService>();
        
        setupHotkeys();
        setupTray();
    }
    
    void run() {
        // 初始不显示主窗口，等待快捷键触发
    }
    
public slots:
    void onFullScreenCapture() {
        QImage img = ScreenCapture::captureVirtualDesktop();
        if (img.isNull()) {
            QMessageBox::warning(nullptr, "截图失败", "无法截取屏幕，请重试。");
            return;
        }
        
        // 直接复制到剪贴板并保存
        ClipboardHelper::copyImageToClipboard(img);
        QString path = m_fileSave->saveScreenshot(img, "全屏截图");
        
        // 显示通知
        if (m_tray) {
            m_tray->showNotification("截图已保存", 
                path.isEmpty() ? "已复制到剪贴板" : "已保存到: " + path);
        }
    }
    
    void onRegionCapture() {
        // 创建全屏遮罩窗口进行区域选择
        OverlayWindow* overlay = new OverlayWindow();
        overlay->setAttribute(Qt::WA_DeleteOnClose);
        
        connect(overlay, &OverlayWindow::regionSelected, this, [this](const QRect& region, QImage image) {
            if (region.isEmpty() || image.isNull()) return;
            
            // 打开标注编辑器
            AnnotationEditor* editor = new AnnotationEditor(image);
            editor->setAttribute(Qt::WA_DeleteOnClose);
            
            connect(editor, &AnnotationEditor::saveRequested, this, [this](const QImage& finalImage) {
                ClipboardHelper::copyImageToClipboard(finalImage);
                m_fileSave->saveScreenshot(finalImage, "区域截图");
            });
            
            connect(editor, &AnnotationEditor::copyRequested, this, [this](const QImage& finalImage) {
                ClipboardHelper::copyImageToClipboard(finalImage);
            });
            
            editor->show();
        });
        
        connect(overlay, &OverlayWindow::cancelled, this, [overlay]() {
            overlay->deleteLater();
        });
        
        overlay->showFullScreen();
    }
    
    void onWindowCapture() {
        // 获取当前活动窗口
        HWND activeWindow = GetForegroundWindow();
        if (!activeWindow) {
            QMessageBox::warning(nullptr, "截图失败", "未找到活动窗口。");
            return;
        }
        
        QImage img = ScreenCapture::captureWindow(activeWindow);
        if (img.isNull()) {
            QMessageBox::warning(nullptr, "截图失败", "无法截取窗口。");
            return;
        }
        
        // 打开标注编辑器
        AnnotationEditor* editor = new AnnotationEditor(img);
        editor->setAttribute(Qt::WA_DeleteOnClose);
        
        connect(editor, &AnnotationEditor::saveRequested, this, [this](const QImage& finalImage) {
            ClipboardHelper::copyImageToClipboard(finalImage);
            m_fileSave->saveScreenshot(finalImage, "窗口截图");
        });
        
        connect(editor, &AnnotationEditor::copyRequested, this, [this](const QImage& finalImage) {
            ClipboardHelper::copyImageToClipboard(finalImage);
        });
        
        editor->show();
    }
    
    void onColorPicker() {
        ScreenColorPicker* picker = new ScreenColorPicker();
        picker->setAttribute(Qt::WA_DeleteOnClose);
        
        connect(picker, &ScreenColorPicker::colorPicked, this, [](const QColor& color, const QPoint& pos) {
            // 颜色值已在 ScreenColorPicker 中复制到剪贴板
            Q_UNUSED(pos);
            QApplication::beep();
        });
        
        picker->show();
    }
    
    void onOcrCapture() {
        // 先进行区域截图
        OverlayWindow* overlay = new OverlayWindow();
        overlay->setAttribute(Qt::WA_DeleteOnClose);
        
        connect(overlay, &OverlayWindow::regionSelected, this, [this](const QRect& region, QImage image) {
            if (image.isNull()) return;
            
            // 执行 OCR
            QString text = m_ocr->recognizeText(image);
            if (text.isEmpty()) {
                QMessageBox::information(nullptr, "OCR 识别", "未识别到文字内容。");
                return;
            }
            
            // 显示识别结果并复制到剪贴板
            QClipboard* clipboard = QApplication::clipboard();
            clipboard->setText(text);
            
            QMessageBox::information(nullptr, "OCR 识别结果", 
                "文字已识别并复制到剪贴板：\n\n" + text.left(500) + (text.length() > 500 ? "..." : ""));
        });
        
        connect(overlay, &OverlayWindow::cancelled, this, [overlay]() {
            overlay->deleteLater();
        });
        
        overlay->showFullScreen();
    }
    
    void onPinToScreen(const QImage& image) {
        PinWindow* pin = new PinWindow(image);
        pin->setAttribute(Qt::WA_DeleteOnClose);
        pin->show();
    }
    
    void onSettings() {
        SettingsDialog* dialog = new SettingsDialog();
        dialog->setAttribute(Qt::WA_DeleteOnClose);
        dialog->exec();
        
        // 设置变更后重新注册快捷键
        setupHotkeys();
    }
    
    void onExit() {
        if (m_tray) {
            m_tray->hide();
        }
        QCoreApplication::quit();
    }

private:
    void setupHotkeys() {
        if (!m_hotkey) {
            m_hotkey = std::make_unique<GlobalHotkey>(this);
        }
        
        m_hotkey->unregisterAll();
        
        // 从配置读取快捷键设置
        auto hotkeys = m_config->hotkeyBindings();
        
        for (const auto& binding : hotkeys) {
            int id = binding.id;
            Qt::Key key = binding.key;
            Qt::KeyboardModifiers mods = binding.modifiers;
            
            std::function<void()> callback;
            switch (id) {
                case HotkeyId::FullScreen:   callback = [this]() { onFullScreenCapture(); }; break;
                case HotkeyId::Region:       callback = [this]() { onRegionCapture(); }; break;
                case HotkeyId::Window:       callback = [this]() { onWindowCapture(); }; break;
                case HotkeyId::ColorPicker:  callback = [this]() { onColorPicker(); }; break;
                case HotkeyId::Ocr:          callback = [this]() { onOcrCapture(); }; break;
                default: break;
            }
            
            if (callback) {
                m_hotkey->registerHotkey(id, key, mods, callback);
            }
        }
    }
    
    void setupTray() {
        m_tray = new TrayManager(this);
        
        // 连接托盘信号到控制器槽
        connect(m_tray, &TrayManager::fullScreenCaptureRequested, 
                this, &AppController::onFullScreenCapture);
        connect(m_tray, &TrayManager::regionCaptureRequested, 
                this, &AppController::onRegionCapture);
        connect(m_tray, &TrayManager::windowCaptureRequested, 
                this, &AppController::onWindowCapture);
        connect(m_tray, &TrayManager::colorPickerRequested, 
                this, &AppController::onColorPicker);
        connect(m_tray, &TrayManager::ocrRequested, 
                this, &AppController::onOcrCapture);
        connect(m_tray, &TrayManager::settingsRequested, 
                this, &AppController::onSettings);
        connect(m_tray, &TrayManager::exitRequested, 
                this, &AppController::onExit);
        
        m_tray->show();
    }
    
    std::unique_ptr<ConfigManager> m_config;
    std::unique_ptr<FileSaveService> m_fileSave;
    std::unique_ptr<OcrService> m_ocr;
    std::unique_ptr<GlobalHotkey> m_hotkey;
    TrayManager* m_tray = nullptr;
};

#include "main.moc"

int main(int argc, char* argv[]) {
    // 单实例检查
    if (SingleInstanceChecker::isAnotherInstanceRunning()) {
        QMessageBox::information(nullptr, "截图工具", 
            "ScreenshotTool 已在运行中。\n请使用快捷键触发截图功能。");
        return 0;
    }
    
    QApplication app(argc, argv);
    app.setApplicationName("ScreenshotTool");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("DeepSeek");
    
    // 设置高 DPI 支持
    app.setAttribute(Qt::AA_EnableHighDpiScaling, true);
    app.setAttribute(Qt::AA_UseHighDpiPixmaps, true);
    
    // DPI 感知（Windows 10/11）
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    
    AppController controller;
    controller.run();
    
    int result = app.exec();
    
    SingleInstanceChecker::release();
    return result;
}