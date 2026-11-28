#!/bin/bash
# Builds the distributable Linux x86_64 package: the engine (no game code) + the builder that
# turns each user's own ROM into libvnba_game.so. Nothing derived from the game is included.
#   vnba/tools/package_linux.sh [outdir]
# Build dependencies (Ubuntu): build-essential cmake ninja-build libsdl2-dev libudev-dev libpulse-dev
#   libasound2-dev libgl-dev zlib1g-dev  (libsdl2-dev only to pull SDL's X11/Wayland headers)
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="${1:-$ROOT/dist}"
BUILD="$ROOT/build-linux-engine"

cmake -S "$ROOT" -B "$BUILD" -G Ninja -DCMAKE_BUILD_TYPE=Release \
	-DVNBA_PRODUCT=ON -DUSE_BREAKPAD=OFF -DUSE_LUA=OFF \
	-DUSE_HOST_SDL=OFF -DUSE_HOST_LIBZIP=OFF -DUSE_LIBAO=OFF -DUSE_OPENMP=OFF \
	-DCMAKE_EXE_LINKER_FLAGS="-static-libstdc++ -static-libgcc"
ninja -C "$BUILD"

# Portability check: the binary may only depend on libraries every desktop Linux has
# (SteamOS, Arch, Fedora, Debian...). SDL and libzip are linked statically, libcurl/libao not used.
ALLOWED='^(linux-vdso|libc|libm|libdl|libpthread|librt|libgcc_s|libstdc\+\+|libz|libzstd|libGL|libOpenGL|libGLX|libEGL|libudev|libpulse|libasound|libpng16|ld-linux-x86-64)\.so'
BAD=$(objdump -p "$BUILD/VirtuaNBA-Recompiled" | awk '/NEEDED/{print $2}' | grep -Ev "$ALLOWED" || true)
objdump -p "$BUILD/VirtuaNBA-Recompiled" | awk '/NEEDED/{print "  needs " $2}'
if [ -n "$BAD" ]; then echo "ERROR: non-portable dependencies: $BAD"; exit 1; fi
GLIBC=$(objdump -T "$BUILD/VirtuaNBA-Recompiled" | grep -o 'GLIBC_[0-9.]*' | sort -uV | tail -1)
echo "  highest glibc symbol: $GLIBC"

# ---- Phase 2 preview: the project's own program + the board emulation as a library ----
CORE="$ROOT/build-linux-core"
cmake -S "$ROOT" -B "$CORE" -G Ninja -DCMAKE_BUILD_TYPE=Release -DLIBRETRO=ON -DUSE_VULKAN=OFF \
	-DUSE_BREAKPAD=OFF -DUSE_LUA=OFF -DUSE_OPENMP=OFF -DUSE_HOST_LIBZIP=OFF -DUSE_LIBAO=OFF \
	-DCMAKE_SHARED_LINKER_FLAGS="-static-libstdc++ -static-libgcc"
ninja -C "$CORE"
NATIVE="$ROOT/build-linux-native"
cmake -S "$ROOT/vnba/native" -B "$NATIVE" -G Ninja -DCMAKE_BUILD_TYPE=Release
ninja -C "$NATIVE"
for f in "$CORE/flycast_libretro.so" "$NATIVE/VirtuaNBA-Native"; do
	BAD=$(objdump -p "$f" | awk '/NEEDED/{print $2}' | grep -Ev "$ALLOWED" || true)
	objdump -p "$f" | awk -v f="$(basename "$f")" '/NEEDED/{print "  " f " needs " $2}'
	if [ -n "$BAD" ]; then echo "ERROR: $f non-portable dependencies: $BAD"; exit 1; fi
done

PKG="$OUT/VirtuaNBA-Recomp"
rm -rf "$PKG"
mkdir -p "$PKG/builder" "$PKG/roms" "$PKG/data"
cp "$BUILD/VirtuaNBA-Recompiled" "$PKG/"
strip "$PKG/VirtuaNBA-Recompiled"
cp "$CORE/flycast_libretro.so" "$PKG/vnba_core.so"
cp "$NATIVE/VirtuaNBA-Native" "$PKG/"
strip "$PKG/vnba_core.so" "$PKG/VirtuaNBA-Native"
chmod +x "$PKG/VirtuaNBA-Native"
cp "$ROOT/vnba/builder/build_game.sh" "$ROOT/vnba/builder/VirtuaNBA.sh" "$PKG/"
chmod +x "$PKG/build_game.sh" "$PKG/VirtuaNBA.sh" "$PKG/VirtuaNBA-Recompiled"
cp "$ROOT/vnba/builder/vnba_seeds.txt" "$PKG/builder/"
while read -r f; do
	mkdir -p "$PKG/builder/sdk/$(dirname "$f")"
	cp "$ROOT/$f" "$PKG/builder/sdk/$f"
done < "$ROOT/vnba/builder/sdk_files.txt"
cp "$ROOT/vnba/docs/LEEME-linux.txt" "$ROOT/vnba/docs/README-linux.txt" "$PKG/"
cp "$ROOT/LICENSE" "$PKG/LICENSE.txt"
echo "Copy your virnba.zip here / Copia aquí tu virnba.zip" > "$PKG/roms/PUT_virnba.zip_HERE.txt"
echo "Copy naomi.zip here (first start only) / Copia aquí naomi.zip (sólo el primer arranque)" > "$PKG/data/PUT_naomi.zip_HERE.txt"
(cd "$OUT" && rm -f VirtuaNBA-Recomp-linux-x64.tar.gz && tar -czf VirtuaNBA-Recomp-linux-x64.tar.gz VirtuaNBA-Recomp)
echo "Package: $OUT/VirtuaNBA-Recomp-linux-x64.tar.gz"
