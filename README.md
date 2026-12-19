# VIRTUA NBA - RECOMP

A static recompilation of **Virtua NBA** (Sega NAOMI, 2000) for Windows and Linux.
Made by **Pocket_lucho** with Claude. [Leer en español](README.es.md)

The game's SH-4 machine code is translated ahead of time into C++ (one function per basic block)
and compiled to native code. The rest of the NAOMI hardware (PowerVR2 graphics, AICA sound,
Maple/JVS input, cartridge) is emulated by the project's own runtime (`base/`, shared by the project's NAOMI recompilations). The project started as a fork of
[Flycast](https://github.com/flyinghead/flycast); of Flycast only the SH-4 opcode table remains.

If you want to support me: https://buymeacoffee.com/pocket_lucho

## What you need

* Your own **Virtua NBA** romset (`virnba.zip`, MAME naming).
* The **NAOMI BIOS** (`naomi.zip`) — only for the first start, to create a boot snapshot. After that,
  the game boots straight to the SEGA logo without it.
* Windows 10/11 x64, or Linux x86_64 (glibc 2.35+: SteamOS 3, Ubuntu 22.04 or newer, Fedora, Arch...).

**No game code, graphics, sound or BIOS is included in this repository or in the releases.**
The recompiled code is generated on your PC from your own ROM (see below).

## Getting started (Windows)

1. Download the release zip and extract it.
2. Copy `virnba.zip` to `roms\` and `naomi.zip` to `data\`.
3. Run **`BUILD_GAME.bat`** (once). It
   * downloads the free [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) compiler (180 MB, first time only,
     checked by SHA-256),
   * runs the game up to its entry point and decodes its whole program into C++ (~76,000 blocks; about a
     minute the first time, when it boots the BIOS, a few seconds afterwards),
   * compiles it into `vnba_game.dll` (a few minutes depending on the CPU),
   * deletes the generated sources.
4. Run **`VirtuaNBA-Recompiled.exe`**. Tab / the Settings menu opens the options.

## Features

* Native performance (recompiled code, no JIT), cycle-exact fallback for anything not precompiled.
* BIOS-free boot from a snapshot, one per BIOS region (Japan, USA, Export, Korea), region selector.
* **Native 16:9**: the game camera renders the real wide view (no culled players at the edges) while the HUD
  keeps its 4:3 proportions; 2D screens are pillarboxed with stretched edge pixels.
* FXAA antialiasing on top of supersampling (internal resolution).
* Smooth 2D images (bilinear filtering for the logos and captions the game draws unfiltered) and an FPS counter.
* Graphics API: OpenGL 4.3, Vulkan 1.3 or DirectX 11 on Windows (Settings > Graphics; falls back to OpenGL if the chosen one is missing).
* Built-in cheats: infinite game clock, infinite shot clock.
* Own launcher and pause menu (same design as Planet Harriers - Recomp): pages Online, Video, Audio, Controls and
  System, keyboard and gamepad navigation, Spanish and English. Keys and gamepad buttons can be remapped.
* Per-pixel transparency sorting (correct floor reflections), or fast transparency for slow GPUs;
  automatic quality step-down on first run if the computer stays below 45 FPS.
* Native depth interpolation by default (avoids graphics glitches on Intel GPUs).
* Online play for two (lockstep with input delay, UDP port 19713; both players need the same built game,
  region and widescreen setting).
* Built-in updater: Settings > System > Updates checks the latest GitHub release, downloads it and installs
  it over the program folder (settings, save states and the built game are kept). Optional check at start.
  When a new version's code generator improves the game code, the menu suggests
  Settings > System > Build the game code again.

## Getting started (Linux x86_64 / SteamOS)

Download `VirtuaNBA-Recomp-linux-x64.tar.gz`, extract it, copy the ROM and BIOS as above, then run
`./build_game.sh` once and play with `./VirtuaNBA.sh`. Nothing needs to be installed: if there is no C++
compiler (SteamOS), the builder downloads a portable one (Zig) into its own folder. On SteamOS do this in
Desktop Mode, then add `VirtuaNBA.sh` to Steam as a non-Steam game. See `README-linux.txt` in the package.

## Releases

Pushing a tag `v*` runs `.github/workflows/release.yml`, which builds both packages
(`base/tools/package_windows.sh vnba`, `base/tools/package_linux.sh vnba`) and publishes them as a GitHub release.
The tag is built into the program (`VNBA_VERSION`) and is what the updater compares against the latest
release; the asset names `VirtuaNBA-Recomp-win64.zip` and `VirtuaNBA-Recomp-linux-x64.tar.gz` must not change.
`base/core/vnba/gen/vnba_gen_version.h` is the code generator's version, stamped into each built game module;
raise it when generated code changes so players are told to build the game again.

## Building from source

```bash
git clone --recursive https://github.com/PocketLucho/Virtua-NBA---Recompilation
cd Virtua-NBA---Recompilation
# Windows package (program + builder), cross-compiled from Linux:
LLVM_MINGW=/path/to/llvm-mingw-20251104-ucrt-ubuntu-22.04-x86_64 base/tools/package_windows.sh vnba dist
# Linux package (see the script header for the apt dependencies):
base/tools/package_linux.sh vnba dist
# just the program, for development:
cmake -S base/program -B build -G Ninja -DNAOMI_GAME_DIR=$PWD/vnba -DCMAKE_BUILD_TYPE=Release && ninja -C build
```

## Repository layout

* `base/` — the common base of the NAOMI recompilations (runtime, code generator, program, menus, online
  play, updater, builder templates, packaging): see [base/README.md](base/README.md). It lives in its
  own repository, here as the git submodule [DC-PC-Base-comun](https://github.com/PocketLucho/DC-PC-Base-comun),
  shared with The House of the Dead 2 - Recomp (clone with `--recursive`, or `git submodule update --init --recursive`).
* `vnba/` — what is Virtua NBA's own: `game.env` (names), `game/game.cpp` (the game's profile: ROM sets,
  entry point, inputs, cheats, the native widescreen patches), `seeds.txt`, `res/` (icon), `docs/`, `tools/`.

Technical documentation: [vnba/docs/TECHNICAL.md](vnba/docs/TECHNICAL.md). Development log (Spanish):
[vnba/docs/STATUS.es.md](vnba/docs/STATUS.es.md).

## The program

`VirtuaNBA-Recompiled` is the project's own program (`base/program` + `base/runtime`): window, OpenGL or
Vulkan presentation (16:9, FXAA), audio, keyboard/gamepad, settings file (`vnba.ini`), save states, cheats and
menus, with the project's own NAOMI board emulation linked in. The builder step uses the same program
(`VNBA_GENERATE`) and the project's own code generator (`base/core/vnba/gen`). Of Flycast only the SH-4 opcode
table remains. Needs OpenGL 4.3, Vulkan 1.3 or Direct3D 11. The own renderer exists in the three APIs (`base/core/vnba/render/vnba_gl.cpp`,
`vnba_vk.cpp`, `vnba_d3d11.cpp`; Vulkan shaders in `base/core/vnba/render/vk`, SPIR-V rebuilt with `base/tools/vk_shaders.py`).
Online play for two (Settings > Online / launcher "Online play"): lockstep with input delay over UDP
(`base/program/netplay.cpp`, port 19713); the host's fresh start is sent to the guest and both load it.
Keys: arrows, Z X C V (buttons 1-4), Enter (start), 5 (coin), Esc/Tab (menu), F11 (fullscreen); reassignable in
Settings > Controls (one key and one gamepad button per input, saved in `vnba.ini` as `key_*` / `pad_*`).
Gamepad: A B X Y = buttons 1-4, Back = coin, Guide or Back+Start = menu.

## Legal

Menu fonts: Orbitron and Rajdhani, SIL Open Font License 1.1 (`base/core/ui/vnba/fonts`).


* This project is licensed under the **GNU GPL v2** (inherited from Flycast, see `LICENSE`).
  Flycast's original README is kept as [base/README.flycast.md](base/README.flycast.md).
* It contains **no copyrighted material from Sega or the NBA**: no ROM, BIOS, graphics, sounds, music or
  translated game code. Graphics, sound and music are always read at run time from the user's own ROM;
  the recompiled code (`vnba_game.dll`) and the boot snapshot are generated locally from the user's files
  and **must not be redistributed**.
* `vnba/seeds.txt` only lists addresses of code entry points, used to guide the decoder.
* "Virtua NBA", "SEGA", "NAOMI" and "NBA" are trademarks of their owners; they are used only to describe
  what this software is compatible with. This project is not affiliated with or endorsed by them.
* This is not legal advice. Dumping your own cartridge is the only way to obtain the ROM legitimately.
