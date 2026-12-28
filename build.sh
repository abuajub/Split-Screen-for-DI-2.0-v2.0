#!/usr/bin/env sh
# Builds an x86 mod with MinGW-w64.
#   Linux:   apt install g++-mingw-w64-i686
#   Windows: MSYS2 -> pacman -S mingw-w64-i686-gcc, then run it in the "MSYS2 MINGW32" terminal with CXX=g++
#
# VERSION=1.2.3 sh build.sh   sets the version shown in the log (default: dev)
# LOADER=directinput sh build.sh   builds SplitScreen.dll and dinput8.dll
set -e
cd "$(dirname "$0")"
CXX=${CXX:-i686-w64-mingw32-g++}
VERSION=${VERSION:-dev}
loader_flag=
case ${LOADER:-xinput} in
    xinput) mod=xinput9_1_0 ;;
    directinput)
        mod=SplitScreen
        loader_flag=-DMOD_DIRECTINPUT_LOADER
        ;;
    *) echo 'LOADER must be xinput or directinput' >&2; exit 1 ;;
esac
mkdir -p build
# --no-insert-timestamp: the same source and compiler always produce the same file.
"$CXX" -std=c++17 -O2 -shared -static -static-libgcc -static-libstdc++ \
    -Wall -Wno-unused-parameter -Wl,--no-insert-timestamp \
    "-DMOD_VERSION=\"$VERSION\"" \
    ${loader_flag:+"$loader_flag"} -o "build/$mod.dll" src/main.cpp "src/$mod.def"
if [ "$mod" = SplitScreen ]; then
    "$CXX" -shared -static -s -Wl,--no-insert-timestamp -o build/dinput8.dll src/dinput8.def
    echo 'ok: build/dinput8.dll'
fi
echo "ok: build/$mod.dll ($VERSION)"
