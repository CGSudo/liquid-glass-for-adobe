// Liquid Glass as an Illustrator Live Effect (Effect > Stylize > Liquid Glass...).
//
// Lives in the Appearance panel. The document notifier catches moves that reuse Illustrator's cached result.
// Go: rasterize the art *below* the shape (the backdrop) and the shape itself (the mask),
// run the Rust engine in-process, return [shadow raster, glass raster] in place of the shape.
#include "GlassLogHost.h"
#include "LiquidGlass.h"
#include "GlassRender.h"
#include <vector>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <algorithm>
#include <string>

using glass_log::Level;

constexpr int kEffectMajor = 1, kEffectMinor = 0;

const float kDefaults[kParamCount] = { -45, 0.75f, 60, 16, 20, 4, 40, 0.02f, 1.15f, 1, 1, 1, 0, 0, 24, 8, 0, 1.5f, 0, 40, 24, 0, 0.9f, 1.5f, 1, 0, 12, 1, 1, 1,
	0, 0, 1, 0.2f, 0, -45, 1, 1, 1, 1, 1, 1,
	0.85f, 0.35f, 24, 0.4f, 0, 0,
	0, 10, 1, 1, 1, 1, 1, 1, 0, 0, 24, 0, 0, 135 };
// Lengths: stored in pt, converted to px at render.
static const int kLengths[] = { 3, 5, 14, 15, 17, 19, 20, 22, 26, 31, 44, 49, 58, 60 };

static AIDictKey ParamKey(int i)
{
	char k[8];
	snprintf(k, sizeof k, "lg%d", i);
	return sAIDictionary->Key(k);
}

static void ReadParams(ConstAIDictionaryRef d, float* p)
{
	for (int i = 0; i < kParamCount; i++) {
		AIReal v = kDefaults[i];
		if (d && sAIDictionary->IsKnown(d, ParamKey(i))) sAIDictionary->GetRealEntry(d, ParamKey(i), &v);
		p[i] = (float)v;
	}
}

static void WriteParams(AIDictionaryRef d, const float* p)
{
	for (int i = 0; i < kParamCount; i++) sAIDictionary->SetRealEntry(d, ParamKey(i), p[i]);
}

static AIDictKey MergeKey() { return sAIDictionary->Key("com.cgsudo.liquidglass.mergeEnabled"); }
static AIDictKey OverrideKey() { return sAIDictionary->Key("com.cgsudo.liquidglass.override"); }

static std::optional<bool> ReadMerge(ConstAIDictionaryRef d)
{
	ai::int32 v = 0;
	if (d && sAIDictionary->IsKnown(d, MergeKey()) && !sAIDictionary->GetIntegerEntry(d, MergeKey(), &v))
		return v != 0;
	return {};
}

static void WriteMerge(AIDictionaryRef d, std::optional<bool> enabled)
{
	if (enabled) sAIDictionary->SetIntegerEntry(d, MergeKey(), *enabled);
	else if (sAIDictionary->IsKnown(d, MergeKey())) sAIDictionary->DeleteEntry(d, MergeKey());
}

static std::optional<ShapeOverride> ReadOverride(AIArtHandle art)
{
	AIDictionaryRef dict = nullptr, record = nullptr;
	if (!sAIArt->HasDictionary(art) || sAIArt->GetDictionary(art, &dict)) return {};
	if (sAIDictionary->IsKnown(dict, OverrideKey())) sAIDictionary->GetDictEntry(dict, OverrideKey(), &record);
	sAIDictionary->Release(dict);
	if (!record) return {};
	ShapeOverride shape;
	ai::int32 version = 0, enabled = 0;
	bool valid = !sAIDictionary->GetIntegerEntry(record, sAIDictionary->Key("version"), &version) && version == 1 &&
		!sAIDictionary->GetIntegerEntry(record, sAIDictionary->Key("enabled"), &enabled) && (enabled == 0 || enabled == 1);
	shape.enabled = enabled != 0;
	for (size_t i = 0; valid && i < shape.optics.size(); ++i) {
		AIReal v = 0;
		valid = !sAIDictionary->GetRealEntry(record, ParamKey(kOverrideParams[i]), &v) && v >= 0 && v <= kOverrideLimits[i];
		shape.optics[i] = float(v);
	}
	sAIDictionary->Release(record);
	return valid ? std::optional<ShapeOverride>{ shape } : std::nullopt;
}

static AIErr WriteOverride(AIArtHandle art, const ShapeOverride& shape)
{
	AIDictionaryRef record = nullptr, dict = nullptr;
	AIErr e = sAIDictionary->CreateDictionary(&record);
	if (e) return e;
	e = sAIDictionary->SetIntegerEntry(record, sAIDictionary->Key("version"), 1);
	if (!e) e = sAIDictionary->SetIntegerEntry(record, sAIDictionary->Key("enabled"), shape.enabled);
	for (size_t i = 0; !e && i < shape.optics.size(); ++i)
		e = sAIDictionary->SetRealEntry(record, ParamKey(kOverrideParams[i]), shape.optics[i]);
	if (!e) e = sAIArt->GetDictionary(art, &dict);
	if (!e) e = sAIDictionary->SetDictEntry(dict, OverrideKey(), record);
	if (dict) sAIDictionary->Release(dict);
	sAIDictionary->Release(record);
	return e;
}

static short ArtType(AIArtHandle a)
{
	short t = kUnknownArt;
	if (a) sAIArt->GetArtType(a, &t);
	return t;
}

static bool IsOrdinaryGroup(AIArtHandle art)
{
	AIBoolean clipped = false;
	return ArtType(art) == kGroupArt && !sAIGroup->GetGroupClipped(art, &clipped) && !clipped &&
		sAIBlendStyle->GetOpacity(art) == 1 && sAIBlendStyle->GetBlendingMode(art) == kAINormalBlendingMode &&
		sAIBlendStyle->GetKnockout(art) != kAIKnockoutOn &&
		sAIBlendStyle->GetInheritedKnockout(art) != kAIKnockoutOn;
}

