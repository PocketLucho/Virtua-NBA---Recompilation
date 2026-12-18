// Virtua NBA (Sega NAOMI, 2000): what the NAOMI recompilation base needs to know about the game.
// Names, ROM sets, program area, inputs, releases, cheats and the native widescreen patches.
#include "vnba/game/vnba_game.h"
#include "types.h"
#include "cfg/option.h"
#include "hw/mem/addrspace.h"
#include "hw/sh4/sh4_if.h"
#include "hw/maple/maple_devs.h"	// NAOMI_*_KEY
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iterator>

extern u32 aot_hook_pc, aot_hook_pc2;
// the renderer's 2D adjustments for a stretched 4:3 frame
extern float vnba_sprite_squeeze, vnba_sprite_keep_z;
extern bool vnba_sprite_fill_edges;

namespace {

using namespace vnba::game;

// ---- cartridge: a NAOMI "M2" ROM board, a 4 MB program EPROM at 0 and 21 mask ROMs of 8 MB
// from 0x800000 (176 MB). The sets (MAME names) differ in the program EPROM, the prototypes in
// some mask ROMs; a child set may leave out the files it shares with virnba.zip.
// mask ROMs shared by the released versions
#define VNBA_MASK_ROMS \
	{ "mpr-22928.ic1",   0x0800000, 0x0800000, 0x63245c98 }, \
	{ "mpr-22929.ic2",   0x1000000, 0x0800000, 0xeea89d21 }, \
	{ "mpr-22930.ic3",   0x1800000, 0x0800000, 0x2fbefa9a }, \
	{ "mpr-22931.ic4",   0x2000000, 0x0800000, 0x7332e559 }, \
	{ "mpr-22932.ic5",   0x2800000, 0x0800000, 0xef80e18c }, \
	{ "mpr-22933.ic6",   0x3000000, 0x0800000, 0x6a374076 }, \
	{ "mpr-22934.ic7",   0x3800000, 0x0800000, 0x72f3ee15 }, \
	{ "mpr-22935.ic8",   0x4000000, 0x0800000, 0x35fda6e9 }, \
	{ "mpr-22936.ic9",   0x4800000, 0x0800000, 0xb26df107 }, \
	{ "mpr-22937.ic10",  0x5000000, 0x0800000, 0x477a374b }, \
	{ "mpr-22938.ic11",  0x5800000, 0x0800000, 0xd59431a4 }, \
	{ "mpr-22939.ic12s", 0x6000000, 0x0800000, 0xb31d3e6d }, \
	{ "mpr-22940.ic13s", 0x6800000, 0x0800000, 0x90a81fbf }, \
	{ "mpr-22941.ic14s", 0x7000000, 0x0800000, 0x8a72a77d }, \
	{ "mpr-22942.ic15s", 0x7800000, 0x0800000, 0x710f709f }, \
	{ "mpr-22943.ic16s", 0x8000000, 0x0800000, 0xc544f593 }, \
	{ "mpr-22944.ic17s", 0x8800000, 0x0800000, 0xcb096baa }, \
	{ "mpr-22945.ic18s", 0x9000000, 0x0800000, 0xf2f914e8 }, \
	{ "mpr-22946.ic19s", 0x9800000, 0x0800000, 0xc79696c5 }, \
	{ "mpr-22947.ic20s", 0xa000000, 0x0800000, 0x5e5eb595 }, \
	{ "mpr-22948.ic21s", 0xa800000, 0x0800000, 0x1b0de917 }


const RomFile k_virnba[] = {
		{ "epr-23073.ic22",  0x0000000, 0x0400000, 0xce5c3d28 },
		VNBA_MASK_ROMS
};

const RomFile k_virnbao[] = {
		{ "epr-22949.ic22",  0x0000000, 0x0400000, 0xfd91447e },
		VNBA_MASK_ROMS
};

const RomFile k_virnbap[] = {
		{ "vnbaearly.ic22",  0x0000000, 0x0400000, 0x5bbf7a45 },
		{ "rom1.ic1s",       0x0800000, 0x0800000, 0x0ea48727 },
		{ "rom2.ic2s",       0x1000000, 0x0800000, 0x2941a358 },
		{ "rom3.ic3s",       0x1800000, 0x0800000, 0x0fa29eef },
		{ "rom4.ic4s",       0x2000000, 0x0800000, 0x5cbcd7a5 },
		{ "rom5.ic5s",       0x2800000, 0x0800000, 0xf026bf67 },
		{ "rom6.ic6s",       0x3000000, 0x0800000, 0x91c452ab },
		{ "rom7.ic7s",       0x3800000, 0x0800000, 0x11e4c24b },
		{ "rom8.ic8s",       0x4000000, 0x0800000, 0x72629663 },
		{ "rom9.ic9s",       0x4800000, 0x0800000, 0x54b660e6 },
		{ "rom10.ic10s",     0x5000000, 0x0800000, 0x8fc00425 },
		{ "rom11.ic11s",     0x5800000, 0x0800000, 0xd55234c4 },
		{ "rom12.ic12s",     0x6000000, 0x0800000, 0x4b42b46d },
		{ "rom13.ic13s",     0x6800000, 0x0800000, 0x6edbb058 },
		{ "rom14.ic14s",     0x7000000, 0x0800000, 0xaa3885d5 },
		{ "rom15.ic15s",     0x7800000, 0x0800000, 0xe4d59ed3 },
		{ "rom16.ic16s",     0x8000000, 0x0800000, 0x9f7a587b },
		{ "rom17.ic17s",     0x8800000, 0x0800000, 0x18b7df45 },
		{ "rom18.ic18s",     0x9000000, 0x0800000, 0x27eae4d8 },
		{ "rom19.ic19s",     0x9800000, 0x0800000, 0x7bb7ff29 },
		{ "rom20.ic20s",     0xa000000, 0x0800000, 0x9a08015e },
		{ "rom21.ic21s",     0xa800000, 0x0800000, 0x194594f2 },
};

const RomFile k_virnbapa[] = {
		{ "11-15.ic22",      0x0000000, 0x0400000, 0xb389295a },
		{ "rom1.ic1s",       0x0800000, 0x0800000, 0xf77b588d },
		{ "rom2.ic2s",       0x1000000, 0x0800000, 0x90851aa4 },
		{ "rom3.ic3s",       0x1800000, 0x0800000, 0x1fc5cd0d },
		{ "rom4.ic4s",       0x2000000, 0x0800000, 0xbb0922b1 },
		{ "rom5.ic5s",       0x2800000, 0x0800000, 0xba187afe },
		{ "rom6.ic6s",       0x3000000, 0x0800000, 0x91c452ab },
		{ "rom7.ic7s",       0x3800000, 0x0800000, 0x11e4c24b },
		{ "rom8.ic8s",       0x4000000, 0x0800000, 0x72629663 },
		{ "rom9.ic9s",       0x4800000, 0x0800000, 0x54b660e6 },
		{ "rom10.ic10s",     0x5000000, 0x0800000, 0x8fc00425 },
		{ "rom11.ic11s",     0x5800000, 0x0800000, 0x352eacfa },
		{ "rom12.ic12s",     0x6000000, 0x0800000, 0x4b42b46d },
		{ "rom13.ic13s",     0x6800000, 0x0800000, 0x6edbb058 },
		{ "rom14.ic14s",     0x7000000, 0x0800000, 0xaa3885d5 },
		{ "rom15.ic15s",     0x7800000, 0x0800000, 0x293293d8 },
		{ "rom16.ic16s",     0x8000000, 0x0800000, 0x83ea7a33 },
		{ "rom17.ic17s",     0x8800000, 0x0800000, 0x97be8db7 },
		{ "rom18.ic18s",     0x9000000, 0x0800000, 0x20c2bc4d },
		{ "rom19.ic19s",     0x9800000, 0x0800000, 0x195d646f },
		{ "rom20.ic20s",     0xa000000, 0x0800000, 0xdf62f303 },
		{ "rom21.ic21s",     0xa800000, 0x0800000, 0x194594f2 },
};

const RomSet kSets[] = {
	{ "virnba", "Virtua NBA (USA)", k_virnba, (int)std::size(k_virnba) },
	{ "virnbao", "Virtua NBA", k_virnbao, (int)std::size(k_virnbao) },
	{ "virnbap", "Virtua NBA (prototype)", k_virnbap, (int)std::size(k_virnbap) },
	{ "virnbapa", "Virtua NBA (prototype, 15.11)", k_virnbapa, (int)std::size(k_virnbapa) },
};

// BIOS ROM ranges the game reads after its entry point (measured with VNBA_BIOS_WATCH):
// null-pointer reads of the header, an ID string, the service-routine table and the
// BIOS identification block at the end of the ROM.
const BiosWindow kBiosWindows[] = {
	{ 0x000000, 0x100 },
	{ 0x010F00, 0x200 },
	{ 0x060000, 0x8000 },
	{ 0x1FFC00, 0x400 },
};

// two buttons (pass, shoot), the joystick, start, and the coin / test / service switches
const Button kButtons[] = {
	{ NAOMI_BTN0_KEY, "PASS" }, { NAOMI_BTN1_KEY, "SHOOT" },
	{ NAOMI_UP_KEY, "" }, { NAOMI_DOWN_KEY, "" }, { NAOMI_LEFT_KEY, "" }, { NAOMI_RIGHT_KEY, "" },
	{ NAOMI_START_KEY, "" },
	{ NAOMI_COIN_KEY, "" }, { NAOMI_TEST_KEY, "" }, { NAOMI_SERVICE_KEY, "" },
};

// built-in cheats (offsets in main RAM), only while the clock runs
const Cheat kCheats[] = {
	{ "Reloj del cuarto infinito", "Infinite quarter clock", 0x00198068, 7200, 4, true },
	{ "Reloj de posesión infinito", "Infinite shot clock", 0x0019E008, 1440, 4, true },
};

// ---- native widescreen ----
//   Cull    keep the game's 4:3 projection (HUD untouched), let the renderer draw the area outside
//           4:3, and widen the game's frustum culling planes so crowd, players and baskets are not
//           discarded at the sides: hooks right after the game computes its camera planes.
//   Stretch make the game's camera 16:9 (aspect literals) and stretch the 4:3 frame to 16:9, the
//           2D HUD squeezed back to 4:3 proportions (the default).
//   Off     original 4:3 picture.
Widescreen wsMode = Widescreen::Off;

constexpr u32 CAMERA_SLOPE_X = 0x0C18E860, CAMERA_SCALE_X = 0x0C18E898, CAMERA_BOUND = 0x0C18E868;
constexpr u32 CAMERA_PLANES = 0x0C2DD5F0;	// 4 planes (x, y, z, d): left, right, top, bottom
constexpr u32 CAMERA_EDGE_DIST = 0x0C2DD630;	// sqrt(f^2 + (W/2)^2): distance to the screen edge
constexpr u32 CAMERA_SCREEN_SCALE = 0x0C2DD64C;	// f in pixels
constexpr float WIDEN = (16.f / 9.f) / (4.f / 3.f);

float rf(u32 a) { u32 u = addrspace::read32(a); float f; memcpy(&f, &u, 4); return f; }
void wf(u32 a, float v) { u32 u; memcpy(&u, &v, 4); addrspace::write32(a, u); }

// Runs after the game has computed its camera frustum planes for the current camera
constexpr u32 HOOK_CAMERA = 0x0C0C1EF6;	// camera planes / view slopes computed
constexpr u32 HOOK_PLAYER_CULL = 0x0C05715E;	// fr14/fr15 = horizontal/vertical tan(fov/2) for the player visibility loop

void runHook(u32 pc, Sh4Context *ctx)
{
	if (wsMode != Widescreen::Cull)
		return;
	if (pc == HOOK_PLAYER_CULL)
	{
		static float extra = getenv("VNBA_WS_PLAYER_X") ? atof(getenv("VNBA_WS_PLAYER_X")) : 1.f;
		ctx->fr[14] *= WIDEN * extra;	// horizontal tan(fov/2); fr15 is the vertical one
		static int dbg = getenv("VNBA_WS_DEBUG") ? 20 : 0;
		if (dbg > 0) { dbg--; fprintf(stderr, "WSHOOK player fr15=%g fr13=%g fr14=%g\n", ctx->fr[15], ctx->fr[13], ctx->fr[14]); }
		return;
	}
	for (u32 plane = 0; plane < 2; plane++)
	{
		u32 a = CAMERA_PLANES + plane * 0x10;
		float c = rf(a), z = rf(a + 8);
		if (c == 0.f)
			continue;
		static float extra = getenv("VNBA_WS_PLANE_X") ? atof(getenv("VNBA_WS_PLANE_X")) : 1.f;
		float t = z / std::fabs(c) * WIDEN * extra;
		float n = 1.f / std::sqrt(1.f + t * t);
		wf(a, c > 0 ? n : -n);
		wf(a + 8, t * n);
	}
	// Horizontal projection scale used by the per-object/strip visibility tests
	// (0x0C0C22E6 / 0x0C0C24EC / 0x0C0C27D0): slopeX, slopeY, distX, distY, bound
	static float lastSx;
	float sx = rf(CAMERA_SLOPE_X);
	if (sx != lastSx)	// not yet widened since the game last computed it
	{
		static float extra = getenv("VNBA_WS_SLOPE_X") ? atof(getenv("VNBA_WS_SLOPE_X")) : 1.f;
		sx /= WIDEN * extra;	// projection scale (f / half-width): smaller = wider view
	}
	lastSx = sx;
	wf(CAMERA_SLOPE_X, sx);
	static int dbg = getenv("VNBA_WS_DEBUG") ? 20 : 0;
	if (dbg > 0) { dbg--; fprintf(stderr, "WSHOOK sx=%g base=%g\n", sx, rf(CAMERA_SCALE_X)); }
	float dx = rf(CAMERA_SCALE_X) * sx;
	float dy = rf(CAMERA_EDGE_DIST + 4);
	wf(CAMERA_EDGE_DIST, dx);
	wf(CAMERA_BOUND, dx > dy ? dx : dy);
}

void applyPatches(Widescreen mode)
{
	wsMode = mode;
	switch (mode)
	{
	case Widescreen::Off:
	{
		// back to the original 4:3 picture (after a reset from widescreen)
		vnba_sprite_squeeze = 1.f;
		vnba_sprite_fill_edges = false;
		config::Widescreen.override(false);
		config::ScreenStretching.override(100);
		return;
	}
	case Widescreen::Cull:
		aot_hook_pc = HOOK_CAMERA;
		aot_hook_pc2 = HOOK_PLAYER_CULL;
		config::Widescreen.override(true);
		config::ScreenStretching.override(100);
		NOTICE_LOG(BOOT, "VNBA: widescreen (game culling widened, HUD 4:3)");
		return;
	case Widescreen::Stretch:
		break;
	}
	wf(0x0C04F0CC, 16.f / 9.f);	// full-screen viewport aspect literal (was 4/3)
	wf(0x0C04F0D8, 8.f / 9.f);	// split-screen viewport aspect literal (was 2/3)
	wf(0x0C13ACD8, 16.f / 9.f);	// already-initialized viewport descriptors
	wf(0x0C13AE40, 8.f / 9.f);
	wf(0x0C13AFA8, 8.f / 9.f);
	config::Widescreen.override(false);	// the game now renders the wide view itself
	config::ScreenStretching.override(133);	// 4:3 frame -> 16:9 display
	// The 2D HUD is drawn with sprites: squeeze them so they keep 4:3 proportions
	// once the frame is stretched.
	vnba_sprite_squeeze = getenv("VNBA_HUD_STRETCH") ? 1.f : 0.75f;
	vnba_sprite_fill_edges = getenv("VNBA_2D_NOFILL") == nullptr;
	vnba_sprite_keep_z = getenv("VNBA_HUD_KEEP_Z") ? atof(getenv("VNBA_HUD_KEEP_Z")) : 0.f;
	NOTICE_LOG(BOOT, "VNBA: widescreen (16:9 camera, 4:3 HUD)");
}


} // namespace

namespace vnba::game {

const Profile& profile()
{
	static const Profile p = {
		// names from vnba/game.env (NAOMI_GAME_*)
		NAOMI_GAME_ID, NAOMI_GAME_TITLE, "Virtua NBA Recomp", { "VIRTUA", "NBA" }, 1, { 0, 0 }, 0, NAOMI_GAME_EXE,
		NAOMI_GAME_ROM_ZIP, kSets, (int)std::size(kSets), 0x0b000000,
		NAOMI_GAME_BIOS_ZIP, kNaomiBios, kNaomiBiosCount, kNaomiBiosSize,
		0x0C020500, 0x0C020000, 0x0C220000, kBiosWindows, (int)std::size(kBiosWindows),
		kButtons, (int)std::size(kButtons), 0,
		NAOMI_GAME_REPO, NAOMI_GAME_PKG "-win64.zip", NAOMI_GAME_PKG "-linux-x64.tar.gz",
		"CONSTRUIR_JUEGO.bat", "build_game.sh",
		kCheats, (int)std::size(kCheats), true, applyPatches, runHook, nullptr, nullptr, nullptr, 0,
	};
	return p;
}

} // namespace vnba::game
