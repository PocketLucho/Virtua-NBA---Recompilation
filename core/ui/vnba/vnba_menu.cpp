// VIRTUA NBA - RECOMP: launcher and pause menu (see vnba_menu.h).
// Drawing engine ported from Planet Harriers - Recomp (emu/ui.c, same author): a premultiplied RGBA
// canvas drawn on the CPU with anti-aliased shapes and stb_truetype text, uploaded as an ImGui texture.
// Look: deep navy arena panels, basketball-orange / gold accents, light-blue details, large type.
#include "vnba_menu.h"
#include "ui/gui.h"
#include "ui/imgui_driver.h"
#include "imgui.h"
#include "types.h"
#include "emulator.h"
#include "cfg/cfg.h"
#include "cfg/option.h"
#include "cheats.h"
#include "input/gamepad_device.h"
#include "hw/flashrom/nvmem.h"
#include "hw/sh4/aot/aot_runtime.h"
#include "oslib/i18n.h"
#include "vnba_product.h"
#include <cmath>
#include <cstring>
#include <cstdio>
#include <string>
#include <vector>
#include <chrono>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "stb_truetype.h"
#include "fonts_embed.h"

void gui_vnba_savestate();
void sdl_set_fullscreen(bool fullscreen);
bool sdl_is_fullscreen();
bool vnba_launcher_done;

