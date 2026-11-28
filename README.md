# AmongJumps

A 2D side-scrolling platformer prototype built with C++ and SDL3.

## About

AmongJumps is an early-stage game project currently using SDL3 and SDL3_image to create a window, render a pixel-art character, and handle basic input and lifecycle events.

## Current Features

- SDL3 window and renderer
- Resizable 800 × 640 logical presentation
- PNG texture loading with SDL3_image
- Nearest-neighbor pixel-art scaling
- Window-close and Escape-key handling

## Controls

| Key | Action |
| :-- | :-- |
| **Escape** | Exit the game |

## Requirements

Before building, install:

- A C++17-compatible compiler
- SDL3 development libraries
- SDL3_image development libraries

On Ubuntu or Debian:

```bash
sudo apt install libsdl3-dev libsdl3-image-dev
```

Package names may differ on other distributions.

## Build

Run from the project root:

```bash
g++ -std=c++17 main.cpp -lSDL3 -lSDL3_image -o AmongJumps
```

If SDL3 package metadata is available, you can also use:

```bash
g++ -std=c++17 main.cpp $(pkg-config --cflags --libs sdl3 sdl3-image) -o AmongJumps
```

## Run

```bash
./AmongJumps
```

> Run the executable from the project root so relative asset paths, such as `assets/idle.png`, resolve correctly.

## Project Layout

```text
AmongJumps/
├── assets/
│   └── idle.png       # Character sprite
├── AmongJumps         # Prebuilt executable
├── main.cpp           # Application source
├── LICENSE            # GNU GPL version 3 or later
└── README.md
```

## Development Roadmap

- Player movement and jumping
- Side-scrolling camera
- Platforms and collision detection
- Enemy characters and hazards
- Multiple levels
- Score and game-state screens
- Sound and additional animation

## License

AmongJumps is free software licensed under the **GNU General Public License v3 or later**. You can redistribute it and/or modify it under the terms of the GNU GPL as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the [GNU General Public License](LICENSE) for the full terms.
