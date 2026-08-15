#include <QGuiApplication>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <iostream>
#include <cstdlib>

#include "core/Image.h"
#include "core/MediaExtractor.h"
#include "core/ProjectModel.h"
#include "export/GifExporter.h"
#include "export/WebPExporter.h"
#include "export/ApngExporter.h"
#include "engine/AnimationRenderer.h"

using namespace Img2Gif;

#define TEST_CHECK(cond, msg) \
    if (!(cond)) { \
        std::cerr << "[FAIL] " << msg << " (" << #cond << " at " << __FILE__ << ":" << __LINE__ << ")\n"; \
        std::exit(1); \
    }

int main(int argc, char* argv[]) {
    // Force offscreen platform for headless test execution
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);

    std::cout << "[TEST] Starting Img2Gif Multiplatform Verification Tests...\n";

    QString testDir = QDir::tempPath() + "/Img2Gif_Tests";
    QDir().mkpath(testDir);

    // ── 1. Create a 1-second test MP4 video using ffmpeg ────────────────────
    QString testVideoPath = testDir + "/sample.mp4";
    std::cout << "[TEST 1] Creating test MP4 video: " << testVideoPath.toStdString() << "\n";
    {
        QProcess proc;
        proc.start("ffmpeg", QStringList() << "-y" << "-f" << "lavfi" << "-i" << "testsrc=duration=1:size=160x120:rate=30" << testVideoPath << "-loglevel" << "error");
        bool ok = proc.waitForFinished(15000);
        TEST_CHECK(ok && proc.exitCode() == 0, "Could not generate test video via ffmpeg");
    }
    TEST_CHECK(QFile::exists(testVideoPath), "Test video file does not exist");
    std::cout << "[PASS] Test video generated successfully.\n";

    // ── 2. Test MediaExtractor on Video (FFmpeg on Linux / MSMF on Windows) ──
    std::cout << "[TEST 2] Testing MediaExtractor::extractFrames with targetFps=10...\n";
    TEST_CHECK(MediaExtractor::isVideo(testVideoPath), "isVideo returned false for MP4");
    QString extractDir = testDir + "/extracted_frames";
    QStringList extracted = MediaExtractor::extractFrames(testVideoPath, extractDir, 10);
    std::cout << "[INFO] Extracted " << extracted.size() << " frames.\n";
    TEST_CHECK(!extracted.isEmpty(), "Extracted frame list is empty");
    TEST_CHECK(extracted.size() >= 9 && extracted.size() <= 11, "Expected ~10 extracted frames");
    for (const auto& f : extracted) {
        TEST_CHECK(QFile::exists(f), "Extracted frame file does not exist");
        Image img = Image::fromFile(f);
        TEST_CHECK(!img.isNull(), "Failed to load extracted frame as Image");
        TEST_CHECK(img.width() == 160 && img.height() == 120, "Frame dimensions mismatch");
    }
    std::cout << "[PASS] Video frame extraction working perfectly!\n";

    // ── 3. Test GIF Exporter (gifski) ────────────────────────────────────────
    std::cout << "[TEST 3] Testing GifExporter (gifski Rust backend)...\n";
    std::vector<Image> frames;
    for (int i = 0; i < 5; ++i) {
        Image f(100, 100);
        f.fill(static_cast<uint8_t>(i * 50), 100, 200, 255);
        frames.push_back(f);
    }

    ExportSettings settings;
    settings.width = 100;
    settings.height = 100;
    settings.fps = 10;
    settings.gifQuality = 90;
    settings.loop = true;

    QString gifPath = testDir + "/output.gif";
    GifExporter gifExp;
    bool gifOk = gifExp.exportAnimation(frames, settings, gifPath);
    TEST_CHECK(gifOk, "GifExporter returned false");
    TEST_CHECK(QFile::exists(gifPath), "GIF output file not created");
    {
        QFile gifFile(gifPath);
        TEST_CHECK(gifFile.open(QIODevice::ReadOnly), "Could not open GIF output file");
        QByteArray gifHeader = gifFile.read(6);
        TEST_CHECK(gifHeader.startsWith("GIF89a") || gifHeader.startsWith("GIF87a"), "Invalid GIF header");
        std::cout << "[PASS] GifExporter generated valid GIF (" << gifFile.size() << " bytes).\n";
    }

    // ── 4. Test WebP Exporter (libwebp) ──────────────────────────────────────
    std::cout << "[TEST 4] Testing WebPExporter (libwebp)...\n";
    QString webpPath = testDir + "/output.webp";
    settings.webpQuality = 90;
    WebPExporter webpExp;
    bool webpOk = webpExp.exportAnimation(frames, settings, webpPath);
    TEST_CHECK(webpOk, "WebPExporter returned false");
    TEST_CHECK(QFile::exists(webpPath), "WebP output file not created");
    {
        QFile webpFile(webpPath);
        TEST_CHECK(webpFile.open(QIODevice::ReadOnly), "Could not open WebP output file");
        QByteArray webpHeader = webpFile.read(12);
        TEST_CHECK(webpHeader.startsWith("RIFF") && webpHeader.endsWith("WEBP"), "Invalid WebP header");
        std::cout << "[PASS] WebPExporter generated valid Animated WebP (" << webpFile.size() << " bytes).\n";
    }

    // ── 5. Test APNG Exporter (libpng) ───────────────────────────────────────
    std::cout << "[TEST 5] Testing ApngExporter (libpng)...\n";
    QString apngPath = testDir + "/output.png";
    ApngExporter apngExp;
    bool apngOk = apngExp.exportAnimation(frames, settings, apngPath);
    TEST_CHECK(apngOk, "ApngExporter returned false");
    TEST_CHECK(QFile::exists(apngPath), "APNG output file not created");
    {
        QFile apngFile(apngPath);
        TEST_CHECK(apngFile.open(QIODevice::ReadOnly), "Could not open APNG output file");
        QByteArray pngHeader = apngFile.read(8);
        const char expectedSig[] = { (char)137, 80, 78, 71, 13, 10, 26, 10 };
        TEST_CHECK(std::memcmp(pngHeader.constData(), expectedSig, 8) == 0, "Invalid PNG signature");
        std::cout << "[PASS] ApngExporter generated valid APNG (" << apngFile.size() << " bytes).\n";
    }

    // ── 6. Test ProjectModel and AnimationRenderer integration ───────────────
    std::cout << "[TEST 6] Testing ProjectModel & AnimationRenderer integration...\n";
    ProjectModel model;
    model.setFps(10);
    model.setOutputWidth(200);
    model.setOutputHeight(200);
    model.setTransitionType(TransitionType::Crossfade);
    model.setTransitionDuration(0.5f);
    model.setDurationPerImage(1.0f);
    model.addFiles(QStringList() << testVideoPath);
    TEST_CHECK(model.itemCount() == 1, "ProjectModel did not add video");

    AnimationRenderer renderer(&model);
    std::vector<Image> rendered = renderer.renderAllFrames();
    TEST_CHECK(!rendered.empty(), "AnimationRenderer produced empty frames");
    TEST_CHECK(rendered[0].width() == 200 && rendered[0].height() == 200, "Rendered dimensions mismatch");
    std::cout << "[PASS] AnimationRenderer rendered " << rendered.size() << " frames successfully!\n";

    // Clean up
    QDir(testDir).removeRecursively();

    std::cout << "\n============================================\n";
    std::cout << " ALL COMPATIBILITY TESTS PASSED SUCCESSFULLY!\n";
    std::cout << "============================================\n";

    return 0;
}
