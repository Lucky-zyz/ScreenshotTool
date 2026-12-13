/**
 * SettingsDialog - 设置对话框实现
 */

#include "SettingsDialog.h"
#include "services/ConfigManager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QFileDialog>
#include <QMessageBox>
#include <QLabel>
#include <QApplication>
#include <QDesktopServices>
#include <QUrl>
#include <QRegularExpression>
#include <QDir>

SettingsDialog::SettingsDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("设置 - ScreenshotTool");
    setMinimumSize(500, 450);
    
    setupUi();
    loadCurrentSettings();
    
    setStyleSheet(
        "QDialog {"
        "  background-color: #2D2D30;"
        "  color: #FFFFFF;"
        "}"
        "QTabWidget::pane {"
        "  border: 1px solid #3F3F46;"
        "  background-color: #2D2D30;"
        "}"
        "QTabBar::tab {"
        "  background-color: #3F3F46;"
        "  color: #FFFFFF;"
        "  padding: 8px 16px;"
        "  border: 1px solid #3F3F46;"
        "}"
        "QTabBar::tab:selected {"
        "  background-color: #2D2D30;"
        "  border-bottom-color: #2D2D30;"
        "}"
        "QGroupBox {"
        "  border: 1px solid #3F3F46;"
        "  border-radius: 4px;"
        "  margin-top: 10px;"
        "  padding-top: 10px;"
        "}"
        "QGroupBox::title {"
        "  subcontrol-origin: margin;"
        "  left: 10px;"
        "  padding: 0 5px;"
        "}"
        "QLineEdit {"
        "  background-color: #3C3C3C;"
        "  border: 1px solid #3F3F46;"
        "  border-radius: 4px;"
        "  padding: 6px;"
        "  color: #FFFFFF;"
        "}"
        "QComboBox {"
        "  background-color: #3C3C3C;"
        "  border: 1px solid #3F3F46;"
        "  border-radius: 4px;"
        "  padding: 6px;"
        "  color: #FFFFFF;"
        "}"
        "QKeySequenceEdit {"
        "  background-color: #3C3C3C;"
        "  border: 1px solid #3F3F46;"
        "  border-radius: 4px;"
        "  padding: 6px;"
        "  color: #FFFFFF;"
        "}"
        "QPushButton {"
        "  background-color: #0078D4;"
        "  color: white;"
        "  border: none;"
        "  padding: 8px 16px;"
        "  border-radius: 4px;"
        "}"
        "QPushButton:hover {"
        "  background-color: #106EBE;"
        "}"
        "QPushButton:default {"
        "  background-color: #0078D4;"
        "}"
    );
}

void SettingsDialog::setupUi() {
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    
    m_tabWidget = new QTabWidget(this);
    mainLayout->addWidget(m_tabWidget);
    
    setupGeneralTab();
    setupHotkeyTab();
    
    // 按钮区域
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    
    QPushButton* resetButton = new QPushButton("恢复默认快捷键", this);
    connect(resetButton, &QPushButton::clicked, this, &SettingsDialog::onResetHotkeys);
    
    QPushButton* cancelButton = new QPushButton("取消", this);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
    
    QPushButton* okButton = new QPushButton("确定", this);
    okButton->setDefault(true);
    connect(okButton, &QPushButton::clicked, this, &SettingsDialog::onOkClicked);
    
    buttonLayout->addWidget(resetButton);
    buttonLayout->addStretch();
    buttonLayout->addWidget(cancelButton);
    buttonLayout->addWidget(okButton);
    
    mainLayout->addLayout(buttonLayout);
}