static bool CanOverride(AIArtHandle art)
{
	const short type = ArtType(art);
	ai::int32 attr = 0;
	return (type == kPathArt || type == kCompoundPathArt || type == kTextFrameArt || IsOrdinaryGroup(art)) &&
		!sAIArt->GetArtUserAttr(art, kArtHidden | kArtIsClipMask, &attr) && !attr;
}

static AIErr Children(AIArtHandle group, std::vector<AIArtHandle>& parts)
{
	AIArtHandle child = nullptr;
	AIErr e = sAIArt->GetArtFirstChild(group, &child);
	while (!e && child) {
		parts.push_back(child);
		e = sAIArt->GetArtSibling(child, &child);
	}
	return e;
}

static bool SameSourceGeometry(AIArtHandle source, AIArtHandle working)
{
	const short type = ArtType(source);
	if (type != ArtType(working)) return false;
	AIRealRect a{}, b{};
	if (sAIArt->GetArtBounds(source, &a) || sAIArt->GetArtBounds(working, &b) ||
		a.left != b.left || a.top != b.top || a.right != b.right || a.bottom != b.bottom) return false;
	return type == kPathArt || type == kCompoundPathArt ? sAIArt->ArtsHaveEqualPaths(source, working) :
		sAIArt->ObjectsAreEquivalent(source, working);
}

static std::vector<ShapeOverride> MatchOverrides(AIArtHandle source, AIArtHandle working, const std::vector<AIArtHandle>& parts)
{
	std::vector<ShapeOverride> result(parts.size());
	std::vector<AIArtHandle> children;
	if (!IsOrdinaryGroup(source) || !IsOrdinaryGroup(working) || Children(source, children)) return result;
	std::vector<ShapeOverride> saved;
	for (AIArtHandle child : children)
		saved.push_back(CanOverride(child) ? ReadOverride(child).value_or(ShapeOverride{}) : ShapeOverride{});
	if (std::none_of(saved.begin(), saved.end(), [](const ShapeOverride& s) { return s.enabled; })) return result;
	std::vector<ShapeOverride> copied;
	for (AIArtHandle part : parts)
		copied.push_back(CanOverride(part) ? ReadOverride(part).value_or(ShapeOverride{}) : ShapeOverride{});
	for (size_t i = 0; i < parts.size(); ++i) {
		if (!CanOverride(parts[i])) continue;
		auto exact = std::find(children.begin(), children.end(), parts[i]);
		if (exact != children.end()) {
			result[i] = saved[exact - children.begin()];
		} else if (parts.size() == children.size() && copied[i].enabled && std::count(saved.begin(), saved.end(), copied[i]) == 1 &&
			std::count(copied.begin(), copied.end(), copied[i]) == 1) {
			result[i] = copied[i];
		} else {
			// Appearance expansion can strip dictionaries. Only use a unique, two-way geometry match.
			auto matches = [&](AIArtHandle child) { return SameSourceGeometry(child, parts[i]); };
			auto first = std::find_if(children.begin(), children.end(), matches);
			if (first == children.end() || !saved[first - children.begin()].enabled ||
				std::find_if(first + 1, children.end(), matches) != children.end()) continue;
			if (std::count_if(parts.begin(), parts.end(), [&](AIArtHandle part) { return SameSourceGeometry(*first, part); }) == 1)
				result[i] = saved[first - children.begin()];
		}
	}
	return result;
}

struct Image {
	int w = 0, h = 0, ch = 0;
	std::vector<unsigned char> px;
	AIRealMatrix m{};
};

// Rasterizes `set` over `r` at `ppi` into `img` (raw channel order: ARGB or RGB). The temporary raster is discarded.
static AIErr Rasterize(AIArtSet set, AIRasterizeType type, AIReal ppi, AIRealRect r, AIArtHandle into, Image& img,
	AIRealRect* artBounds = nullptr)
{
	AIRasterizeSettings s;
	s.type = type;
	s.resolution = ppi;
	s.antialiasing = 2;
	AIArtHandle ras = nullptr;
	AIErr e = sAIRasterize->Rasterize(set, &s, &r, kPlaceInsideOnTop, into, &ras, nullptr);
	if (e) return e;
	AIRasterRecord rec;
	e = sAIRaster->GetRasterInfo(ras, &rec);
	if (!e) e = sAIRaster->GetRasterMatrix(ras, &img.m);
	if (!e && artBounds) e = sAIArt->GetArtBounds(ras, artBounds);
	if (!e) {
		img.w = rec.bounds.right - rec.bounds.left;
		img.h = rec.bounds.bottom - rec.bounds.top;
		img.ch = rec.bitsPerPixel / 8;
		img.px.assign(size_t(img.w) * img.h * img.ch, 0);
		AISlice sl;
		sl.Init();
		sl.right = img.w;
		sl.bottom = img.h;
		sl.back = img.ch;
		AITile t;
		memset(&t, 0, sizeof t);
		t.data = img.px.data();
		t.bounds = sl;
		t.rowBytes = img.w * img.ch;
		t.colBytes = img.ch;
		for (int i = 0; i < img.ch; i++) t.channelInterleave[i] = (ai::int16)i;
		e = sAIRaster->GetRasterTile(ras, &sl, &t, &sl);
	}
	sAIArt->DisposeArt(ras);
	return e;
}

