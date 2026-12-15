// SDK-free Studio layout and interaction rules keep drawing and hit-testing in agreement.
#pragma once
#include <string>
#include "GlassStudioHelp.h"
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#pragma comment(lib, "gdi32.lib")
#endif

namespace studio {
constexpr int kWidth = 380, kHeight = 344;
constexpr int kPreviewWidth = 120, kPreviewHeight = 64;
constexpr int kSliderIds[] = { P_FROST, P_LENS, P_EDGE, P_SHINE };
constexpr int kVisibleLooks = 4;
constexpr int kLookOrder[] = { 1, 2, 11, 4, 5, 0, 3, 6, 7, 8, 9, 10 };
static_assert(sizeof kLookOrder / sizeof *kLookOrder == kLookCount);
constexpr int kLastPage = (kLookCount - 1) / kVisibleLooks;

struct Box {
	float x, y, w, h;
	bool contains(float px, float py) const { return px >= x && py >= y && px < x + w && py < y + h; }
};
enum Target { None, LookCard, Page, Control, Help, More, Shortcut, Suggestion, LayerCount, Link };
struct Hit {
	Target type = None;
	int index = -1;
	bool operator==(const Hit& b) const { return type == b.type && index == b.index; }
};
enum Signal { Letters, Layers, Overrides, Motion, Projection, kSignalCount };
constexpr const char* kSignalNames[] = { "Letters", "Layers", "Overrides", "Motion", "3D" };

struct Context {
	bool text = false, motion = false, projection = false;
	unsigned slots = 0;
	bool slotsKnown = false;
	int suggestion = 1;
	bool sampled = false;
	bool has(Signal s) const
	{
		switch (s) {
		case Letters: return text;
		case Layers: case Overrides: return (slots & ~1u) != 0;
		case Motion: return motion;
		case Projection: return projection;
		default: return false;
		}
	}
	bool operator==(const Context& other) const
	{
		return text == other.text && motion == other.motion && projection == other.projection
			&& slots == other.slots && slotsKnown == other.slotsKnown && suggestion == other.suggestion && sampled == other.sampled;
	}
};

inline float Clamp(float v, float lo, float hi) { return std::max(lo, std::min(hi, v)); }
inline float PanelWidth(float width) { return Clamp(width, 240, 800); }
inline Box Hero() { return { 16, 14, kPreviewWidth, kPreviewHeight }; }
inline Box HelpBox(float w) { return w < 320 ? Box{ w - 40, 13, 24, 23 } : Box{ w - 79, 13, 63, 23 }; }
inline Box SuggestionBox(float w) { return { 148, 53, w - 164, 24 }; }
inline Box StatusBox(float w) { return { 0, 292, w, 28 }; }
inline Box MoreBox(float w) { return { w - 56, 256, 40, 26 }; }
inline Box Arrow(int side, float w) { return { side < 0 ? 14.f : w - 32, 89, 18, 52 }; }
inline int PageAt(int page, int delta) { return std::clamp(page + delta, 0, kLastPage); }
inline Box PageDot(int page, float w) { return { w / 2 - (kLastPage + 1) * 8 + page * 16, 141, 16, 17 }; }
inline Box CountBox(int side) { return side < 0 ? Box{ 88, 256, 67, 26 } : Box{ 16, 256, 68, 26 }; }
inline Box LinkBox(int index) { return index == 0 ? Box{ 86, 320, 43, 24 } : Box{ 139, 320, 59, 24 }; }
inline Box LookBox(int i, float w)
{
	const float cell = std::floor((w - 68) / kVisibleLooks);
	return { 34 + i * cell, 89, cell - 5, 52 };
}
inline Box Thumbnail(const Box& card) { return { card.x + 2, card.y + 2, card.w - 4, 31 }; }
inline Box RowBox(int i, float w) { return { 16, 158 + i * 21.f, w - 32, 20 }; }
inline Box Track(const Box& row) { return { row.x + 79, row.y + 8, row.w - 130, 4 }; }
inline Box ShortcutBox(Signal signal, float w, const Context& context)
{
	int count = 0, before = 0;
	for (int i = 0; i < kSignalCount; i++) if (context.has(Signal(i))) {
		count++;
		if (i < signal) before++;
	}
	const float cell = std::floor((w - 32) / std::max(1, count));
	return { 16 + before * cell, 241, cell - 4, 15 };
}
inline float Fraction(const Row& r, float v) { return Clamp((v - r.min) / (r.max - r.min), 0, 1); }
inline float SliderValue(const Row& r, float current, const Box& track, float x, float y, float dx, bool first, bool fine, bool reset)
{
	if (reset) return r.dflt;
	if (first && !fine && Box{ track.x - 6, track.y - 8, track.w + 12, track.h + 16 }.contains(x, y))
		return r.min + Clamp((x - track.x) / track.w, 0, 1) * (r.max - r.min);
	return Clamp(current + dx / track.w * (r.max - r.min) * (fine ? 0.1f : 1.f), r.min, r.max);
}
inline Hit HitTest(float x, float y, float w, int page, const Context& context, int layers = 0)
{
	if (HelpBox(w).contains(x, y)) return { Help };
	if (SuggestionBox(w).contains(x, y)) return { Suggestion, context.suggestion };
	for (int dir : { -1, 1 })
		if (PageAt(page, dir) != page && Arrow(dir, w).contains(x, y)) return { Page, PageAt(page, dir) };
	for (int i = 0; i <= kLastPage; i++) if (PageDot(i, w).contains(x, y)) return { Page, i };
	for (int i = 0; i < kVisibleLooks && page * kVisibleLooks + i < kLookCount; i++)
		if (LookBox(i, w).contains(x, y)) return { LookCard, kLookOrder[page * kVisibleLooks + i] };
	for (int i = 0; i < 4; i++) if (RowBox(i, w).contains(x, y)) return { Control, i };
	for (int i = 0; i < kSignalCount; i++)
		if (context.has(Signal(i)) && ShortcutBox(Signal(i), w, context).contains(x, y)) return { Shortcut, i };
	if (MoreBox(w).contains(x, y)) return { More };
	if (layers > 0 && layers < kSlots && CountBox(1).contains(x, y)) return { LayerCount, 1 };
	if (layers > 1 && CountBox(-1).contains(x, y)) return { LayerCount, -1 };
	for (int i = 0; i < 2; i++) if (LinkBox(i).contains(x, y)) return { Link, i };
	return {};
}

// Samples at most 16 existing pixels, ignoring fully transparent pixels.
template<class P> inline int SuggestLook(const World& backdrop)
{
	if (!backdrop.data || backdrop.w <= 0 || backdrop.h <= 0) return -1;
	float sums[3] = {}, weight = 0;
	for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) {
		const auto* px = PixelAt<P>(backdrop, backdrop.ox + (2 * i + 1) * backdrop.w / 8,
			backdrop.oy + (2 * j + 1) * backdrop.h / 8);
		const float a = Clamp(float(px[P::A]) / P::Max, 0, 1);
		if (!(a > 0) || !std::isfinite(float(px[P::R]) + float(px[P::G]) + float(px[P::B]))) continue;
		sums[0] += a * Clamp(float(px[P::R]) / P::Max, 0, 1);
		sums[1] += a * Clamp(float(px[P::G]) / P::Max, 0, 1);
		sums[2] += a * Clamp(float(px[P::B]) / P::Max, 0, 1);
		weight += a;
	}
	if (!(weight > 0)) return -1;
	const float luma = (0.2126f * sums[0] + 0.7152f * sums[1] + 0.0722f * sums[2]) / weight;
	if (luma > 0.72f) return 5; // Smoked offsets a bright backdrop.
	if (luma < 0.24f) return 2; // Frosted lifts a dark backdrop.
	return sums[2] - sums[0] > 0.15f * weight ? 4 : 1; // Ice on cool colours, Clear otherwise.
}

