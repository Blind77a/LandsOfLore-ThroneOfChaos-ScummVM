# SPDX-License-Identifier: GPL-3.0-or-later
#
# Sourced by build.sh and package-release.sh. Downloads zlib (zlib license),
# checks it against the published SHA-256, and builds it as a static library
# with the given MSVC runtime. ScummVM uses zlib for compressed save files.
#
#   build_zlib <deps dir> <MultiThreaded | MultiThreadedDLL> <msvc.bat as Windows path>
#
# Sets ZLIB_PREFIX to a folder with include/ and lib/zlibstatic.lib.

ZLIB_VER=1.3.1
ZLIB_SHA256=9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23

build_zlib() {
  local deps="$1" rt="$2" msvc="$3"
  local src="$deps/zlib-$ZLIB_VER" out="$deps/zlib-$ZLIB_VER-$rt"

  if [ ! -f "$src/zlib.h" ]; then
    echo "Downloading zlib $ZLIB_VER..."
    curl -sL -o "$deps/zlib-$ZLIB_VER.tar.gz" "https://github.com/madler/zlib/releases/download/v$ZLIB_VER/zlib-$ZLIB_VER.tar.gz"
    if [ "$(sha256sum "$deps/zlib-$ZLIB_VER.tar.gz" | cut -d' ' -f1)" != "$ZLIB_SHA256" ]; then
      echo "zlib download does not match its published checksum."
      exit 1
    fi
    tar -xzf "$deps/zlib-$ZLIB_VER.tar.gz" -C "$deps"
  fi

  if [ ! -f "$out/lib/zlibstatic.lib" ]; then
    # zlib's CMake file predates CMake 3.5; the runtime must match ScummVM's.
    cmd //c "$msvc cmake -S $(cygpath -w "$src") -B $(cygpath -w "$out/build") -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DCMAKE_POLICY_DEFAULT_CMP0091=NEW -DCMAKE_MSVC_RUNTIME_LIBRARY=$rt" > /dev/null
    cmd //c "$msvc cmake --build $(cygpath -w "$out/build") --target zlibstatic" > /dev/null
    mkdir -p "$out/include" "$out/lib"
    cp "$src/zlib.h" "$out/build/zconf.h" "$out/include/"
    cp "$out/build/zlibstatic.lib" "$out/lib/"
  fi

  ZLIB_PREFIX="$(cygpath -m "$(cd "$out" && pwd)")"
}