// New RGBA raster (straight alpha) on top inside `group`, placed with matrix `m`. Skipped when fully transparent.
static AIErr AddRaster(AIArtHandle group, const std::vector<unsigned char>& rgba, int w, int h, AIRealMatrix m,
	const AIRealRect& full)
{
	const PixelBounds crop = AlphaBounds(rgba.data(), w, h);
	if (crop.Empty()) return kNoErr;
	const int width = crop.right - crop.left, height = crop.bottom - crop.top;
	AIArtHandle ras = nullptr;
	AIErr e = sAIArt->NewArt(kRasterArt, kPlaceInsideOnTop, group, &ras);
	if (e) return e;
	AIRasterRecord rec;
	rec.colorSpace = kAlphaRGBColorSpace;
	rec.bitsPerPixel = 32;
	rec.bounds.left = rec.bounds.top = 0;
	rec.bounds.right = width;
	rec.bounds.bottom = height;
	rec.byteWidth = width * 4;
	e = sAIRaster->SetRasterInfo(ras, &rec);
	if (!e) e = sAIRaster->SetRasterMatrix(ras, &m);
	if (e) return e;
	std::vector<unsigned char> argb(size_t(width) * height * 4);
	for (int y = 0; y < height; ++y) {
		const unsigned char* src = rgba.data() + (size_t(y + crop.top) * w + crop.left) * 4;
		unsigned char* dst = argb.data() + size_t(y) * width * 4;
		for (int x = 0; x < width; ++x, src += 4, dst += 4) {
			dst[0] = src[3];
			dst[1] = src[0];
			dst[2] = src[1];
			dst[3] = src[2];
		}
	}
	AISlice sl;
	sl.Init();
	sl.right = width;
	sl.bottom = height;
	sl.back = 4;
	AITile t;
	memset(&t, 0, sizeof t);
	t.data = argb.data();
	t.bounds = sl;
	t.rowBytes = width * 4;
	t.colBytes = 4;
	for (int i = 0; i < 4; i++) t.channelInterleave[i] = (ai::int16)i;
	e = sAIRaster->SetRasterTile(ras, &sl, &t, &sl);
	AIRealRect placed{};
	if (!e) e = sAIArt->GetArtBounds(ras, &placed);
	if (e) return e;
	m = PlaceRasterCrop(m, full, w, h, crop, placed);
	return sAIRaster->SetRasterMatrix(ras, &m);
}

static bool IsHidden(AIArtHandle a)
{
	ai::int32 attr = 0;
	sAIArt->GetArtUserAttr(a, kArtHidden, &attr);
	return attr != 0;
}

static void Stamp(AIArtHandle a, Below& sig)
{
	size_t t = 0;
	if (!sAIArt->GetArtTimeStamp(a, kAITimeStampOfArt, &t)) sig.stamp = std::max(sig.stamp, t);
	if (!sAIArt->GetArtTimeStamp(a, kAITimeStampOfDescendents, &t)) sig.stamp = std::max(sig.stamp, t);
	sig.count++;
}

// Everything painted below `src`: later siblings at each level up the tree, then the visible layers underneath.
// `set` (optional) gets the visible art; `sig` covers hidden art too, so hiding something below also re-runs the glass.
static void AddArtBelow(AIArtHandle src, AIArtSet set, Below& sig)
{
	for (AIArtHandle a = src; a;) {
		AIArtHandle s = nullptr;
		for (sAIArt->GetArtSibling(a, &s); s; sAIArt->GetArtSibling(s, &s)) {
			Stamp(s, sig);
			if (set && !IsHidden(s)) sAIArtSet->AddArtToArtSet(set, s);
		}
		AIArtHandle parent = nullptr;
		if (sAIArt->GetArtParent(a, &parent) || !parent) break;
		a = parent;
	}
	AILayerHandle layer = nullptr, up = nullptr;
	if (sAIArt->GetLayerOfArt(src, &layer) || !layer) return;
	while (!sAILayer->GetLayerParent(layer, &up) && up) layer = up;
	for (AILayerHandle l = layer; !sAILayer->GetNextLayer(l, &l) && l;) {
		AIBoolean visible = false;
		AIArtHandle art = nullptr;
		sAILayer->GetLayerVisible(l, &visible);
		if (sAIArt->GetFirstArtOfLayer(l, &art) || !art) continue;
		Stamp(art, sig);
		if (set && visible) sAIArtSet->AddArtToArtSet(set, art);
	}
}

static SourceBounds ReadSourceBounds(AIArtHandle src)
{
	AIRealRect b;
	// Exclude the rendered effect so cropping or shadow edits cannot change the source position.
	if (!src || sAIArt->GetArtTransformBounds(src, nullptr, kVisibleBounds | kNoStrokeBounds | kExcludeGuideBounds, &b))
		return std::nullopt;
	return std::array<double, 4>{ b.left, b.top, b.right, b.bottom };
}

// Glasses rendered in this session, with their source and backdrop at their last render.
struct Tracked {
	AIDocumentHandle doc;
	AIArtHandle src;
	RenderState state;
	PanelContext panel;
};
static std::vector<Tracked> gGlasses;

static void Track(AIArtHandle src, const RenderState& state, const PanelContext& panel)
{
	AIDocumentHandle doc = nullptr;
	sAIDocument->GetDocument(&doc);
	for (auto& g : gGlasses)
		if (g.doc == doc && g.src == src) {
			g.state = state;
			g.panel = panel;
			return;
		}
	gGlasses.push_back({ doc, src, state, panel });
}

// Invalidate cached output when the source moves or its backdrop changes.
static void RefreshChangedGlasses()
{
	static bool busy = false;
	if (busy) return;
	busy = true;
	AIDocumentHandle doc = nullptr;
	sAIDocument->GetDocument(&doc);
	bool redraw = false;
	for (size_t i = 0; i < gGlasses.size();) {
		Tracked& g = gGlasses[i];
		if (g.doc != doc) { // other documents are checked when they are active again
			i++;
			continue;
		}
		if (!sAIArt->ValidArt(g.src, false)) {
			gGlasses.erase(gGlasses.begin() + i);
			continue;
		}
		RenderState now{ ReadSourceBounds(g.src), {} };
		AddArtBelow(g.src, nullptr, now.below);
		if (now.NeedsRender(g.state) && !sAIArt->MarkDirty(g.src, true)) {
			redraw = true;
			glass_log::Record({ "notifier re-run" });
			glass_log::Write(Level::Debug, "notifier re-run");
		}
		i++;
	}
	if (redraw) sAIDocument->RedrawDocument();
	busy = false;
}

