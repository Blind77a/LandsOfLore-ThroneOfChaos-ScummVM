#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Builds a release of this fork for 64-bit Windows and packs it into a zip.
# Same requirements as build.sh (Visual Studio 2022 or Build Tools, CMake,
# Ninja, Git Bash, Python 3). Run from Git Bash:
#
#   lol-widescreen/package-release.sh <version>      e.g. 1.0.0
#
# Output: build-lol-release/LoL-Widescreen-<version>-win64.zip
# The C/C++ runtime is linked statically, so only SDL2.dll is needed next to
# scummvm.exe. Kyra's engine data and the GUI theme are built into the exe.
set -e
VER="$1"
[ -n "$VER" ] || { echo "usage: $0 <version>"; exit 1; }

HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(cd "$HERE/.." && pwd)"
BUILD="$REPO/build-lol-release"
DEPS="$REPO/build-lol/deps"
SDL_VER=2.30.10
SDL="$DEPS/SDL2-$SDL_VER"
MSVC="$(cygpath -w "$HERE/msvc.bat")"
NAME="LoL-Widescreen-$VER-win64"

mkdir -p "$DEPS" "$BUILD/svm"

if [ ! -d "$SDL" ]; then
  echo "Downloading SDL2 $SDL_VER..."
  curl -sL -o "$DEPS/sdl2.zip" "https://github.com/libsdl-org/SDL/releases/download/release-$SDL_VER/SDL2-devel-$SDL_VER-VC.zip"
  (cd "$DEPS" && unzip -q sdl2.zip)
fi
SDL_W="$(cygpath -m "$SDL")"

# zlib, for compressed save files like official ScummVM builds.
. "$HERE/zlib.sh"
build_zlib "$DEPS" MultiThreaded "$MSVC"
ZLIB_ARGS="-DZLIB_INCLUDE_DIR=$ZLIB_PREFIX/include -DZLIB_LIBRARY=$ZLIB_PREFIX/lib/zlibstatic.lib"

if [ ! -f "$BUILD/cp/create_project.exe" ]; then
  cmd //c "$MSVC cmake -S $(cygpath -w "$REPO/devtools/create_project/cmake") -B $(cygpath -w "$BUILD/cp") -G Ninja -DCMAKE_BUILD_TYPE=Release" > /dev/null
  cmd //c "$MSVC cmake --build $(cygpath -w "$BUILD/cp")" > /dev/null
fi

# Always generate the project afresh, so the release matches the sources.
cd "$BUILD/svm"
rm -rf out CMakeLists.txt
D=""
for f in mad fribidi ogg vorbis flac png mpeg2 theoradec freetype2 jpeg fluidsynth libcurl \
         sdlnet cloud http basic-net enet nasm tts discord 3d tinygl opengl_game_shaders; do
  D="$D --disable-$f"
done
../cp/create_project.exe ../.. --cmake --disable-all-engines --enable-engine=kyra,lol $D > /dev/null
python - "$SDL_W" <<'PY'
import sys
sdl = sys.argv[1]
s = open('CMakeLists.txt').read()
# Static C/C++ runtime: no Visual C++ Redistributable needed.
s = s.replace('project(ScummVM)',
              'cmake_policy(SET CMP0091 NEW)\nset(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")\nproject(ScummVM)', 1)
s = s.replace('get_target_property(SDL2_LIBRARIES SDL2::SDL2 LOCATION)',
              'set(SDL2_LIBRARIES %s/lib/x64/SDL2.lib)' % sdl)
s = s.replace('include_directories(${SDL2_INCLUDE_DIRS})',
              'include_directories(${SDL2_INCLUDE_DIRS})\nlist(FILTER SCUMMVM_LIBS EXCLUDE REGEX "SDL2main")\n'
              'add_link_options(/ENTRY:WinMainCRTStartup /MANIFEST:NO)', 1)
open('CMakeLists.txt', 'w', newline='\n').write(s)
PY
cmd //c "$MSVC cmake -S . -B out -G Ninja -DCMAKE_BUILD_TYPE=Release -DSDL2_DIR=$SDL_W/cmake $ZLIB_ARGS" > /dev/null
if ! cmd //c "$MSVC cmake --build out" > build.log 2>&1; then
  grep -E "error|FAILED" build.log | head -30
  exit 1
fi

