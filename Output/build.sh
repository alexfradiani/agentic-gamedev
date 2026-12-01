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

"${CXX:-clang++}" -std=c++20 -O2 -Wall -Wextra -Wpedantic \
    -I"$sdl_prefix/include" "$output_dir/main.cpp" \
    -L"$sdl_prefix/lib" -Wl,-rpath,"$sdl_prefix/lib" -lSDL3 \
    -o "$output_dir/game"