static AIErr RenderGlass(AILiveEffectGoMessage* msg)
{
	float p[kParamCount];
	ReadParams(msg->parameters, p);
	p[kMergeDistance] = EffectiveMerge(p[kMergeDistance], ReadMerge(msg->parameters));
	AIArtHandle art = msg->art;
	short type = kUnknownArt;
	sAIArt->GetArtType(art, &type);
	if (type == kRasterArt || type == kPlacedArt) return kNoErr; // images aren't shapes: left untouched

	AIRealRect b;
	AIErr e = sAIArt->GetArtBounds(art, &b);
	if (e) return e;
	glass_log::Breadcrumb render{ "Live Effect go" };
	render.artWidthPt = b.right - b.left;
	render.artHeightPt = b.top - b.bottom;
	render.params = kParamCount;
	glass_log::Record(render);

	AIArtHandle group = nullptr;
	e = sAIArt->NewArt(kGroupArt, kPlaceAbove, art, &group);
	if (e) return e;

	// One mask per part, so separate shapes in a group fuse with a liquid bridge instead of a plain union.
	// Text arrives as a group of letter outlines: one mask keeps the word readable instead of melting the letters.
	short srcType = kUnknownArt;
	if (msg->srcArt) sAIArt->GetArtType(msg->srcArt, &srcType);
	std::vector<AIArtHandle> parts;
	if (type == kGroupArt && srcType != kTextFrameArt) {
		if ((e = Children(art, parts))) {
			sAIArt->DisposeArt(group);
			return e;
		}
	}
	const bool split = !parts.empty();
	if (parts.empty()) parts.push_back(art);
	const auto candidates = split ? MatchOverrides(msg->srcArt, art, parts) : std::vector<ShapeOverride>(1);

	const AIReal width = b.right - b.left, height = b.top - b.bottom;
	const AIReal radius = std::min(width, height) / 2;
	AIReal scale = 2; // 2 px per pt, capped to keep large shapes fast
	const auto paddingAt = [&](AIReal actualScale) {
		float padding = RenderPadding(p, actualScale, radius, parts.size());
		for (const auto& shape : candidates) {
			if (!shape.enabled) continue;
			float optics[kParamCount];
			std::copy_n(p, kParamCount, optics);
			ApplyOverride(optics, shape, 1);
			padding = std::max(padding, RenderPadding(optics, actualScale, radius, parts.size()));
		}
		return padding;
	};
	AIReal padding = paddingAt(scale);
	constexpr AIReal maxPixels = 4.0e6;
	for (AIReal area; (area = (width * scale + 2 * padding) * (height * scale + 2 * padding)) > maxPixels;) {
		scale *= std::sqrt(maxPixels / area) * 0.99f;
		padding = paddingAt(scale);
	}
	const AIReal m = padding / scale, ppi = 72 * scale;
	const AIRealRect r{ b.left - m, b.top + m, b.right + m, b.bottom - m };
	RenderState state{ ReadSourceBounds(msg->srcArt), {} };
	PanelContext panel;

	int w = 0, h = 0;
	AIRealMatrix mat{};
	AIRealRect rasterBounds{};
	std::vector<unsigned char> masks;
	std::vector<ShapeOverride> shapes;
	Image img;
	panel.masks = 0;
	for (size_t i = 0; i < parts.size(); ++i) {
		AIArtSet set = nullptr;
		e = sAIArtSet->NewArtSet(&set);
		if (!e) e = sAIArtSet->AddArtToArtSet(set, parts[i]);
		if (!e) e = Rasterize(set, kRasterizeARGB, ppi, r, group, img, w ? nullptr : &rasterBounds);
		if (set) sAIArtSet->DisposeArtSet(&set);
		if (e) break;
		if (!w) {
			w = img.w;
			h = img.h;
			mat = img.m;
			render.width = w;
			render.height = h;
			glass_log::Record(render);
		}
		size_t base = masks.size();
		masks.resize(base + size_t(w) * h, 0);
		for (int y = 0; y < std::min(h, img.h); y++)
			for (int x = 0; x < std::min(w, img.w); x++) masks[base + size_t(y) * w + x] = img.px[(size_t(y) * img.w + x) * img.ch];
		const bool filled = std::any_of(masks.begin() + base, masks.end(), [](unsigned char v) { return v != 0; });
		panel.masks += filled;
		shapes.push_back(filled ? candidates[i] : ShapeOverride{});
	}
	if (e || !w || !panel.masks) {
		sAIArt->DisposeArt(group);
		return e; // no filled shape here (glass needs a fill to know its outline): leave the art as it is
	}

	// Backdrop over white paper; empty when nothing is below.
	std::vector<unsigned char> bd(size_t(w) * h * 4, 255);
	if (msg->srcArt) {
		AIArtSet set = nullptr;
		sAIArtSet->NewArtSet(&set);
		AddArtBelow(msg->srcArt, set, state.below);
		panel.text = srcType == kTextFrameArt;
		size_t n = 0;
		sAIArtSet->CountArtSet(set, &n);
		if (n && !Rasterize(set, kRasterizeRGB, ppi, r, group, img)) {
			for (int y = 0; y < std::min(h, img.h); y++)
				for (int x = 0; x < std::min(w, img.w); x++)
					for (int c = 0; c < 3; c++) bd[(size_t(y) * w + x) * 4 + c] = img.px[(size_t(y) * img.w + x) * img.ch + c];
			int totals[3] = {};
			for (int y = 0; y < 8; y++) {
				for (int x = 0; x < 8; x++) {
					const size_t i = (size_t((2 * y + 1) * h / 16) * w + (2 * x + 1) * w / 16) * 4;
					for (int c = 0; c < 3; c++) totals[c] += bd[i + c];
				}
			}
			for (int c = 0; c < 3; c++) panel.rgb[c] = totals[c] / 64;
		}
		sAIArtSet->DisposeArtSet(&set);
	}

	float px[kParamCount];
	memcpy(px, p, sizeof px);
	for (int i : kLengths) px[i] = p[i] * float(ppi / 72);
	std::vector<unsigned char> glass(size_t(w) * h * 4), under(size_t(w) * h * 4);
	glass_log::Write(Level::Debug, "Live Effect go: art %gx%g pt, %dx%d px, %d params",
		render.artWidthPt, render.artHeightPt, w, h, render.params);
	render.command = "lg_render";
	glass_log::Record(render);
	const auto renderPass = [&](const float* optics, unsigned char* out, unsigned char* shadow) {
		return lg_render(optics, bd.data(), masks.data(), unsigned(shapes.size()), w, h, out, shadow);
	};
	int renderError = renderPass(px, glass.data(), under.data());
	if (!renderError) {
		std::vector<unsigned char> scratchUnder;
		renderError = BlendOverrides(px, float(ppi / 72), masks, w, h, shapes, glass, [&](const float* optics, unsigned char* out) {
			// The bridge outputs glass-only RGB with a separate under buffer.
			scratchUnder.resize(under.size());
			return renderPass(optics, out, scratchUnder.data());
		});
	}
	if (renderError) {
		glass_log::Write(Level::Error, "lg_render returned %d", renderError);
		sAIArt->DisposeArt(group);
		return kCantHappenErr;
	}
	e = AddRaster(group, under, w, h, mat, rasterBounds);
	if (!e) e = AddRaster(group, glass, w, h, mat, rasterBounds); // added last = on top
	if (e) {
		sAIArt->DisposeArt(group);
		return e;
	}
	if (msg->srcArt) Track(msg->srcArt, state, panel);
	sAIArt->DisposeArt(art);
	msg->art = group;
	return kNoErr;
}

