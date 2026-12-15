// Included after ApplyLookToParams. Drawbot state is accessed on the UI thread.
#pragma once
#include "GlassStudioModel.h"
#include "AE_EffectSuites.h"
#include <mutex>
#include <shellapi.h>
#include <utility>
#pragma comment(lib, "shell32.lib")

namespace studio_ui {
using namespace studio;
constexpr unsigned Ink = 0x101216, Surface = 0x16191f, Text = 0xeef2f8, Muted = 0xa3adbc,
	Border = 0x313846, Blue = 0x0057ff, BlueLight = 0x6ca8ff;

struct State {
	PF_ProgPtr owner = nullptr;
	int openTopic = 0;
	ULONGLONG nextContextRead = 0;
	Hit hover;
	Context context;
	CachedPreview preview;
	int thumbWidth[kLookCount] = {};
	std::vector<unsigned char> thumbs[kLookCount];
};
static State state;

// Render threads publish only the suggested look. No pixels or Adobe handles are retained.
struct Sample { PF_ProgPtr owner = nullptr; int look = -1; };
static std::mutex sampleLock;
static Sample samples[64];
static size_t nextSample = 0;

static void PublishSample(PF_ProgPtr owner, int look)
{
	std::lock_guard<std::mutex> lock(sampleLock);
	for (auto& sample : samples) if (sample.owner == owner) {
		sample = look < 0 ? Sample{} : Sample{ owner, look };
		return;
	}
	if (look >= 0) samples[nextSample++ % _countof(samples)] = { owner, look };
}

static int SampledLook(PF_ProgPtr owner)
{
	std::lock_guard<std::mutex> lock(sampleLock);
	for (const auto& sample : samples) if (sample.owner == owner) return sample.look;
	return -1;
}

static void SampleBackdrop(PF_InData* in, PixFmt fmt, const World& world)
{
	if (in->appl_id == kAppID_Premiere) return;
	int look = -1;
	switch (fmt) {
	case FMT_ARGB8: look = SuggestLook<PxARGB8>(world); break;
	case FMT_ARGB16: look = SuggestLook<PxARGB16>(world); break;
	case FMT_ARGBF: look = SuggestLook<PxARGBF>(world); break;
	default: break;
	}
	PublishSample(in->effect_ref, look);
}

static DRAWBOT_ColorRGBA Colour(unsigned hex)
{
	return { ((hex >> 16) & 255) / 255.f, ((hex >> 8) & 255) / 255.f, (hex & 255) / 255.f, 1 };
}

static std::wstring Wide(const std::string& text)
{
	const int size = MultiByteToWideChar(CP_UTF8, 0, text.data(), (int)text.size(), nullptr, 0);
	std::wstring result(size, L'\0');
	if (size) MultiByteToWideChar(CP_UTF8, 0, text.data(), (int)text.size(), result.data(), size);
	return result;
}

struct Canvas {
	GlassSuite<DRAWBOT_DrawbotSuite1> draw;
	GlassSuite<DRAWBOT_SupplierSuite1> supply;
	GlassSuite<DRAWBOT_SurfaceSuite1> paint;
	GlassSuite<DRAWBOT_PathSuite1> paths;
	DRAWBOT_Suites suites = {};
	DRAWBOT_Suites* s = &suites;
	DRAWBOT_SupplierRef supplier = nullptr;
	DRAWBOT_SurfaceRef surface = nullptr;
	float ox, oy;
	Canvas(PF_InData* in, PF_EventExtra* e) :
		draw(in, kDRAWBOT_DrawSuite, kDRAWBOT_DrawSuite_Version1),
		supply(in, kDRAWBOT_SupplierSuite, kDRAWBOT_SupplierSuite_Version1),
		paint(in, kDRAWBOT_SurfaceSuite, kDRAWBOT_SurfaceSuite_Version1),
		paths(in, kDRAWBOT_PathSuite, kDRAWBOT_PathSuite_Version1),
		ox((float)e->effect_win.current_frame.left), oy((float)e->effect_win.current_frame.top)
	{
		GlassSuite<PF_EffectCustomUISuite1> ui(in, kPFEffectCustomUISuite, kPFEffectCustomUISuiteVersion1);
		if (!ui || !draw || !supply || !paint || !paths) return;
		DRAWBOT_DrawRef ref = nullptr;
		if (ui->PF_GetDrawingReference(e->contextH, &ref) || !ref || draw->GetSupplier(ref, &supplier) ||
			draw->GetSurface(ref, &surface)) return;
		s->surface_suiteP = const_cast<DRAWBOT_SurfaceSuite1*>(paint.get());
		s->supplier_suiteP = const_cast<DRAWBOT_SupplierSuite1*>(supply.get());
		s->path_suiteP = const_cast<DRAWBOT_PathSuite1*>(paths.get());
	}
	explicit operator bool() const { return s->surface_suiteP && surface && supplier; }
	void Rect(Box b, unsigned hex)
	{
		DRAWBOT_RectF32 r = { ox + b.x, oy + b.y, b.w, b.h };
		auto c = Colour(hex);
		DRAWBOT_ErrorToException(s->surface_suiteP->PaintRect(surface, &c, &r));
	}
	void Round(Box b, float radius, unsigned hex, bool outline = false)
	{
		DRAWBOT_PathP path(s->supplier_suiteP, supplier);
		const float x = ox + b.x, y = oy + b.y, r = std::min(radius, std::min(b.w, b.h) / 2);
		DRAWBOT_PointF32 centers[] = { {x + b.w - r, y + r}, {x + b.w - r, y + b.h - r}, {x + r, y + b.h - r}, {x + r, y + r} };
		DRAWBOT_ErrorToException(s->path_suiteP->MoveTo(path, x + r, y));
		for (int i = 0; i < 4; i++) {
			const float angle = float(i * 90 - 90);
			const float rad = angle * 3.14159265f / 180;
			DRAWBOT_ErrorToException(s->path_suiteP->LineTo(path, centers[i].x + r * std::cos(rad), centers[i].y + r * std::sin(rad)));
			DRAWBOT_ErrorToException(s->path_suiteP->AddArc(path, &centers[i], r, angle, 90));
		}
		DRAWBOT_ErrorToException(s->path_suiteP->Close(path));
		auto c = Colour(hex);
		if (outline) {
			DRAWBOT_PenP pen(s->supplier_suiteP, supplier, &c, 1);
			DRAWBOT_ErrorToException(s->surface_suiteP->StrokePath(surface, pen, path));
		} else {
			DRAWBOT_BrushP brush(s->supplier_suiteP, supplier, &c);
			DRAWBOT_ErrorToException(s->surface_suiteP->FillPath(surface, brush, path, kDRAWBOT_FillType_Default));
		}
	}
	void Label(const char* text, float x, float y, unsigned hex = Text, float size = 12, float width = 380, bool right = false)
	{
		const auto utf16 = Wide(text);
		const std::vector<DRAWBOT_UTF16Char> wide(utf16.c_str(), utf16.c_str() + utf16.size() + 1);
		auto c = Colour(hex);
		DRAWBOT_BrushP brush(s->supplier_suiteP, supplier, &c);
		DRAWBOT_FontP font(s->supplier_suiteP, supplier, size);
		DRAWBOT_PointF32 origin = { ox + x, oy + y };
		DRAWBOT_ErrorToException(s->surface_suiteP->DrawString(surface, brush, font, wide.data(), &origin,
			right ? kDRAWBOT_TextAlignment_Right : kDRAWBOT_TextAlignment_Left, kDRAWBOT_TextTruncation_EndEllipsis, width));
	}
	void Image(const std::vector<unsigned char>& pixels, int w, int h, float x, float y)
	{
		DRAWBOT_ImageRef image = nullptr;
		DRAWBOT_ErrorToException(s->supplier_suiteP->NewImageFromBuffer(supplier, w, h, w * 4,
			kDRAWBOT_PixelLayout_32BGRA_Straight, pixels.data(), &image));
		SharedRefImpl<DRAWBOT_ImageRef> owned(s->supplier_suiteP);
		owned.Reset(image, false);
		DRAWBOT_PointF32 origin = { ox + x, oy + y };
		DRAWBOT_ErrorToException(s->surface_suiteP->DrawImage(surface, image, &origin, 1));
	}
};

static float Value(const Row& r, const PF_ParamDef& p)
{
	switch (r.kind) {
	case K_FLOAT: return (float)p.u.fs_d.value;
	case K_ANGLE: return (float)FIX_2_FLOAT(p.u.ad.value);
	case K_POPUP: return (float)p.u.pd.value;
	case K_CHECK: return p.u.bd.value ? 1.f : 0.f;
	default: return 0;
	}
}
static bool SetValue(const Row& r, PF_ParamDef& p, float v)
{
	if (v == Value(r, p)) return false;
	switch (r.kind) {
	case K_FLOAT:
		v = studio::Clamp(v, r.min, r.max);
		if (v == Value(r, p)) return false;
		p.u.fs_d.value = v; break;
	case K_CHECK:
		if ((v != 0) == (p.u.bd.value != 0)) return false;
		p.u.bd.value = v != 0; break;
	case K_POPUP: p.u.pd.value = (A_long)v; break;
	default: return false;
	}
	p.uu.change_flags |= PF_ChangeFlag_CHANGED_VALUE;
	return true;
}
static void Core(PF_ParamDef* params[], float* core)
{
	std::copy(kDefaults, kDefaults + kCoreCount, core);
	for (int i = 0; i < kRowCount; i++) {
		const Row& r = kRows[i];
		if (r.core < 0) continue;
		const PF_ParamDef& p = *params[i + 1];
		if (r.kind == K_COLOR) {
			core[r.core] = p.u.cd.value.red / 255.f;
			core[r.core + 1] = p.u.cd.value.green / 255.f;
			core[r.core + 2] = p.u.cd.value.blue / 255.f;
		} else core[r.core] = Value(r, p) - (r.kind == K_POPUP ? 1.f : 0.f);
	}
}

static bool IsAnimated(AEGP_LayerH layer, const AEGP_StreamSuite1* streams, const AEGP_DynamicStreamSuite4* dynamic)
{
	const AEGP_LayerStream transforms[] = { AEGP_LayerStream_POSITION, AEGP_LayerStream_SCALE, AEGP_LayerStream_ROTATION,
		AEGP_LayerStream_ANCHORPOINT, AEGP_LayerStream_ORIENTATION, AEGP_LayerStream_ROTATE_X, AEGP_LayerStream_ROTATE_Y };
	for (const auto transform : transforms) {
		AEGP_StreamRefH stream = nullptr;
		if (streams->AEGP_GetNewLayerStream(gPlugin, layer, transform, &stream) || !stream) continue;
		A_Boolean active = FALSE, separated = FALSE;
		streams->AEGP_IsStreamTimevarying(stream, &active);
		if (!active && dynamic && transform == AEGP_LayerStream_POSITION && !dynamic->AEGP_AreDimensionsSeparated(stream, &separated) && separated) {
			for (A_short axis = 0; axis < 3 && !active; axis++) {
				AEGP_StreamRefH follower = nullptr;
				if (!dynamic->AEGP_GetSeparationFollower(stream, axis, &follower) && follower) {
					streams->AEGP_IsStreamTimevarying(follower, &active);
					streams->AEGP_DisposeStream(follower);
				}
			}
		}
		streams->AEGP_DisposeStream(stream);
		if (active) return true;
	}
	return false;
}

// Read stream metadata and resolve layer IDs at the current comp time. Never check out pixels here.
static Context ReadContext(PF_InData* in, int layerLimit = kSlots, bool metadata = true)
{
	Context context;
	if (in->appl_id == kAppID_Premiere || !gPlugin) return context;
	const int suggestion = SampledLook(in->effect_ref);
	context.sampled = suggestion >= 0;
	if (context.sampled) context.suggestion = suggestion;
	GlassSuite<AEGP_PFInterfaceSuite1> pfi(in, kAEGPPFInterfaceSuite, kAEGPPFInterfaceSuiteVersion1);
	GlassSuite<AEGP_LayerSuite6> ls(in, kAEGPLayerSuite, kAEGPLayerSuiteVersion6);
	GlassSuite<AEGP_StreamSuite1> ss(in, kAEGPStreamSuite, kAEGPStreamSuiteVersion1);
	GlassSuite<AEGP_EffectSuite1> fx(in, kAEGPEffectSuite, kAEGPEffectSuiteVersion1);
	if (!pfi || !ls || !ss || !fx) return context;
	AEGP_LayerH owner = nullptr;
	AEGP_CompH comp = nullptr;
	A_Time time = {};
	if (pfi->AEGP_GetEffectLayer(in->effect_ref, &owner) || !owner || ls->AEGP_GetLayerParentComp(owner, &comp) || !comp ||
		pfi->AEGP_ConvertEffectToCompTime(in->effect_ref, in->current_time, in->time_scale, &time)) return context;
	AEGP_EffectRefH effect = nullptr;
	AEGP_LayerH source[kSlots] = {};
	if (!pfi->AEGP_GetNewEffectForEffect(gPlugin, in->effect_ref, &effect) && effect) {
		context.slotsKnown = true;
		for (int i = 0; i < layerLimit; i++) {
			AEGP_StreamRefH stream = nullptr;
			if (ss->AEGP_GetNewEffectStreamByIndex(gPlugin, effect, IndexOf(SlotId(i)), &stream) || !stream) {
				context.slotsKnown = false;
				continue;
			}
			AEGP_StreamValue value = {};
			if (!ss->AEGP_GetNewStreamValue(gPlugin, stream, AEGP_LTimeMode_CompTime, &time, FALSE, &value)) {
				if (value.val.layer_id && !ls->AEGP_GetLayerFromLayerID(comp, value.val.layer_id, &source[i]) && source[i])
					context.slots |= 1u << i;
				ss->AEGP_DisposeStreamValue(&value);
			} else context.slotsKnown = false;
			ss->AEGP_DisposeStream(stream);
		}
		fx->AEGP_DisposeEffect(effect);
	}
	if (!metadata) return context;
	GlassSuite<AEGP_DynamicStreamSuite4> ds(in, kAEGPDynamicStreamSuite, kAEGPDynamicStreamSuiteVersion4);
	AEGP_LayerFlags flags = 0;
	if (!source[0] && !ls->AEGP_GetLayerFlags(owner, &flags) && !(flags & AEGP_LayerFlag_ADJUSTMENT_LAYER)) source[0] = owner;
	for (const auto layer : source) if (layer) {
		AEGP_ObjectType type = AEGP_ObjectType_NONE;
		A_Boolean layer3D = FALSE;
		if (!ls->AEGP_GetLayerObjectType(layer, &type)) context.text |= type == AEGP_ObjectType_TEXT;
		if (!ls->AEGP_IsLayer3D(layer, &layer3D)) context.projection |= layer3D != FALSE;
		if (!context.motion) context.motion = IsAnimated(layer, ss.get(), ds.get());
	}
	return context;
}

static const Row& RowFor(int id) { return kRows[IndexOf(id) - 1]; }

static HWND PopupOwner()
{
	// The Effect Controls window can be docked or floating.
	const HWND active = GetActiveWindow();
	return active ? active : GetForegroundWindow();
}

static void Info(const std::string& title, const std::string& body)
{
	MessageBoxW(PopupOwner(), Wide(body).c_str(), Wide(title).c_str(), MB_OK | MB_ICONINFORMATION);
}

struct Popup {
	HMENU menu = CreatePopupMenu();
	~Popup() { if (menu) DestroyMenu(menu); }
	int show() const
	{
		POINT cursor = {};
		const HWND owner = PopupOwner();
		return menu && owner && GetCursorPos(&cursor) ? TrackPopupMenu(menu,
			TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON, cursor.x, cursor.y, 0, owner, nullptr) : 0;
	}
	static void item(HMENU menu, int id, const std::string& label, bool checked = false)
	{
		AppendMenuW(menu, MF_STRING | (checked ? MF_CHECKED : 0), id, Wide(label).c_str());
	}
};

// Display the existing topics simple first without moving their saved stream indices.
constexpr int kTopicOrder[] = { P_T_QUICK, P_T_SHAPE, P_T_SHAPE2, P_T_LENS, P_T_LIGHT, P_T_COLOUR,
	P_T_SHADOW, P_T_DIM, P_T_GLOW, P_T_STROKE, P_T_GRAIN, P_T_LUMA, P_T_GROUP,
	P_T_ANIM, P_T_LIQUID, P_T_OV1, P_T_OV2, P_T_OV3, P_T_OV4, P_T_OV5, P_T_OV6, P_T_OV7, P_T_OV8,
	P_T_APPLE, P_T_EXTRA, P_T_ADV };

static void NativeHelp()
{
	Popup popup;
	Popup::item(popup.menu, P_LOOK, "Look");
	for (const int topic : kTopicOrder) {
		const int start = IndexOf(topic);
		if (start < 0) continue;
		const HMENU submenu = CreatePopupMenu();
		if (!submenu) continue;
		if (!AppendMenuW(popup.menu, MF_POPUP, (UINT_PTR)submenu, Wide(kRows[start - 1].label).c_str())) {
			DestroyMenu(submenu);
			continue;
		}
		for (int i = start; i < kRowCount && kRows[i].kind != K_END; i++)
			Popup::item(submenu, kRows[i].id, "\xe2\x93\x98 " + HelpLabel(kRows[i]));
	}
	const int id = popup.show();
	const auto entry = SettingHelp(id);
	if (entry.description) Info(HelpLabel(RowFor(id)), std::string(entry.description) + "\n\n" + entry.tip);
}

static void SelectTopic(int id, bool premiere)
{
	if (premiere) { Info("Effect Controls", std::string("Expand ") + RowFor(id).label + " below Glass Studio."); return; }
	state.openTopic = id;
}

static bool OverrideEnabled(PF_ParamDef* params[], int slot)
{
	return params[IndexOf(OverrideTopic(slot) + 1)]->u.bd.value != 0;
}

static unsigned UpdateLayers(PF_InData* in, PF_ParamDef* params[], int layers)
{
	GlassSuite<AEGP_PFInterfaceSuite1> pfi(in, kAEGPPFInterfaceSuite, kAEGPPFInterfaceSuiteVersion1);
	GlassSuite<AEGP_EffectSuite1> fx(in, kAEGPEffectSuite, kAEGPEffectSuiteVersion1);
	GlassSuite<AEGP_StreamSuite1> ss(in, kAEGPStreamSuite, kAEGPStreamSuiteVersion1);
	GlassSuite<AEGP_DynamicStreamSuite2> ds(in, kAEGPDynamicStreamSuite, kAEGPDynamicStreamSuiteVersion2);
	if (!pfi || !fx || !ss || !ds) return 0;
	AEGP_EffectRefH effect = nullptr;
	if (pfi->AEGP_GetNewEffectForEffect(gPlugin, in->effect_ref, &effect) || !effect) return 0;
	const auto show = [&](int id, bool visible) {
		AEGP_StreamRefH stream = nullptr;
		if (ss->AEGP_GetNewEffectStreamByIndex(gPlugin, effect, IndexOf(id), &stream) || !stream) return false;
		AEGP_DynStreamFlags flags = 0;
		bool shown = false;
		if (!ds->AEGP_GetDynamicStreamFlags(stream, &flags) && bool(flags & AEGP_DynStreamFlag_HIDDEN) == visible) {
			const auto err = ds->AEGP_SetDynamicStreamFlag(stream, AEGP_DynStreamFlag_HIDDEN, FALSE, !visible);
			shown = !err && visible;
			if (err) glass_log::Write(Level::Debug, "layer UI visibility for %d returned %ld", id, long(err));
		}
		ss->AEGP_DisposeStream(stream);
		return shown;
	};
	constexpr unsigned kMoreLayersBit = 1u << kSlots;
	unsigned opened = show(P_T_GROUP, layers > 1) ? kMoreLayersBit : 0;
	for (int i = 0; i < kSlots; i++) {
		if (i) show(SlotId(i), i < layers);
		if (gStudio && show(OverrideTopic(i), i < layers && OverrideEnabled(params, i))) opened |= 1u << i;
	}
	fx->AEGP_DisposeEffect(effect);
	return opened;
}

// Names and twirl state are cosmetic in this selector. Registration keeps the original stream names.
static PF_Err UpdateNativeUI(PF_InData* in, PF_OutData*, PF_ParamDef* params[])
{
	if (in->appl_id == kAppID_Premiere || !params) return PF_Err_NONE;
	int topic = 0;
	if (state.owner == in->effect_ref) {
		topic = std::exchange(state.openTopic, 0);
		state.nextContextRead = 0;
	}
	const int menu = params[IndexOf(P_LAYER_COUNT)]->u.pd.value;
	unsigned opened = 0;
	if (gPlugin) {
		const auto context = menu <= 1 ? ReadContext(in, kSlots, false) : Context{};
		const int layers = menu > 1 || context.slotsKnown ? VisibleLayers(menu, context.slots) : kSlots;
		opened = UpdateLayers(in, params, layers);
	}
	GlassSuite<PF_ParamUtilsSuite1> ui(in, kPFParamUtilsSuite, kPFParamUtilsSuiteVersion1);
	if (!ui) return PF_Err_NONE;
	for (int i = 0; i < kRowCount; i++) {
		const Row& row = kRows[i];
		const auto help = SettingHelp(row.id);
		const char* name = row.id == P_T_SHAPE ? "Layers / Glass shape" :
			row.id == P_T_GROUP ? "More layers" : row.id == P_T_OV1 ? "Override: Layer 1" : help.rename ? help.name : nullptr;
		const bool rename = name && std::strcmp(params[i + 1]->PF_DEF_NAME, name);
		bool open = row.id == topic || (row.id == P_T_GROUP && (opened & (1u << kSlots)));
		if (row.id >= P_T_OV1 && row.id <= P_T_OV8 && (row.id - P_T_OV1) % kOverrideRows == 0)
			open |= (opened & (1u << ((row.id - P_T_OV1) / kOverrideRows))) != 0;
		if (!rename && !open) continue;
		PF_ParamDef def = *params[i + 1];
		if (rename) strcpy_s(def.PF_DEF_NAME, name);
		if (open) def.flags &= ~PF_ParamFlag_COLLAPSE_TWIRLY;
		if (const auto err = ui->PF_UpdateParamUI(in->effect_ref, i + 1, &def))
			glass_log::Write(Level::Debug, "PF_UpdateParamUI for %d returned %ld", row.id, long(err));
	}
	return PF_Err_NONE;
}

static PF_Err Refresh(PF_InData* in, PF_OutData* out, PF_EventExtra* e, bool changed, bool openTopic = false)
{
	GlassSuite<PFAppSuite4> app(in, kPFAppSuite, kPFAppSuiteVersion4);
	PF_Rect rect = e->effect_win.current_frame;
	e->evt_out_flags |= PF_EO_HANDLED_EVENT | PF_EO_UPDATE_NOW;
	if (changed || openTopic || !app) out->out_flags |= PF_OutFlag_REFRESH_UI;
	if (changed) out->out_flags |= PF_OutFlag_FORCE_RERENDER;
	if (!changed && !openTopic) e->evt_out_flags |= PF_EO_NEVER_UPDATE;
	if (app && app->PF_InvalidateRect(e->contextH, &rect)) out->out_flags |= PF_OutFlag_REFRESH_UI;
	return PF_Err_NONE;
}

static std::string HoverHelp(Hit hit, const Context& context)
{
	if (hit.type == Control) return SettingHelp(kSliderIds[hit.index]).description;
	if (hit.type == LookCard) return std::string("Apply ") + kLooks[hit.index].name + ".";
	if (hit.type == Suggestion) return context.sampled ? "Suggested from the last available backdrop. Click to apply." : "Clear is the starting suggestion. Click to apply.";
	if (hit.type == Page) return "Browse all material looks.";
	if (hit.type == LayerCount) return hit.index > 0 ? "Show another layer picker below. Pick a layer under the glass." :
		"Pause the last layer. Add it back to restore its settings.";
	if (hit.type == Help) return "Find help for any native setting by group and label.";
	if (hit.type == More) return "Open a native group below Glass Studio.";
	if (hit.type == Shortcut) {
		switch (hit.index) {
		case Letters: return SettingHelp(P_LIQUID_LETTERS).description;
		case Layers: return SettingHelp(P_SLOT2).description;
		case Overrides: return SettingHelp(P_OV1_ON).description;
		case Motion: return SettingHelp(P_LIQUID).description;
		case Projection: return "Check the outline through the active camera and adjust Side thickness.";
		}
	}
	return "Pick a layer below in Effect Controls. Shift-drag sliders to fine-tune.";
}

static int LayerCountFor(PF_ParamDef* params[], const Context& context)
{
	return VisibleLayers(params[IndexOf(P_LAYER_COUNT)]->u.pd.value, context.slots);
}

static void MergeMark(Canvas& c, float x, float y)
{
	// A single silhouette keeps the liquid join visible at small sizes.
	DRAWBOT_PathP path(c.s->supplier_suiteP, c.supplier);
	x += c.ox; y += c.oy;
	const DRAWBOT_PointF32 points[] = { {x, y - 7}, {x + 5, y + 2}, {x + 9, y - 4},
		{x + 13, y - 1}, {x + 13, y + 5}, {x + 7, y + 5}, {x, y + 5}, {x - 2, y + 2}, {x, y - 3} };
	DRAWBOT_ErrorToException(c.s->path_suiteP->MoveTo(path, points[0].x, points[0].y));
	for (int i : { 1, 4, 7 }) {
		const auto end = (i + 2) % 9;
		DRAWBOT_ErrorToException(c.s->path_suiteP->BezierTo(path, &points[i], &points[i + 1], &points[end]));
	}
	DRAWBOT_ErrorToException(c.s->path_suiteP->Close(path));
	auto color = Colour(BlueLight);
	DRAWBOT_BrushP brush(c.s->supplier_suiteP, c.supplier, &color);
	DRAWBOT_ErrorToException(c.s->surface_suiteP->FillPath(c.surface, brush, path, kDRAWBOT_FillType_Default));
}

static PF_Err Draw(PF_InData* in, PF_ParamDef* params[], PF_EventExtra* e, float w, int page, int layers)
{
	Canvas c(in, e);
	if (!c) return PF_Err_NONE;
	DRAWBOT_SaveAndRestoreStateStack restore(c.s->surface_suiteP, c.surface);
	DRAWBOT_Rect32 clip = { (int)c.ox, (int)c.oy, (int)w, kHeight };
	DRAWBOT_ErrorToException(c.s->surface_suiteP->Clip(c.surface, c.supplier, &clip));
	c.Rect({ 0, 0, w, kHeight }, Ink);
	float core[kCoreCount];
	Core(params, core);
	const Box hero = Hero();
	const bool text = state.context.text, liquid = params[IndexOf(P_LIQUID_LETTERS)]->u.bd.value != 0;
	const float bx[] = { 0.40f, 0.60f }, by[] = { 0.5f, 0.5f };
	if (!state.preview.Ensure(core, text, liquid))
		return PF_Err_INTERNAL_STRUCT_DAMAGED;
	c.Image(state.preview.pixels, kPreviewWidth, kPreviewHeight, hero.x, hero.y);
	c.Round(hero, 8, Border, true);
	const auto help = HelpBox(w);
	c.Label(w < 265 ? "Studio" : "Glass Studio", 148, 29, Text, 13, help.x - 152);
	c.Round(help, 10, state.hover.type == Help ? Border : Surface);
	c.Label(w < 320 ? "\xe2\x93\x98" : "\xe2\x93\x98 Help", help.x + 7, help.y + 15, Text, 12, help.w - 12);
	int active = -1;
	for (int i = 0; i < kLookCount && active < 0; i++) if (MatchesLook(i, core)) active = i;
	c.Label(active < 0 ? "Custom" : kLooks[active].name, 148, 45, Muted, 10, w - 164);
	const auto suggest = SuggestionBox(w);
	const auto caption = std::string(w >= 320 ? "Try " : "") + kLooks[state.context.suggestion].name;
	c.Round(suggest, 9, state.hover.type == Suggestion ? Border : Surface);
	c.Label(caption.c_str(), suggest.x + 7, suggest.y + 16, Text, 10, suggest.w - 13);
	for (int side : { -1, 1 }) {
		const auto arrow = Arrow(side, w);
		const bool enabled = PageAt(page, side) != page;
		c.Round({ arrow.x, arrow.y + 12, arrow.w, 27 }, 5, enabled ? Surface : Ink);
		c.Label(side < 0 ? "\xe2\x80\xb9" : "\xe2\x80\xba", arrow.x + 4, arrow.y + 28, enabled ? Text : Border, 12, 12);
	}
	for (int i = 0; i < kVisibleLooks && page * kVisibleLooks + i < kLookCount; i++) {
		const int n = kLookOrder[page * kVisibleLooks + i];
		const auto box = LookBox(i, w), thumb = Thumbnail(box);
		const int tw = (int)thumb.w, th = (int)thumb.h;
		if (state.thumbWidth[n] != tw) {
			float look[kCoreCount];
			ApplyLook(n, look);
			if (Preview(look, tw, th, bx, by, state.thumbs[n], nullptr, false, true, n)) return PF_Err_INTERNAL_STRUCT_DAMAGED;
			state.thumbWidth[n] = tw;
		}
		c.Round(box, 7, Surface);
		c.Image(state.thumbs[n], tw, th, thumb.x, thumb.y);
		c.Round(box, 7, n == active ? Blue : state.hover == Hit{ LookCard, n } ? Muted : Border, true);
		c.Label(kLooks[n].name, box.x + 4, box.y + 46, Text, 10, box.w - 8);
	}
	for (int i = 0; i <= kLastPage; i++) {
		const auto dot = PageDot(i, w);
		c.Round({ dot.x + 5, dot.y + 5, 6, 6 }, 3, page == i ? BlueLight : Muted);
	}
	const char* labels[] = { "Frost", "Lens", "Edge width", "Shine" };
	for (int i = 0; i < 4; i++) {
		const int index = IndexOf(kSliderIds[i]);
		const Row& row = kRows[index - 1];
		const auto box = RowBox(i, w), track = Track(box);
		const float value = Value(row, *params[index]), fill = Fraction(row, value) * track.w;
		const bool modified = std::fabs(value - row.dflt) > 0.0001f;
		c.Label(labels[i], box.x, box.y + 14, Text, 13, 75);
		c.Round(track, 2, Border);
		if (fill >= 1) c.Round({ track.x, track.y, fill, track.h }, 2, Blue);
		c.Round({ track.x + fill - 4, track.y - 2, 8, 8 }, 4, 0xf7f8fa);
		char number[36];
		std::snprintf(number, sizeof number, "%.*f%s", row.prec, value, i == 0 || i == 2 ? " px" : "");
		c.Label(number, box.x + box.w, box.y + 14, modified ? BlueLight : Muted, 12, 45, true);
	}
	for (int i = 0; i < kSignalCount; i++) if (state.context.has(Signal(i))) {
		const auto box = ShortcutBox(Signal(i), w, state.context);
		const bool fused = i == Letters && liquid;
		c.Round(box, 8, state.hover == Hit{ Shortcut, i } ? Border : Surface);
		c.Label(i == Overrides && box.w < 51 ? "Override" : kSignalNames[i], box.x + 4, box.y + 11,
			fused ? BlueLight : Text, 10, box.w - 6);
	}
	if (layers > 0) {
		for (int side : { 1, -1 }) {
			const auto box = CountBox(side);
			const bool enabled = side > 0 ? layers < kSlots : layers > 1;
			c.Round(box, 7, state.hover == Hit{ LayerCount, side } ? Border : Surface);
			c.Label(side > 0 ? "+ Add layer" : "\xe2\x88\x92 Remove", box.x + 5, box.y + 17, enabled ? Text : Muted, 10, box.w - 8);
		}
		const auto count = std::to_string(layers);
		c.Label(count.c_str(), 161, 273, Text, 11, 10);
		MergeMark(c, 172, 269);
	}
	const auto more = MoreBox(w), status = StatusBox(w);
	c.Round(more, 7, state.hover.type == More ? Border : Surface);
	c.Label("More", more.x + 6, more.y + 17, Text, 10, more.w - 10);
	c.Rect(status, Surface);
	c.Rect({ 0, status.y, w, 1 }, Border);
	c.Label(HoverHelp(state.hover, state.context).c_str(), 16, status.y + 18, Muted, 10, w - 32);
	c.Label("by CG Sudo \xc2\xb7", 16, 336, Muted, 10, 69);
	c.Label("GitHub", LinkBox(0).x, 336, state.hover == Hit{ Link, 0 } ? Text : BlueLight, 10, LinkBox(0).w);
	c.Label("\xc2\xb7", 131, 336, Muted, 10, 6);
	c.Label("LinkedIn", LinkBox(1).x, 336, state.hover == Hit{ Link, 1 } ? Text : BlueLight, 10, LinkBox(1).w);
	e->evt_out_flags |= PF_EO_HANDLED_EVENT;
	return PF_Err_NONE;
}

static bool SyncContext(PF_InData* in, PF_ParamDef* params[])
{
	if (state.owner != in->effect_ref) {
		state.owner = in->effect_ref;
		state.openTopic = 0;
		state.hover = {};
		state.context = {};
		state.nextContextRead = 0;
	}
	const auto now = GetTickCount64();
	if (now < state.nextContextRead) return false;
	state.nextContextRead = now + 400;
	const Context next = ReadContext(in, LayerLimit(params[IndexOf(P_LAYER_COUNT)]->u.pd.value));
	if (state.context == next) return false;
	state.context = next;
	state.hover = {};
	return true;
}

static PF_Err Event(PF_InData* in, PF_OutData* out, PF_ParamDef* params[], PF_EventExtra* e)
{
	const bool premiere = in->appl_id == kAppID_Premiere;
	if (!gStudio || !e || !e->contextH || !*e->contextH || (*e->contextH)->w_type != PF_Window_EFFECT) return PF_Err_NONE;
	auto& page = (*e->contextH)->plugin_state[0];
	if (e->e_type == PF_Event_NEW_CONTEXT) { page = 0; return PF_Err_NONE; }
	if (!params) return PF_Err_NONE;
	const auto frame = e->effect_win.current_frame;
	if (!premiere && gPlugin && e->effect_win.area == PF_EA_PARAM_TITLE) {
		for (int i = 0; i < kSlots; i++) if (e->effect_win.index == IndexOf(SlotId(i))) {
			const float w = float(frame.right - frame.left), h = float(frame.bottom - frame.top);
			const bool expanded = w >= 110;
			const Box toggle{ std::max(0.f, w - (expanded ? 62.f : 17.f)), 0, expanded ? 62.f : 17.f, h };
			const auto overToggle = [&](PF_Point pt) { return toggle.contains(float(pt.h - frame.left), float(pt.v - frame.top)); };
			if (e->e_type == PF_Event_DRAW) {
				Canvas c(in, e);
				if (!c || w <= 0 || h <= 0) return PF_Err_NONE;
				c.Rect({0, 0, w, h}, Ink);
				const auto label = "Layer " + std::to_string(i + 1);
				c.Label(label.c_str(), 2, h / 2 + 4, Text, 11, std::max(0.f, toggle.x - 3));
				const bool on = OverrideEnabled(params, i);
				c.Round({ toggle.x + 2, h / 2 - 5, 10, 10 }, 2, on ? BlueLight : Muted, !on);
				if (expanded) c.Label("Override", toggle.x + 16, h / 2 + 4, Text, 10, 45);
				e->evt_out_flags |= PF_EO_HANDLED_EVENT;
			} else if (e->e_type == PF_Event_ADJUST_CURSOR && overToggle(e->u.adjust_cursor.screen_point)) {
				e->u.adjust_cursor.set_cursor = PF_Cursor_FINGER_POINTER;
				e->evt_out_flags |= PF_EO_HANDLED_EVENT;
			} else if (e->e_type == PF_Event_DO_CLICK && overToggle(e->u.do_click.screen_point)) {
				const int id = OverrideTopic(i) + 1;
				const bool on = !OverrideEnabled(params, i);
				if (on) {
					state.owner = in->effect_ref;
					state.openTopic = OverrideTopic(i);
				}
				return Refresh(in, out, e, SetValue(RowFor(id), *params[IndexOf(id)], on));
			}
			return PF_Err_NONE;
		}
	}
	if (e->effect_win.index != IndexOf(P_LOOK) || e->effect_win.area != PF_EA_CONTROL) return PF_Err_NONE;

	static constexpr const char* events[] = { "new context", "activate", "click", "drag", "draw", "deactivate",
		"close context", "idle", "obsolete keydown", "adjust cursor", "keydown", "mouse exited" };
	static constexpr const char* targets[] = { "none", "look", "page", "control", "help", "more", "shortcut", "suggestion", "layers", "link" };
	static_assert(_countof(events) == PF_Event_NUM_EVENTS && _countof(targets) == Link + 1);
	auto crumb = CommandCrumb(PF_Cmd_EVENT, in);
	crumb.command = "Glass Studio";
	crumb.event = e->e_type >= 0 && e->e_type < PF_Event_NUM_EVENTS ? events[e->e_type] : "unknown";
	const auto record = [&](Hit hit) {
		crumb.hit = targets[hit.type];
		crumb.hitIndex = hit.index;
		glass_log::Record(crumb);
	};
	record(state.hover);
	const float w = PanelWidth(float(frame.right - frame.left));
	const auto layers = [&] { return premiere ? 0 : LayerCountFor(params, state.context); };
	page = PageAt(int(page), 0);
	const auto at = [&](const PF_Point& p) {
		return HitTest(float(p.h - frame.left), float(p.v - frame.top), w, int(page), state.context, layers());
	};

	if (e->e_type == PF_Event_DRAW) {
		SyncContext(in, params);
		return Draw(in, params, e, w, int(page), layers());
	}
	if (e->e_type == PF_Event_IDLE) {
		if (state.owner == in->effect_ref && SyncContext(in, params)) return Refresh(in, out, e, false);
		return PF_Err_NONE;
	}
	if (e->e_type == PF_Event_MOUSE_EXITED && state.owner == in->effect_ref && state.hover.type != None) {
		state.hover = {};
		return Refresh(in, out, e, false);
	}
	if (e->e_type == PF_Event_ADJUST_CURSOR) {
		const bool updated = SyncContext(in, params);
		Hit hit = at(e->u.adjust_cursor.screen_point);
		record(hit);
		e->u.adjust_cursor.set_cursor = hit.type == None ? PF_Cursor_ARROW :
			hit.type == Control ? PF_Cursor_RESIZE_HORIZONTAL : PF_Cursor_FINGER_POINTER;
		e->evt_out_flags |= PF_EO_HANDLED_EVENT;
		if (!updated && hit == state.hover) return PF_Err_NONE;
		state.hover = hit;
		return Refresh(in, out, e, false);
	}
	if (e->e_type != PF_Event_DO_CLICK && e->e_type != PF_Event_DRAG) return PF_Err_NONE;

	auto& click = e->u.do_click;
	const float x = float(click.screen_point.h - frame.left), y = float(click.screen_point.v - frame.top);
	// Only a running slider drag owns a continuation.
	const bool first = e->e_type == PF_Event_DO_CLICK && !(premiere && click.send_drag && click.continue_refcon[0]);
	if (first) SyncContext(in, params);
	Hit hit = first ? at(click.screen_point) : Hit{ Control, int(click.continue_refcon[0]) - 1 };
	if (hit.type == None || (hit.type == Control && (hit.index < 0 || hit.index >= _countof(kSliderIds)))) return PF_Err_NONE;
	record(hit);
	state.hover = hit;
	switch (hit.type) {
	case Page:
		page = hit.index;
		state.hover = {};
		out->out_flags |= PF_OutFlag_REFRESH_UI;
		return Refresh(in, out, e, false);
	case LayerCount: {
		if (!state.context.slotsKnown && params[IndexOf(P_LAYER_COUNT)]->u.pd.value <= 1) {
			Info("Layers", "The host could not read the current layer pickers. Check the AE log for missing suites.");
			break;
		}
		const int count = layers() + hit.index;
		auto& param = *params[IndexOf(P_LAYER_COUNT)];
		state.openTopic = count > 1 ? P_T_GROUP : P_T_SHAPE;
		state.nextContextRead = 0;
		return Refresh(in, out, e, SetValue(RowFor(P_LAYER_COUNT), param, float(count + 1)), true);
	}
	case Link: {
		const wchar_t* urls[] = { L"https://github.com/CGSudo/liquid-glass-for-adobe", L"https://www.linkedin.com/in/cgsudo/" };
		const auto result = reinterpret_cast<INT_PTR>(ShellExecuteW(PopupOwner(), L"open", urls[hit.index], nullptr, nullptr, SW_SHOWNORMAL));
		if (result <= 32) glass_log::Write(Level::Warn, "Studio link: ShellExecuteW returned %lld", static_cast<long long>(result));
		break;
	}
	case LookCard:
	case Suggestion: {
		float core[kCoreCount];
		Core(params, core);
		if (!MatchesLook(hit.index, core)) {
			const auto err = ApplyLookToParams(params, hit.index);
			if (err) return err;
			return Refresh(in, out, e, true);
		}
		break;
	}
	case Help:
		NativeHelp();
		break;
	case More: {
		Popup popup;
		for (const int topic : kTopicOrder)
			if (IndexOf(topic) > 0) Popup::item(popup.menu, topic, RowFor(topic).label);
		if (const int topic = popup.show()) SelectTopic(topic, premiere);
		break;
	}
	case Shortcut:
		switch (hit.index) {
		case Letters: {
			auto& letters = *params[IndexOf(P_LIQUID_LETTERS)];
			return Refresh(in, out, e, SetValue(RowFor(P_LIQUID_LETTERS), letters, !letters.u.bd.value));
		}
		case Layers: SelectTopic(P_T_GROUP, premiere); break;
		case Overrides: {
			Popup popup;
			for (int i = 0; i < kSlots; i++) if (state.context.slots & (1u << i)) {
				const int topic = P_T_OV1 + i * kOverrideRows, enabled = IndexOf(topic + 1);
				Popup::item(popup.menu, topic, RowFor(topic).label, params[enabled]->u.bd.value != 0);
			}
			if (const int topic = popup.show()) SelectTopic(topic, premiere);
			break;
		}
		case Motion: SelectTopic(P_T_LIQUID, premiere); break;
		case Projection:
			Info("3D glass", "Check the outline through the active camera. Side thickness adds visible depth.");
			SelectTopic(P_T_EXTRA, premiere);
			break;
		}
		break;
	case Control: {
		const int index = IndexOf(kSliderIds[hit.index]);
		const auto& row = kRows[index - 1];
		const auto track = Track(RowBox(hit.index, w));
		auto& p = *params[index];
		const bool reset = first && click.num_clicks == 2, fine = (click.modifiers & PF_Mod_SHIFT_KEY) != 0;
		const float dx = first ? 0.f : x - click.continue_refcon[1] / 65536.f;
		const float value = SliderValue(row, Value(row, p), track, x, y, dx, first, fine, reset);
		click.continue_refcon[0] = hit.index + 1;
		click.continue_refcon[1] = A_intptr_t(x * 65536);
		click.send_drag = !click.last_time && !reset;
		return Refresh(in, out, e, SetValue(row, p, value));
	}
	default: break;
	}
	return Refresh(in, out, e, false, state.openTopic != 0);
}

}
