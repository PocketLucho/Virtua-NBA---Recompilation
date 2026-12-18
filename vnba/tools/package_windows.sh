#!/bin/bash
# Builds the distributable Windows package: the program (the project's own, with the emulated
# NAOMI inside; no game code) + the builder that turns each user's own ROM into vnba_game.dll.
# Nothing derived from the game is included.
#
#   LLVM_MINGW=/opt/llvm-mingw-20251104-ucrt-ubuntu-22.04-x86_64 vnba/tools/package_windows.sh [outdir]
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="${1:-$ROOT/dist}"
: "${LLVM_MINGW:?set LLVM_MINGW to the llvm-mingw toolchain folder}"
export LLVM_MINGW

NATIVE="$ROOT/build-win-native"
cmake -S "$ROOT/vnba/native" -B "$NATIVE" -G Ninja -DCMAKE_BUILD_TYPE=Release -DVNBA_VERSION="${VNBA_VERSION:-}" \
	-DCMAKE_TOOLCHAIN_FILE="$ROOT/vnba/tools/mingw-toolchain.cmake"
ninja -C "$NATIVE"

PKG="$OUT/VirtuaNBA-Recomp"
rm -rf "$PKG"
mkdir -p "$PKG/builder" "$PKG/roms" "$PKG/data"
cp "$NATIVE/VirtuaNBA-Native.exe" "$PKG/VirtuaNBA-Recompiled.exe"
cp "$ROOT/vnba/builder/CONSTRUIR_JUEGO.bat" "$ROOT/vnba/builder/BUILD_GAME.bat" "$PKG/"
cp "$ROOT/vnba/builder/build_game.ps1" "$ROOT/vnba/builder/Makefile" "$ROOT/vnba/builder/vnba_seeds.txt" "$PKG/builder/"
while read -r f; do
	mkdir -p "$PKG/builder/sdk/$(dirname "$f")"
	cp "$ROOT/$f" "$PKG/builder/sdk/$f"
done < "$ROOT/vnba/builder/sdk_files.txt"
cp "$ROOT/vnba/docs/LEEME.txt" "$ROOT/vnba/docs/README.txt" "$PKG/"
cp "$ROOT/LICENSE" "$PKG/LICENSE.txt"
echo "Copy your virnba.zip here / Copia aquí tu virnba.zip" > "$PKG/roms/PUT_virnba.zip_HERE.txt"
echo "Copy naomi.zip here (first start only) / Copia aquí naomi.zip (sólo el primer arranque)" > "$PKG/data/PUT_naomi.zip_HERE.txt"
(cd "$OUT" && rm -f VirtuaNBA-Recomp-win64.zip && zip -q -r -9 VirtuaNBA-Recomp-win64.zip VirtuaNBA-Recomp)
echo "Package: $OUT/VirtuaNBA-Recomp-win64.zip"
