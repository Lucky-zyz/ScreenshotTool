/**
 * OcrService - OCR 文字识别服务实现
 * 
 * 使用 Windows.Media.Ocr WinRT API
 * 需要 Windows 10/11 和相应的语言包
 */

#include "OcrService.h"
#include <QDebug>
#include <QBuffer>
#include <QImageWriter>

// Windows WinRT 头文件
// 注意：这些头文件需要 Windows SDK 支持
#ifdef _WIN32

#include <winrt/Windows.Media.Ocr.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.Globalization.h>
#include <winrt/base.h>

// OCR 实现类（使用 Pimpl 隐藏 WinRT 细节）
class OcrService::Impl {
public:
    Impl() {
        try {
            // 初始化 WinRT
            winrt::init_apartment(winrt::apartment_type::multi_threaded);
        } catch (const winrt::hresult_error& e) {
            qWarning() << "Failed to init WinRT:" << e.message().c_str();
        }
    }
    
    ~Impl() {
        try {
            winrt::clear_apartment();
        } catch (...) {
            // 忽略清理错误
        }
    }
    
    /**
     * 执行 OCR 识别
     */
    OcrResult recognize(const QImage& image, const QString& language = "zh-Hans") {
        OcrResult result;
        
        if (image.isNull()) {
            result.success = false;
            return result;
        }
        
        try {
            // 1. 将 QImage 转换为 PNG 字节流
            QByteArray pngData;
            QBuffer buffer(&pngData);
            buffer.open(QIODevice::WriteOnly);
            
            if (!image.save(&buffer, "PNG")) {
                qWarning() << "Failed to convert QImage to PNG";
                result.success = false;
                return result;
            }
            
            // 2. 创建 WinRT 流
            winrt::Windows::Storage::Streams::InMemoryRandomAccessStream stream;
            winrt::Windows::Storage::Streams::DataWriter writer(stream.GetOutputStreamAt(0));
            
            // 将 QByteArray 转换为 WinRT Buffer
            winrt::Windows::Storage::Streams::Buffer winrtBuffer(
                reinterpret_cast<uint8_t*>(pngData.data()),
                static_cast<uint32_t>(pngData.size())
            );
            
            writer.WriteBuffer(winrtBuffer);
            writer.StoreAsync();
            
            // 3. 解码图片
            auto decoder = winrt::Windows::Graphics::Imaging::BitmapDecoder::CreateAsync(stream).get();
            auto bitmap = decoder.GetBitmap().get();
            
            // 4. 创建 OCR 引擎
            winrt::Windows::Globalization::Language lang(language.toStdWString().c_str());
            auto ocrEngine = winrt::Windows::Media::Ocr::OcrEngine::TryCreateFromLanguage(lang);
            
            if (!ocrEngine) {
                // 尝试使用默认语言
                ocrEngine = winrt::Windows::Media::Ocr::OcrEngine::TryCreateFromUserProfileLanguages();
                
                if (!ocrEngine) {
                    qWarning() << "Failed to create OCR engine. Language pack may not be installed.";
                    result.success = false;
                    return result;
                }
            }
            
            // 5. 执行识别
            auto ocrResult = ocrEngine.RecognizeAsync(bitmap).get();
            
            // 6. 提取文本
            result.text = QString::fromStdWString(ocrResult.Text().c_str());
            result.success = true;
            
            // 7. 提取词位置（可选）
            for (const auto& line : ocrResult.Lines()) {
                for (const auto& word : line.Words()) {
                    QRect wordRect(
                        word.BoundingRect().X,
                        word.BoundingRect().Y,
                        static_cast<int>(word.BoundingRect().Width),
                        static_cast<int>(word.BoundingRect().Height)
                    );
                    result.words.append(wordRect);
                }
            }
            
            // 8. 计算置信度（简单估算）
            result.confidence = result.text.isEmpty() ? 0.0 : 0.85;
            
        } catch (const winrt::hresult_error& e) {
            qWarning() << "OCR recognition failed:" << e.message().c_str();
            result.success = false;
        } catch (const std::exception& e) {
            qWarning() << "OCR error:" << e.what();
            result.success = false;
        }
        
        return result;
    }
    
    /**
     * 检查 OCR 是否可用
     */
    bool isOcrAvailable() {
        try {
            auto engine = winrt::Windows::Media::Ocr::OcrEngine::TryCreateFromUserProfileLanguages();
            return engine != nullptr;
        } catch (...) {
            return false;
        }
    }
    
    /**
     * 获取支持的语言
     */
    QStringList getAvailableLanguages() {
        QStringList languages;
        
        try {
            auto languagesMap = winrt::Windows::Media::Ocr::OcrEngine::AvailableRecognizerLanguages();
            for (const auto& lang : languagesMap) {
                languages.append(QString::fromStdWString(lang.LanguageTag().c_str()));
            }
        } catch (...) {
            // 返回默认语言列表
            languages << "zh-Hans" << "zh-Hant" << "en-US" << "ja-JP" << "ko-KR";
        }
        
        return languages;
    }
};

#endif // _WIN32

// ========== OcrService 公共接口实现 ==========

OcrService::OcrService()
    : m_language("zh-Hans")
{
#ifdef _WIN32
    m_impl = new Impl();
#endif
}

OcrService::~OcrService() {
#ifdef _WIN32
    delete m_impl;
#endif
}

OcrResult OcrService::recognizeText(const QImage& image) {
#ifdef _WIN32
    if (m_impl) {
        return m_impl->recognize(image, m_language);
    }
#endif
    
    // 非 Windows 平台或初始化失败
    OcrResult result;
    result.success = false;
    qWarning() << "OCR is only available on Windows 10/11";
    return result;
}

QString OcrService::recognizeTextSimple(const QImage& image) {
    OcrResult result = recognizeText(image);
    return result.success ? result.text : QString();
}

bool OcrService::isAvailable() {
#ifdef _WIN32
    OcrService service;
    if (service.m_impl) {
        return service.m_impl->isOcrAvailable();
    }
#endif
    return false;
}

QStringList OcrService::availableLanguages() {
#ifdef _WIN32
    OcrService service;
    if (service.m_impl) {
        return service.m_impl->getAvailableLanguages();
    }
#endif
    
    // 默认语言列表
    return {"zh-Hans", "zh-Hant", "en-US", "ja-JP", "ko-KR"};
}

void OcrService::setLanguage(const QString& language) {
    m_language = language;
}

QString OcrService::currentLanguage() const {
    return m_language;
}