// Finds the Liquid Glass effect in `art`'s appearance, wherever it sits: on the whole object or on a fill row.
// `found` stays valid while `parser` is alive and unchanged (EditEffectParameters needs that). With `count`, it keeps
// going and counts every copy.
static bool FindGlass(AIStyleParser parser, AIArtHandle art, AILiveEffectHandle effect, AIArtStyleHandle* style,
	AIParserLiveEffect* found, int* count = nullptr)
{
	if (sAIArtStyle->GetArtStyle(art, style) || !*style || sAIArtStyleParser->ParseStyle(parser, *style)) return false;
	auto is = [&](AIParserLiveEffect e) {
		AILiveEffectHandle h = nullptr;
		if (!e || sAIArtStyleParser->GetLiveEffectHandle(e, &h) || h != effect) return false;
		*found = e;
		return count ? (++*count, false) : true;
	};
	AIParserLiveEffect e = nullptr;
	for (ai::int32 i = 0, n = sAIArtStyleParser->CountPreEffects(parser); i < n; i++)
		if (!sAIArtStyleParser->GetNthPreEffect(parser, i, &e) && is(e)) return true;
	for (ai::int32 i = 0, n = sAIArtStyleParser->CountPostEffects(parser); i < n; i++)
		if (!sAIArtStyleParser->GetNthPostEffect(parser, i, &e) && is(e)) return true;
	for (ai::int32 i = 0, n = sAIArtStyleParser->CountPaintFields(parser); i < n; i++) {
		AIParserPaintField pf = nullptr;
		if (sAIArtStyleParser->GetNthPaintField(parser, i, &pf)) continue;
		for (ai::int32 j = 0, m = sAIArtStyleParser->CountEffectsOfPaintField(pf); j < m; j++)
			if (!sAIArtStyleParser->GetNthEffectOfPaintField(pf, j, &e) && is(e)) return true;
	}
	return false;
}

// How many Liquid Glass effects `art` carries.
static int CountGlass(AIArtHandle art, AILiveEffectHandle effect)
{
	AIStyleParser parser = nullptr;
	if (sAIArtStyleParser->NewParser(&parser)) return 0;
	AIArtStyleHandle style = nullptr;
	AIParserLiveEffect e = nullptr;
	int n = 0;
	FindGlass(parser, art, effect, &style, &e, &n);
	sAIArtStyleParser->DisposeParser(parser);
	return n;
}

static bool HasGlass(AIArtHandle art, AILiveEffectHandle effect) { return CountGlass(art, effect) > 0; }

static bool IsOverrideChild(AIArtHandle child, AIArtHandle owner, AILiveEffectHandle effect)
{
	AIArtHandle parent = nullptr;
	return child && owner && sAIArt->ValidArt(child, false) && sAIArt->ValidArt(owner, false) &&
		!sAIArt->GetArtParent(child, &parent) && parent == owner && IsOrdinaryGroup(owner) &&
		CanOverride(child) && HasGlass(owner, effect);
}

static AIArtHandle SelectedOverrideChild(AIArtHandle owner, AILiveEffectHandle effect)
{
	AIArtHandle** matches = nullptr;
	ai::int32 count = 0;
	AIArtHandle child = nullptr;
	if (!sAIMatchingArt->GetSelectedArt(&matches, &count) && matches) {
		for (ai::int32 i = 0; i < count; ++i) {
			AIArtHandle selected = (*matches)[i];
			if (selected == owner) {
				ai::int32 attr = 0;
				if (!sAIArt->GetArtUserAttr(owner, kArtFullySelected, &attr) && !attr) continue;
			}
			if (child || !IsOverrideChild(selected, owner, effect)) {
				child = nullptr;
				break;
			}
			child = selected;
		}
	}
	if (matches) sAIMdMemory->MdMemoryDisposeHandle((AIMdMemoryHandle)matches);
	return child;
}