namespace {

// ---------------------------------------------------------------- colours
struct Col { float r, g, b; };
const Col kGold = { 255, 206, 84 }, kOrange = { 255, 122, 26 }, kHolo = { 120, 196, 255 },
	kText = { 228, 234, 245 }, kDim = { 130, 146, 174 }, kPanelTop = { 14, 22, 42 }, kPanelBot = { 3, 6, 15 },
	kFrame = { 16, 30, 56 }, kBlack = { 0, 0, 0 }, kWood = { 168, 104, 52 }, kWoodDark = { 92, 52, 24 };
Col mix(Col a, Col b, float t) { return Col{ a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t }; }

// ---------------------------------------------------------------- canvas
std::vector<u32> canvas;
u32 *C; int CW, CH;
float S;	// layout units: the layout is made for 720 lines

inline void blend(int x, int y, Col c, float a)	// a = coverage * opacity, 0..1
{
	if (x < 0 || y < 0 || x >= CW || y >= CH || a <= 0.002f) return;
	if (a > 1) a = 1;
	u32 d = C[y * CW + x];
	float k = 1 - a;
	int r = (int)(c.r * a + (d & 255) * k + 0.5f), g = (int)(c.g * a + ((d >> 8) & 255) * k + 0.5f),
		b = (int)(c.b * a + ((d >> 16) & 255) * k + 0.5f), al = (int)(255 * a + (d >> 24) * k + 0.5f);
	r = std::min(r, 255); g = std::min(g, 255); b = std::min(b, 255); al = std::min(al, 255);
	C[y * CW + x] = (u32)r | (u32)g << 8 | (u32)b << 16 | (u32)al << 24;
}
float rr_cov(float px, float py, float x, float y, float w, float h, float rad)	// rounded-rect coverage
{
	float cx = px < x + rad ? x + rad : px > x + w - rad ? x + w - rad : px;
	float cy = py < y + rad ? y + rad : py > y + h - rad ? y + h - rad : py;
	float dx = px - cx, dy = py - cy;
	if (dx == 0 && dy == 0) {
		float e = std::min(std::min(px - x, x + w - px), std::min(py - y, y + h - py));
		return e >= 0.5f ? 1 : e + 0.5f > 0 ? e + 0.5f : 0;
	}
	float dist = rad - std::sqrt(dx * dx + dy * dy);
	return dist >= 0.5f ? 1 : dist + 0.5f > 0 ? dist + 0.5f : 0;
}
void rrect_v(float x, float y, float w, float h, float rad, Col c0, float a0, Col c1, float a1)
{
	int ix0 = (int)std::floor(x), iy0 = (int)std::floor(y), ix1 = (int)std::ceil(x + w), iy1 = (int)std::ceil(y + h);
	for (int py = std::max(iy0, 0); py < std::min(iy1, CH); py++) {
		float t = h > 1 ? (py + 0.5f - y) / h : 0; t = std::clamp(t, 0.f, 1.f);
		Col c = mix(c0, c1, t); float a = a0 + (a1 - a0) * t;
		for (int px = std::max(ix0, 0); px < std::min(ix1, CW); px++) {
			float cov;
			if (rad > 0) cov = rr_cov(px + 0.5f, py + 0.5f, x, y, w, h, rad);
			else { float e = std::min(std::min(px + 1 - x, x + w - px), std::min(py + 1 - y, y + h - py)); cov = e < 1 ? (e > 0 ? e : 0) : 1; }
			blend(px, py, c, cov * a);
		}
	}
}
void rrect_h(float x, float y, float w, float h, float rad, Col c0, float a0, Col c1, float a1)
{
	int ix0 = (int)std::floor(x), iy0 = (int)std::floor(y), ix1 = (int)std::ceil(x + w), iy1 = (int)std::ceil(y + h);
	for (int px = std::max(ix0, 0); px < std::min(ix1, CW); px++) {
		float t = w > 1 ? (px + 0.5f - x) / w : 0; t = std::clamp(t, 0.f, 1.f);
		Col c = mix(c0, c1, t); float a = a0 + (a1 - a0) * t;
		for (int py = std::max(iy0, 0); py < std::min(iy1, CH); py++) blend(px, py, c, rr_cov(px + 0.5f, py + 0.5f, x, y, w, h, rad) * a);
	}
}
void rrect(float x, float y, float w, float h, float rad, Col c, float a) { rrect_v(x, y, w, h, rad, c, a, c, a); }
void rrect_line(float x, float y, float w, float h, float rad, float th, Col c, float a)
{
	int ix0 = (int)std::floor(x), iy0 = (int)std::floor(y), ix1 = (int)std::ceil(x + w), iy1 = (int)std::ceil(y + h);
	for (int py = std::max(iy0, 0); py < std::min(iy1, CH); py++) for (int px = std::max(ix0, 0); px < std::min(ix1, CW); px++) {
		float o = rr_cov(px + 0.5f, py + 0.5f, x, y, w, h, rad);
		float i = rr_cov(px + 0.5f, py + 0.5f, x + th, y + th, w - 2 * th, h - 2 * th, rad > th ? rad - th : 0);
		blend(px, py, c, (o - i) * a);
	}
}
void disc(float cx, float cy, float r, Col c, float a) { rrect(cx - r, cy - r, 2 * r, 2 * r, r, c, a); }
void ring(float cx, float cy, float r, float th, Col c, float a)	// circle outline
{
	for (int y = (int)(cy - r) - 1; y <= (int)(cy + r) + 1; y++) for (int x = (int)(cx - r) - 1; x <= (int)(cx + r) + 1; x++) {
		float d = std::sqrt((x + 0.5f - cx) * (x + 0.5f - cx) + (y + 0.5f - cy) * (y + 0.5f - cy));
		float cov = std::clamp(th / 2 + 0.5f - std::fabs(d - r), 0.f, 1.f);
		if (cov > 0) blend(x, y, c, cov * a);
	}
}
void tri(float cx, float cy, float r, int dir, Col c, float a)	// triangle pointing left (-1) / right (+1)
{
	for (int y = (int)(cy - r) - 1; y <= (int)(cy + r) + 1; y++) for (int x = (int)(cx - r) - 1; x <= (int)(cx + r) + 1; x++) {
		float py = y + 0.5f - cy, px = (x + 0.5f - cx) * dir;
		float w = (r - px) * 0.5f;
		if (px < -r * 0.8f - 0.5f || px > r + 0.5f) continue;
		float cov = std::min(std::min(w - std::fabs(py) + 0.5f, px + r * 0.8f + 0.5f), 1.f);
		if (cov > 0) blend(x, y, c, cov * a);
	}
}
void hline(float x0, float x1, float y, Col c, float a) { for (int x = (int)x0; x < (int)x1; x++) blend(x, (int)y, c, a); }
void line(float x0, float y0, float x1, float y1, float th, Col c, float a)	// anti-aliased thick line
{
	float minx = std::min(x0, x1) - th, maxx = std::max(x0, x1) + th, miny = std::min(y0, y1) - th, maxy = std::max(y0, y1) + th;
	float dx = x1 - x0, dy = y1 - y0, len2 = dx * dx + dy * dy;
	if (len2 <= 0) return;
	for (int y = std::max((int)miny, 0); y <= std::min((int)maxy, CH - 1); y++) for (int x = std::max((int)minx, 0); x <= std::min((int)maxx, CW - 1); x++) {
		float px = x + 0.5f - x0, py = y + 0.5f - y0;
		float t = std::clamp((px * dx + py * dy) / len2, 0.f, 1.f);
		float ex = px - t * dx, ey = py - t * dy;
		float cov = std::clamp(th / 2 + 0.5f - std::sqrt(ex * ex + ey * ey), 0.f, 1.f);
		if (cov > 0) blend(x, y, c, cov * a);
	}
}

// ---------------------------------------------------------------- text
enum { F_TITLE, F_BODY, F_BOLD, F_N };
stbtt_fontinfo font[F_N]; bool fonts_ok;
struct Glyph { u8 *bm; int w, h, xo, yo; float adv; bool done; };
struct GSet { int f, px; float scale; int asc; Glyph g[256 + 16]; };
std::vector<GSet *> gsets;
const int extra_cp[16] = { 0x2013, 0x2014, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2026, 0x2190, 0x2191, 0x2192, 0x2193, 0x25b2, 0x25b6, 0x25bc, 0x25c0 };
int gidx(int cp) { if (cp < 256) return cp; for (int i = 0; i < 16; i++) if (extra_cp[i] == cp) return 256 + i; return '?'; }
void fonts_init()
{
	if (fonts_ok) return;
	const unsigned char *d[F_N] = { font_title, font_body, font_bold };
	for (int i = 0; i < F_N; i++) stbtt_InitFont(&font[i], d[i], stbtt_GetFontOffsetForIndex(d[i], 0));
	fonts_ok = true;
}
GSet *gset(int f, int px)
{
	for (GSet *s : gsets) if (s->f == f && s->px == px) return s;
	if (gsets.size() >= 48) {	// window resized many times: drop the oldest
		GSet *o = gsets.front();
		for (Glyph& g : o->g) if (g.bm) stbtt_FreeBitmap(g.bm, nullptr);
		delete o; gsets.erase(gsets.begin());
	}
	GSet *s = new GSet{}; s->f = f; s->px = px;
	s->scale = stbtt_ScaleForPixelHeight(&font[f], (float)px);
	int asc, desc, gap; stbtt_GetFontVMetrics(&font[f], &asc, &desc, &gap); s->asc = (int)(asc * s->scale + 0.5f);
	gsets.push_back(s); return s;
}
Glyph *glyph(GSet *s, int cp)
{
	int i = gidx(cp); Glyph *g = &s->g[i];
	if (!g->done) {
		int code = i < 256 ? i : extra_cp[i - 256], adv, lsb;
		stbtt_GetCodepointHMetrics(&font[s->f], code, &adv, &lsb); g->adv = adv * s->scale;
		g->bm = stbtt_GetCodepointBitmap(&font[s->f], s->scale, s->scale, code, &g->w, &g->h, &g->xo, &g->yo);
		g->done = true;
	}
	return g;
}
int utf8(const char **p)
{
	const unsigned char *s = (const unsigned char *)*p; int c = *s;
	if (c < 0x80) { *p += 1; return c; }
	if ((c & 0xe0) == 0xc0 && s[1]) { *p += 2; return ((c & 31) << 6) | (s[1] & 63); }
	if ((c & 0xf0) == 0xe0 && s[1] && s[2]) { *p += 3; return ((c & 15) << 12) | ((s[1] & 63) << 6) | (s[2] & 63); }
	*p += 1; return '?';
}
float text_w(int f, int px, const char *s, float track)
{
	GSet *g = gset(f, px); float w = 0; int n = 0;
	while (*s) { w += glyph(g, utf8(&s))->adv + track; n++; }
	return n ? w - track : 0;
}
// y = top of the line box; align 0 left, 1 centre, 2 right; returns the width
float text(int f, int px, float x, float y, const char *s, Col c, float a, int align, float track)
{
	GSet *g = gset(f, px); float w = text_w(f, px, s, track);
	if (align == 1) x -= w / 2; else if (align == 2) x -= w;
	float pen = x; int base = (int)(y + g->asc);
	while (*s) {
		Glyph *gl = glyph(g, utf8(&s));
		int ox = (int)std::floor(pen + 0.5f) + gl->xo, oy = base + gl->yo;
		for (int j = 0; j < gl->h; j++) for (int i = 0; i < gl->w; i++) {
			u8 v = gl->bm[j * gl->w + i]; if (v) blend(ox + i, oy + j, c, a * v / 255.0f);
		}
		pen += gl->adv + track;
	}
	return w;
}
void text_glow(int f, int px, float x, float y, const char *s, Col c, Col glow, float ga, int align, float track, int rad)
{
	for (int dy = -rad; dy <= rad; dy += 2) for (int dx = -rad; dx <= rad; dx += 2) {
		float d = std::sqrt((float)(dx * dx + dy * dy)); if (d > rad || (!dx && !dy)) continue;
		text(f, px, x + dx, y + dy, s, glow, ga * (1 - d / (rad + 1)), align, track);
	}
	text(f, px, x, y, s, c, 1, align, track);
	if (f == F_TITLE) text(f, px, x + px / 36.0f, y, s, c, 1, align, track);
}
// shorten a value with ".." until it fits
std::string fit(int f, int px, std::string s, float maxw)
{
	while (s.size() > 4 && text_w(f, px, s.c_str(), 0) > maxw) { s.resize(s.size() - 3); s += ".."; }
	return s;
}

// ---------------------------------------------------------------- language
bool english()
{
	std::string l = config::UILanguage.get();
	if (l.empty()) l = i18n::getCurrentLocale();
	return l.rfind("es", 0) != 0;
}
#define T(es, en) (english() ? (en) : (es))

// ---------------------------------------------------------------- state
VnbaMenuScreen screen = VnbaMenuScreen::Pause;
int page = -1, sel, launchSel;
bool subSettings;	// launcher -> settings pages
std::string toastMsg; double toastUntil;
float selBox[4];	// selected item in canvas coordinates: pulsed on the GPU every frame

enum { P_GAME, P_VIDEO, P_AUDIO, P_CHEATS, P_SYSTEM, P_N };
enum { K_ACTION, K_CHOICE, K_TOGGLE, K_SLIDER, K_INFO };
struct Row { int id, kind, arg; };
enum { R_CONTINUE, R_RESET, R_SAVE, R_LOAD, R_SLOT, R_QUIT,
	R_RES, R_WIDE, R_FXAA, R_SORT, R_API, R_VSYNC, R_FULL, R_FPS,
	R_VOL, R_LATENCY, R_CHEAT, R_NOCHEATS,
	R_REGION, R_LANG, R_SHOWL, R_ADVANCED };

int firstPage() { return screen == VnbaMenuScreen::Pause ? P_GAME : P_VIDEO; }
bool pageShown(int p) { return p >= firstPage() && (p != P_CHEATS || screen == VnbaMenuScreen::Pause); }	// no game loaded in the launcher
int stepPage(int p, int d) { do p = (p + d + P_N) % P_N; while (!pageShown(p)); return p; }

// ---- option helpers
bool perPixel() { return config::RendererType == RenderType::OpenGL_OIT || config::RendererType == RenderType::Vulkan_OIT || config::RendererType == RenderType::DirectX11_OIT; }
int apiOf(RenderType t) { return isOpenGL(t) ? 0 : isVulkan(t) ? 1 : 2; }	// 0 GL, 1 Vulkan, 2 DirectX
std::vector<int> apis()
{
	std::vector<int> v;
#ifdef _WIN32
	v.push_back(2);
#endif
#ifdef USE_OPENGL
	v.push_back(0);
#endif
#ifdef USE_VULKAN
	v.push_back(1);
#endif
	return v;
}
const char *apiName(int a) { return a == 0 ? "OpenGL" : a == 1 ? "Vulkan" : "DirectX 11"; }
void setRenderer(int api, bool pp)
{
	config::RendererType = api == 0 ? (pp ? RenderType::OpenGL_OIT : RenderType::OpenGL)
			: api == 1 ? (pp ? RenderType::Vulkan_OIT : RenderType::Vulkan)
			: (pp ? RenderType::DirectX11_OIT : RenderType::DirectX11);
}
const float kScales[] = { 1.f, 1.5f, 2.f, 3.f, 4.f, 5.f, 6.f, 8.f };
int scaleIndex()
{
	int best = 0;
	for (int i = 0; i < (int)std::size(kScales); i++)
		if (std::fabs(kScales[i] * 480 - config::RenderResolution) < std::fabs(kScales[best] * 480 - config::RenderResolution)) best = i;
	return best;
}
bool wideSetting() { return config::loadBool("vnba", "Widescreen", config::loadBool("config", "rend.WideScreen", true)); }
std::vector<size_t> cheatList()
{
	std::vector<size_t> v;
	for (size_t i = 0; i < cheatManager.cheatCount(); i++)
		if (!cheatManager.cheatDescription(i).empty()) v.push_back(i);
	return v;
}

int rows(int p, Row *r)
{
	int n = 0;
	switch (p) {
	case P_GAME:
		r[n++] = { R_CONTINUE, K_ACTION }; r[n++] = { R_RESET, K_ACTION };
		r[n++] = { R_SAVE, K_ACTION }; r[n++] = { R_LOAD, K_ACTION }; r[n++] = { R_SLOT, K_CHOICE };
		r[n++] = { R_QUIT, K_ACTION }; break;
	case P_VIDEO:
		r[n++] = { R_RES, K_CHOICE }; r[n++] = { R_WIDE, K_TOGGLE }; r[n++] = { R_FXAA, K_TOGGLE }; r[n++] = { R_SORT, K_TOGGLE };
		if (apis().size() > 1) r[n++] = { R_API, K_CHOICE };
		r[n++] = { R_VSYNC, K_TOGGLE }; r[n++] = { R_FULL, K_TOGGLE }; r[n++] = { R_FPS, K_TOGGLE }; break;
	case P_AUDIO:
		r[n++] = { R_VOL, K_SLIDER }; r[n++] = { R_LATENCY, K_CHOICE }; break;
	case P_CHEATS: {
		std::vector<size_t> c = cheatList();
		for (size_t i = 0; i < c.size() && n < 9; i++) r[n++] = { R_CHEAT, K_TOGGLE, (int)c[i] };
		if (n == 0) r[n++] = { R_NOCHEATS, K_INFO };
		break; }
	case P_SYSTEM:
		r[n++] = { R_REGION, K_CHOICE }; r[n++] = { R_LANG, K_CHOICE }; r[n++] = { R_SHOWL, K_TOGGLE }; r[n++] = { R_ADVANCED, K_ACTION }; break;
	}
	return n;
}
const char *pageName(int p)
{
	switch (p) {
	case P_GAME: return T("PARTIDA", "GAME");
	case P_VIDEO: return T("VÍDEO", "VIDEO");
	case P_AUDIO: return "AUDIO";
	case P_CHEATS: return T("TRUCOS", "CHEATS");
	default: return T("SISTEMA", "SYSTEM");
	}
}
std::string rowLabel(const Row& r)
{
	switch (r.id) {
	case R_CONTINUE: return T("Continuar", "Resume");
	case R_RESET: return T("Reiniciar la partida", "Reset the game");
	case R_SAVE: return T("Guardar estado", "Save state");
	case R_LOAD: return T("Cargar estado", "Load state");
	case R_SLOT: return T("Ranura de estado", "State slot");
	case R_QUIT: return T("Salir al escritorio", "Quit to desktop");
	case R_RES: return T("Resolución interna", "Internal resolution");
	case R_WIDE: return T("Panorámico 16:9", "Widescreen 16:9");
	case R_FXAA: return T("Antialiasing (FXAA)", "Antialiasing (FXAA)");
	case R_SORT: return T("Transparencias precisas", "Accurate transparency");
	case R_API: return T("Gráficos", "Graphics API");
	case R_VSYNC: return T("Sincronización vertical", "Vertical sync");
	case R_FULL: return T("Pantalla completa", "Fullscreen");
	case R_FPS: return T("Mostrar FPS", "Show FPS");
	case R_VOL: return T("Volumen", "Volume");
	case R_LATENCY: return T("Latencia del audio", "Audio latency");
	case R_CHEAT: return cheatManager.cheatDescription(r.arg);
	case R_NOCHEATS: return T("No hay trucos para este juego", "No cheats for this game");
	case R_REGION: return T("País / región", "Country / region");
	case R_LANG: return "Idioma / Language";
	case R_SHOWL: return T("Mostrar el lanzador al iniciar", "Show the launcher at start");
	case R_ADVANCED: return T("Ajustes avanzados (mandos, online...)", "Advanced settings (controls, online...)");
	}
	return "";
}
const char *rowHelp(const Row& r)
{
	bool pause = screen == VnbaMenuScreen::Pause;
	switch (r.id) {
	case R_CONTINUE: return T("Vuelve a la partida.", "Back to the game.");
	case R_RESET: return T("Vuelve a empezar desde el arranque, como el botón de reset de la máquina.", "Starts again from boot, like the cabinet's reset button.");
	case R_SAVE: return T("Guarda la partida tal como está en la ranura elegida.", "Saves the game exactly as it is in the selected slot.");
	case R_LOAD: return T("Recupera la partida guardada en la ranura elegida.", "Restores the game saved in the selected slot.");
	case R_SLOT: return T("Hay 10 ranuras para estados guardados.", "There are 10 slots for saved states.");
	case R_QUIT: return T("Guarda los ajustes y cierra el programa.", "Saves the settings and closes the program.");
	case R_RES: return T("Multiplica los 640x480 de la placa. Más alto = más nítido y más trabajo para la GPU.", "Multiplies the board's 640x480. Higher = sharper and more GPU work.");
	case R_WIDE: return pause ? T("La cámara del juego ve en 16:9; el marcador queda en 4:3. Cambiarlo reinicia la partida.", "The game camera sees 16:9; the scoreboard stays 4:3. Changing it resets the game.")
	                          : T("La cámara del juego ve en 16:9; el marcador queda en 4:3.", "The game camera sees 16:9; the scoreboard stays 4:3.");
	case R_FXAA: return T("Suaviza los bordes al mostrar la imagen. Con DirectX 11 y OpenGL.", "Smooths edges when the picture is shown. With DirectX 11 and OpenGL.");
	case R_SORT: return T("Ordena las transparencias píxel a píxel como la placa real (reflejos del parqué).", "Sorts transparency per pixel like the real board (floor reflections).");
	case R_API: return T("Cambia el motor gráfico. Si uno da problemas en tu PC, prueba otro.", "Changes the graphics backend. If one misbehaves on your PC, try another.");
	case R_VSYNC: return T("Evita el desgarro de la imagen.", "Avoids screen tearing.");
	case R_FULL: return T("También con F11 o Alt+Intro.", "Also with F11 or Alt+Enter.");
	case R_FPS: return T("Muestra los fotogramas por segundo en una esquina.", "Shows the frames per second in a corner.");
	case R_VOL: return T("Volumen general del juego.", "Overall game volume.");
	case R_LATENCY: return T("Más bajo = sonido más inmediato; súbelo si se oyen cortes.", "Lower = more immediate sound; raise it if the sound crackles.");
	case R_CHEAT: return T("Se aplica al momento. Los trucos se desactivan al jugar online.", "Applies immediately. Cheats are disabled when playing online.");
	case R_NOCHEATS: return "";
	case R_REGION: return pause ? T("Textos y avisos del país. Cambiarlo reinicia la partida.", "The country's texts and notices. Changing it resets the game.")
	                            : T("Textos y avisos del país que muestra el juego.", "The country's texts and notices shown by the game.");
	case R_LANG: return T("Idioma de los menús de este programa.", "Language of this program's menus.");
	case R_SHOWL: return T("Si no, el juego arranca directamente (Tab o el botón de menú abren este menú).", "Otherwise the game starts directly (Tab or the menu button open this menu).");
	case R_ADVANCED: return T("Asignar botones, juego online (GGPO) y el resto de opciones de Flycast.", "Button mapping, online play (GGPO) and Flycast's other options.");
	}
	return "";
}
const char *regionName(int r)
{
	static const char *es[4] = { "Japón", "EE. UU.", "Exportación", "Corea" }, *e[4] = { "Japan", "USA", "Export", "Korea" };
	return (english() ? e : es)[std::clamp(r, 0, 3)];
}
std::string rowValue(const Row& r)
{
	char v[96] = "";
	switch (r.id) {
	case R_SLOT: {
		int s = config::SavestateSlot;
		time_t d = dc_getStateCreationDate(s);
		snprintf(v, sizeof(v), "%d  ·  %s", s + 1, d ? i18n::formatShortDateTime(d).c_str() : T("vacía", "empty"));
		break; }
	case R_RES: {
		float k = kScales[scaleIndex()];
		snprintf(v, sizeof(v), "%gx  ·  %dx%d", k, (int)((wideSetting() ? 854 : 640) * k), (int)(480 * k));
		break; }
	case R_API: snprintf(v, sizeof(v), "%s", apiName(apiOf(config::RendererType))); break;
	case R_LATENCY: snprintf(v, sizeof(v), "%d ms", (int)config::AudioBufferSize * 1000 / 44100); break;
	case R_REGION: snprintf(v, sizeof(v), "%s", regionName(config::Region)); break;
	case R_LANG: {
		std::string l = config::UILanguage.get();
		snprintf(v, sizeof(v), "%s", l.empty() ? "Auto" : l == "es" ? "Español" : "English");
		break; }
	}
	return v;
}
bool toggleOn(const Row& r)
{
	switch (r.id) {
	case R_WIDE: return wideSetting();
	case R_FXAA: return config::Fxaa;
	case R_SORT: return perPixel();
	case R_VSYNC: return config::VSync;
	case R_FULL: return sdl_is_fullscreen();
	case R_FPS: return config::ShowFPS;
	case R_CHEAT: return cheatManager.cheatEnabled(r.arg);
	case R_SHOWL: return vnba_menu_launcher_enabled();
	}
	return false;
}
void requestReset()
{
	nvmem::saveFiles();
	emu.dc_reset(false);	// boots again from the boot snapshot of the selected region / widescreen mode
}
void toast(const std::string& msg) { toastMsg = msg; toastUntil = ImGui::GetTime() + 2.5; }

// ---- actions
void resume()
{
	GamepadDevice::load_system_mappings();
	gui_setState(GuiState::Closed);
}
void save() { SaveSettings(); }

void change(const Row& r, int d)	// d = -1 / +1 (0 = accept: toggles and choices go forward)
{
	int fwd = d ? d : 1;
	bool pause = screen == VnbaMenuScreen::Pause;
	auto onOff = [&](bool cur) { return d ? d > 0 : !cur; };
	switch (r.id) {
	case R_SLOT: config::SavestateSlot = (config::SavestateSlot + fwd + 10) % 10; break;
	case R_RES: {
		int i = std::clamp(scaleIndex() + fwd, 0, (int)std::size(kScales) - 1);
		if (!d && i == scaleIndex()) i = 0;
		config::RenderResolution = (int)(kScales[i] * 480);
		break; }
	case R_WIDE:
		config::saveBool("vnba", "Widescreen", onOff(wideSetting()));
		if (pause) { save(); requestReset(); resume(); return; }
		break;
	case R_FXAA: config::Fxaa = onOff(config::Fxaa); break;
	case R_SORT: setRenderer(apiOf(config::RendererType), onOff(perPixel())); break;
	case R_API: {
		std::vector<int> a = apis(); int cur = apiOf(config::RendererType), i = 0;
		for (size_t k = 0; k < a.size(); k++) if (a[k] == cur) i = (int)k;
		i = (i + fwd + (int)a.size()) % (int)a.size();
		setRenderer(a[i], perPixel());
		break; }
	case R_VSYNC: config::VSync = onOff(config::VSync); break;
	case R_FULL: sdl_set_fullscreen(onOff(sdl_is_fullscreen())); break;
	case R_FPS: config::ShowFPS = onOff(config::ShowFPS); break;
	case R_VOL:
		config::AudioVolume.set(std::clamp((int)config::AudioVolume + fwd * 10, 0, 100));
		config::AudioVolume.calcDbPower();
		break;
	case R_LATENCY: {
		static const int sizes[] = { 1024, 2048, 2822, 4096, 5644 };
		int i = 0; for (int k = 0; k < 5; k++) if (sizes[k] <= config::AudioBufferSize) i = k;
		i = std::clamp(i + fwd, 0, 4);
		config::AudioBufferSize = sizes[i];
		break; }
	case R_CHEAT:
		if (settings.network.online) { toast(T("No disponible online", "Not available online")); return; }
		cheatManager.enableCheat(r.arg, onOff(cheatManager.cheatEnabled(r.arg)));
		break;
	case R_REGION:
		config::Region = (config::Region + fwd + 4) % 4;
		if (pause) { save(); requestReset(); resume(); return; }
		break;
	case R_LANG: {
		std::string l = config::UILanguage.get();
		int i = l.empty() ? 0 : l == "es" ? 1 : 2;
		i = (i + fwd + 3) % 3;
		config::UILanguage = i == 0 ? "" : i == 1 ? "es" : "en";
		i18n::reloadLanguage();
		break; }
	case R_SHOWL: config::saveBool("vnba", "ShowLauncher", onOff(vnba_menu_launcher_enabled())); break;
	default: return;
	}
	save();
}

void activate(const Row& r)
{
	switch (r.id) {
	case R_CONTINUE: resume(); break;
	case R_RESET:
		if (settings.network.online) { toast(T("No disponible online", "Not available online")); break; }
		nvmem::saveFiles();
		requestReset();
		resume();
		break;
	case R_SAVE:
		if (!dc_savestateAllowed()) { toast(T("Ahora no se puede guardar", "Cannot save now")); break; }
		gui_setState(GuiState::Closed);
		gui_vnba_savestate();
		break;
	case R_LOAD:
		if (!dc_savestateAllowed() || dc_getStateCreationDate(config::SavestateSlot) == 0) { toast(T("La ranura está vacía", "The slot is empty")); break; }
		gui_setState(GuiState::Closed);
		dc_loadstate(config::SavestateSlot);
		break;
	case R_QUIT: save(); gui_stop_game(); break;
	case R_ADVANCED: subSettings = false; gui_setState(GuiState::Settings); break;
	default: change(r, 0); break;
	}
}

// ---------------------------------------------------------------- input
enum { K_UP, K_DOWN, K_LEFT, K_RIGHT, K_OK, K_BACK, K_PREV, K_NEXT, K_NONE };
int readKey()
{
	auto p = [](ImGuiKey k) { return ImGui::IsKeyPressed(k, true); };
	if (p(ImGuiKey_UpArrow) || p(ImGuiKey_GamepadDpadUp) || p(ImGuiKey_GamepadLStickUp)) return K_UP;
	if (p(ImGuiKey_DownArrow) || p(ImGuiKey_GamepadDpadDown) || p(ImGuiKey_GamepadLStickDown)) return K_DOWN;
	if (p(ImGuiKey_LeftArrow) || p(ImGuiKey_GamepadDpadLeft) || p(ImGuiKey_GamepadLStickLeft)) return K_LEFT;
	if (p(ImGuiKey_RightArrow) || p(ImGuiKey_GamepadDpadRight) || p(ImGuiKey_GamepadLStickRight)) return K_RIGHT;
	if (ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false)
			|| ImGui::IsKeyPressed(ImGuiKey_Space, false) || ImGui::IsKeyPressed(ImGuiKey_GamepadFaceDown, false)) return K_OK;
	if (ImGui::IsKeyPressed(ImGuiKey_Escape, false) || ImGui::IsKeyPressed(ImGuiKey_Backspace, false)
			|| ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false)) return K_BACK;
	// (Tab is Flycast's menu key: it opens and closes this menu)
	// gamepad page switching read straight from the pad (ImGui only gets A/B/Y and the d-pad):
	// X or left trigger = previous page, Y or right trigger = next page
	static bool prevDown, nextDown;
	const bool pDown = (kcode[0] & DC_BTN_X) == 0 || lt[0] > 0x8000;
	const bool nDown = (kcode[0] & DC_BTN_Y) == 0 || rt[0] > 0x8000;
	const bool pEdge = pDown && !prevDown, nEdge = nDown && !nextDown;
	prevDown = pDown; nextDown = nDown;
	if (pEdge) return K_PREV;
	if (nEdge) return K_NEXT;
	if (ImGui::IsKeyPressed(ImGuiKey_PageUp, false) || ImGui::IsKeyPressed(ImGuiKey_Q, false) || ImGui::IsKeyPressed(ImGuiKey_GamepadL1, false)) return K_PREV;
	if (ImGui::IsKeyPressed(ImGuiKey_PageDown, false) || ImGui::IsKeyPressed(ImGuiKey_E, false) || ImGui::IsKeyPressed(ImGuiKey_GamepadR1, false)
			) return K_NEXT;
	return K_NONE;
}

