VIRTUA NBA - RECOMP  (Made by Pocket_lucho with Claude)
=======================================================

Static recompilation of Virtua NBA (Sega NAOMI, 2000).
If you want to support me: https://buymeacoffee.com/pocket_lucho

SETUP
1. Copy your virnba.zip romset to the "roms" folder.
2. Copy the NAOMI BIOS naomi.zip to the "data" folder (only needed the first time).
3. Run BUILD_GAME.bat ONCE. It downloads the free llvm-mingw compiler (180 MB, first time
   only), generates the game code from YOUR ROM and compiles it into vnba_game.dll
   (3 to 15 minutes).
4. Run VirtuaNBA-Recompiled.exe.

This package contains nothing from the game: no ROM, BIOS, graphics, sound or code.
vnba_game.dll and data\vnba_boot_*.state are generated from your files: do not share them.

OPTIONS (Tab key or the menu)
- Video: "Widescreen 16:9" (real 16:9 camera, 4:3 scoreboard), "Antialiasing (FXAA)",
  Internal Resolution (supersampling).
- General: Region (Japan, USA, Export, Korea). naomi.zip is needed the first time a region
  is used.
- Menu: Reset, Cheats (infinite game clock, infinite shot clock).

TROUBLESHOOTING
- "Game code module not found": run BUILD_GAME.bat.
- After updating the .exe to a new version: run BUILD_GAME.bat again.
- Boot problems: delete data\vnba_boot_*.state (recreated with naomi.zip).

REQUIREMENTS: 64-bit Windows 10/11 and a graphics card with OpenGL 4.3 or Vulkan 1.3.

GRAPHICS: OpenGL (default) or Vulkan. Choose it in Settings > Graphics; it applies the next time
the program starts. If Vulkan is not available on the computer, the program uses OpenGL.

Also in Settings > Video: "Smooth 2D images" (filters the logos and captions the game draws
unfiltered) and "Show FPS" (counter in the top-left corner).

CONTROLS: keyboard Z X C V (buttons 1-4), Enter (Start), 5 (coin), arrows; gamepad A B X Y, Start,
Back (coin), d-pad or stick. Change them in Settings > Controls: choose the input and press the
new key or button (Esc cancels). "Restore default controls" goes back to the usual ones.

GPL v2 license (it started from Flycast; the program is now the project's own code). Source code:
https://github.com/PocketLucho/Virtua-NBA---Recompilation
