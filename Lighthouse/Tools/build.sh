#!/usr/bin/env bash
# Build the independent desktop renderer against an extracted raylib 5.5 release.
set -euo pipefail
cd "$(dirname "$0")/.."
target=${1:-test}
common=(-std=c++17 -O2 -Wall -Wextra -ISource/CipherCove Source/CipherCove/Cove.cpp Source/CipherCove/Island.cpp Source/CipherCove/District.cpp Source/CipherCove/Voyage.cpp)
mkdir -p build
if [ "$target" = test ]; then
    "${CXX:-g++}" "${common[@]}" Tests/route.cpp -o build/route
    ./build/route
    exit
fi
: "${RAYLIB:?Set RAYLIB to the absolute path of the unpacked raylib directory}"
desktop=(Standalone/main.cpp -isystem "$RAYLIB/include" "$RAYLIB/lib/libraylib.a")
dest=build/$target
mkdir -p "$dest/Standalone" "$dest/Content"
case "$target" in
  linux)
    "${CXX:-g++}" "${common[@]}" "${desktop[@]}" -l:libGL.so.1 -l:libX11.so.6 -ldl -lm -lpthread -o "$dest/CipherCove";;
  win64)
    "${CXX:-x86_64-w64-mingw32-clang++}" "${common[@]}" "${desktop[@]}" -static -mwindows -lwinmm -lgdi32 -lshell32 -lopengl32 -o "$dest/CipherCove.exe";;
  *) echo "Expected test, linux or win64" >&2; exit 2;;
esac
cp -r Content/Field "$dest/Content/"
cp Standalone/*.{vs,fs,ttf,txt} "$dest/Standalone/"
cp PLAY.txt "$dest/"
