#!/bin/sh
set -eu

output_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
sdl_prefix=${SDL3_PREFIX:-}

if [ -z "$sdl_prefix" ] && [ -f "$output_dir/SDL3/lib/libSDL3.dylib" ]; then
    sdl_prefix=$output_dir/SDL3
fi

if [ -z "$sdl_prefix" ] && command -v brew >/dev/null 2>&1; then
    sdl_prefix=$(brew --prefix sdl3 2>/dev/null) || sdl_prefix=
fi

if [ ! -f "$sdl_prefix/include/SDL3/SDL.h" ] ||
   [ ! -f "$sdl_prefix/lib/libSDL3.dylib" ]; then
    printf '%s\n' 'SDL3 is required. Install it with brew install sdl3 or set SDL3_PREFIX to an existing installation.' >&2
    exit 1
fi

box2d_prefix=${BOX2D_PREFIX:-}

if [ -z "$box2d_prefix" ] && [ -f "$output_dir/Box2D/include/box2d/box2d.h" ]; then
    box2d_prefix=$output_dir/Box2D
fi

if [ -z "$box2d_prefix" ] && command -v brew >/dev/null 2>&1; then
    box2d_prefix=$(brew --prefix box2d 2>/dev/null) || box2d_prefix=
fi

if [ ! -f "$box2d_prefix/include/box2d/box2d.h" ] ||
   { [ ! -f "$box2d_prefix/lib/libbox2d.a" ] &&
     [ ! -f "$box2d_prefix/lib/libbox2d.dylib" ]; }; then
    printf '%s\n' 'Box2D 3.x is required. Install it with brew install box2d or set BOX2D_PREFIX.' >&2
    exit 1
fi

"${CXX:-clang++}" -std=c++20 -O2 -Wall -Wextra -Wpedantic \
    -I"$sdl_prefix/include" -I"$box2d_prefix/include" "$output_dir/main.cpp" \
    -L"$sdl_prefix/lib" -Wl,-rpath,"$sdl_prefix/lib" -lSDL3 \
    -L"$box2d_prefix/lib" -Wl,-rpath,"$box2d_prefix/lib" -lbox2d \
    -o "$output_dir/game"