void startGame()
{
	subSettings = false;
	page = -1;
	vnba_launcher_done = true;
	gui_start_game(settings.content.path);
}
void key(int k)
{
	if (k == K_NONE) return;
	if (screen == VnbaMenuScreen::Launcher && !subSettings) {	// Start / Settings / Quit
		if (k == K_UP) launchSel = (launchSel + 2) % 3;
		else if (k == K_DOWN) launchSel = (launchSel + 1) % 3;
		else if (k == K_OK) {
			if (launchSel == 0) startGame();
			else if (launchSel == 1) { subSettings = true; page = P_VIDEO; sel = 0; }
			else { save(); gui_stop_game(); }
		}
		else if (k == K_BACK) launchSel = 2;
		return;
	}
	Row r[12]; int n = rows(page, r);
	sel = std::clamp(sel, 0, n - 1);
	switch (k) {
	case K_UP: sel = (sel + n - 1) % n; break;
	case K_DOWN: sel = (sel + 1) % n; break;
	case K_PREV: case K_NEXT:
		page = stepPage(page, k == K_NEXT ? 1 : -1); sel = 0;
		break;
	case K_LEFT: case K_RIGHT:
		if (r[sel].kind == K_ACTION || r[sel].kind == K_INFO) key(k == K_LEFT ? K_PREV : K_NEXT);
		else change(r[sel], k == K_LEFT ? -1 : 1);
		break;
	case K_OK:
		if (r[sel].kind == K_INFO) break;
		if (r[sel].kind == K_ACTION) activate(r[sel]); else change(r[sel], 0);
		break;
	case K_BACK:
		if (screen == VnbaMenuScreen::Launcher) { subSettings = false; launchSel = 1; }
		else resume();
		break;
	}
}

