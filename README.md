# Img2Gif — Animation Creator

A modern C++ desktop application that creates **GIF**, **Animated WebP**, and **APNG** animations from image sequences.

![Qt 6](https://img.shields.io/badge/Qt-6-41CD52?style=flat-square&logo=qt)
![C++17](https://img.shields.io/badge/C++-17-00599C?style=flat-square&logo=c%2B%2B)
![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20Linux%20%7C%20macOS-blue?style=flat-square)

## Features

- **Folder Import** — Automatically load and sort all images from a folder
- **Real-time Preview** — See your animation exactly as it will be exported
- **Rich Effects** — Crossfade, Fade In/Out, Zoom (Ken Burns), Pan, Rotation, Opacity
- **Easing Functions** — Linear, Ease In/Out, Cubic In/Out
- **High-Quality GIF** — Per-frame color quantization via libimagequant + Floyd-Steinberg dithering
- **Lossless WebP** — Animated WebP via libwebp
- **APNG** — Custom encoder with backward-compatible PNG output
- **Dark Theme** — Modern, clean UI with dark color palette

## Technology Stack

| Component        | Library            | Purpose                          |
|------------------|--------------------|----------------------------------|
| UI Framework     | Qt 6 (Widgets)     | Cross-platform desktop UI        |
| Image Loading    | stb_image          | Zero-dependency image loader     |
| Image Resizing   | stb_image_resize2  | High-quality resize/resampling   |
| GIF Quantization | libimagequant      | Best-in-class color quantization |
| GIF Encoding     | cgif               | Lightweight GIF encoder          |
| WebP Encoding    | libwebp            | Google's WebP encoder            |
| APNG Encoding    | Custom (libpng)    | Raw APNG chunk writer            |

## Building

### Prerequisites

- **CMake** ≥ 3.20
- **C++17** compatible compiler (MSVC 2019+, GCC 9+, Clang 10+)
- **vcpkg** (for dependency management)

### Install Dependencies

```bash
# Set VCPKG_ROOT environment variable to your vcpkg installation
vcpkg install qtbase libwebp[anim,mux] libpng libimagequant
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

1. **File → Open Folder** (Ctrl+O) — Select a folder containing images
2. Configure animation settings in the right panel:
   - FPS, duration per image, transition effect and duration
   - Output resolution and format
   - GIF quality (0–100, visible only for GIF format)
3. Preview the animation with the play/pause controls
4. Click **Export Animation** or **File → Export** (Ctrl+E)

## License

MIT
