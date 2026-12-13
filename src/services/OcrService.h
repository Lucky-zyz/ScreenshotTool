/**
 * OcrService - OCR 文字识别服务
 * 
 * 使用 Windows.Media.Ocr API（Windows 10/11 内置）
 * 支持中文、英文等多种语言
 * 无需额外依赖
 */

#pragma once

#include <QString>
#include <QImage>
#include <QVector>

// OCR 识别结果
struct OcrResult {
    QString text;           // 完整文本
    QVector<QRect> words;   // 每个词的位置
    double confidence;      // 置信度 (0-1)
    bool success;           // 是否成功
    
    OcrResult() : confidence(0), success(false) {}
};

class OcrService {
public:
    OcrService();
    ~OcrService();
    
    /**
     * 识别图片中的文字
     * @param image 要识别的图片
     * @return 识别结果
     */
    OcrResult recognizeText(const QImage& image);
    
    /**
     * 识别图片中的文字（仅返回文本）
     */
    QString recognizeTextSimple(const QImage& image);
    
    /**
     * 检查 OCR 是否可用
     */
    static bool isAvailable();
    
    /**
     * 获取支持的语言列表
     */
    static QStringList availableLanguages();
    
    /**
     * 设置识别语言
     * @param language 语言代码，如 "zh-Hans"（简体中文）、"en-US"（英文）
     */
    void setLanguage(const QString& language);
    QString currentLanguage() const;

private:
    class Impl;
    Impl* m_impl;
    QString m_language;
    
    /**
     * 将 QImage 转换为 WinRT 流
     */
    // 实现细节在 .cpp 中
};