# Stage the package.
STAGE="$BUILD/$NAME"
rm -rf "$STAGE" "$BUILD/$NAME.zip"
mkdir -p "$STAGE/licenses"
cp out/scummvm.exe "$SDL/lib/x64/SDL2.dll" "$STAGE/"
cp "$HERE/play.bat" "$HERE/playlastsave.bat" "$HERE/setup-gog.ps1" "$HERE/setup-gog.bat" "$STAGE/"
# Windows line endings: cmd.exe can miss goto labels in a batch file with bare LF.
for f in play.bat playlastsave.bat setup-gog.ps1 setup-gog.bat; do
  sed -i 's/\r$//; s/$/\r/' "$STAGE/$f"
done
# The fork README without its screenshots (they are not part of the package).
python - "$HERE/README.md" "$STAGE/README-fork.md" <<'PY2'
import sys
import re
lines = open(sys.argv[1], encoding='utf-8').read().splitlines()
keep = [l for l in lines if 'screenshots/' not in l and not l.startswith('|') and not l.startswith('*Screenshot')]
out = re.sub(r'\n{3,}', r'\n\n', '\n'.join(keep) + '\n')
open(sys.argv[2], 'w', encoding='utf-8', newline='\r\n').write(out)
PY2
cp "$REPO/COPYING" "$STAGE/COPYING.txt"
cp "$REPO/COPYRIGHT" "$STAGE/COPYRIGHT.txt"
cp "$REPO/AUTHORS" "$STAGE/AUTHORS.txt"
cp "$REPO"/LICENSES/* "$STAGE/licenses/"
cp "$SDL/LICENSE.txt" "$STAGE/licenses/SDL2-LICENSE.txt"
cp "$DEPS/zlib-$ZLIB_VER/LICENSE" "$STAGE/licenses/zlib-LICENSE.txt"

COMMIT="$(git -C "$REPO" rev-parse HEAD)"
cat > "$STAGE/README.txt" <<EOF
Lands of Lore: The Throne of Chaos (1993) Widescreen $VER - an unofficial ScummVM fork
======================================================================================

16:9 output with an always-visible automap, an expandable inventory, a
combat pause and WASD movement for Lands of Lore: The Throne of Chaos (1993, DOS, 256 colors).
Not an official ScummVM release; please do not report its bugs to ScummVM.

No game files are included. You need your own copy of the game.

Quick start
-----------
1. Unzip this folder anywhere you can write to, for example Documents.
   It does not need to go into the game's folder, and your GOG install
   is not changed.
2. GOG version: install 7-Zip (https://www.7-zip.org), then run
   setup-gog.bat (or just run play.bat: it runs the setup the first time).
   It finds your GOG install (or asks for its folder) and copies the game
   files from GOG's disc image (GAME.DAT) into a "gamedata" folder next to
   play.bat.
   Other versions: copy the game's files into a folder named "gamedata"
   next to play.bat, or start play.bat with your data folder:
   play.bat "C:\\path\\to\\data"
3. Run play.bat. Settings and saves go to the "play" folder next to it.
   playlastsave.bat continues from your most recent save.
   If something goes wrong, play.bat and setup-gog.bat say what and
   wait for a key press, and ScummVM's log is play\\scummvm.log.

Features, options and controls: README-fork.md

License and source
------------------
ScummVM and this fork are licensed under the GNU GPL version 3 or later
(COPYING.txt; bundled third-party licenses in the licenses folder).
SDL2 is included under the zlib license (licenses/SDL2-LICENSE.txt), and
zlib is built in under its own license (licenses/zlib-LICENSE.txt).
The complete source code of this build:
  https://github.com/Blind77a/LandsOfLore-ThroneOfChaos-ScummVM/tree/$COMMIT
Built with lol-widescreen/package-release.sh from that source.

The code, scripts and documentation of this fork were generated with an AI
assistant (Claude, by Anthropic), directed, tested and published by Blind77a.
Lands of Lore and Westwood Studios are trademarks of their respective owners.
EOF
unix2dos -q "$STAGE/README.txt" 2>/dev/null || sed -i 's/$/\r/' "$STAGE/README.txt"

# Zip with forward slashes in the entry names, as the zip format requires.
# (Windows PowerShell's Compress-Archive writes backslashes, which unzip on
# Linux, macOS and the Steam Deck turns into file names instead of folders.)
python - "$BUILD" "$NAME" <<'PY3'
import os, sys, zipfile
build, name = sys.argv[1], sys.argv[2]
with zipfile.ZipFile(os.path.join(build, name + '.zip'), 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for root, dirs, files in os.walk(os.path.join(build, name)):
        dirs.sort()
        for f in sorted(files):
            full = os.path.join(root, f)
            z.write(full, os.path.relpath(full, build).replace(os.sep, '/'))
PY3
echo "PACKAGE OK: $BUILD/$NAME.zip"
