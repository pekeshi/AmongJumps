# AmongJumps

AmongJumps is a small 2D platformer prototype written in C++ with SDL3 and SDL3_image. Move, jump, and slide through a tile-based level with basic collision handling and layered background art.

## Features

- Resizable SDL3 window with a 640 × 320 logical render area
- PNG texture loading with nearest-neighbor scaling
- Horizontal player movement with acceleration and deceleration
- 120 ms buffered jumping with grounded collision checks
- Idle, two-frame running, and slide poses
- Tile-based ground and stone platforms with layered backgrounds

## Controls

| Key | Action |
| :-- | :-- |
| **A** | Move left |
| **D** | Move right |
| **W** | Jump (release before jumping again) |
| **Space** | Spit |
| **Escape** | Exit |

## Requirements

- C++20-compatible compiler
- SDL3 development libraries
- SDL3_image development libraries

On Ubuntu or Debian, install the SDL libraries with:

```bash
sudo apt install libsdl3-dev libsdl3-image-dev
```

## Build

From the project root, run:

```bash
g++ -std=c++20 main.cpp -lSDL3 -lSDL3_image -o amongjumps
```

If `pkg-config` is installed and SDL3 package metadata is available, this also works:

```bash
g++ -std=c++20 main.cpp $(pkg-config --cflags --libs sdl3 sdl3-image) -o amongjumps
```

## Run

Run the game from the project root so the relative asset paths resolve:

```bash
./amongjumps
```

## Project Layout

```text
.
├── assets/
│   ├── idle.png
│   ├── run.png
│   ├── slide.png
│   ├── bg/
│   └── tiles/
├── animations.h
├── colors.h
├── gameobject.h
├── main.cpp
├── timer.h
├── LICENSE
└── README.md
```

## License

AmongJumps is licensed under the GNU General Public License, version 3 or later. See [LICENSE](LICENSE) for the full text.