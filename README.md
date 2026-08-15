# Img2Gif — Animation Creator

A modern C++ desktop application that creates **GIF**, **Animated WebP**, and **APNG** animations from image sequences and video clips. Fully cross-platform on **Linux** and **Windows**.

![Qt 6](https://img.shields.io/badge/Qt-6-41CD52?style=flat-square&logo=qt)
![C++17](https://img.shields.io/badge/C++-17-00599C?style=flat-square&logo=c%2B%2B)
![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20Linux-blue?style=flat-square)

## Features

- **Media Import** — Add images, animated GIFs, animated WebP, and videos (MP4, AVI, WebM, MKV, MOV) into the timeline
- **Folder Import** — Automatically load and sort all files from a folder
- **Real-time Preview** — See your animation exactly as it will be exported (with OpenGL acceleration and CPU fallback)
- **Rich Effects** — Crossfade, Fade In/Out, Zoom (Ken Burns), Pan (Left/Right/Up/Down), Rotation, Opacity
- **Easing Functions** — Linear, Ease In/Out, Cubic In/Out
- **High-Quality GIF** — Stunning quality via `gifski` (Rust) with advanced cross-frame quantization
- **Lossless / Lossy WebP** — Animated WebP via `libwebp` with configurable quality
- **APNG** — Custom encoder with backward-compatible PNG output
- **Configuration Profiles** — Save and import your settings (.ini)
- **Dark Theme** — Modern, clean UI with dark color palette

## Technology Stack

| Component        | Library / Tool        | Platform Support                 | Purpose                          |
|------------------|-----------------------|----------------------------------|----------------------------------|
| UI Framework     | Qt 6 (Widgets/OpenGL) | Linux / Windows                  | Cross-platform desktop UI        |
| Image Loading    | stb_image             | Linux / Windows                  | Zero-dependency image loader     |
| Video Decoding   | MSMF & FFmpeg         | MSMF (Windows) / FFmpeg (Linux)  | Native video frame decoding      |
| GIF Extraction   | stb_image / Qt        | Linux / Windows                  | Native GIF frame decoding        |
| Image Resizing   | stb_image_resize2     | Linux / Windows                  | High-quality resize/resampling   |
| GIF Encoding     | gifski (Rust)         | Linux / Windows                  | Best-in-class GIF encoder        |
| WebP Encoding    | libwebp               | Linux / Windows                  | Google's WebP encoder            |
| APNG Encoding    | Custom (libpng)       | Linux / Windows                  | Raw APNG chunk writer            |

## Building

### Prerequisites

- **CMake** ≥ 3.20
- **C++17** compatible compiler (GCC 9+, Clang 10+, MSVC 2019+)
- **Rust Toolchain** (`rustc` & `cargo`) — required for compiling `gifski` via Corrosion

---

### Linux

#### 1. Install Dependencies

- **Arch Linux / CachyOS / Manjaro**:
  ```bash
  sudo pacman -S qt6-base qt6-declarative libwebp libpng ffmpeg rust
  ```

- **Ubuntu / Debian (22.04+)**:
  ```bash
  sudo apt install qt6-base-dev qt6-base-private-dev libgl1-mesa-dev libwebp-dev libpng-dev ffmpeg cargo
  ```

- **Fedora**:
  ```bash
  sudo dnf install qt6-qtbase-devel libwebp-devel libpng-devel ffmpeg cargo
  ```

#### 2. Build

```bash
# Using CMake presets
cmake --preset default
cmake --build build -j$(nproc)

# Or manual CMake
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

#### 3. Run

```bash
./build/src/app/Img2Gif
```

#### 4. Install (Optional)

```bash
sudo cmake --install build
```

---

### Windows

#### 1. Install Dependencies via vcpkg

```cmd
vcpkg install qtbase libwebp[anim,mux] libpng
```

#### 2. Build

```cmd
cmake --preset vcpkg-release
cmake --build build-vcpkg --config Release
```

#### 3. Run

```cmd
.\build-vcpkg\src\app\Release\Img2Gif.exe
```

---

## Architecture

```
src/
├── core/       Core types: Image, ProjectModel, Timeline, Easing, MediaExtractor
├── effects/    Effect classes: Fade, Crossfade, Zoom, Pan, Rotation, Opacity
├── engine/     AnimationRenderer (shared by preview & export with OpenGL)
├── export/     Format encoders: GIF (gifski), WebP (libwebp), APNG (libpng) + ExportManager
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
