// VIRTUA NBA - RECOMP: the program's own menus (launcher and pause menu with pages), replacing
// Flycast's ImGui command screen. Same look and engine as the Planet Harriers - Recomp menus:
// drawn on the CPU into an RGBA canvas (stb_truetype, embedded OFL fonts) shown through ImGui.
#pragma once

enum class VnbaMenuScreen { Launcher, Pause };

// Called from gui_display_ui() inside an ImGui frame. Draws the menu and handles its input.
void vnba_menu_frame(VnbaMenuScreen screen);
// Forget the current page / selection (next frame starts on the first page)
void vnba_menu_reset();
// The launcher is shown before the game when enabled in the System page (default on)
bool vnba_menu_launcher_enabled();
void vnba_menu_test_tick();