// ---------------------------------------------------------------- drawing
void ball(float cx, float cy, float r, float a)	// a basketball: orange disc with seams
{
	for (int y = (int)(cy - r) - 1; y <= (int)(cy + r) + 1; y++) for (int x = (int)(cx - r) - 1; x <= (int)(cx + r) + 1; x++) {
		float dx = x + 0.5f - cx, dy = y + 0.5f - cy, d = std::sqrt(dx * dx + dy * dy);
		float cov = std::clamp(r + 0.5f - d, 0.f, 1.f); if (cov <= 0) continue;
		float shade = 1.0f - 0.45f * std::clamp((dx + dy) / (2 * r) + 0.2f, 0.f, 1.f);	// light from the top left
		blend(x, y, Col{ 236 * shade, 112 * shade, 30 * shade }, cov * a);
	}
	Col seam = { 40, 16, 6 }; float th = std::max(1.5f, r * 0.045f);
	line(cx - r, cy, cx + r, cy, th, seam, a * 0.9f);
	line(cx, cy - r, cx, cy + r, th, seam, a * 0.9f);
	// curved seams: arcs of circles centred outside the ball
	for (int side = -1; side <= 1; side += 2) {
		float ccx = cx + side * r * 1.35f, R = r * 1.0f;
		for (int y = (int)(cy - r); y <= (int)(cy + r); y++) for (int x = (int)(cx - r); x <= (int)(cx + r); x++) {
			float dx = x + 0.5f - cx, dy = y + 0.5f - cy; if (dx * dx + dy * dy > r * r) continue;
			float d = std::sqrt((x + 0.5f - ccx) * (x + 0.5f - ccx) + dy * dy);
			float cov = std::clamp(th / 2 + 0.5f - std::fabs(d - R), 0.f, 1.f);
			if (cov > 0) blend(x, y, seam, cov * a * 0.9f);
		}
	}
	ring(cx, cy, r, th, seam, a * 0.6f);
}
void backdrop(double t)	// launcher: dark arena, spotlights, hardwood floor in perspective
{
	for (int y = 0; y < CH; y++) {
		float k = (float)y / CH; Col c = mix(Col{ 8, 14, 32 }, Col{ 2, 4, 10 }, k);
		u32 px = (u32)c.r | (u32)c.g << 8 | (u32)c.b << 16 | 0xff000000u;
		for (int x = 0; x < CW; x++) C[y * CW + x] = px;
	}
	float hz = CH * 0.62f;	// horizon: the far baseline
	// floor: warm hardwood gradient with planks converging to the vanishing point
	for (int y = (int)hz; y < CH; y++) {
		float u = (y - hz) / (CH - hz);
		Col c = mix(kWoodDark, kWood, u);
		for (int x = 0; x < CW; x++) blend(x, y, c, 0.30f + 0.25f * u);
	}
	for (int i = -18; i <= 18; i++) {
		float xb = CW * 0.5f + i * CW * 0.07f;
		for (int y = (int)hz; y < CH; y++) { float u = (y - hz) / (CH - hz); float x = CW * 0.5f + (xb - CW * 0.5f) * u; blend((int)x, y, kBlack, 0.10f * u); }
	}
	// court lines: baseline, three-point arc and key seen in perspective, drifting slowly
	float sway = std::sin((float)t * 0.25f) * CW * 0.02f;
	auto P = [&](float cx, float cz, float& sx, float& sy) {	// court coords (x -1..1, z 0 far..1 near) -> screen
		float persp = 0.35f + 0.65f * cz;
		sx = CW * 0.5f + sway + cx * CW * 0.75f * persp; sy = hz + (CH - hz) * cz * cz;
	};
	float ax, ay, bx, by;
	P(-1.4f, 0.02f, ax, ay); P(1.4f, 0.02f, bx, by); line(ax, ay, bx, by, 2.f * S, kText, 0.35f);
	P(-0.22f, 0.02f, ax, ay); P(-0.22f, 0.45f, bx, by); line(ax, ay, bx, by, 2.f * S, kText, 0.3f);
	P(0.22f, 0.02f, ax, ay); P(0.22f, 0.45f, bx, by); line(ax, ay, bx, by, 2.f * S, kText, 0.3f);
	P(-0.22f, 0.45f, ax, ay); P(0.22f, 0.45f, bx, by); line(ax, ay, bx, by, 2.f * S, kText, 0.3f);
	for (int i = 0; i < 48; i++) {	// three-point arc
		float a0 = (float)M_PI * i / 48, a1 = (float)M_PI * (i + 1) / 48;
		P(std::cos(a0) * 0.85f, 0.02f + std::sin(a0) * 0.75f, ax, ay); P(std::cos(a1) * 0.85f, 0.02f + std::sin(a1) * 0.75f, bx, by);
		line(ax, ay, bx, by, 2.f * S, kOrange, 0.35f);
	}
	// spotlights from the roof
	for (int s = 0; s < 3; s++) {
		float sx = CW * (0.2f + 0.3f * s) + std::sin((float)t * 0.4f + s * 2) * CW * 0.05f;
		for (int y = 0; y < (int)hz; y += 1) {
			float u = (float)y / hz, half = CW * (0.02f + 0.10f * u);
			for (int x = (int)(sx - half); x < (int)(sx + half); x++) {
				float e = 1 - std::fabs(x - sx) / half;
				blend(x, y, Col{ 190, 210, 255 }, 0.05f * e * e * (1 - u * 0.4f));
			}
		}
	}
	for (int x = 0; x < CW; x++) for (int k = 0; k < 3; k++) blend(x, (int)hz - k, kOrange, 0.22f - k * 0.07f);
}
void panel(float x, float y, float w, float h)
{
	rrect(x + 6 * S, y + 10 * S, w, h, 18 * S, kBlack, 0.35f);
	rrect_v(x, y, w, h, 16 * S, kPanelTop, 238 / 255.0f, kPanelBot, 246 / 255.0f);
	rrect_line(x, y, w, h, 16 * S, 1.5f * S, kHolo, 0.28f);
	rrect_h(x + 24 * S, y, w - 48 * S, 2 * S, 1 * S, kOrange, 0.0f, kGold, 0.9f);
}
bool padConnected(std::string *name = nullptr)
{
	for (int i = 0; i < GamepadDevice::GetGamepadCount(); i++) {
		auto g = GamepadDevice::GetGamepad(i);
		if (!g) continue;
		std::string n = g->name();
		if (g->unique_id().rfind("sdl_joystick_", 0) != 0)	// keyboards, mice, virtual gamepad
			continue;
		if (name) *name = n;
		return true;
	}
	return false;
}
void chip(float x, float y, const char *keyName, const char *label, float *adv)
{
	int px = (int)(24 * S); bool arrows = !strcmp(keyName, "<>");
	float kw = arrows ? 56 * S : text_w(F_BOLD, px, keyName, 0) + 18 * S;
	rrect(x, y, kw, 32 * S, 8 * S, kFrame, 1); rrect_line(x, y, kw, 32 * S, 8 * S, 1.2f * S, kHolo, 0.7f);
	if (arrows) { tri(x + 18 * S, y + 16 * S, 7 * S, -1, kHolo, 1); tri(x + kw - 18 * S, y + 16 * S, 7 * S, 1, kHolo, 1); }
	else text(F_BOLD, px, x + kw / 2, y + 3 * S, keyName, kHolo, 1, 1, 0);
	float lw = text(F_BODY, px, x + kw + 10 * S, y + 3 * S, label, kText, 0.9f, 0, 0);
	*adv = kw + 10 * S + lw + 30 * S;
}
void footer(bool launcher)
{
	float y = CH - 54 * S;
	rrect_v(0, y - 8 * S, (float)CW, 62 * S, 0, kBlack, 0.0f, kBlack, 0.55f);
	bool pad = padConnected(); float x = 40 * S, a;
	chip(x, y, pad ? "A" : T("Intro", "Enter"), T("Aceptar", "Accept"), &a); x += a;
	chip(x, y, pad ? "B" : "Esc", T("Volver", "Back"), &a); x += a;
	if (!launcher) { chip(x, y, pad ? "X / Y" : "Q / E", T("Pestaña", "Tab"), &a); x += a;
	                 chip(x, y, "<>", T("Cambiar", "Change"), &a); x += a; }
	text(F_BODY, (int)(22 * S), CW - 40 * S, y + 4 * S, T("Apóyame: buymeacoffee.com/pocket_lucho", "Support me: buymeacoffee.com/pocket_lucho"), kDim, 0.9f, 2, 0);
}
void drawSwitch(float x, float y, bool on)	// x = right edge
{
	float w = 74 * S, h = 34 * S; x -= w;
	if (on) rrect_h(x, y, w, h, h / 2, kOrange, 1, kGold, 1);
	else { rrect(x, y, w, h, h / 2, kFrame, 1); rrect_line(x, y, w, h, h / 2, 1.5f * S, kDim, 0.6f); }
	disc(on ? x + w - h / 2 : x + h / 2, y + h / 2, h / 2 - 4 * S, on ? Col{ 255, 250, 235 } : kDim, 1);
}
void drawSlider(float x, float y, int v, int vmax, bool selected, const char *suffix)
{
	float w = 300 * S, h = 12 * S; x -= w + 74 * S;
	rrect(x, y + 11 * S, w, h, h / 2, kFrame, 1);
	float f = (float)v / vmax;
	rrect_h(x, y + 11 * S, w * f, h, h / 2, kOrange, 1, kGold, 1);
	disc(x + w * f, y + 17 * S, 13 * S, selected ? kGold : kText, 1);
	char b[16]; snprintf(b, sizeof b, "%d%s", v, suffix);
	text(F_BOLD, (int)(30 * S), x + w + 74 * S, y - 2 * S, b, selected ? kGold : kText, 1, 2, 0);
}
std::string thousands(size_t n)
{
	std::string s = std::to_string(n);
	for (int i = (int)s.size() - 3; i > 0; i -= 3) s.insert(i, english() ? "," : ".");
	return s;
}
std::string version()
{
	static const char *m[12] = { "Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec" };
	const char *d = __DATE__;	// "Nov 28 2026"
	int mo = 1; for (int i = 0; i < 12; i++) if (!strncmp(d, m[i], 3)) mo = i + 1;
	char b[16]; snprintf(b, sizeof b, "%.4s.%02d.%02d", d + 7, mo, atoi(d + 4));
	return b;
}
void drawLauncher(double t)
{
	backdrop(t);
	float x = 80 * S;
	text(F_BOLD, (int)(24 * S), x, 64 * S, T("SEGA NAOMI  ·  RECOMPILACIÓN ESTÁTICA", "SEGA NAOMI  ·  STATIC RECOMPILATION"), kHolo, 0.95f, 0, 3 * S);
	text_glow(F_TITLE, (int)(76 * S), x - 4 * S, 96 * S, "VIRTUA", kGold, kOrange, 0.12f, 0, 4 * S, (int)(8 * S));
	float nw = text_w(F_TITLE, (int)(76 * S), "NBA", 4 * S);
	text_glow(F_TITLE, (int)(76 * S), x - 4 * S, 176 * S, "NBA", kGold, kOrange, 0.12f, 0, 4 * S, (int)(8 * S));
	ball(x + nw + 58 * S, 176 * S + 42 * S, 36 * S, 1);
	rrect_h(x, 272 * S, 520 * S, 4 * S, 2 * S, kOrange, 1, kGold, 0.0f);
	const char *items[3] = { T("Iniciar partida", "Start game"), T("Ajustes", "Settings"), T("Salir", "Quit") };
	for (int i = 0; i < 3; i++) {
		float y = (318 + i * 74) * S;
		bool s = i == launchSel;
		if (s) {
			float pulse = 0.75f + 0.25f * std::sin((float)t * 4);
			rrect_h(x - 24 * S, y - 6 * S, 470 * S, 62 * S, 12 * S, kOrange, 0.32f * pulse, kOrange, 0.0f);
			selBox[0] = x - 18 * S; selBox[1] = y - 6 * S; selBox[2] = 440 * S; selBox[3] = 62 * S;
			rrect(x - 24 * S, y - 6 * S, 6 * S, 62 * S, 3 * S, kGold, 1);
			tri(x + 400 * S, y + 26 * S, 12 * S, 1, kGold, pulse);
		}
		text(F_BOLD, (int)(44 * S), x, y, items[i], s ? kGold : kText, s ? 1 : 0.85f, 0, 0);
	}
	// status card
	float pw = 440 * S, ph = 300 * S, px = CW - pw - 60 * S, py = 300 * S;
	if (CW < 1000 * S) { pw = 340 * S; px = CW - pw - 40 * S; }
	panel(px, py, pw, ph);
	text(F_TITLE, (int)(22 * S), px + 26 * S, py + 22 * S, T("ESTADO", "STATUS"), kHolo, 1, 0, 3 * S);
	int fs = (int)(26 * S); float ly = py + 66 * S;
	std::string pad;
	bool havePad = padConnected(&pad);
	const size_t blocks = aot_table_count();
	std::string rom = settings.content.path; size_t sl = rom.find_last_of("/\\"); if (sl != std::string::npos) rom = rom.substr(sl + 1);
	struct { const char *k; std::string v; bool ok; } L[5] = {
		{ "ROM", rom.empty() ? T("no encontrada", "not found") : rom, !rom.empty() },
		{ T("Código", "Code"), blocks ? thousands(blocks) + T(" bloques", " blocks") : T("sin compilar", "not built"), blocks > 0 },
		{ T("Gráficos", "Graphics"), std::string(apiName(apiOf(config::RendererType))) + (perPixel() ? T(" · por píxel", " · per pixel") : ""), true },
		{ T("Mando", "Gamepad"), havePad ? pad : T("no conectado", "not connected"), havePad },
		{ T("Versión", "Version"), version(), true },
	};
	for (int i = 0; i < 5; i++, ly += 44 * S) {
		disc(px + 34 * S, ly + 16 * S, 5 * S, L[i].ok ? kGold : kOrange, L[i].ok ? 1 : 0.6f);
		text(F_BODY, fs, px + 50 * S, ly, L[i].k, kDim, 1, 0, 0);
		text(F_BOLD, fs, px + pw - 24 * S, ly, fit(F_BOLD, fs, L[i].v, pw - 190 * S).c_str(), kText, 1, 2, 0);
	}
	text(F_BODY, (int)(22 * S), px + pw / 2, py + ph + 18 * S, T("Hecho por Pocket_lucho con Claude", "Made by Pocket_lucho with Claude"), kDim, 1, 1, 0);
	footer(true);
}
void drawPages(double t)
{
	bool pause = screen == VnbaMenuScreen::Pause;
	if (!pause) backdrop(t);
	float pw = CW - 120 * S; if (pw > 1080 * S) pw = 1080 * S;
	float ph = 600 * S, px = (CW - pw) / 2, py = 40 * S;
	panel(px, py, pw, ph);
	text_glow(F_TITLE, (int)(40 * S), px + 36 * S, py + 26 * S, pause ? T("PAUSA", "PAUSED") : T("AJUSTES", "SETTINGS"), kGold, kOrange, 0.10f, 0, 3 * S, (int)(5 * S));
	text(F_BOLD, (int)(22 * S), px + pw - 36 * S, py + 38 * S, "VIRTUA NBA", kHolo, 0.8f, 2, 3 * S);
	// tabs
	float tx = px + 36 * S, ty = py + 92 * S;
	for (int p = firstPage(); p < P_N; p++) {
		if (!pageShown(p)) continue;
		const char *nm = pageName(p); float w = text_w(F_BOLD, (int)(26 * S), nm, 2 * S) + 36 * S;
		if (p == page) { rrect_v(tx, ty, w, 44 * S, 10 * S, Col{ 40, 66, 110 }, 0.55f, kFrame, 0.55f); rrect_h(tx + 10 * S, ty + 41 * S, w - 20 * S, 3 * S, 1.5f * S, kOrange, 1, kGold, 1); }
		text(F_BOLD, (int)(26 * S), tx + 18 * S, ty + 8 * S, nm, p == page ? kGold : kDim, 1, 0, 2 * S);
		tx += w + 10 * S;
	}
	hline(px + 36 * S, px + pw - 36 * S, ty + 46 * S, kHolo, 0.25f);
	// rows
	Row r[12]; int n = rows(page, r); sel = std::clamp(sel, 0, n - 1);
	float rh = n > 7 ? 46 * S : 54 * S;
	float ry = ty + 62 * S, rx0 = px + 36 * S, rx1 = px + pw - 36 * S;
	int fsz = (int)((n > 7 ? 28 : 31) * S);
	for (int i = 0; i < n; i++, ry += rh) {
		bool s = i == sel && r[i].kind != K_INFO;
		if (s) { rrect_h(rx0, ry, rx1 - rx0, rh - 6 * S, 10 * S, kHolo, 0.16f, kHolo, 0.04f); rrect(rx0, ry + 8 * S, 5 * S, rh - 22 * S, 2.5f * S, kGold, 1);
		         selBox[0] = rx0 + 6 * S; selBox[1] = ry; selBox[2] = rx1 - rx0 - 6 * S; selBox[3] = rh - 6 * S; }
		Col lc = r[i].kind == K_INFO ? kDim : s ? kGold : kText;
		float vy = ry + (rh - 6 * S) / 2;	// vertical centre of the row
		std::string label = rowLabel(r[i]);
		text(F_BOLD, fsz, rx0 + 22 * S, vy - fsz * 0.56f, fit(F_BOLD, fsz, label, (rx1 - rx0) * 0.55f).c_str(), lc, 1, 0, 0);
		if (r[i].kind == K_CHOICE) {
			std::string v = rowValue(r[i]);
			float w = text(F_BOLD, (int)(fsz * 0.95f), rx1 - 52 * S, vy - fsz * 0.54f, v.c_str(), s ? kGold : kText, 1, 2, 0);
			tri(rx1 - 24 * S, vy, 10 * S, 1, s ? kOrange : kDim, 1);
			tri(rx1 - 76 * S - w, vy, 10 * S, -1, s ? kOrange : kDim, 1);
		}
		else if (r[i].kind == K_TOGGLE) drawSwitch(rx1 - 16 * S, vy - 17 * S, toggleOn(r[i]));
		else if (r[i].kind == K_SLIDER) drawSlider(rx1 - 16 * S, vy - 17 * S, config::AudioVolume, 100, s, "%");
		else if (r[i].kind == K_ACTION && s) tri(rx1 - 30 * S, vy, 10 * S, 1, kGold, 0.75f + 0.25f * std::sin((float)t * 4));
	}
	// help for the selected row
	hline(rx0, rx1, py + ph - 62 * S, kHolo, 0.18f);
	text(F_BODY, (int)(25 * S), rx0 + 4 * S, py + ph - 50 * S, fit(F_BODY, (int)(25 * S), rowHelp(r[sel]), rx1 - rx0).c_str(), kDim, 1, 0, 0);
	footer(false);
}

} // namespace

