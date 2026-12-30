#!/usr/bin/env bash
# Builds "Speaker Test.exe" for Windows on Ubuntu/Debian. Everything is fetched into build-win/.
# Needs: curl tar cmake ninja-build gcc-mingw-w64-x86-64-posix g++-mingw-w64-x86-64-posix python3-pil
set -euo pipefail
cd "$(dirname "$0")"; w=build-win; mkdir -p $w; gh=https://github.com/libsdl-org; t=x86_64-w64-mingw32
get() { [ -d "$w/$1" ] || curl -fsSL "$2" | tar -xz -C $w; }
get SDL2-2.32.10 $gh/SDL/releases/download/release-2.32.10/SDL2-devel-2.32.10-mingw.tar.gz
get SDL2_ttf-2.24.0 $gh/SDL_ttf/releases/download/release-2.24.0/SDL2_ttf-2.24.0.tar.gz
get SDL2_gfx-1.0.4 https://www.ferzkopp.net/Software/SDL2_gfx/SDL2_gfx-1.0.4.tar.gz
s=$w/SDL2-2.32.10/$t; cc=$t-gcc-posix
[ -f $w/ttf/libSDL2_ttf.a ] || { rm -rf $w/ttf; cmake -S $w/SDL2_ttf-2.24.0 -B $w/ttf -G Ninja -DCMAKE_SYSTEM_NAME=Windows -DCMAKE_SYSTEM_PROCESSOR=x86_64 \
  -DCMAKE_C_COMPILER=$cc -DCMAKE_CXX_COMPILER=$t-g++-posix -DCMAKE_RC_COMPILER=$t-windres -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
  -DSDL2_DIR="$PWD/$s/lib/cmake/SDL2" -DBUILD_SHARED_LIBS=OFF -DSDL2TTF_VENDORED=ON -DSDL2TTF_HARFBUZZ=OFF -DSDL2TTF_SAMPLES=OFF -DSDL2TTF_INSTALL=OFF; cmake --build $w/ttf; }
mkdir -p $w/inc/SDL2; cp $s/include/SDL2/*.h $w/SDL2_ttf-2.24.0/SDL_ttf.h $w/SDL2_gfx-1.0.4/SDL2_*.h $w/inc/SDL2/
python3 -c "from PIL import Image; Image.open('icon0.png').save('$w/icon.ico', sizes=[(16,16),(32,32),(48,48),(64,64),(128,128),(256,256)])"
echo '1 ICON "icon.ico"' > $w/icon.rc; $t-windres -I $w $w/icon.rc $w/icon.o
$cc -O2 -Wall -Wextra -I$w/inc -I$w/inc/SDL2 -c main.c tone.c audio_pc.c fonts.S
$cc -O2 -w -I$w/inc -I$w/inc/SDL2 -c $w/SDL2_gfx-1.0.4/SDL2_gfxPrimitives.c $w/SDL2_gfx-1.0.4/SDL2_rotozoom.c
$cc -static -s -mwindows -o "Speaker Test.exe" main.o tone.o audio_pc.o fonts.o SDL2_gfxPrimitives.o SDL2_rotozoom.o $w/icon.o \
  -L$s/lib -lmingw32 -lSDL2main $(find $w/ttf -name '*.a') -lSDL2 -lm -ldinput8 -ldxguid -ldxerr8 -luser32 -lgdi32 -lwinmm -limm32 -lole32 -loleaut32 -lshell32 -lsetupapi -lversion -luuid
rm -f ./*.o; ls -l "Speaker Test.exe"
