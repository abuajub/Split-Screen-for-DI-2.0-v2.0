#!/usr/bin/env sh
# Builds build/xinput9_1_0.dll (x86, 32-bit) with MinGW-w64.
#   Linux:   apt install g++-mingw-w64-i686
#   Windows: MSYS2 -> pacman -S mingw-w64-i686-gcc, then run it in the "MSYS2 MINGW32" terminal with CXX=g++
#
# VERSION=1.2.3 sh build.sh   sets the version shown in the log (default: dev)
set -e
cd "$(dirname "$0")"
CXX=${CXX:-i686-w64-mingw32-g++}
VERSION=${VERSION:-dev}
mkdir -p build
# --no-insert-timestamp: the same source and compiler always produce the same file.
"$CXX" -std=c++17 -O2 -shared -static -static-libgcc -static-libstdc++ \
    -Wall -Wno-unused-parameter -Wl,--no-insert-timestamp \
    "-DMOD_VERSION=\"$VERSION\"" \
    -o build/xinput9_1_0.dll src/main.cpp src/xinput9_1_0.def
echo "ok: build/xinput9_1_0.dll ($VERSION)"
