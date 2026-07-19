# Img2Gif — Animation Creator

A modern C++ desktop application that creates **GIF**, **Animated WebP**, and **APNG** animations from image sequences.

![Qt 6](https://img.shields.io/badge/Qt-6-41CD52?style=flat-square&logo=qt)
![C++17](https://img.shields.io/badge/C++-17-00599C?style=flat-square&logo=c%2B%2B)
![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20Linux%20%7C%20macOS-blue?style=flat-square)

## Features

- **Media Import** — Add images, GIFs, and MP4/AVI videos into the timeline natively (no FFmpeg needed)
- **Folder Import** — Automatically load and sort all files from a folder
- **Real-time Preview** — See your animation exactly as it will be exported
- **Rich Effects** — Crossfade, Fade In/Out, Zoom (Ken Burns), Pan, Rotation, Opacity
- **Easing Functions** — Linear, Ease In/Out, Cubic In/Out
- **High-Quality GIF** — Stunning quality via `gifski` (Rust) with advanced cross-frame quantization
- **Lossless WebP** — Animated WebP via `libwebp` with configurable quality
- **APNG** — Custom encoder with backward-compatible PNG output
- **Configuration Profiles** — Save and import your settings (.ini)
- **Dark Theme** — Modern, clean UI with dark color palette

## Technology Stack

| Component        | Library            | Purpose                          |
|------------------|--------------------|----------------------------------|
| UI Framework     | Qt 6 (Widgets)     | Cross-platform desktop UI        |
| Image Loading    | stb_image          | Zero-dependency image loader     |
| Video Decoding   | MSMF (Media Found.)| Native Windows video decoding    |
| GIF Extraction   | stb_image          | Native GIF frame decoding        |
| Image Resizing   | stb_image_resize2  | High-quality resize/resampling   |
| GIF Encoding     | gifski (Rust)      | Best-in-class GIF encoder        |
| WebP Encoding    | libwebp            | Google's WebP encoder            |
| APNG Encoding    | Custom (libpng)    | Raw APNG chunk writer            |

## Building

### Prerequisites

- **CMake** ≥ 3.20
- **C++17** compatible compiler (MSVC 2019+, GCC 9+, Clang 10+)
- **Rust Toolchain** (required for compiling `gifski` via Corrosion)
- **vcpkg** (for dependency management)

### Install Dependencies

```bash
# Set VCPKG_ROOT environment variable to your vcpkg installation
vcpkg install qtbase libwebp[anim,mux] libpng
```

### Build

```bash
cmake --preset default
cmake --build build --config Release
```

### Run

```bash
./build/src/app/Release/Img2Gif.exe
```

## Architecture

```
src/
├── core/       Core types: Image, ProjectModel, Timeline, Easing
├── effects/    Effect classes: Fade, Crossfade, Zoom, Pan, Rotation, Opacity
├── engine/     AnimationRenderer (shared by preview & export)
├── export/     Format encoders: GIF, WebP, APNG + ExportManager
├── ui/         Qt widgets: MainWindow, panels, dialogs, dark theme
└── app/        Entry point (main.cpp)
```

The **AnimationRenderer** is the single rendering engine used by both the real-time preview and the export pipeline, ensuring pixel-perfect WYSIWYG output.

## Usage

1. **File → Open Folder** (Ctrl+O) or **Open File(s)** (Ctrl+Shift+O) — Select images/videos
2. Configure animation settings in the right panel:
   - FPS, duration per image, transition effect and duration
   - Output resolution (use `⇄` to swap width/height) and scale mode
   - Output format (GIF, WebP, APNG) and quality slider
3. Save or load your configuration via **File → Export Config** and **Import Config**
4. Preview the animation with the play/pause controls
5. Click **Export Animation** or **File → Export** (Ctrl+E)

## License

GPLv3
