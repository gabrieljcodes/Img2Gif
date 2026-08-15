#include "MediaExtractor.h"
#include <QFileInfo>
#include <QImageReader>
#include <QImage>
#include <QDir>
#include <QDebug>
#include <QProcess>
#include <QStandardPaths>
#include "stb_image.h"

#ifdef _WIN32
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "ole32.lib")
#endif

namespace Img2Gif {

static void logExtractor(const QString& msg) {
    QFile file(QDir::tempPath() + "/Img2Gif_MediaExtractor.log");
    if (file.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&file);
        out << msg << "\n";
    }
}

static QStringList extractVideoWithFFmpeg(const QString& path, const QString& tempDir, int targetFps) {
    QString ffmpegExe = QStandardPaths::findExecutable("ffmpeg");
    if (ffmpegExe.isEmpty()) {
        logExtractor("FFmpeg executable not found in PATH.");
        return {};
    }

    logExtractor("Found FFmpeg: " + ffmpegExe + ", starting extraction...");

    QString outPattern = tempDir + "/frame_%04d.png";
    QStringList args;
    args << "-y" << "-i" << path;

    if (targetFps > 0) {
        args << "-vf" << QString("fps=%1").arg(targetFps);
    }

    args << "-q:v" << "2" << outPattern;

    QProcess process;
    process.start(ffmpegExe, args);
    bool finished = process.waitForFinished(60000);
    if (!finished) {
        logExtractor("FFmpeg process timed out or failed to start.");
        process.kill();
        return {};
    }

    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        logExtractor(QString("FFmpeg failed with exit code %1: %2")
            .arg(process.exitCode())
            .arg(QString::fromUtf8(process.readAllStandardError())));
        return {};
    }

    QDir dir(tempDir);
    QFileInfoList entries = dir.entryInfoList(QStringList() << "frame_*.png", QDir::Files, QDir::Name);
    QStringList extracted;
    for (const auto& fi : entries) {
        extracted.append(fi.absoluteFilePath());
    }

    logExtractor(QString("FFmpeg extracted %1 frames from video.").arg(extracted.size()));
    return extracted;
}

bool MediaExtractor::isVideo(const QString& path) {
    QString ext = QFileInfo(path).suffix().toLower();
    return ext == "mp4" || ext == "avi" || ext == "webm" || ext == "mkv" || ext == "mov";
}

bool MediaExtractor::isGifOrWebp(const QString& path) {
    QString ext = QFileInfo(path).suffix().toLower();
    return ext == "gif" || ext == "webp";
}

