# Agentic Gamedev

A spec-driven game development prototype for macOS, built with C++20 and SDL3. The first milestone is a fullscreen 2D platformer scene with horizontal movement and a scrolling background.

## Build and Run

Install the Xcode Command Line Tools for a C++ compiler. The game requires SDL 3.4.0 or later. If SDL3 is available through your Homebrew installation, install it with `brew install sdl3`. You can also set `SDL3_PREFIX` to an SDL3 installation containing `include/SDL3/SDL.h` and `lib/libSDL3.dylib`. The build script detects a local installation under `Output/SDL3` automatically.

The game also requires Box2D 3.x. Install it with `brew install box2d` where available.
Alternatively, build an [official Box2D release](https://github.com/erincatto/box2d/releases)
from source with CMake. From the project root, substitute the path to the extracted source:

```sh
cmake -S /path/to/box2d -B /tmp/agentic-box2d-build \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PWD/Output/Box2D" \
  -DBOX2D_SAMPLES=OFF -DBOX2D_UNIT_TESTS=OFF
cmake --build /tmp/agentic-box2d-build --parallel
cmake --install /tmp/agentic-box2d-build
```

The build script detects `Output/Box2D` automatically.
Set `BOX2D_PREFIX` to use a Box2D installation elsewhere.

From the repository root, run:

```sh
sh Output/build.sh
./Output/game
```

Hold **Left** or **Right** to move. Release to stop, and press **Esc** to quit.

## Project Layout

- [Game/spec.md](Game/spec.md) defines the milestone and its manual acceptance test.
- [Output/main.cpp](Output/main.cpp) contains the game implementation.
- [Output/Assets](Output/Assets) contains the player and background PNGs.