// Opens the settings for `art`'s glass, as a double-click in the Appearance panel would. Going through
// Illustrator keeps undo and the Appearance panel in step; the re-run also re-reads the background.
static bool EditGlass(AIArtHandle art, AILiveEffectHandle effect)
{
	AIStyleParser parser = nullptr;
	if (sAIArtStyleParser->NewParser(&parser)) return false;
	AIArtStyleHandle style = nullptr;
	AIParserLiveEffect e = nullptr;
	bool hit = FindGlass(parser, art, effect, &style, &e);
	if (hit) {
		sAIMatchingArt->DeselectAll(); // the edit applies to everything selected
		sAIArt->SetArtUserAttr(art, kArtSelected, kArtSelected);
		sAIArtStyleParser->EditEffectParameters(style, e);
	}
	sAIArtStyleParser->DisposeParser(parser);
	return hit;
}

// Re-runs every glass in the document, so each one re-reads what is behind it now.
static void RefreshAll(AILiveEffectHandle effect)
{
	AIMatchingArtSpec spec(kAnyArt, 0, 0);
	AIArtHandle** matches = nullptr;
	ai::int32 count = 0;
	if (sAIMatchingArt->GetMatchingArt(&spec, 1, &matches, &count) || !matches) return;
	for (ai::int32 i = 0; i < count; i++)
		if (HasGlass((*matches)[i], effect)) sAIArt->MarkDirty((*matches)[i], true);
	sAIMdMemory->MdMemoryDisposeHandle((AIMdMemoryHandle)matches);
	sAIDocument->RedrawDocument();
}

static void Alert(const wchar_t* text, UINT icon = MB_ICONINFORMATION)
{
	AIWindowRef parent = nullptr;
	sAIAppContext->GetPlatformAppWindow(&parent);
	MessageBoxW(HWND(parent), text, L"Liquid Glass for Adobe", icon | MB_OK);
}

struct EditContext {
	AILiveEffectEditParamMessage* msg;
	AIArtHandle owner;
};

static PanelContext SelectedPanelContext(void* ctx)
{
	PanelContext panel;
	AIArtHandle art = static_cast<EditContext*>(ctx)->owner;
	if (!art) {
		AIArtHandle** matches = nullptr;
		ai::int32 count = 0;
		if (sAIMatchingArt->GetSelectedArt(&matches, &count) || !matches) return panel;
		if (count) art = (*matches)[0];
		sAIMdMemory->MdMemoryDisposeHandle((AIMdMemoryHandle)matches);
	}
	if (!art) return panel;

	AIDocumentHandle doc = nullptr;
	sAIDocument->GetDocument(&doc);
	for (const auto& tracked : gGlasses)
		if (tracked.doc == doc && tracked.src == art) return tracked.panel;

	const short type = ArtType(art);
	panel.text = type == kTextFrameArt;
	if (type == kGroupArt) {
		panel.masks = 0;
		AIArtHandle child = nullptr;
		if (!sAIArt->GetArtFirstChild(art, &child))
			for (; child; ++panel.masks)
				if (sAIArt->GetArtSibling(child, &child)) break;
	}
	return panel;
}

static bool HasImage(AIArtHandle a)
{
	short t = ArtType(a);
	if (t == kRasterArt || t == kPlacedArt) return true;
	AIArtHandle c = nullptr;
	for (sAIArt->GetArtFirstChild(a, &c); c; sAIArt->GetArtSibling(c, &c))
		if (HasImage(c)) return true;
	return false;
}

// Why Liquid Glass can't go on `art`, in plain words, or null when it can. `allowed` = copies it may already carry
// (1 while Illustrator is adding a new one, which can already be in the appearance).
static const wchar_t* Refusal(AIArtHandle art, AILiveEffectHandle effect, int allowed = 0)
{
	short t = ArtType(art);
	if (t == kRasterArt || t == kPlacedArt)
		return L"This is a pixel image (a photo or other raster). Liquid Glass needs a vector shape or text, because it "
			L"follows the shape's edge.\n\nTip: draw a shape on top of the image and apply Liquid Glass to the shape. "
			L"The image shows through the glass.";
	if (HasImage(art))
		return L"This group contains a pixel image. Inside a glass, an image would turn into a hard-edged rectangle "
			L"of glass.\n\nTip: keep images outside the group, below the glass. They'll show through it.";
	if (CountGlass(art, effect) > allowed)
		return L"This object already has Liquid Glass. A second copy would only slow Illustrator down.\n\n"
			L"To change it: double-click Liquid Glass in the Appearance panel, or use Object > Edit Liquid Glass...";
	return nullptr;
}

class LiquidGlassPlugin : public Plugin {
public:
	LiquidGlassPlugin(SPPluginRef ref) : Plugin(ref) { strncpy(fPluginName, "LiquidGlass", kMaxStringLength); }
	FIXUP_VTABLE_EX(LiquidGlassPlugin, Plugin);

protected:
	ASErr Message(char* caller, char* selector, void* message) override
	{
		ASErr error = kNoErr;
		try {
			error = Plugin::Message(caller, selector, message);
		} catch (ai::Error& ex) {
			error = ex;
		} catch (...) {
			error = kCantHappenErr;
		}
		if (error == kUnhandledMsgErr) error = kNoErr;
		return error;
	}