void SettingsDialog::setupGeneralTab() {
    QWidget* generalTab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(generalTab);
    
    // 保存设置组
    QGroupBox* saveGroup = new QGroupBox("保存设置", generalTab);
    QFormLayout* saveLayout = new QFormLayout(saveGroup);
    
    // 保存路径
    QHBoxLayout* pathLayout = new QHBoxLayout();
    m_savePathEdit = new QLineEdit(saveGroup);
    m_savePathEdit->setPlaceholderText("选择保存路径...");
    
    QPushButton* browseButton = new QPushButton("浏览...", saveGroup);
    connect(browseButton, &QPushButton::clicked, this, &SettingsDialog::onBrowseSavePath);
    
    pathLayout->addWidget(m_savePathEdit);
    pathLayout->addWidget(browseButton);
    saveLayout->addRow("保存路径：", pathLayout);
    
    // 图片格式
    m_formatCombo = new QComboBox(saveGroup);
    m_formatCombo->addItems({"PNG (无损，推荐)", "JPG (有损，体积小)", "BMP (无压缩)", "WEBP (现代格式)"});
    saveLayout->addRow("图片格式：", m_formatCombo);
    
    // 自动保存
    m_autoSaveCheck = new QCheckBox("截图后自动保存到文件", saveGroup);
    saveLayout->addRow(m_autoSaveCheck);
    
    layout->addWidget(saveGroup);
    
    // 系统设置组
    QGroupBox* systemGroup = new QGroupBox("系统设置", generalTab);
    QFormLayout* systemLayout = new QFormLayout(systemGroup);
    
    m_startWithWindowsCheck = new QCheckBox("开机自启动", systemGroup);
    systemLayout->addRow(m_startWithWindowsCheck);
    
    m_showNotificationCheck = new QCheckBox("显示截图通知", systemGroup);
    systemLayout->addRow(m_showNotificationCheck);
    
    layout->addWidget(systemGroup);
    
    layout->addStretch();
    
    m_tabWidget->addTab(generalTab, "常规");
}

void SettingsDialog::setupHotkeyTab() {
    QWidget* hotkeyTab = new QWidget();
    QVBoxLayout* layout = new QVBoxLayout(hotkeyTab);
    
    QGroupBox* hotkeyGroup = new QGroupBox("快捷键设置", hotkeyTab);
    QFormLayout* hotkeyLayout = new QFormLayout(hotkeyGroup);
    
    // 获取默认快捷键配置
    ConfigManager config;
    auto bindings = config.hotkeyBindings();
    
    for (const auto& binding : bindings) {
        QLabel* label = new QLabel(binding.description, hotkeyGroup);
        
        QKeySequenceEdit* edit = new QKeySequenceEdit(hotkeyGroup);
        edit->setKeySequence(binding.toKeySequence());
        edit->setMaximumLength(0); // 不限制长度
        
        // 连接信号以检测冲突
        connect(edit, &QKeySequenceEdit::keySequenceChanged, 
                this, &SettingsDialog::onHotkeyEdited);
        
        m_hotkeyEdits[binding.id] = edit;
        m_hotkeyLabels[binding.id] = label;
        
        hotkeyLayout->addRow(label, edit);
    }
    
    // 提示标签
    QLabel* hintLabel = new QLabel(
        "提示：点击快捷键输入框，然后按下 desired 组合键。\n"
        "如果快捷键冲突，会显示警告。", hotkeyGroup);
    hintLabel->setStyleSheet("color: #AAAAAA; font-size: 12px;");
    hotkeyLayout->addRow(hintLabel);
    
    layout->addWidget(hotkeyGroup);
    layout->addStretch();
    
    m_tabWidget->addTab(hotkeyTab, "快捷键");
}

void SettingsDialog::loadCurrentSettings() {
    ConfigManager config;
    
    m_savePath = config.savePath();
    m_imageFormat = config.imageFormat();
    m_autoSave = config.autoSave();
    m_startWithWindows = config.startWithWindows();
    m_showNotification = config.showNotification();
    
    // 更新 UI
    m_savePathEdit->setText(m_savePath);
    
    // 格式索引
    int formatIndex = 0;
    if (m_imageFormat == "JPG") formatIndex = 1;
    else if (m_imageFormat == "BMP") formatIndex = 2;
    else if (m_imageFormat == "WEBP") formatIndex = 3;
    m_formatCombo->setCurrentIndex(formatIndex);
    
    m_autoSaveCheck->setChecked(m_autoSave);
    m_startWithWindowsCheck->setChecked(m_startWithWindows);
    m_showNotificationCheck->setChecked(m_showNotification);
}