QStringList MediaExtractor::extractFrames(const QString& path, const QString& tempDir, int targetFps) {
    logExtractor("=== Starting extraction for: " + path);
    logExtractor("Temp dir: " + tempDir);
    
    bool mkpathOk = QDir().mkpath(tempDir);
    logExtractor(QString("mkpath returned: %1").arg(mkpathOk ? "true" : "false"));
    
    QStringList extracted;

    if (isGifOrWebp(path)) {
        logExtractor("Detected as GIF/WebP");
        
        // Try stb_image first for GIFs (doesn't require Qt plugins)
        if (path.endsWith(".gif", Qt::CaseInsensitive)) {
            QFile f(path);
            if (f.open(QIODevice::ReadOnly)) {
                QByteArray data = f.readAll();
                int w, h, frames, comp;
                int* delays = nullptr;
                stbi_uc* raw = stbi_load_gif_from_memory((const stbi_uc*)data.constData(), data.size(), &delays, &w, &h, &frames, &comp, 4);
                if (raw && frames > 0) {
                    logExtractor(QString("stb_image extracted %1 frames").arg(frames));
                    
                    int currentExtracted = 0;
                    float timeAccumulator = 0.0f;
                    float msPerTargetFrame = targetFps > 0 ? (1000.0f / targetFps) : 100.0f;

                    for (int i = 0; i < frames; ++i) {
                        QImage img(raw + (i * w * h * 4), w, h, QImage::Format_RGBA8888);
                        
                        int delay = (delays && delays[i] > 0) ? delays[i] : 100;
                        timeAccumulator += delay;
                        
                        while (timeAccumulator >= msPerTargetFrame || (i == frames - 1 && timeAccumulator > msPerTargetFrame / 2)) {
                            QString outPath = tempDir + QString("/frame_%1.png").arg(currentExtracted, 4, 10, QChar('0'));
                            img.save(outPath, "PNG");
                            extracted.append(outPath);
                            currentExtracted++;
                            timeAccumulator -= msPerTargetFrame;
                        }
                    }
                    stbi_image_free(raw);
                    if (delays) stbi_image_free(delays);
                    return extracted;
                }
            }
        }
        
        // Fallback to QImageReader (for WebP or if stb_image fails)
        QImageReader reader(path);
        if (reader.supportsAnimation()) {
            logExtractor("supportsAnimation is TRUE");
            int count = reader.imageCount();
            int i = 0;
            while (true) {
                if (count > 0 && i >= count) break;
                
                QImage frame = reader.read();
                if (frame.isNull()) break;
                
                QString outPath = tempDir + QString("/frame_%1.png").arg(i, 4, 10, QChar('0'));
                frame.save(outPath, "PNG");
                extracted.append(outPath);
                
                i++;
            }
            logExtractor(QString("Extracted %1 frames via QImageReader.").arg(extracted.size()));
            return extracted;
        } else {
            logExtractor("supportsAnimation is FALSE. Returning single file.");
            extracted.append(path);
            return extracted;
        }
    }

#ifdef _WIN32
    if (isVideo(path)) {
        logExtractor("Detected as Video. Starting MSMF.");
        
        CoInitializeEx(NULL, COINIT_MULTITHREADED); // Ensure COM is initialized
        
        HRESULT hr = MFStartup(MF_VERSION);
        if (FAILED(hr)) {
            logExtractor(QString("MFStartup failed: %1").arg(hr, 0, 16));
            return extractVideoWithFFmpeg(path, tempDir, targetFps);
        }

        IMFSourceReader* pReader = nullptr;
        QString nativePath = QDir::toNativeSeparators(path);
        logExtractor("Native path: " + nativePath);
        
        IMFAttributes* pAttributes = nullptr;
        MFCreateAttributes(&pAttributes, 1);
        pAttributes->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING, TRUE);

        hr = MFCreateSourceReaderFromURL(reinterpret_cast<LPCWSTR>(nativePath.utf16()), pAttributes, &pReader);
        pAttributes->Release();

        if (FAILED(hr)) {
            logExtractor(QString("MFCreateSourceReaderFromURL failed: %1").arg(hr, 0, 16));
            MFShutdown();
            return extractVideoWithFFmpeg(path, tempDir, targetFps);
        }
        logExtractor("MFCreateSourceReaderFromURL succeeded.");

        IMFMediaType* pType = nullptr;
        hr = MFCreateMediaType(&pType);
        if (SUCCEEDED(hr)) {
            pType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
            pType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);
            hr = pReader->SetCurrentMediaType(MF_SOURCE_READER_FIRST_VIDEO_STREAM, NULL, pType);
            if (FAILED(hr)) logExtractor(QString("SetCurrentMediaType failed: %1").arg(hr, 0, 16));
            pType->Release();
        }

        if (FAILED(hr)) {
            pReader->Release();
            MFShutdown();
            return extractVideoWithFFmpeg(path, tempDir, targetFps);
        }
        logExtractor("Configured Media Type successfully.");

        int frameIndex = 0;
        LONGLONG step100ns = targetFps > 0 ? (10000000LL / targetFps) : 0;
        LONGLONG nextExpectedTimestamp = 0;

        while (true) {
            DWORD streamIndex, flags;
            LONGLONG llTimestamp;
            IMFSample* pSample = nullptr;
            
            hr = pReader->ReadSample(MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, &streamIndex, &flags, &llTimestamp, &pSample);
            if (FAILED(hr) || (flags & MF_SOURCE_READERF_ENDOFSTREAM)) {
                if (pSample) pSample->Release();
                break;
            }

            if (pSample) {
                bool keep = true;
                if (step100ns > 0) {
                    if (llTimestamp < nextExpectedTimestamp && frameIndex > 0) {
                        keep = false;
                    } else {
                        nextExpectedTimestamp += step100ns;
                    }
                }

                if (keep) {
                    IMFMediaBuffer* pBuffer = nullptr;
                    hr = pSample->ConvertToContiguousBuffer(&pBuffer);
                    if (SUCCEEDED(hr)) {
                        BYTE* pData = nullptr;
                        DWORD cbData = 0;
                        hr = pBuffer->Lock(&pData, NULL, &cbData);
                        if (SUCCEEDED(hr)) {
                            IMFMediaType* pCurrentType = nullptr;
                            if (SUCCEEDED(pReader->GetCurrentMediaType(MF_SOURCE_READER_FIRST_VIDEO_STREAM, &pCurrentType))) {
                                UINT32 width = 0, height = 0;
                                MFGetAttributeSize(pCurrentType, MF_MT_FRAME_SIZE, &width, &height);
                                
                                if (width > 0 && height > 0) {
                                    // Convert BGRA to QImage
                                    QImage img(pData, width, height, QImage::Format_RGB32);
                                    
                                    // Check stride to see if image is bottom-up (which is standard for RGB32 in MSMF)
                                    LONG stride = 0;
                                    bool isBottomUp = false;
                                    if (SUCCEEDED(pCurrentType->GetUINT32(MF_MT_DEFAULT_STRIDE, (UINT32*)&stride))) {
                                        isBottomUp = (stride < 0);
                                    } else if (SUCCEEDED(MFGetStrideForBitmapInfoHeader(MFVideoFormat_RGB32.Data1, width, &stride))) {
                                        isBottomUp = (stride < 0);
                                    }
                                    
                                    if (isBottomUp) {
                                        img = img.mirrored(false, true);
                                    }
                                    
                                    QString outPath = tempDir + QString("/frame_%1.png").arg(frameIndex, 4, 10, QChar('0'));
                                    bool saved = img.save(outPath, "PNG");
                                    if (!saved) logExtractor("Failed to save frame: " + outPath);
                                    
                                    extracted.append(outPath);
                                    frameIndex++;
                                }
                                pCurrentType->Release();
                            }
                            pBuffer->Unlock();
                        }
                        pBuffer->Release();
                    }
                }
                pSample->Release();
            }
        }

        logExtractor(QString("Extracted %1 frames from Video.").arg(extracted.size()));
        pReader->Release();
        MFShutdown();
        if (!extracted.isEmpty()) {
            return extracted;
        }
        return extractVideoWithFFmpeg(path, tempDir, targetFps);
    }
#else
    if (isVideo(path)) {
        logExtractor("Detected as Video on non-Windows. Using FFmpeg.");
        QStringList videoFrames = extractVideoWithFFmpeg(path, tempDir, targetFps);
        if (!videoFrames.isEmpty()) {
            return videoFrames;
        }
    }
#endif

    extracted.append(path);
    return extracted;
}

} // namespace Img2Gif