bool vnba_menu_launcher_enabled()
{
	return config::loadBool("vnba", "ShowLauncher", true);
}

void vnba_menu_test_tick()	// VNBA_MENU_AT=<frames>: open the pause menu once (test automation)
{
	static int frames;
	if (gui_state != GuiState::Closed) return;	// count game frames only
	static const int at = getenv("VNBA_MENU_AT") ? atoi(getenv("VNBA_MENU_AT")) : -1;
	if (at > 0 && ++frames == at)
		gui_open_settings();
}

void vnba_menu_reset()
{
	page = -1;
	subSettings = false;
}

void vnba_menu_frame(VnbaMenuScreen scr)
{
	fonts_init();
	if (scr != screen || page < 0) {
		screen = scr;
		page = firstPage(); sel = 0; launchSel = 0;
		if (scr == VnbaMenuScreen::Launcher) subSettings = false;
	}
	if (page < firstPage()) page = firstPage();
	key(readKey());
	// test automation: VNBA_MENU_KEYS = digits (0 up 1 down 2 left 3 right 4 ok 5 back 6 prev 7 next), one every 20 frames
	if (const char *k = getenv("VNBA_MENU_KEYS")) {
		static size_t pos; static int wait = 40;
		if (pos < strlen(k) && --wait <= 0) { wait = 20; key(k[pos++] - '0'); }
	}

	// canvas: window aspect, at most 1080 lines (the GPU scales it to the window)
	const ImVec2 ds = ImGui::GetIO().DisplaySize;
	if (ds.x < 16 || ds.y < 16) return;
	CH = (int)std::min(ds.y, 1080.f); CW = (int)(ds.x * CH / ds.y);
	S = CH / 720.0f;
	const double now = ImGui::GetTime();
	if (gui_state == GuiState::Closed || gui_state == GuiState::Loading || gui_state == GuiState::Settings)
		return;	// an action closed the menu this frame

	ImDrawList *dl = ImGui::GetBackgroundDrawList();
	if (screen == VnbaMenuScreen::Pause)	// the game stays visible, darkened, with a blue tint towards the bottom
		dl->AddRectFilledMultiColor(ImVec2(0, 0), ds, IM_COL32(0, 0, 0, 158), IM_COL32(0, 0, 0, 158), IM_COL32(3, 6, 15, 204), IM_COL32(3, 6, 15, 204));

	// The canvas is drawn on the CPU only when something shown changes (a full redraw takes
	// 10-40 ms); the selection pulse is animated on the GPU.
	std::string sig = std::to_string(CW) + "x" + std::to_string(CH) + "|" + std::to_string((int)screen) + "|" + std::to_string(page)
			+ "|" + std::to_string(sel) + "|" + std::to_string(launchSel) + "|" + std::to_string(subSettings) + "|" + (english() ? "en" : "es")
			+ "|" + std::to_string(padConnected()) + "|" + (now < toastUntil ? toastMsg : "");
	if (screen == VnbaMenuScreen::Launcher && !subSettings)
		sig += std::to_string(aot_table_count()) + apiName(apiOf(config::RendererType)) + std::to_string(perPixel());
	else {
		Row rr[12]; int n = rows(page, rr);
		for (int i = 0; i < n; i++) sig += "|" + rowValue(rr[i]) + (toggleOn(rr[i]) ? "1" : "0") + std::to_string((int)config::AudioVolume);
	}
	static std::string lastSig;
	static ImTextureID tex {};
	static ImGuiDriver *texDriver;
	if (texDriver != imguiDriver.get()) { texDriver = imguiDriver.get(); tex = ImTextureID(); }	// graphics API changed
	const auto t0 = std::chrono::steady_clock::now();
	if (sig != lastSig || tex == ImTextureID())
	{
		lastSig = sig;
		canvas.assign((size_t)CW * CH, 0);
		C = canvas.data();
		if (screen == VnbaMenuScreen::Launcher && !subSettings) drawLauncher(0);
		else drawPages(0);
	if (!toastMsg.empty() && now < toastUntil) {
		int fs = (int)(28 * S); float w = text_w(F_BOLD, fs, toastMsg.c_str(), 0) + 48 * S;
		rrect((CW - w) / 2, CH - 130 * S, w, 50 * S, 12 * S, kFrame, 0.95f);
		rrect_line((CW - w) / 2, CH - 130 * S, w, 50 * S, 12 * S, 1.5f * S, kOrange, 0.9f);
		text(F_BOLD, fs, CW / 2.f, CH - 122 * S, toastMsg.c_str(), kGold, 1, 1, 0);
	}
	// premultiplied alpha -> straight alpha for ImGui's blending
	for (u32& p : canvas) {
		u32 a = p >> 24;
		if (a == 0 || a == 255) continue;
		u32 r = std::min(255u, (p & 255) * 255 / a), g = std::min(255u, ((p >> 8) & 255) * 255 / a), b = std::min(255u, ((p >> 16) & 255) * 255 / a);
		p = r | g << 8 | b << 16 | a << 24;
	}
	if (getenv("VNBA_MENU_PROF")) {
		static int n; static double acc;
		acc += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
		if (++n == 120) { fprintf(stderr, "vnba menu: %.2f ms/frame (%dx%d)\n", acc / n, CW, CH); n = 0; acc = 0; }
	}
	imguiDriver->deleteTexture("vnba_menu");
	tex = imguiDriver->updateTexture("vnba_menu", (const u8 *)canvas.data(), CW, CH, false);
	}
	if (tex == ImTextureID())
		return;
	dl->AddImage(tex, ImVec2(0, 0), ds);
	// pulse of the selected item
	const float k = ds.y / CH, pulse = 0.5f + 0.5f * std::sin((float)now * 4);
	dl->AddRectFilled(ImVec2(selBox[0] * k, selBox[1] * k), ImVec2((selBox[0] + selBox[2]) * k, (selBox[1] + selBox[3]) * k),
			IM_COL32(255, 160, 60, (int)(28 * pulse)), 10 * S * k);
}