void SettingsDialog::saveCurrentSettings() {
    ConfigManager config;
    
    m_savePath = m_savePathEdit->text();
    
    // 格式
    QString format = "PNG";
    switch (m_formatCombo->currentIndex()) {
        case 1: format = "JPG"; break;
        case 2: format = "BMP"; break;
        case 3: format = "WEBP"; break;
        default: format = "PNG"; break;
    }
    
    config.setSavePath(m_savePath);
    config.setImageFormat(format);
    config.setAutoSave(m_autoSaveCheck->isChecked());
    config.setStartWithWindows(m_startWithWindowsCheck->isChecked());
    config.setShowNotification(m_showNotificationCheck->isChecked());
    
    // 保存快捷键
    QVector<HotkeyBinding> bindings;
    for (auto it = m_hotkeyEdits.begin(); it != m_hotkeyEdits.end(); ++it) {
        int id = it.key();
        QKeySequenceEdit* edit = it.value();
        
        HotkeyBinding binding;
        binding.id = id;
        binding.key = Qt::Key_NoKey;
        binding.modifiers = Qt::NoModifier;
        
        QKeySequence seq = edit->keySequence();
        if (!seq.isEmpty()) {
            int key = seq[0];
            binding.key = static_cast<Qt::Key>(key & Qt::KeyboardModifierMask);
            binding.modifiers = static_cast<Qt::KeyboardModifiers>(key & ~Qt::KeyboardModifierMask);
            binding.defaultKeySequence = seq.toString();
        }
        
        // 添加描述
        switch (id) {
            case (int)HotkeyId::FullScreen: binding.description = "全屏截图"; break;
            case (int)HotkeyId::Region: binding.description = "区域截图"; break;
            case (int)HotkeyId::Window: binding.description = "窗口截图"; break;
            case (int)HotkeyId::ColorPicker: binding.description = "取色器"; break;
            case (int)HotkeyId::Ocr: binding.description = "OCR 识别"; break;
            default: binding.description = "自定义"; break;
        }
        
        bindings.append(binding);
    }
    
    config.setHotkeyBindings(bindings);
    config.save();
}

void SettingsDialog::onBrowseSavePath() {
    QString path = QFileDialog::getExistingDirectory(
        this, "选择保存路径", m_savePath.isEmpty() ? QDir::HomePath() : m_savePath);
    
    if (!path.isEmpty()) {
        m_savePathEdit->setText(path);
    }
}

void SettingsDialog::onResetHotkeys() {
    ConfigManager config;
    auto defaultBindings = config.defaultHotkeyBindings();
    
    for (const auto& binding : defaultBindings) {
        auto it = m_hotkeyEdits.find(binding.id);
        if (it != m_hotkeyEdits.end()) {
            it.value()->setKeySequence(binding.toKeySequence());
        }
    }
    
    QMessageBox::information(this, "重置完成", "快捷键已恢复为默认设置。");
}

void SettingsDialog::onHotkeyEdited() {
    // 检查快捷键冲突
    QSet<QKeySequence> usedSequences;
    bool hasConflict = false;
    
    for (auto it = m_hotkeyEdits.begin(); it != m_hotkeyEdits.end(); ++it) {
        QKeySequence seq = it.value()->keySequence();
        if (seq.isEmpty()) continue;
        
        if (usedSequences.contains(seq)) {
            hasConflict = true;
            it.value()->setStyleSheet("border: 2px solid red;");
        } else {
            usedSequences.insert(seq);
            it.value()->setStyleSheet("");
        }
    }
    
    if (hasConflict) {
        QMessageBox::warning(this, "快捷键冲突", 
            "检测到重复的快捷键设置，请修改冲突的快捷键。");
    }
}

void SettingsDialog::onOkClicked() {
    saveCurrentSettings();
    emit settingsChanged();
    accept();
}

QVector<HotkeyBinding> SettingsDialog::hotkeyBindings() const {
    QVector<HotkeyBinding> bindings;
    
    for (auto it = m_hotkeyEdits.begin(); it != m_hotkeyEdits.end(); ++it) {
        int id = it.key();
        QKeySequence seq = it.value()->keySequence();
        
        HotkeyBinding binding;
        binding.id = id;
        binding.key = Qt::Key_NoKey;
        binding.modifiers = Qt::NoModifier;
        
        if (!seq.isEmpty()) {
            int key = seq[0];
            binding.key = static_cast<Qt::Key>(key & Qt::KeyboardModifierMask);
            binding.modifiers = static_cast<Qt::KeyboardModifiers>(key & ~Qt::KeyboardModifierMask);
            binding.defaultKeySequence = seq.toString();
        }
        
        bindings.append(binding);
    }
    
    return bindings;
}

void SettingsDialog::applySettings() {
    saveCurrentSettings();
}