	ASErr StartupPlugin(SPInterfaceMessage* message) override
	{
		ASErr e = Plugin::StartupPlugin(message);
		if (e) return e;
		if (lg_param_count() != kParamCount) return kCantHappenErr; // engine and plug-in built from different versions
		e = sAINotifier->AddNotifier(message->d.self, "LiquidGlass", kAIDocumentChangedNotifier, &fChanged);
		AIPlatformAddMenuItemDataUS edit{ kObjectUtilsMenuGroup, ai::UnicodeString("Edit Liquid Glass...") };
		AIPlatformAddMenuItemDataUS refresh{ kObjectUtilsMenuGroup, ai::UnicodeString("Refresh All Liquid Glass") };
		if (!e) e = sAIMenu->AddMenuItem(message->d.self, "LiquidGlassEdit", &edit, kMenuItemNoOptions, &fEditItem);
		if (!e) e = sAIMenu->AddMenuItem(message->d.self, "LiquidGlassRefresh", &refresh, kMenuItemNoOptions, &fRefreshItem);
		if (e) return e;
		AILiveEffectData d;
		d.self = message->d.self;
		d.name = "LiquidGlass";
		d.title = (char*)"Liquid Glass";
		d.majorVersion = kEffectMajor;
		d.minorVersion = kEffectMinor;
		// Strokes arrive outlined, so a stroke (variable-width profiles included) becomes part of the glass shape.
		d.prefersAsInput = kGroupInputArt | kPathInputArt | kCompoundPathInputArt | kOutlinedStrokeInputArt;
		d.styleFilterFlags = kPostEffectFilter;
		e = sAILiveEffect->AddLiveEffect(&d, &fEffect);
		if (e) return e;
		AddLiveEffectMenuData menu;
		menu.category = (char*)"Stylize";
		menu.title = (char*)"Liquid Glass...";
		menu.options = 0;
		AIMenuItemHandle item = nullptr;
		e = sAILiveEffect->AddLiveEffectMenuItem(fEffect, "LiquidGlass", &menu, &item, nullptr);
		glass_log::Write(Level::Info, "started %s (error %d)", kVersion, int(e));
		return e;
	}

	ASErr GoLiveEffect(AILiveEffectGoMessage* msg) override { return RenderGlass(msg); }

	ASErr Notify(AINotifierMessage* msg) override
	{
		if (msg->notifier == fChanged) RefreshChangedGlasses();
		return Plugin::Notify(msg);
	}

	AIArtHandle SelectedGlass()
	{
		AIArtHandle** matches = nullptr;
		ai::int32 count = 0;
		AIArtHandle glass = nullptr;
		if (!sAIMatchingArt->GetSelectedArt(&matches, &count) && matches) {
			for (ai::int32 i = 0; i < count && !glass; i++)
				for (AIArtHandle a = (*matches)[i], parent = nullptr; a && !glass; a = sAIArt->GetArtParent(a, &parent) ? nullptr : parent)
					if (HasGlass(a, fEffect)) glass = a;
			sAIMdMemory->MdMemoryDisposeHandle((AIMdMemoryHandle)matches);
		}
		return glass;
	}

	ASErr GoMenuItem(AIMenuMessage* msg) override
	{
		if (msg->menuItem == fRefreshItem) {
			RefreshAll(fEffect);
		} else if (msg->menuItem == fEditItem) {
			if (AIArtHandle glass = SelectedGlass()) {
				fEditOwner = glass;
				fEditChild = SelectedOverrideChild(glass, fEffect);
				EditGlass(glass, fEffect);
				fEditChild = fEditOwner = nullptr;
			} else Alert(L"Select an object that has Liquid Glass first.\n\nTo add it: Effect > Stylize > Liquid Glass...");
		}
		return kNoErr;
	}

