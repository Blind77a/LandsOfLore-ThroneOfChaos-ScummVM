#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Builds this ScummVM fork with only the Kyra / Lands of Lore engine, using
# Visual Studio 2022 (Build Tools are enough), CMake and Ninja. Run from Git Bash.
#
#   lol-widescreen/build.sh          incremental build
#   lol-widescreen/build.sh regen    regenerate the CMake project (after adding/removing source files)
#
# Output: build-lol/svm/out/scummvm.exe (next to it: SDL2.dll)
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/.." && pwd)"
BUILD="$REPO/build-lol"
SDL_VER=2.30.10
SDL="$BUILD/deps/SDL2-$SDL_VER"
MSVC="$(cygpath -w "$HERE/msvc.bat")"

mkdir -p "$BUILD/deps" "$BUILD/svm"

# SDL2 development package for Visual C++ (zlib license).
if [ ! -d "$SDL" ]; then
  echo "Downloading SDL2 $SDL_VER..."
  curl -sL -o "$BUILD/deps/sdl2.zip" "https://github.com/libsdl-org/SDL/releases/download/release-$SDL_VER/SDL2-devel-$SDL_VER-VC.zip"
  (cd "$BUILD/deps" && unzip -q sdl2.zip)
fi
SDL_W="$(cygpath -m "$SDL")"

# zlib, for compressed save files like official ScummVM builds.
. "$HERE/zlib.sh"
build_zlib "$BUILD/deps" MultiThreadedDLL "$MSVC"
ZLIB_ARGS="-DZLIB_INCLUDE_DIR=$ZLIB_PREFIX/include -DZLIB_LIBRARY=$ZLIB_PREFIX/lib/zlibstatic.lib"

# ScummVM's project generator.
if [ ! -f "$BUILD/cp/create_project.exe" ]; then
  cmd //c "$MSVC cmake -S $(cygpath -w "$REPO/devtools/create_project/cmake") -B $(cygpath -w "$BUILD/cp") -G Ninja -DCMAKE_BUILD_TYPE=Release" > /dev/null
  cmd //c "$MSVC cmake --build $(cygpath -w "$BUILD/cp")" > /dev/null
fi

cd "$BUILD/svm"
if [ "$1" = "regen" ] || [ ! -f CMakeLists.txt ]; then
  D=""
  for f in mad fribidi ogg vorbis flac png mpeg2 theoradec freetype2 jpeg fluidsynth libcurl \
           sdlnet cloud http basic-net enet nasm tts discord 3d tinygl opengl_game_shaders; do
    D="$D --disable-$f"
  done
  ../cp/create_project.exe ../.. --cmake --disable-all-engines --enable-engine=kyra,lol $D > /dev/null
  # Link SDL2's import library (not the DLL), drop SDL2main (ScummVM has its own WinMain).
  python - "$SDL_W" <<'PY'
import sys
sdl = sys.argv[1]
s = open('CMakeLists.txt').read()
s = s.replace('get_target_property(SDL2_LIBRARIES SDL2::SDL2 LOCATION)',
              'set(SDL2_LIBRARIES %s/lib/x64/SDL2.lib)' % sdl)
s = s.replace('include_directories(${SDL2_INCLUDE_DIRS})',
              'include_directories(${SDL2_INCLUDE_DIRS})\nlist(FILTER SCUMMVM_LIBS EXCLUDE REGEX "SDL2main")\n'
              'add_link_options(/ENTRY:WinMainCRTStartup /MANIFEST:NO)', 1)
open('CMakeLists.txt', 'w', newline='\n').write(s)
PY
  cmd //c "$MSVC cmake -S . -B out -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DSDL2_DIR=$SDL_W/cmake $ZLIB_ARGS" > /dev/null
fi

if ! cmd //c "$MSVC cmake --build out" > build.log 2>&1; then
  grep -E "error|FAILED" build.log | head -30
  exit 1
fi
cp -u "$SDL/lib/x64/SDL2.dll" out/
echo "BUILD OK: $BUILD/svm/out/scummvm.exe"
