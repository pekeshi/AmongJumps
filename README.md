# AmongJumps

**AmongJumps** is a 2D side-scrolling game built with C++ and SDL3.

## Overview

The project uses SDL3 for window creation, rendering, and event handling, with SDL3_image for loading image assets. It currently renders an idle character sprite in a 800 × 640 logical window.

## Features

- SDL3 window and renderer setup
- Resizable window with letterbox presentation
- PNG texture loading through SDL3_image
- Pixel-art scaling with nearest-neighbor filtering
- Escape-key and window-close handling

## Controls

| Key | Action |
| --- | --- |
| <kbd>Esc</kbd> | Quit the game |

## Requirements

- C++17-compatible compiler
- SDL3
- SDL3_image

### Ubuntu/Debian

```bash
sudo apt install libsdl3-dev libsdl3-image-dev
```

Package names can vary by distribution.

## Build

From the project directory:

```bash
g++ -std=c++17 main.cpp -lSDL3 -lSDL3_image -o AmongJumps
```

## Run

```bash
./AmongJumps
```

Alternatively, run the prebuilt executable included in the repository:

```bash
./main
```

## Project Structure

```text
.
├── assets/
│   └── idle.png
├── main
├── main.cpp
└── README.md
```

## Assets

Keep the game's runtime assets in the `assets` directory. The executable loads `assets/idle.png` relative to the current working directory, so run the game from the project root.

## Development Status

This repository contains an early SDL3 prototype. Gameplay systems such as player movement, jumping, scrolling, collisions, enemies, and level progression are planned for future development.

## License

Add a license if you intend to distribute or open-source the project.
