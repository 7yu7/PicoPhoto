# PicoPhoto

A simple, lightweight image editor focused on essential image editing tools.

## The Problem

Image editing programs, especially on Linux, tend to be clunky. Advanced programs such as GIMP and Krita offer many features beyond what I need, making them feel bloated. Meanwhile, lighter-weight alternatives often have poor user interfaces.

This project aims to provide a simpler alternative with only the essential image editing features.

## How It Works

PicoPhoto lets you open images, make edits using a brush tool, and save the edited image.

Current features:
- Loading and saving images (PNG, JPG).
- Multiple open images with tabs.
- Smooth panning and zooming.
- Customizable brush (color, size, antialiasing).
- Multi-step Undo and Redo per tab.

<img src="docs/flowchart.png" alt="System flowchart" width="600">

## Tech Stack

- **Language:** C++17
- **Libraries:** Qt 6 (Widgets)
- **Build System:** CMake (3.16+)

## Setup

### Windows
Download the latest Windows release from the [Releases](https://github.com/7yu7/PicoPhoto/releases) page, extract the `.zip`, and run `PicoPhoto.exe`.

### Linux (Build from Source)

#### Prerequisites
- CMake 3.16 or newer
- A C++17-compatible compiler
- Qt 6 (`Qt6Widgets`)

On Ubuntu / Debian:
```bash
sudo apt update && sudo apt install -y cmake g++ qt6-base-dev
```

#### Build & Run
```bash
git clone https://github.com/7yu7/PicoPhoto.git
cd PicoPhoto
cmake -B build
cmake --build build
./build/PicoPhoto
```

#### Example
1. Launch `./build/PicoPhoto`.
2. Open an image `File → Open` (`Ctrl+O`) or draw directly on the blank canvas.
3. Adjust brush color and size in the top-right menu bar, draw on the canvas, and save the edited image `File → Save as` (`Ctrl+S`).

## Usage

### Files & Tabs
- **Open image:** `File → Open` (`Ctrl+O`)
- **Save image:** `File → Save as` (`Ctrl+S`)
- **New tab:** `File → New Tab` (`Ctrl+T`)
- **Close tab:** `Ctrl+W` or click the tab's close button
- **Rename tab:** Double-click a tab

### Drawing
- **Draw:** Left-click or drag on the canvas
- **Brush options (menu bar):**
  - **Color:** Click the color button to pick a color and opacity
  - **Size:** `1–200 px` (or press `[` / `]` to decrease/increase by 1 px)
  - **Antialiasing:** Toggle smooth edges on/off
- **Undo / Redo:** `Edit → Undo` (`Ctrl+Z`) / `Edit → Redo` (`Ctrl+Shift+Z`)

### Canvas Navigation
- **Pan:** Middle-click + drag, trackpad scroll, or `Ctrl` + mouse wheel
- **Zoom:** Mouse wheel, trackpad pinch gesture, or `Ctrl` + trackpad scroll

## Demo
[Video Walkthrough](https://youtu.be/EgJEdo0RocQ)

## Roadmap

Planned features for future versions:

- [x] Support for multiple open images.
- [ ] Image cropping and resizing.
- [ ] Shape tools.
- [ ] Selection tools.
- [ ] Text tools.
- [ ] Layers.

## Author

Yousef Alkhalawi ([7yu7](https://github.com/7yu7))