	ASErr EditLiveEffectParameters(AILiveEffectEditParamMessage* msg) override
	{
		float p[kParamCount], orig[kParamCount];
		ReadParams(msg->parameters, p);
		if (msg->isNewInstance) {
			// Applying from the Effect menu: stop the things that can't work, with the reason.
			AIArtHandle** matches = nullptr;
			ai::int32 count = 0;
			const wchar_t* why = nullptr;
			if (!sAIMatchingArt->GetSelectedArt(&matches, &count) && matches) {
				for (ai::int32 i = 0; i < count && !why; i++) {
					AIArtHandle a = (*matches)[i], parent = nullptr;
					ASBoolean layer = false;
					if (!sAIArt->GetArtParent(a, &parent) && parent) sAIArt->IsArtLayerGroup(parent, &layer);
					if (layer) why = Refusal(a, fEffect, 1); // whole objects only, not the parts of a selected group
				}
				sAIMdMemory->MdMemoryDisposeHandle((AIMdMemoryHandle)matches);
			}
			if (why) {
				glass_log::Write(Level::Info, "apply refused");
				Alert(why);
				return kCanceledErr;
			}
			ai::int16 model = 0;
			static bool warned = false;
			if (!warned && !sAIDocument->GetDocumentColorModel(&model) && model == kDocCMYKColor) {
				warned = true;
				Alert(L"This is a CMYK document. Liquid Glass is worked out in RGB, so its colours can shift a little "
					L"when printed. For screen work, use an RGB document (File > Document Color Mode > RGB).",
					MB_ICONWARNING);
			}
			AutoSize(p);
		}
		memcpy(orig, p, sizeof p);
		LiquidSettings liquid{ ReadMerge(msg->parameters), {} };
		const auto owner = fEditOwner, child = fEditChild;
		if (!msg->isNewInstance && IsOverrideChild(child, owner, fEffect)) {
			ShapeOverride initial;
			for (size_t i = 0; i < initial.optics.size(); ++i)
				initial.optics[i] = std::clamp(p[kOverrideParams[i]], 0.f, kOverrideLimits[i]);
			liquid.shape = ReadOverride(child).value_or(initial);
		}
		const auto originalLiquid = liquid;
		AIDocumentSetup setup;
		float docW = sAIDocument->GetDocumentSetup(&setup) ? 612.f : float(setup.width);
		DialogHost host;
		EditContext edit{ msg, owner };
		AIWindowRef parent = nullptr;
		sAIAppContext->GetPlatformAppWindow(&parent);
		host.parent = parent;
		host.docWidthPt = docW;
		host.allowPreview = msg->allowPreview != 0;
		host.panelContext = SelectedPanelContext;
		host.ctx = &edit;
		host.preview = [](const float* q, const LiquidSettings& settings, void* c) {
			auto m = static_cast<EditContext*>(c)->msg;
			WriteParams(m->parameters, q);
			WriteMerge(m->parameters, settings.merge);
			sAILiveEffect->UpdateParameters(m->context);
			sAIDocument->RedrawDocument();
		};
		// A changing counter makes the parameters differ, so Illustrator re-runs the effect even with the same settings.
		host.refresh = [](const float* q, const LiquidSettings& settings, void* c) {
			static ai::int32 seq = 0;
			auto m = static_cast<EditContext*>(c)->msg;
			WriteParams(m->parameters, q);
			WriteMerge(m->parameters, settings.merge);
			sAIDictionary->SetIntegerEntry(m->parameters, sAIDictionary->Key("lgRefresh"), ++seq);
			sAILiveEffect->UpdateParameters(m->context);
			sAIDocument->RedrawDocument();
		};
		const bool ok = RunDialog(p, liquid, host);
		AIErr error = ok ? kNoErr : kCanceledErr;
		const bool shapeChanged = ok && liquid.shape && !(*liquid.shape == *originalLiquid.shape);
		if (shapeChanged) {
			if (!IsOverrideChild(child, owner, fEffect)) error = kCanceledErr;
			else {
				const ai::UnicodeString label("Edit Liquid Glass Shape");
				sAIUndo->SetUndoTextUS(label, label);
				error = WriteOverride(child, *liquid.shape);
				if (!error) sAIArt->MarkDirty(owner, true);
			}
		}
		WriteParams(msg->parameters, error ? orig : p);
		WriteMerge(msg->parameters, error ? originalLiquid.merge : liquid.merge);
		sAILiveEffect->UpdateParameters(msg->context);
		if (shapeChanged && !error) sAIDocument->RedrawDocument();
		return error;
	}

private:
	AIArtHandle fEditOwner = nullptr, fEditChild = nullptr;
	AILiveEffectHandle fEffect = nullptr;
	AINotifierHandle fChanged = nullptr;
	AIMenuItemHandle fEditItem = nullptr, fRefreshItem = nullptr;

	// Rim width and blur scale with the selection's short side (25% and 6%), so big shapes look like small ones.
	static void AutoSize(float* p)
	{
		AIArtHandle** matches = nullptr;
		ai::int32 count = 0;
		if (!sAIMatchingArt->GetSelectedArt(&matches, &count) && matches) {
			AIRealRect u{};
			for (ai::int32 i = 0; i < count; i++) {
				AIRealRect b;
				if (sAIArt->GetArtBounds((*matches)[i], &b)) continue;
				if (!i) u = b;
				else {
					u.left = std::min(u.left, b.left);
					u.right = std::max(u.right, b.right);
					u.top = std::max(u.top, b.top);
					u.bottom = std::min(u.bottom, b.bottom);
				}
			}
			float s = float(std::min(u.right - u.left, u.top - u.bottom));
			if (count) {
				p[kDepth] = std::round(std::min(200.f, std::max(8.f, 0.25f * s)));
				// Frost too: the look's value is for a 200 pt shape, so each look keeps its own strength at any size.
				if (p[kFrost] > 0) p[kFrost] = std::round(std::min(200.f, std::max(1.f, p[kFrost] * s / 200)));
			}
			sAIMdMemory->MdMemoryDisposeHandle((AIMdMemoryHandle)matches);
		}
	}
};

Plugin* AllocatePlugin(SPPluginRef pluginRef) { return new LiquidGlassPlugin(pluginRef); }
void FixupReload(Plugin* plugin) { LiquidGlassPlugin::FixupVTable((LiquidGlassPlugin*)plugin); }

extern "C" ASAPI ASErr SDKPluginMain(char* caller, char* selector, void* message);

// SDKPluginMain handles SuitePea lifecycle calls that bypass Plugin::Message.
extern "C" ASAPI ASErr PluginMain(char* caller, char* selector, void* message)
{
	glass_log::PrepareThread();
	glass_log::Breadcrumb entry{ "Plug-in message" };
	strncpy_s(entry.caller, caller, _TRUNCATE);
	strncpy_s(entry.selectorName, selector, _TRUNCATE);
	glass_log::Record(entry);

	const bool interfaceCall = strcmp(caller, kSPInterfaceCaller) == 0;
	const bool access = strcmp(caller, kSPAccessCaller) == 0;
	const bool starting = (interfaceCall && strcmp(selector, kSPInterfaceStartupSelector) == 0) ||
		(access && strcmp(selector, kSPAccessReloadSelector) == 0);
	const bool stopping = (interfaceCall && strcmp(selector, kSPInterfaceShutdownSelector) == 0) ||
		(access && strcmp(selector, kSPAccessUnloadSelector) == 0);
	if (starting && !glass_log::Install(kEffectMajor, kEffectMinor))
		glass_log::Write(Level::Warn, "%s: crash capture unavailable", selector);
	glass_log::Write(Level::Debug, "%s / %s", caller, selector);
	ASErr error = kNoErr;
	try {
		error = SDKPluginMain(caller, selector, message);
	} catch (ai::Error& ex) {
		error = ex;
	} catch (...) {
		error = kCantHappenErr;
	}
	if (error) glass_log::Write(Level::Error, "%s / %s returned %ld", caller, selector, long(error));
	if (stopping || (starting && error)) glass_log::Remove();
	return error;
}
