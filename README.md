# Agentic Gamedev

A spec-driven game development prototype for macOS, built with C++20 and SDL3. The first milestone is a fullscreen 2D platformer scene with horizontal movement and a scrolling background.

## Build and run

Install the Xcode Command Line Tools for a C++ compiler. The game requires SDL 3.4.0 or later. If SDL3 is available through your Homebrew installation, install it with `brew install sdl3`. You can also set `SDL3_PREFIX` to an SDL3 installation containing `include/SDL3/SDL.h` and `lib/libSDL3.dylib`. The build script detects a local installation under `Output/SDL3` automatically.

From the repository root, run:

```sh
sh Output/build.sh
./Output/game
```

Hold **Left** or **Right** to move. Release to stop, and press **Esc** to quit.

## Project layout

- [Game/spec.md](Game/spec.md) defines the milestone and its manual acceptance test.
- [Output/main.cpp](Output/main.cpp) contains the game implementation.
- [Output/Assets](Output/Assets) contains the player and background PNGs.
