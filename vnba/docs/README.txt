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
  Internal Resolution (supersampling), "Accurate transparency" (turn it off on slow GPUs such
  as Intel: fast transparency, much lighter).
- General: Region (Japan, USA, Export, Korea). naomi.zip is needed the first time a region
  is used.
- Menu: Reset, Cheats (infinite game clock, infinite shot clock).

TROUBLESHOOTING
- "Game code module not found": run BUILD_GAME.bat.
- If the menu says the game code can be improved: Settings > System >
  Build the game code again (or run BUILD_GAME.bat).
- Boot problems: delete data\vnba_boot_*.state (recreated with naomi.zip).

REQUIREMENTS: 64-bit Windows 10/11 and a graphics card with OpenGL 4.3 or Vulkan 1.3.

SLOW COMPUTERS: the first time you play, the program measures the speed. Below 45 FPS it turns
off "Accurate transparency" and lowers the internal resolution to 1.5x; if it is still slow, to
1x. It shows a notice on screen; change it back in Settings > Video.

GRAPHICS: OpenGL (default), Vulkan or DirectX 11 (Windows). Choose it in Settings > Graphics; it
applies the next time the program starts. If the chosen one is not available on the computer, the
program uses OpenGL and writes the reason to data\graphics.log. On Intel GPUs DirectX 11 is usually faster.

Also in Settings > Video: "Smooth 2D images" (filters the logos and captions the game draws
unfiltered) and "Show FPS" (counter in the top-left corner).

CONTROLS: keyboard Z X C V (buttons 1-4), Enter (Start), 5 (coin), arrows; gamepad A B X Y, Start,
Back (coin), d-pad or stick. Change them in Settings > Controls: choose the input and press the
new key or button (Esc cancels). "Restore default controls" goes back to the usual ones.

UPDATES: Settings > System > Updates looks for a new version on GitHub. If there is one, press again
to download it and once more to install it: the program closes, updates itself and opens again (your
settings, save states and the built game are kept). "Check at start" tells you in the menu when a new
version is out. If the new version improves the game code, the menu says so: use
Settings > System > Build the game code again.

ONLINE PLAY (2 players): in the launcher, "Online play".
- The host chooses "Host a game" and gives their IP to the other player. Over the internet the
  host forwards UDP port 19713 on the router (or both use a VPN such as Tailscale, ZeroTier or
  Radmin VPN). The first time, Windows asks whether to allow the program through the firewall: allow.
- The other player types that IP in "Host's address" and chooses "Join the game".
- The game and its settings are the host's; both need the same built game, the same region and
  the same Widescreen setting.
- "Input delay": 1-2 on the same network, 3-4 over the internet (raise it if the game stutters).
- During an online game there is no pause, no save states and no cheats.

GPL v2 license (it started from Flycast; the program is now the project's own code). Source code:
https://github.com/PocketLucho/Virtua-NBA---Recompilation