inline bool MatchesLook(int n, const float* core)
{
	float expected[kCoreCount];
	std::copy(core, core + kCoreCount, expected);
	ApplyLook(n, expected);
	for (int i = 0; i < kCoreCount; i++) if (std::fabs(expected[i] - core[i]) > 0.5f / 255.f) return false;
	return true;
}

inline void Scene(int w, int h, std::vector<unsigned char>& rgba)
{
	rgba.resize(size_t(w) * h * 4);
	for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
		const size_t at = size_t(y) * w + x;
		float u = float(x) / w, v = float(y) / h;
		const float mint = std::exp(-7 * ((u - 0.14f) * (u - 0.14f) + (v - 0.3f) * (v - 0.3f)));
		const float violet = std::exp(-9 * ((u - 0.85f) * (u - 0.85f) + (v - 0.65f) * (v - 0.65f)));
		const float gold = std::exp(-18 * ((u - 0.67f) * (u - 0.67f) + (v - 0.08f) * (v - 0.08f)));
		// A single soft ribbon gives refraction an edge to bend without a checkerboard.
		const float ribbonAt = v - 0.7f + 0.3f * u;
		const float ribbon = std::exp(-180 * ribbonAt * ribbonAt);
		const float rgb[] = { 14 + (30 * mint + 118 * violet + 166 * gold + 48 * ribbon),
			20 + (140 * mint + 35 * violet + 106 * gold + 55 * ribbon),
			24 + (136 * mint + 160 * violet + 38 * gold + 50 * ribbon) };
		for (int c = 0; c < 3; c++) rgba[at * 4 + c] = (unsigned char)Clamp(rgb[c], 0, 255);
		rgba[at * 4 + 3] = 255;
	}
}
inline float RoundMask(float x, float y, float w, float h, float radius)
{
	const float dx = std::fabs(x - w / 2) - (w / 2 - radius), dy = std::fabs(y - h / 2) - (h / 2 - radius);
	return Clamp(radius - std::sqrt(std::max(0.f, dx) * std::max(0.f, dx) + std::max(0.f, dy) * std::max(0.f, dy)) - std::min(0.f, std::max(dx, dy)) + 0.5f, 0, 1);
}
inline bool LetterMasks(int w, int h, std::vector<unsigned char>& masks)
{
#ifdef _WIN32
	HDC dc = CreateCompatibleDC(nullptr);
	if (!dc) return false;
	BITMAPINFO info = {};
	info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	info.bmiHeader.biWidth = w; info.bmiHeader.biHeight = -h;
	info.bmiHeader.biPlanes = 1; info.bmiHeader.biBitCount = 32; info.bmiHeader.biCompression = BI_RGB;
	void* bits = nullptr;
	HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
	HFONT font = CreateFontW(-int(h * 0.86f), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
		OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Segoe UI");
	if (!bitmap || !font) { if (bitmap) DeleteObject(bitmap); if (font) DeleteObject(font); DeleteDC(dc); return false; }
	HGDIOBJ oldBitmap = SelectObject(dc, bitmap), oldFont = SelectObject(dc, font);
	SetTextColor(dc, RGB(255, 255, 255)); SetBkColor(dc, RGB(0, 0, 0));
	SIZE sizes[2] = {};
	GetTextExtentPoint32W(dc, L"A", 1, &sizes[0]); GetTextExtentPoint32W(dc, L"a", 1, &sizes[1]);
	const int gap = std::max(4, h / 20), left = (w - sizes[0].cx - sizes[1].cx - gap) / 2;
	masks.assign(size_t(w) * h * 2, 0);
	bool ok = true;
	for (int i = 0; i < 2; i++) {
		std::memset(bits, 0, size_t(w) * h * 4);
		ok = TextOutW(dc, left + (i ? sizes[0].cx + gap : 0), (h - sizes[i].cy) / 2, i ? L"a" : L"A", 1) && ok;
		GdiFlush();
		for (size_t at = 0; at < size_t(w) * h; at++) masks[size_t(i) * w * h + at] = ((unsigned char*)bits)[at * 4];
	}
	SelectObject(dc, oldFont); SelectObject(dc, oldBitmap);
	DeleteObject(font); DeleteObject(bitmap); DeleteDC(dc);
	return ok;
#else
	return false;
#endif
}
// An opaque test scene makes engine RGBA safe to upload as a Drawbot BGRA image.
inline int Preview(const float* core, int w, int h, const float* bx, const float* by, std::vector<unsigned char>& bgra,
	const std::vector<unsigned char>* letters = nullptr, bool liquidLetters = false, bool thumbnail = false, int lookIndex = -1)
{
	std::vector<unsigned char> scene, masks(size_t(w) * h * 2), out(size_t(w) * h * 4);
	Scene(w, h, scene);
	for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
		const size_t at = size_t(y) * w + x;
		for (int i = 0; i < 2; i++) {
			float dx = x + 0.5f - bx[i] * w, dy = y + 0.5f - by[i] * h;
			masks[size_t(i) * w * h + at] = (unsigned char)(Clamp(h * 0.27f - std::sqrt(dx * dx + dy * dy) + 0.5f, 0, 1) * 255);
		}
		if (thumbnail) {
			// One fine ribbon makes clear and frosted glass visibly different on the same calm scene.
			const float ribbon = Clamp(1.5f - std::fabs(y - h * 0.56f + (x - w * 0.5f) * 0.1f), 0, 1);
			for (int c = 0; c < 3; c++) scene[at * 4 + c] = (unsigned char)(scene[at * 4 + c] * (1 - ribbon * 0.65f) + 224 * ribbon * 0.65f);
			float mask = RoundMask(x + 0.5f - w * 0.14f, y + 0.5f - h * 0.16f, w * 0.72f, h * 0.68f, h * (lookIndex == 2 ? 0.3f : 0.18f));
			if (lookIndex == 6) mask = Clamp((1 - std::fabs(x - w * 0.5f) / (w * 0.32f) - std::fabs(y - h * 0.5f) / (h * 0.4f)) * h * 0.4f + 0.5f, 0, 1);
			if (lookIndex == 7) mask = Clamp(h * 0.36f - std::hypot(x - w * 0.5f, y - h * 0.5f) + 0.5f, 0, 1);
			if (lookIndex != 0) masks[at] = (unsigned char)(255 * mask);
		}
	}
	float p[kCoreCount];
	std::copy(core, core + kCoreCount, p);
	for (int k : kLengths) p[k] *= h / 240.f;
	if (letters && !liquidLetters) p[20] = 0;
	if (thumbnail) { p[3] = h * 0.12f; p[22] = std::max(0.7f, p[22]); }
	int err = lg_render(p, scene.data(), letters ? letters->data() : masks.data(), thumbnail && lookIndex != 0 ? 1 : 2, w, h, out.data(), nullptr);
	if (err) return err;
	bgra.resize(out.size());
	for (size_t at = 0; at < out.size(); at += 4) {
		for (int c = 0; c < 3; c++) bgra[at + 2 - c] = (unsigned char)((out[at + c] * out[at + 3] + scene[at + c] * (255 - out[at + 3]) + 127) / 255);
		bgra[at + 3] = 255;
	}
	return 0;
}

struct CachedPreview {
	std::vector<unsigned char> pixels;

	bool Ensure(const float* core, bool text, bool liquid)
	{
		liquid = text && liquid;
		if (!pixels.empty() && text == savedText && liquid == savedLiquid &&
			!std::memcmp(core, savedCore, sizeof savedCore)) return true;
		if (text && letters.empty() && !LetterMasks(kPreviewWidth, kPreviewHeight, letters)) return false;
		const float bx[] = { 0.40f, 0.60f }, by[] = { 0.5f, 0.5f };
		if (Preview(core, kPreviewWidth, kPreviewHeight, bx, by, pixels, text ? &letters : nullptr, liquid)) return false;
		std::copy_n(core, kCoreCount, savedCore);
		savedText = text;
		savedLiquid = liquid;
		return true;
	}

private:
	std::vector<unsigned char> letters;
	float savedCore[kCoreCount] = {};
	bool savedText = false, savedLiquid = false;
};

}
