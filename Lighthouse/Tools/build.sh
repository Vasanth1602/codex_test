#!/usr/bin/env bash
# Run from a trusted checkout. Tools/deps.py fetches the pinned desktop toolchain.
set -euo pipefail
cd "$(dirname "$0")/.."
target=${1:-test}
common=(-std=c++17 -Wall -Wextra -Wformat=2 -Werror=format-security -fstack-protector-strong
        -ISource/CipherCove Source/CipherCove/{Cove,Island,District,Voyage,Checkpoint}.cpp)
linux_flags=(-fPIE -pie -Wl,-z,relro,-z,now,-z,noexecstack -D_FORTIFY_SOURCE=3 -fstack-clash-protection)
mkdir -p build
case "$target" in
  test|sanitize)
    tuning=(-O2)
    if [[ $target == sanitize ]]; then
        tuning=(-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
    fi
    for suite in route security; do
        "${CXX:-g++}" "${common[@]}" "${linux_flags[@]}" "${tuning[@]}" "Tests/$suite.cpp" -o "build/$suite-$target"
        "build/$suite-$target"
    done
    python3 Tests/assets.py
    exit;;
  linux|win64) ;;
  *) echo "Expected test, sanitize, linux or win64" >&2; exit 2;;
esac

: "${RAYLIB:?Use Tools/deps.py build to fetch verified dependencies or set RAYLIB}"
generated=build/resources-$target
python3 Tools/assets.py "$target" "$RAYLIB" "$generated" "${COVE_CACHE:-build/downloads}"

# Never link the prebuilt font module. Compile the pinned source without any
# font file loaders that can reach the runtime atlas generator.
ar_tool=${AR:-ar}
cp "$RAYLIB/lib/libraylib.a" "$generated/libraylib.a"
"$ar_tool" d "$generated/libraylib.a" rtext.o
"${CC:-gcc}" -std=c11 -O2 -fstack-protector-strong -ffunction-sections -fdata-sections \
    -DSUPPORT_FILEFORMAT_TTF=0 -DSUPPORT_FILEFORMAT_BDF=0 -DSUPPORT_FILEFORMAT_FNT=0 \
    -include math.h -I"$RAYLIB/include" -c "$generated/rtext.c" -o "$generated/bitmap.o"
dest=build/$target
mkdir -p "$dest/Standalone"
desktop=(-O2 -I"$generated" -isystem "$RAYLIB/include" Standalone/main.cpp
         Standalone/Packed.S -Wa,-I,"$generated" -Wl,--gc-sections
         "$generated/bitmap.o" "$generated/libraylib.a")
case "$target" in
  linux)
    "${CXX:-g++}" "${common[@]}" "${linux_flags[@]}" "${desktop[@]}" \
        -l:libGL.so.1 -l:libX11.so.6 -ldl -lm -lpthread -o "$dest/CipherCove";;
  win64)
    "${CXX:-x86_64-w64-mingw32-clang++}" "${common[@]}" "${desktop[@]}" \
        -static -mwindows -Wl,--dynamicbase,--high-entropy-va,--nxcompat,--no-insert-timestamp \
        -lwinmm -lgdi32 -lshell32 -lopengl32 -o "$dest/CipherCove.exe";;
esac
cp Standalone/{dm-sans,eb-garamond,llvm-mingw,raylib}-LICENSE.txt "$dest/Standalone/"
cp PLAY.txt "$dest/"
