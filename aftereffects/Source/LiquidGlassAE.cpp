// Liquid Glass for Adobe: AE reads the layer outline and the composite below an idle-created helper.
// Raster inputs keep layer coordinates; backdrop sampling follows AE transforms and SmartFX origins.
// LG_BRIGHTNESS builds the AE-only luma-mask effect; the main binary also supports Premiere adjustment layers.
// SmartFX uses per-frame settings and per-thread scratch for Multi-Frame Rendering.
#include "AEConfig.h"
#include "AE_EffectUI.h"
#include <adobesdk/DrawbotSuite.h>
#include "entry.h"
#include "AEFX_SuiteHelper.h"
#include "PrSDKAESupport.h"
#include "AE_Effect.h"
#include "AE_EffectCB.h"
#include "AE_EffectCBSuites.h"
#include "AE_Macros.h"
#include "Param_Utils.h"
#include "AE_GeneralPlug.h"
#include "GlassHost.h"
#include "GlassConvert.h"
#include "GlassStudioModel.h"
#include "GlassSuites.h"
#include "GlassPremiereSDK.h"
#include <optional>

enum { MAJOR = LG_VERSION_MAJOR, MINOR = LG_VERSION_MINOR, BUG = LG_VERSION_PATCH, BUILD = 0 };
using glass_log::Level;
static AEGP_PluginID gPlugin = 0; // both written once in GLOBAL_SETUP, before any render thread exists
static SPBasicSuite* gBasic = nullptr;
static bool gStudio = false;

// Checkout ids of the extra layers in a smart render.
// CHECK_SLOT + i: Liquid layers slot i (1..7; slot 0 is CHECK_SHAPE). CHECK_LIQUID + slot * 16 + k: slot's shape k samples ago.
enum { CHECK_INPUT = 0, CHECK_SHAPE = 1, CHECK_BACK = 2, CHECK_LIQUID = 10, CHECK_SLOT = 200 };

static PF_Err About(PF_InData* in_data, PF_OutData* out_data)
{
	PF_SPRINTF(out_data->return_msg, "%s %d.%d.%d by CGSudo\rhttps://www.linkedin.com/in/cgsudo\rhttps://github.com/CGSudo/liquid-glass-for-adobe", LG_NAME, MAJOR, MINOR, BUG);
	return PF_Err_NONE;
}

static const char* SelectorName(PF_Cmd cmd)
{
	static constexpr const char* names[] = {
		"PF_Cmd_ABOUT", "PF_Cmd_GLOBAL_SETUP", "PF_Cmd_UNUSED_0", "PF_Cmd_GLOBAL_SETDOWN", "PF_Cmd_PARAMS_SETUP",
		"PF_Cmd_SEQUENCE_SETUP", "PF_Cmd_SEQUENCE_RESETUP", "PF_Cmd_SEQUENCE_FLATTEN", "PF_Cmd_SEQUENCE_SETDOWN",
		"PF_Cmd_DO_DIALOG", "PF_Cmd_FRAME_SETUP", "PF_Cmd_RENDER", "PF_Cmd_FRAME_SETDOWN", "PF_Cmd_USER_CHANGED_PARAM",
		"PF_Cmd_UPDATE_PARAMS_UI", "PF_Cmd_EVENT", "PF_Cmd_GET_EXTERNAL_DEPENDENCIES", "PF_Cmd_COMPLETELY_GENERAL",
		"PF_Cmd_QUERY_DYNAMIC_FLAGS", "PF_Cmd_AUDIO_RENDER", "PF_Cmd_AUDIO_SETUP", "PF_Cmd_AUDIO_SETDOWN",
		"PF_Cmd_ARBITRARY_CALLBACK", "PF_Cmd_SMART_PRE_RENDER", "PF_Cmd_SMART_RENDER", "PF_Cmd_RESERVED1",
		"PF_Cmd_RESERVED2", "PF_Cmd_RESERVED3", "PF_Cmd_GET_FLATTENED_SEQUENCE_DATA", "PF_Cmd_TRANSLATE_PARAMS_TO_PREFS",
		"PF_Cmd_RESERVED4", "PF_Cmd_SMART_RENDER_GPU", "PF_Cmd_GPU_DEVICE_SETUP", "PF_Cmd_GPU_DEVICE_SETDOWN"
	};
	static_assert(_countof(names) == PF_Cmd_NUM_CMDS);
	return cmd >= 0 && cmd < PF_Cmd_NUM_CMDS ? names[cmd] : "PF_Cmd_UNKNOWN";
}

static glass_log::Breadcrumb CommandCrumb(PF_Cmd cmd, const PF_InData* in)
{
	return { SelectorName(cmd), int(cmd), in ? int(in->width) : 0, in ? int(in->height) : 0,
		0, 0, 0, in ? int(in->num_params) : 0 };
}

static A_Err OnIdle(AEGP_GlobalRefcon, AEGP_IdleRefcon, A_long*);
static void RegisterIdle(PF_InData* in_data)
{
	GlassSuite<AEGP_RegisterSuite5> reg(in_data, kAEGPRegisterSuite, kAEGPRegisterSuiteVersion5);
	if (!reg) return;
	if (const A_Err err = reg->AEGP_RegisterIdleHook(gPlugin, OnIdle, nullptr))
		glass_log::Write(Level::Error, "PF_Cmd_GLOBAL_SETUP: AEGP_RegisterIdleHook returned %ld", long(err));
}

static PF_Err GlobalSetup(PF_InData* in_data, PF_OutData* out_data)
{
#ifdef LG_BRIGHTNESS
	if (in_data->appl_id == kAppID_Premiere) return PF_Err_INVALID_CALLBACK;
#endif
	if (!glass_log::Install(in_data->version.major, in_data->version.minor))
		glass_log::Write(Level::Warn, "PF_Cmd_GLOBAL_SETUP: crash capture unavailable");
	if (lg_param_count() != kCoreCount) {
		glass_log::Write(Level::Error, "engine and plug-in built from different versions (param count)");
		return PF_Err_INTERNAL_STRUCT_DAMAGED;
	}
	out_data->my_version = PF_VERSION(MAJOR, MINOR, BUG, PF_Stage_RELEASE, BUILD);
	// WIDE_TIME_INPUT: Liquid motion reads the shape at earlier times; AE then knows those frames feed this one.
	out_data->out_flags = PF_OutFlag_DEEP_COLOR_AWARE | PF_OutFlag_I_EXPAND_BUFFER | PF_OutFlag_CUSTOM_UI | PF_OutFlag_WIDE_TIME_INPUT;
	out_data->out_flags2 = PF_OutFlag2_PARAM_GROUP_START_COLLAPSED_FLAG | PF_OutFlag2_SUPPORTS_SMART_RENDER | PF_OutFlag2_FLOAT_COLOR_AWARE |
		PF_OutFlag2_I_MIX_GUID_DEPENDENCIES | PF_OutFlag2_SUPPORTS_THREADED_RENDERING | PF_OutFlag2_I_USE_3D_CAMERA;
	gStudio = StudioAvailable(in_data);
	if (!gStudio) out_data->out_flags &= ~PF_OutFlag_CUSTOM_UI;
	if (in_data->appl_id == kAppID_Premiere) {
		PremiereSetup(in_data);
		// Premiere has no GUID mixing, and Wobble changes with time alone.
		out_data->out_flags |= PF_OutFlag_NON_PARAM_VARY;
		GlassSuite<PF_PixelFormatSuite1> pf(in_data, kPFPixelFormatSuite, kPFPixelFormatSuiteVersion1);
		if (pf) {
			pf->ClearSupportedPixelFormats(in_data->effect_ref);
			pf->AddSupportedPixelFormat(in_data->effect_ref, PrPixelFormat_BGRA_4444_32f);
			pf->AddSupportedPixelFormat(in_data->effect_ref, PrPixelFormat_BGRA_4444_8u);
		}
	} else {
		out_data->out_flags |= PF_OutFlag_SEND_UPDATE_PARAMS_UI;
		GlassSuite<AEGP_UtilitySuite4> util(in_data, kAEGPUtilitySuite, kAEGPUtilitySuiteVersion4);
		if (util) {
			if (const A_Err err = util->AEGP_RegisterWithAEGP(nullptr, LG_NAME, &gPlugin))
				glass_log::Write(Level::Error, "PF_Cmd_GLOBAL_SETUP: AEGP_RegisterWithAEGP returned %ld", long(err));
			if (gPlugin) {
				gBasic = in_data->pica_basicP;
				RegisterIdle(in_data);
			}
		}
	}
	glass_log::Write(Level::Info, "PF_Cmd_GLOBAL_SETUP: host %s, effect API %d.%d", glass_log::hostVersion,
		in_data->version.major, in_data->version.minor);
	return PF_Err_NONE;
}

static float Ratio(const PF_RationalScale& r) { return r.den ? (float)r.num / r.den : 1.f; }

static bool OwnLayerType(AEGP_ObjectType type, AEGP_LayerFlags flags)
{
	return (type == AEGP_ObjectType_VECTOR || type == AEGP_ObjectType_TEXT || type == AEGP_ObjectType_AV) &&
		!(flags & (AEGP_LayerFlag_ADJUSTMENT_LAYER | AEGP_LayerFlag_NULL_LAYER));
}

static bool HasVideo(const PF_InData* in, const AEGP_LayerSuite6* ls, AEGP_LayerH layer, AEGP_ObjectType type)
{
	if (type != AEGP_ObjectType_AV) return type == AEGP_ObjectType_VECTOR || type == AEGP_ObjectType_TEXT;
	GlassSuite<AEGP_ItemSuite6> items(in, kAEGPItemSuite, kAEGPItemSuiteVersion6);
	AEGP_ItemH source = nullptr;
	AEGP_ItemFlags flags = 0;
	return items && !ls->AEGP_GetLayerSourceItem(layer, &source) && source &&
		!items->AEGP_GetItemFlags(source, &flags) && (flags & AEGP_ItemFlag_HAS_VIDEO);
}

static bool ReadBackdropMap(PF_InData* in, const AEGP_PFInterfaceSuite1* pfi, const AEGP_LayerSuite6* ls,
	AEGP_LayerH layer, AEGP_ObjectType type, AEGP_LayerFlags flags, const A_Time& time, double map[3][3])
{
	if (type != AEGP_ObjectType_AV) return true; // shape and text have already been transformed before effects
	GlassSuite<AEGP_ItemSuite6> items(in, kAEGPItemSuite, kAEGPItemSuiteVersion6);
	if (!items) return false;
	AEGP_ItemH source = nullptr;
	AEGP_ItemType sourceType = AEGP_ItemType_NONE;
	if (ls->AEGP_GetLayerSourceItem(layer, &source) || !source || items->AEGP_GetItemType(source, &sourceType)) return false;
	if ((flags & AEGP_LayerFlag_COLLAPSE) && sourceType != AEGP_ItemType_COMP) return true; // continuously rasterized vector footage
	A_Matrix4 layerMatrix = {};
	if (ls->AEGP_GetLayerToWorldXform(layer, &time, &layerMatrix)) return false;
	const double dx = Ratio(in->downsample_x), dy = Ratio(in->downsample_y);
	if (!(dx > 0 && dy > 0)) return false;
	if (!(flags & AEGP_LayerFlag_LAYER_IS_3D)) {
		BackdropMap(layerMatrix.mat, dx, dy, map);
		return true;
	}
	GlassSuite<AEGP_CompSuite1> comps(in, kAEGPCompSuite, kAEGPCompSuiteVersion1);
	if (!comps) return false;
	AEGP_CompH comp = nullptr;
	AEGP_ItemH compItem = nullptr;
	A_long width = 0, height = 0;
	if (ls->AEGP_GetLayerParentComp(layer, &comp) || comps->AEGP_GetItemFromComp(comp, &compItem) || items->AEGP_GetItemDimensions(compItem, &width, &height)) return false;
	AEGP_LayerH camera = nullptr;
	A_Matrix4 cameraMatrix = {};
	A_FpLong zoom = 0;
	if (pfi->AEGP_GetEffectCamera(in->effect_ref, &time, &camera)) return false;
	if (camera) {
		GlassSuite<AEGP_StreamSuite1> streams(in, kAEGPStreamSuite, kAEGPStreamSuiteVersion1);
		AEGP_StreamVal value = {};
		if (!streams || ls->AEGP_GetLayerToWorldXform(camera, &time, &cameraMatrix) ||
			streams->AEGP_GetLayerStreamValue(camera, AEGP_LayerStream_ZOOM, AEGP_LTimeMode_CompTime, &time, FALSE, &value, nullptr)) return false;
		zoom = value.one_d;
	} else {
		GlassSuite<AEGP_CameraSuite1> cameras(in, kAEGPCameraSuite, kAEGPCameraSuiteVersion1);
		if (!cameras || cameras->AEGP_GetDefaultCameraDistanceToImagePlane(comp, &zoom)) return false;
		for (int i = 0; i < 4; i++) cameraMatrix.mat[i][i] = 1;
		cameraMatrix.mat[3][0] = width * 0.5;
		cameraMatrix.mat[3][1] = height * 0.5;
		cameraMatrix.mat[3][2] = -zoom;
	}
	// shortcut: camera projection assumes square pixels; add pixel-aspect conversion when validating anamorphic comps.
	return zoom > 0 && CameraBackdropMap(layerMatrix.mat, cameraMatrix.mat, zoom, width, height, dx, dy, map);
}

// An ordinary AV layer can't see what's under it, but an effect on an adjustment layer can. So applying the effect also puts a
// small adjustment layer right below (an empty shape layer, so no Solid lands in the project), and the render reads through it.
#define LG_BACKDROP_LAYER "Liquid Glass backdrop"

// True if this is the backdrop layer. Wide name compare, no conversions: the name is ours and plain ASCII.
static bool IsBackdropLayer(const AEGP_LayerSuite6* ls, const AEGP_MemorySuite1* mem, AEGP_LayerH l)
{
	AEGP_MemHandle name = nullptr;
	if (ls->AEGP_GetLayerName(gPlugin, l, &name, nullptr) || !name) return false;
	const A_UTF16Char* p = nullptr;
	mem->AEGP_LockMemHandle(name, (void**)&p);
	const char* want = LG_BACKDROP_LAYER;
	bool same = p != nullptr;
	for (int i = 0; same; i++) {
		if (p[i] != (A_UTF16Char)want[i]) same = false;
		if (!want[i]) break;
	}
	mem->AEGP_UnlockMemHandle(name);
	mem->AEGP_FreeMemHandle(name);
	return same;
}

// Right below the layer.
static void MakeBackdropLayer(const PF_InData* in_data, const AEGP_LayerSuite6* ls, AEGP_CompH comp, AEGP_LayerH layer)
{
	GlassSuite<AEGP_CompSuite6> cs(in_data, kAEGPCompSuite, kAEGPCompSuiteVersion6);
	GlassSuite<AEGP_EffectSuite1> fx(in_data, kAEGPEffectSuite, kAEGPEffectSuiteVersion1);
	GlassSuite<AEGP_UtilitySuite4> util(in_data, kAEGPUtilitySuite, kAEGPUtilitySuiteVersion4);
	if (!cs || !fx || !util || util->AEGP_StartUndoGroup("Liquid Glass")) return;
	// A new layer takes the selection, which would swap the Effect Controls panel away from the layer the user is working on.
	GlassSuite<AEGP_CollectionSuite2> coll(in_data, kAEGPCollectionSuite, kAEGPCollectionSuiteVersion2);
	AEGP_Collection2H selected = nullptr;
	if (coll) cs->AEGP_GetNewCollectionFromCompSelection(gPlugin, comp, &selected);
	AEGP_LayerH helper = nullptr;
	A_Err e = cs->AEGP_CreateVectorLayerInComp(comp, &helper);
	if (!e && helper) {
		const char* name = LG_BACKDROP_LAYER;
		A_UTF16Char wide[64] = {};
		for (int i = 0; name[i]; i++) wide[i] = (A_UTF16Char)name[i];
		ls->AEGP_SetLayerName(helper, wide);
		ls->AEGP_SetLayerFlag(helper, AEGP_LayerFlag_ADJUSTMENT_LAYER, TRUE);
		ls->AEGP_SetLayerFlag(helper, AEGP_LayerFlag_SHY, TRUE);
		AEGP_InstalledEffectKey key = AEGP_InstalledEffectKey_NONE;
		while (!fx->AEGP_GetNextInstalledEffect(key, &key) && key != AEGP_InstalledEffectKey_NONE) {
			A_char match[AEGP_MAX_EFFECT_MATCH_NAME_SIZE + 1] = {};
			if (!fx->AEGP_GetEffectMatchName(key, match) && !std::strcmp(match, "ADBE Slider Control")) {
				AEGP_EffectRefH slider = nullptr;
				e = fx->AEGP_ApplyEffect(gPlugin, helper, key, &slider);
				if (e) glass_log::Write(Level::Error, "backdrop conversion: AEGP_ApplyEffect returned %ld", long(e));
				if (slider) fx->AEGP_DisposeEffect(slider);
				break;
			}
		}
		// The new layer went on top, pushing this one down one.
		A_long at = 0;
		ls->AEGP_GetLayerIndex(layer, &at);
		e = ls->AEGP_ReorderLayer(helper, at);
		if (e) glass_log::Write(Level::Error, "backdrop conversion: AEGP_ReorderLayer returned %ld", long(e));
	} else glass_log::Write(Level::Error, "backdrop conversion: AEGP_CreateVectorLayerInComp returned %ld, layer=%p", long(e), helper);
	if (selected) {
		cs->AEGP_SetSelection(comp, selected);
		coll->AEGP_DisposeCollection(selected);
	}
	util->AEGP_EndUndoGroup();
}

// Layers the effect was just applied to, waiting for the next idle. UI thread only: SEQUENCE_SETUP and the idle hook both run there.
struct NewGlass {
	A_long compItem;
	AEGP_LayerIDVal layer;
};
static std::vector<NewGlass> gNewGlass;

// Hides the built-in shape controls of this effect on the layer: they mean nothing when the layer itself is the shape.
static void HideShapeControls(const PF_InData* in_data, AEGP_LayerH layer)
{
	GlassSuite<AEGP_LayerSuite6> ls(in_data, kAEGPLayerSuite, kAEGPLayerSuiteVersion6);
	if (!ls) return;
	AEGP_ObjectType type = AEGP_ObjectType_NONE;
	ls->AEGP_GetLayerObjectType(layer, &type);
	GlassSuite<AEGP_EffectSuite1> fx(in_data, kAEGPEffectSuite, kAEGPEffectSuiteVersion1);
	GlassSuite<AEGP_StreamSuite1> ss(in_data, kAEGPStreamSuite, kAEGPStreamSuiteVersion1);
	GlassSuite<AEGP_DynamicStreamSuite2> ds(in_data, kAEGPDynamicStreamSuite, kAEGPDynamicStreamSuiteVersion2);
	if (!fx || !ss || !ds) return;
	A_long effects = 0;
	if (fx->AEGP_GetLayerNumEffects(layer, &effects)) return;
	for (A_long i = 0; i < effects; i++) {
		AEGP_EffectRefH ref = nullptr;
		if (fx->AEGP_GetLayerEffectByIndex(gPlugin, layer, i, &ref) || !ref) continue;
		AEGP_InstalledEffectKey key = AEGP_InstalledEffectKey_NONE;
		A_char match[AEGP_MAX_EFFECT_MATCH_NAME_SIZE + 1] = {};
		if (!fx->AEGP_GetInstalledKeyFromLayerEffect(ref, &key) && !fx->AEGP_GetEffectMatchName(key, match) && !std::strcmp(match, LG_MATCH)) {
			const auto hide = [&](int from, int to) {
				for (int id = from; id <= to; id++) {
					AEGP_StreamRefH st = nullptr;
					if (ss->AEGP_GetNewEffectStreamByIndex(gPlugin, ref, IndexOf(id), &st) || !st) continue;
					ds->AEGP_SetDynamicStreamFlag(st, AEGP_DynStreamFlag_HIDDEN, FALSE, TRUE);
					ss->AEGP_DisposeStream(st);
				}
			};
			hide(P_T_SHAPE, P_E_SHAPE2);
			hide(P_FOLLOW, P_FOLLOW);
			hide(P_T_ANIM, P_E_ANIM);
			if (type != AEGP_ObjectType_TEXT) hide(P_LIQUID_LETTERS, P_LIQUID_LETTERS);
		}
		fx->AEGP_DisposeEffect(ref);
	}
}

// Moves the glass to an adjustment layer above the art (see GlassConvert.h). False if the script didn't report "ok".
static bool ConvertToAdjustment(PF_InData* host, const AEGP_MemorySuite1* mem, const NewGlass& g)
{
	GlassSuite<AEGP_UtilitySuite4> util(host, kAEGPUtilitySuite, kAEGPUtilitySuiteVersion4);
	if (!util) return false;
	const std::string js = ConvertScript(g.compItem, g.layer, LG_MATCH, P_SHAPE_LAYER, P_MERGE, P_LIQUID_LETTERS, P_SLOT2, P_LAYER_COUNT);
	AEGP_MemHandle result = nullptr, error = nullptr;
	const A_Err e = util->AEGP_ExecuteScript(gPlugin, js.c_str(), FALSE, &result, &error);
	if (e) glass_log::Write(Level::Error, "adjustment conversion: AEGP_ExecuteScript returned %ld", long(e));
	bool ok = false;
	if (result) {
		void* p = nullptr;
		mem->AEGP_LockMemHandle(result, &p);
		ok = !e && p && std::strcmp(static_cast<const char*>(p), "ok") == 0;
		mem->AEGP_UnlockMemHandle(result);
		mem->AEGP_FreeMemHandle(result);
	}
	if (error) {
		void* p = nullptr;
		mem->AEGP_LockMemHandle(error, &p);
		if (p && *static_cast<const char*>(p)) glass_log::Write(Level::Error, "conversion script error: %.500s", static_cast<const char*>(p));
		mem->AEGP_UnlockMemHandle(error);
		mem->AEGP_FreeMemHandle(error);
	}
	if (!ok && !e) glass_log::Write(Level::Warn, "conversion did not report ok; trying the backdrop layer");
	return ok;
}

// Nothing else is running here, so changing the project is safe. Ids, not handles: the layer may be gone by now (undo, project closed).
static A_Err OnIdle(AEGP_GlobalRefcon, AEGP_IdleRefcon, A_long*)
try {
	glass_log::PrepareThread();
	glass_log::Record({ "AEGP idle" });
	if (gNewGlass.empty() || !gBasic) return A_Err_NONE;
	const std::vector<NewGlass> todo = std::move(gNewGlass);
	gNewGlass.clear();
	glass_log::Write(Level::Debug, "AEGP idle: processing %zu queued conversions", todo.size());
	PF_InData host = {}; // the suite helpers only read the suite pointer from it
	host.pica_basicP = gBasic;
	GlassSuite<AEGP_ProjSuite5> ps(&host, kAEGPProjSuite, kAEGPProjSuiteVersion5);
	GlassSuite<AEGP_ItemSuite6> is(&host, kAEGPItemSuite, kAEGPItemSuiteVersion6);
	GlassSuite<AEGP_CompSuite1> cs(&host, kAEGPCompSuite, kAEGPCompSuiteVersion1);
	GlassSuite<AEGP_LayerSuite6> ls(&host, kAEGPLayerSuite, kAEGPLayerSuiteVersion6);
	GlassSuite<AEGP_MemorySuite1> mem(&host, kAEGPMemorySuite, kAEGPMemorySuiteVersion1);
	if (!ps || !is || !cs || !ls || !mem) return A_Err_NONE;
	AEGP_ProjectH project = nullptr;
	if (ps->AEGP_GetProjectByIndex(0, &project) || !project) return A_Err_NONE;
	for (const NewGlass& g : todo) {
		AEGP_ItemH item = nullptr;
		is->AEGP_GetFirstProjItem(project, &item);
		for (; item; ) {
			A_long id = 0;
			if (!is->AEGP_GetItemID(item, &id) && id == g.compItem) break;
			AEGP_ItemH next = nullptr;
			if (is->AEGP_GetNextProjItem(project, item, &next)) next = nullptr;
			item = next;
		}
		AEGP_CompH comp = nullptr;
		AEGP_LayerH layer = nullptr;
		if (!item || cs->AEGP_GetCompFromItem(item, &comp) || !comp || ls->AEGP_GetLayerFromLayerID(comp, g.layer, &layer) || !layer) { continue; }
		AEGP_ObjectType type = AEGP_ObjectType_NONE;
		AEGP_LayerFlags flags = 0;
		if (ls->AEGP_GetLayerObjectType(layer, &type) || ls->AEGP_GetLayerFlags(layer, &flags) ||
			!OwnLayerType(type, flags) || !HasVideo(&host, ls.get(), layer, type)) continue;
		A_long at = 0, count = 0;
		AEGP_LayerH below = nullptr;
		if (ls->AEGP_GetLayerIndex(layer, &at) || ls->AEGP_GetCompNumLayers(comp, &count)) continue;
		if (at + 1 < count && !ls->AEGP_GetCompLayerByIndex(comp, at + 1, &below) && below && IsBackdropLayer(ls.get(), mem.get(), below)) continue;
		A_long width = 0, height = 0;
		is->AEGP_GetItemDimensions(item, &width, &height);
		glass_log::Breadcrumb conversion{ "adjustment conversion" };
		conversion.compWidth = width;
		conversion.compHeight = height;
#ifndef LG_BRIGHTNESS
		glass_log::Record(conversion);
		if (ConvertToAdjustment(&host, mem.get(), g)) continue;
#endif
		conversion.command = "backdrop conversion";
		glass_log::Record(conversion);
		MakeBackdropLayer(&host, ls.get(), comp, layer); // fallback, and the Brightness effect (its mask comes from the layer itself)
		HideShapeControls(&host, layer);
	}
	return A_Err_NONE;
} catch (PF_Err& e) {
	glass_log::Write(Level::Error, "AEGP idle: PF_Err %ld", long(e));
	return e;
} catch (...) {
	glass_log::Write(Level::Error, "AEGP idle: unexpected C++ exception");
	return PF_Err_OUT_OF_MEMORY;
}

// Only notes the layer. From inside this call a script locks up the script engine, touching the effect's streams stalls, and a
// new layer never reaches the render threads' copy of the project.
static PF_Err SequenceSetup(PF_InData* in_data, PF_OutData* out_data)
{
	if (in_data->appl_id == kAppID_Premiere || !in_data->effect_ref || !gPlugin) return PF_Err_NONE;
	GlassSuite<AEGP_PFInterfaceSuite1> pfi(in_data, kAEGPPFInterfaceSuite, kAEGPPFInterfaceSuiteVersion1);
	GlassSuite<AEGP_LayerSuite6> ls(in_data, kAEGPLayerSuite, kAEGPLayerSuiteVersion6);
	GlassSuite<AEGP_CompSuite1> cs(in_data, kAEGPCompSuite, kAEGPCompSuiteVersion1);
	GlassSuite<AEGP_ItemSuite6> is(in_data, kAEGPItemSuite, kAEGPItemSuiteVersion6);
	if (!pfi || !ls || !cs || !is) return PF_Err_NONE;
	AEGP_LayerH layer = nullptr;
	AEGP_ObjectType type = AEGP_ObjectType_NONE;
	AEGP_LayerFlags flags = 0;
	if (pfi->AEGP_GetEffectLayer(in_data->effect_ref, &layer) || !layer || ls->AEGP_GetLayerObjectType(layer, &type) || ls->AEGP_GetLayerFlags(layer, &flags)) return PF_Err_NONE;
	if (!OwnLayerType(type, flags) || !HasVideo(in_data, ls.get(), layer, type)) return PF_Err_NONE;
	AEGP_CompH comp = nullptr;
	AEGP_ItemH item = nullptr;
	NewGlass g = {};
	if (ls->AEGP_GetLayerParentComp(layer, &comp) || cs->AEGP_GetItemFromComp(comp, &item) || is->AEGP_GetItemID(item, &g.compItem) || ls->AEGP_GetLayerID(layer, &g.layer)) return PF_Err_NONE;
	A_long width = 0, height = 0;
	if (!is->AEGP_GetItemDimensions(item, &width, &height)) {
		auto crumb = CommandCrumb(PF_Cmd_SEQUENCE_SETUP, in_data);
		crumb.compWidth = width;
		crumb.compHeight = height;
		glass_log::Record(crumb);
	}
	gNewGlass.push_back(g);
	return PF_Err_NONE;
}

// What's under the glass: the input of the effect on the nearest backdrop layer below, as 8-bit ARGB in comp pixels.
// Held by a frame receipt until this goes out of scope. ok = false for any other layer type, or with no backdrop layer.
struct UnderFrame {
	PF_InData* id;
	std::optional<GlassSuite<AEGP_RenderSuite4>> render;
	AEGP_FrameReceiptH receipt = nullptr;
	World world;
	bool ok = false;
	bool ownLayer = false, textLayer = false, unsupported = false;
	double map[3][3] = { {1, 0, 0}, {0, 1, 0}, {0, 0, 1} };

	explicit UnderFrame(PF_InData* in) : id(in)
	{
		if (!gPlugin || id->appl_id == kAppID_Premiere) return;
		GlassSuite<AEGP_PFInterfaceSuite1> pfi(id, kAEGPPFInterfaceSuite, kAEGPPFInterfaceSuiteVersion1);
		GlassSuite<AEGP_LayerSuite6> ls(id, kAEGPLayerSuite, kAEGPLayerSuiteVersion6);
		if (!pfi || !ls) return; // AE still provides the adjustment layer input and the layer pickers.
		AEGP_LayerH layer = nullptr;
		AEGP_ObjectType type = AEGP_ObjectType_NONE;
		AEGP_LayerFlags flags = 0;
		if (pfi->AEGP_GetEffectLayer(id->effect_ref, &layer) || !layer || ls->AEGP_GetLayerObjectType(layer, &type) || ls->AEGP_GetLayerFlags(layer, &flags)) return;
		if (flags & AEGP_LayerFlag_ADJUSTMENT_LAYER) return;
		if (!OwnLayerType(type, flags) || !HasVideo(id, ls.get(), layer, type)) { unsupported = true; return; }
		ownLayer = true;
		textLayer = type == AEGP_ObjectType_TEXT;
		A_Time time = {};
		if (pfi->AEGP_ConvertEffectToCompTime(id->effect_ref, id->current_time, id->time_scale, &time) ||
			!ReadBackdropMap(id, pfi.get(), ls.get(), layer, type, flags, time, map)) return;

		AEGP_CompH comp = nullptr;
		A_long at = 0, count = 0;
		if (ls->AEGP_GetLayerParentComp(layer, &comp) || ls->AEGP_GetLayerIndex(layer, &at) || ls->AEGP_GetCompNumLayers(comp, &count)) return;
		AEGP_LayerH helper = nullptr;
		GlassSuite<AEGP_MemorySuite1> mem(id, kAEGPMemorySuite, kAEGPMemorySuiteVersion1);
		if (!mem) return;
		for (A_long i = at + 1; i < count && !helper; i++) {
			AEGP_LayerH l = nullptr;
			if (!ls->AEGP_GetCompLayerByIndex(comp, i, &l) && l && IsBackdropLayer(ls.get(), mem.get(), l)) helper = l;
		}
		if (!helper) return;

		GlassSuite<AEGP_EffectSuite1> fx(id, kAEGPEffectSuite, kAEGPEffectSuiteVersion1);
		GlassSuite<AEGP_LayerRenderOptionsSuite1> lro(id, kAEGPLayerRenderOptionsSuite, kAEGPLayerRenderOptionsSuiteVersion1);
		GlassSuite<AEGP_WorldSuite1> ws(id, kAEGPWorldSuite, kAEGPWorldSuiteVersion1);
		const auto& rs = render.emplace(id, kAEGPRenderSuite, kAEGPRenderSuiteVersion4);
		if (!fx || !lro || !rs || !ws) return;
		AEGP_EffectRefH tap = nullptr;
		AEGP_LayerRenderOptionsH opt = nullptr;
		A_Err e = fx->AEGP_GetLayerEffectByIndex(gPlugin, helper, 0, &tap);
		if (!e) e = lro->AEGP_NewFromUpstreamOfEffect(gPlugin, tap, &opt);
		if (!e) {
			A_Time st = { id->time_step, (A_u_long)id->time_scale };
			lro->AEGP_SetTime(opt, time);
			lro->AEGP_SetTimeStep(opt, st);
			lro->AEGP_SetWorldType(opt, AEGP_WorldType_8);
			lro->AEGP_SetDownsampleFactor(opt, (A_short)(1 / Ratio(id->downsample_x) + 0.5f), (A_short)(1 / Ratio(id->downsample_y) + 0.5f));
			e = rs->AEGP_RenderAndCheckoutLayerFrame(opt, FALSE, nullptr, nullptr, &receipt);
		}
		if (opt) lro->AEGP_Dispose(opt);
		if (tap) fx->AEGP_DisposeEffect(tap);
		if (e || !receipt) { return; }
		AEGP_WorldH wh = nullptr;
		A_long w = 0, h = 0;
		A_u_long rb = 0;
		PF_Pixel8* base = nullptr;
		if (rs->AEGP_GetReceiptWorld(receipt, &wh) || ws->AEGP_GetSize(wh, &w, &h) || ws->AEGP_GetRowBytes(wh, &rb) || ws->AEGP_GetBaseAddr8(wh, &base)) return;
		world.data = reinterpret_cast<unsigned char*>(base);
		world.rowbytes = (int)rb;
		world.w = w;
		world.h = h;
		A_LRect region = {};
		if (rs->AEGP_GetRenderedRegion(receipt, &region)) return;
		world.ox = region.left;
		world.oy = region.top;
		ok = true;
	}
	// AE doesn't know the glass depends on this frame: without this, changes below would leave stale glass in the cache.
	void MixGuid(PF_PreRenderExtra* extra)
	{
		if (!ok || !extra->cb->GuidMixInPtr) return;
		extra->cb->GuidMixInPtr(id->effect_ref, sizeof map, map);
		extra->cb->GuidMixInPtr(id->effect_ref, sizeof textLayer, &textLayer);
		const auto& rs = *render;
		GlassSuite<AEGP_MemorySuite1> mem(id, kAEGPMemorySuite, kAEGPMemorySuiteVersion1);
		if (!mem) return;
		AEGP_MemHandle guid = nullptr;
		if (rs->AEGP_GetReceiptGuid(receipt, &guid) || !guid) return;
		void* p = nullptr;
		AEGP_MemSize n = 0;
		mem->AEGP_LockMemHandle(guid, &p);
		mem->AEGP_GetMemHandleSize(guid, &n);
		if (p && n) extra->cb->GuidMixInPtr(id->effect_ref, (A_u_long)n, p);
		mem->AEGP_UnlockMemHandle(guid);
		mem->AEGP_FreeMemHandle(guid);
	}
	~UnderFrame()
	{
		if (receipt) (*render)->AEGP_CheckinFrame(receipt);
	}
};

static PF_Err ParamsSetup(PF_InData* in_data, PF_OutData* out_data)
{
	PF_ParamDef def;
	const bool premiere = in_data->appl_id == kAppID_Premiere;
	const bool studio = gStudio;
	for (const Row& r : kRows) {
		AEFX_CLR_STRUCT(def);
		if (premiere && r.id == P_BACK_LAYER) def.ui_flags = PF_PUI_INVISIBLE;
		switch (r.kind) {
		case K_TOPIC_CLOSED:
			def.flags = PF_ParamFlag_START_COLLAPSED;
			if (!premiere && (r.id == P_T_SHAPE || r.id == P_T_GROUP)) def.flags = 0;
			PF_ADD_TOPIC(r.label, r.id);
			break;
		case K_END: PF_END_TOPIC(r.id); break;
		case K_FLOAT:
			PF_ADD_FLOAT_SLIDERX(r.label, r.min, r.max, r.min, r.max, premiere && r.id == P_DISP ? 0 : r.dflt, r.prec, 0, 0, r.id);
			break;
		case K_ANGLE: PF_ADD_ANGLE(r.label, r.dflt, r.id); break;
		case K_COLOR: {
			const auto c = [&](int i) { return r.core < 0 ? (A_u_char)255 : (A_u_char)(kDefaults[r.core + i] * 255 + 0.5f); };
			PF_ADD_COLOR(r.label, c(0), c(1), c(2), r.id);
			break;
		}
		case K_POPUP: {
			if (r.id == P_LAYER_COUNT) {
				def.flags = PF_ParamFlag_SUPERVISE | PF_ParamFlag_CANNOT_TIME_VARY;
				if (premiere || (studio && gPlugin)) def.ui_flags = PF_PUI_INVISIBLE;
			}
			int n = 1;
			for (const char* p = r.items; *p; p++) n += *p == '|';
			PF_ADD_POPUP(r.label, n, (int)r.dflt, r.items, r.id);
			break;
		}
		case K_LOOK: {
			def.flags = PF_ParamFlag_SUPERVISE | PF_ParamFlag_CANNOT_TIME_VARY;
			// Reuse the first parameter's custom control so saved projects and Premiere keep every index.
			if (studio) {
				def.ui_flags = PF_PUI_CONTROL | PF_PUI_DONT_ERASE_CONTROL;
				def.ui_width = studio::kWidth;
				def.ui_height = studio::kHeight;
			}
			PF_ADD_POPUP(studio ? "Glass Studio" : r.label, kLookCount + 1, 1, r.items, r.id);
			break;
		}
		case K_CHECK: {
			const bool override = r.id >= P_OV1_ON && r.id <= P_OV8_ON && (r.id - P_OV1_ON) % kOverrideRows == 0;
			PF_ADD_CHECKBOXX(r.label, premiere && r.id == P_CLIP_ALPHA, override && !premiere ? PF_ParamFlag_SUPERVISE : 0, r.id);
			break;
		}
		case K_POINT: PF_ADD_POINT(r.label, r.max, r.dflt, FALSE, r.id); break;
		case K_LAYER:
			if (!premiere && r.id != P_BACK_LAYER) {
				def.flags = PF_ParamFlag_SUPERVISE;
				if (studio && gPlugin) def.ui_flags = PF_PUI_TOPIC | PF_PUI_DONT_ERASE_TOPIC;
			}
			PF_ADD_LAYER(premiere && r.id == P_SHAPE_LAYER ? "Glass from" : r.label, PF_LayerDefault_NONE, r.id);
			break;
		}
	}
	out_data->num_params = kRowCount + 1;
	if (studio) {
		PF_CustomUIInfo ci = {};
		ci.events = PF_CustomEFlag_EFFECT;
		return in_data->inter.register_ui(in_data->effect_ref, &ci);
	}
	return PF_Err_NONE;
}

// Both the popup and Studio write the same native streams at the current time.
static PF_Err ApplyLookToParams(PF_ParamDef* params[], int n)
{
	PF_ParamDef* look = params[IndexOf(P_LOOK)];
	if (n < 0 || n >= kLookCount) return PF_Err_BAD_CALLBACK_PARAM;
	float core[kCoreCount];
	core[3] = 0;
	core[20] = 0;
	ApplyLook(n, core);
	for (int i = 0; i < kRowCount; i++) {
		const Row& r = kRows[i];
		if (r.core < 0 || r.core == 3 || r.core == 20) continue;
		PF_ParamDef* d = params[i + 1];
		switch (r.kind) {
		case K_FLOAT:
			if (d->u.fs_d.value == core[r.core]) continue;
			d->u.fs_d.value = core[r.core]; break;
		case K_ANGLE:
			if (d->u.ad.value == FLOAT2FIX(core[r.core])) continue;
			d->u.ad.value = FLOAT2FIX(core[r.core]); break;
		case K_POPUP:
			if (d->u.pd.value == (A_long)core[r.core] + 1) continue;
			d->u.pd.value = (A_long)core[r.core] + 1; break;
		case K_COLOR: {
			const A_u_char red = (A_u_char)(core[r.core] * 255 + 0.5f), green = (A_u_char)(core[r.core + 1] * 255 + 0.5f), blue = (A_u_char)(core[r.core + 2] * 255 + 0.5f);
			if (d->u.cd.value.red == red && d->u.cd.value.green == green && d->u.cd.value.blue == blue) continue;
			d->u.cd.value.red = red;
			d->u.cd.value.green = green;
			d->u.cd.value.blue = blue;
			break;
		}
		default: continue;
		}
		d->uu.change_flags |= PF_ChangeFlag_CHANGED_VALUE;
	}
	if (look->u.pd.value != 1) {
		look->u.pd.value = 1;
		look->uu.change_flags |= PF_ChangeFlag_CHANGED_VALUE;
	}
	return PF_Err_NONE;
}

// Look popup: write the look into the parameters, then snap the popup back.
static PF_Err UserChangedParam(PF_InData* in_data, PF_OutData* out_data, PF_ParamDef* params[], const PF_UserChangedParamExtra* extra)
{
	if (!extra) return PF_Err_NONE;
	if (extra->param_index == IndexOf(P_LAYER_COUNT) || extra->param_index == IndexOf(P_SHAPE_LAYER) ||
		(extra->param_index >= IndexOf(P_SLOT2) && extra->param_index <= IndexOf(P_SLOT8)))
		out_data->out_flags |= PF_OutFlag_REFRESH_UI;
	for (int i = 0; i < kSlots; i++) if (extra->param_index == IndexOf(OverrideTopic(i) + 1)) {
		out_data->out_flags |= PF_OutFlag_REFRESH_UI;
		return PF_Err_NONE;
	}
	PF_ParamDef* look = params[IndexOf(P_LOOK)];
	if (extra->param_index != IndexOf(P_LOOK) || look->u.pd.value < 2) return PF_Err_NONE;
	out_data->out_flags |= PF_OutFlag_REFRESH_UI;
	return ApplyLookToParams(params, look->u.pd.value - 2);
}

#include "GlassStudioUI.h"

// All values at the current time, in this render's pixels. `params`: the render call's own parameters (Premiere), so no checkouts;
// null in a smart render, which has none.
static PF_Err ReadSettings(PF_InData* in_data, PF_ParamDef* params[], Settings& s)
{
	PF_Err err = PF_Err_NONE, err2 = PF_Err_NONE;
	std::copy(kDefaults, kDefaults + kCoreCount, s.core);
	std::optional<GlassSuite<PF_ColorParamSuite1>> colors;
	if (in_data->appl_id != kAppID_Premiere)
		colors.emplace(in_data, kPFColorParamSuite, kPFColorParamSuiteVersion1);
	const float ds = Ratio(in_data->downsample_x);
	for (int i = 0; i < kRowCount && !err; i++) {
		const Row& r = kRows[i];
		if (r.kind == K_TOPIC_CLOSED || r.kind == K_END || r.kind == K_LAYER || r.kind == K_LOOK) continue;
		const int slot = r.id >= P_T_OV1 && r.id <= P_E_OV8 ? (r.id - P_T_OV1) / kOverrideRows : -1;
		const int id = slot >= 0 ? r.id - slot * kOverrideRows : r.id;
		if (slot >= 0 && id != P_OV1_ON && !s.overrideOn[slot]) continue;
		PF_ParamDef held;
		AEFX_CLR_STRUCT(held);
		if (!params) ERR(PF_CHECKOUT_PARAM(in_data, i + 1, in_data->current_time, in_data->time_step, in_data->time_scale, &held));
		if (err) break;
		const PF_ParamDef& d = params ? *params[i + 1] : held;
		float v = 0, x = 0, y = 0;
		switch (r.kind) {
		case K_FLOAT: v = (float)d.u.fs_d.value; break;
		case K_ANGLE: v = (float)FIX_2_FLOAT(d.u.ad.value); break;
		case K_POPUP: v = (float)d.u.pd.value; break;
		case K_CHECK: v = d.u.bd.value ? 1.f : 0.f; break;
		case K_POINT:
			x = (float)FIX_2_FLOAT(d.u.td.x_value);
			y = (float)FIX_2_FLOAT(d.u.td.y_value);
			break;
		case K_COLOR: {
			float* rgb = slot >= 0 ? s.ovTint[slot] : s.core + r.core;
			rgb[0] = d.u.cd.value.red / 255.f;
			rgb[1] = d.u.cd.value.green / 255.f;
			rgb[2] = d.u.cd.value.blue / 255.f;
			if (colors && *colors) {
				PF_PixelFloat color = {};
				if (!(*colors)->PF_GetFloatingPointColorFromColorDef(in_data->effect_ref, &d, &color)) {
					rgb[0] = color.red;
					rgb[1] = color.green;
					rgb[2] = color.blue;
				}
			}
			break;
		}
		default: break;
		}
		if (r.core >= 0 && r.kind != K_COLOR) s.core[r.core] = r.kind == K_POPUP ? v - 1 : v;
		switch (id) {
		case P_TYPE: s.shape[0].type = (int)v; break;
		case P_CENTER: s.shape[0].cx = x; s.shape[0].cy = y; break;
		case P_WIDTH: s.shape[0].w = v; break;
		case P_HEIGHT: s.shape[0].h = v; break;
		case P_RADIUS: s.shape[0].radius = v; break;
		case P_ROTATION: s.shape[0].rotation = v; break;
		case P_CLIP_ALPHA: s.clipAlpha = v != 0; break;
		case P_SECOND: s.second = v != 0; break;
		case P_TYPE2: s.shape[1].type = (int)v; break;
		case P_CENTER2: s.shape[1].cx = x; s.shape[1].cy = y; break;
		case P_WIDTH2: s.shape[1].w = v; break;
		case P_HEIGHT2: s.shape[1].h = v; break;
		case P_RADIUS2: s.shape[1].radius = v; break;
		case P_ROTATION2: s.shape[1].rotation = v; break;
		case P_FOLLOW: s.follow = v != 0; break;
		case P_WOBBLE: s.wobble = v; break;
		case P_WOBBLE_SPEED: s.wobbleSpeed = v; break;
		case P_LIQUID_LETTERS: s.liquidLetters = v != 0; break;
		case P_LAYER_COUNT: s.layerLimit = LayerLimit((int)v); break;
		case P_LIQUID: s.liquid = v != 0; break;
		case P_LIQ_AMOUNT: s.liqAmount = v / 100; break;
		case P_VISCOSITY: s.viscosity = v / 100; break;
		case P_TENSION: s.tension = v / 100; break;
		case P_STRETCH: s.stretch = v / 100; break;
		case P_TAIL: s.tail = v / 100; break;
		case P_RIPPLES: s.ripples = v / 100; break;
		case P_OV1_ON: s.overrideOn[slot] = v != 0; break;
		case P_OV1_BULGE: s.ovDome[slot] = v; break;
		case P_OV1_LENS: s.ovLens[slot] = v; break;
		case P_OV1_FROST: s.ovFrost[slot] = v; break;
		case P_OV1_TINT_AMT: s.ovTintAmt[slot] = v; break;
#ifdef LG_BRIGHTNESS
		case P_THRESHOLD: s.threshold = v; break;
		case P_MASK_SOFTNESS: s.maskSoftness = v; break;
		case P_INVERT: s.invertMask = v != 0; break;
#endif
		default: break;
		}
		if (!params) ERR2(PF_CHECKIN_PARAM(in_data, &held));
	}
	if (err) return err;
	s.seconds = in_data->time_scale ? (float)in_data->current_time / in_data->time_scale : 0;
	ScaleToBuffer(s, ds);

	if (s.follow) { // where the centre was one frame ago
		PF_ParamDef d;
		AEFX_CLR_STRUCT(d);
		ERR(PF_CHECKOUT_PARAM(in_data, IndexOf(P_CENTER), in_data->current_time - in_data->time_step, in_data->time_step, in_data->time_scale, &d));
		if (!err) {
			const float dx = s.shape[0].cx - (float)FIX_2_FLOAT(d.u.td.x_value), dy = s.shape[0].cy - (float)FIX_2_FLOAT(d.u.td.y_value);
			s.core[0] = FollowLight(s.core[0], dx, dy, ds);
			ERR2(PF_CHECKIN_PARAM(in_data, &d));
		}
	}
	return err;
}

static World ToWorld(const PF_EffectWorld& w, bool smart)
{
	World o;
	o.data = reinterpret_cast<unsigned char*>(w.data);
	o.rowbytes = w.rowbytes;
	o.w = w.width;
	o.h = w.height;
	o.ox = smart ? w.origin_x : 0; // only smart checkouts fill the origin
	o.oy = smart ? w.origin_y : 0;
	return o;
}

// Keeps the scratch for the next frame, unless it's big enough that holding on to it per thread costs real memory.
static Scratch& ThreadScratch()
{
	thread_local Scratch sc;
	return sc;
}
static void TrimScratch(Scratch& sc)
{
	if (sc.backdrop.capacity() > 48u << 20) sc = Scratch();
}

static PF_LRect ToLRect(const Rect& r)
{
	PF_LRect o;
	o.left = r.l;
	o.top = r.t;
	o.right = r.r;
	o.bottom = r.b;
	return o;
}
static Rect FromLRect(const PF_LRect& r) { return { r.left, r.top, r.right, r.bottom }; }

static void DeleteSettings(void* p) noexcept { delete static_cast<Settings*>(p); }

// Liquid motion: where the shape was over the last second. A "Shape from layer" source gives its bounds centre at each
// time (AE reports bounds without rendering pixels); the built-in shape gives its Center. Times before the layer
// starts hold the first known position.
static void SampleLiquid(PF_InData* in_data, PF_PreRenderExtra* extra, Settings& s, int slot)
{
	const int n = kLiquidSamples;
	float xs[n], ys[n];
	bool known[n] = {};
	float half = 0;
	const A_long step = std::max<A_long>(1, A_long(in_data->time_scale * kLiquidWindow / (n - 1) + 0.5f));
	PF_RenderRequest wide = extra->input->output_request;
	wide.rect = ToLRect({ -in_data->width, -in_data->height, 2 * in_data->width, 2 * in_data->height }); // wherever it went
	bool layer = false;
	for (int k = n - 1; k >= 0; k--) { // newest first: it decides whether a source layer is there at all
		const A_long t = in_data->current_time - A_long(n - 1 - k) * step;
		PF_CheckoutResult r;
		AEFX_CLR_STRUCT(r);
		if ((k == n - 1 || layer) && !extra->cb->checkout_layer(in_data->effect_ref, IndexOf(SlotId(slot)), CHECK_LIQUID + slot * 16 + k, &wide, t,
			in_data->time_step, in_data->time_scale, &r) && r.result_rect.right > r.result_rect.left && r.result_rect.bottom > r.result_rect.top) {
			layer = true;
			xs[k] = 0.5f * (r.result_rect.left + r.result_rect.right);
			ys[k] = 0.5f * (r.result_rect.top + r.result_rect.bottom);
			known[k] = true;
			if (k == n - 1) half = 0.5f * std::max(r.result_rect.right - r.result_rect.left, r.result_rect.bottom - r.result_rect.top);
		} else if (!layer && slot == 0) { // the built-in shape only stands in for the first slot
			PF_ParamDef d;
			AEFX_CLR_STRUCT(d);
			if (!PF_CHECKOUT_PARAM(in_data, IndexOf(P_CENTER), t, in_data->time_step, in_data->time_scale, &d)) {
				xs[k] = (float)FIX_2_FLOAT(d.u.td.x_value);
				ys[k] = (float)FIX_2_FLOAT(d.u.td.y_value);
				known[k] = true;
				PF_CHECKIN_PARAM(in_data, &d);
			}
			if (k == n - 1) half = 0.5f * std::max(s.shape[0].w, s.shape[0].h);
		}
	}
	int first = 0;
	while (first < n && !known[first]) first++;
	if (first == n) return;
	for (int k = 0; k < n; k++) if (!known[k]) { // hold: before the start, the first position; in a gap, the one before it
		const int from = k < first ? first : k - 1;
		xs[k] = xs[from]; ys[k] = ys[from];
	}
	const LiquidMotion m = LiquidResponse(xs, ys, n, float(step) / in_data->time_scale, s.viscosity, s.tension);
	s.lagX[slot] = m.lagX; s.lagY[slot] = m.lagY; s.velX[slot] = m.velX; s.velY[slot] = m.velY;
	s.liqExtent = std::max(s.liqExtent, LiquidExtent(s, slot, half));
}

static PF_Err SmartPreRender(PF_InData* in_data, PF_OutData* out_data, PF_PreRenderExtra* extra)
{
	PF_Err err = PF_Err_NONE;
	Settings* held = new Settings; // handed to SmartRender so each frame checks out its parameters once
	extra->output->pre_render_data = held;
	extra->output->delete_pre_render_data_func = DeleteSettings;
	Settings& s = *held;
	ERR(ReadSettings(in_data, nullptr, s));
	if (err) return err;

	UnderFrame under(in_data);
	s.textLayer = under.textLayer;
	if (under.ok) {
		s.ownLayer = true;
		s.clipAlpha = true; // the layer is the outline; its colour is never used
		std::memcpy(s.backdropMap, under.map, sizeof s.backdropMap);
#ifdef LG_BRIGHTNESS
		s.brightnessMask = true;
#endif
		under.MixGuid(extra);
	}
	s.noGlass = under.unsupported || (under.ownLayer && !under.ok);
	if (s.noGlass) s.clipAlpha = false;
	if (s.ownLayer || s.noGlass) s.liquid = false; // the old backdrop-layer route has no source layer to follow
	if (s.liquid) for (int i = 0; i < s.layerLimit; i++) SampleLiquid(in_data, extra, s, i);
	const Rect request = FromLRect(extra->input->output_request.rect);
	const float layerRadius = 0.5f * std::min(in_data->width * Ratio(in_data->downsample_x), in_data->height * Ratio(in_data->downsample_y));
	const int margin = RenderMargin(s, layerRadius);
	PF_RenderRequest req = extra->input->output_request;
	req.channel_mask = PF_ChannelMask_ARGB;
	req.rect = ToLRect(Grow(request, margin)); // the lens and the frost read past the requested area
	req.preserve_rgb_of_zero_alpha = FALSE;

	PF_CheckoutResult in, shape, back;
	Rect slotsMax; // bounds of Layer 2..8, joined
	AEFX_CLR_STRUCT(in);
	AEFX_CLR_STRUCT(shape);
	AEFX_CLR_STRUCT(back);
	ERR(extra->cb->checkout_layer(in_data->effect_ref, 0, CHECK_INPUT, &req, in_data->current_time, in_data->time_step, in_data->time_scale, &in));
	if (!s.ownLayer && !s.noGlass) {
		ERR(extra->cb->checkout_layer(in_data->effect_ref, IndexOf(P_SHAPE_LAYER), CHECK_SHAPE, &req, in_data->current_time, in_data->time_step, in_data->time_scale, &shape));
		ERR(extra->cb->checkout_layer(in_data->effect_ref, IndexOf(P_BACK_LAYER), CHECK_BACK, &req, in_data->current_time, in_data->time_step, in_data->time_scale, &back));
		for (int i = 1; i < s.layerLimit && !err; i++) { // empty slots return an empty rect
			PF_CheckoutResult r;
			AEFX_CLR_STRUCT(r);
			ERR(extra->cb->checkout_layer(in_data->effect_ref, IndexOf(SlotId(i)), CHECK_SLOT + i, &req, in_data->current_time, in_data->time_step, in_data->time_scale, &r));
			const Rect m = FromLRect(r.max_result_rect);
			if (!err && !m.empty()) { s.slotUsed |= 1 << i; slotsMax = Join(slotsMax, m); }
		}
	}
	if (err) return err;

	// Glass may reach past the input (a shadow off the edge of a small layer). Outside it, the input just passes through.
	const Rect shapeMax = s.ownLayer ? Rect{} : Join(FromLRect(shape.max_result_rect), slotsMax);
	const Rect glassMax = s.noGlass ? Rect{} : !shapeMax.empty() ? Grow(shapeMax, margin) : s.clipAlpha ? Grow(FromLRect(in.max_result_rect), margin) : Grow(BuiltInBounds(s), margin);
	Rect inResult = FromLRect(in.result_rect);
	if (s.clipAlpha) inResult = {}; // the input isn't passed through in this mode
	extra->output->result_rect = ToLRect(Clip(Join(inResult, glassMax), request));
	extra->output->max_result_rect = ToLRect(Join(s.clipAlpha ? Rect{} : FromLRect(in.max_result_rect), glassMax));
	extra->output->solid = FALSE;
	extra->output->flags = 0;

	// What the parameters at this time don't show: time for the Wobble, the follow-motion angle.
	if (extra->cb->GuidMixInPtr) {
		float mix[3 + 4 * kSlots] = { s.wobble > 0 ? s.seconds * s.wobbleSpeed : 0, s.core[0], s.liquid && s.ripples > 0 ? s.seconds : 0 };
		for (int i = 0; i < kSlots; i++) { mix[3 + 4 * i] = s.lagX[i]; mix[4 + 4 * i] = s.lagY[i]; mix[5 + 4 * i] = s.velX[i]; mix[6 + 4 * i] = s.velY[i]; }
		extra->cb->GuidMixInPtr(in_data->effect_ref, sizeof mix, mix);
	}
	return err;
}

static PF_Err WorldFormat(PF_InData* in_data, PF_OutData*, PF_EffectWorld* world, PixFmt& fmt)
{
	if (in_data->appl_id == kAppID_Premiere) {
		GlassSuite<PF_PixelFormatSuite1> pf(in_data, kPFPixelFormatSuite, kPFPixelFormatSuiteVersion1);
		if (!pf) return PF_Err_INVALID_CALLBACK;
		PrPixelFormat f = PrPixelFormat_Invalid;
		pf->GetPixelFormat(world, &f);
		if (f == PrPixelFormat_BGRA_4444_8u) fmt = FMT_BGRA8;
		else if (f == PrPixelFormat_BGRA_4444_32f) fmt = FMT_BGRAF;
		else return PF_Err_INVALID_CALLBACK;
		return PF_Err_NONE;
	}
	GlassSuite<PF_WorldSuite2> ws(in_data, kPFWorldSuite, kPFWorldSuiteVersion2);
	if (!ws) return PF_Err_INVALID_CALLBACK;
	PF_PixelFormat f = PF_PixelFormat_INVALID;
	PF_Err err = ws->PF_GetPixelFormat(world, &f);
	if (err) return err;
	if (f == PF_PixelFormat_ARGB32) fmt = FMT_ARGB8;
	else if (f == PF_PixelFormat_ARGB64) fmt = FMT_ARGB16;
	else if (f == PF_PixelFormat_ARGB128) fmt = FMT_ARGBF;
	else return PF_Err_INVALID_CALLBACK;
	return PF_Err_NONE;
}

static PF_Err Draw(PF_InData* in_data, PF_OutData* out_data, const Settings& s, PF_EffectWorld* in, PF_EffectWorld* out, PF_EffectWorld* shape, PF_EffectWorld* back, bool smart, const World* under = nullptr,
	PF_EffectWorld* const* slots = nullptr)
{
	PixFmt fmt = FMT_ARGB8;
	PF_Err err = WorldFormat(in_data, out_data, out, fmt);
	if (err) return err;
	if (!smart || under) {
		auto crumb = CommandCrumb(smart ? PF_Cmd_SMART_RENDER : PF_Cmd_RENDER, in_data);
		crumb.depth = fmt == FMT_ARGB8 ? 8 : fmt == FMT_ARGB16 ? 16 : 32;
		// The legacy helper's world is in composition pixels at the render scale.
		if (under) { crumb.compWidth = under->w; crumb.compHeight = under->h; }
		glass_log::Record(crumb);
	}
	World wIn, wShape, wBack;
	if (in && in->data) wIn = ToWorld(*in, smart);
	const bool hasShape = shape && shape->data, hasBack = back && back->data;
	if (hasShape) wShape = ToWorld(*shape, smart);
	if (hasBack) wBack = ToWorld(*back, smart);
	// Use the existing render checkout. The UI keeps a neutral suggestion until one is available.
	studio_ui::SampleBackdrop(in_data, under ? FMT_ARGB8 : fmt,
		s.noGlass ? World{} : under ? *under : hasBack ? wBack : wIn);
	Scratch& sc = ThreadScratch();
	World wSlots[kSlots];
	const World* more[kSlots];
	int nMore = 0;
	Settings rs = s;
	const bool hasOverrides = std::count(s.overrideOn, s.overrideOn + kSlots, true) != 0;
	int plane = hasShape ? 1 : 0;
	for (int i = 1; slots && i < kSlots; i++) if (s.slotUsed & (1 << i)) {
		const bool hasPixels = slots[i] && slots[i]->data;
		// Preserve legacy motion indexing when overrides are off. Ownership uses the actual checked-out planes.
		if (!hasOverrides || hasPixels) rs.planeSlot[plane++] = (signed char)i;
		if (!hasPixels) continue;
		wSlots[nMore] = ToWorld(*slots[i], smart);
		more[nMore] = &wSlots[nMore];
		nMore++;
	}
	// The extra slots join "Shape from layer"; without it the first of them takes its place.
	const World* first = hasShape ? &wShape : nMore ? more[0] : nullptr;
	const int skip = !hasShape && nMore ? 1 : 0;
	int e = RenderFrame(fmt, rs, wIn, ToWorld(*out, smart), first, hasBack ? &wBack : nullptr, sc, under, more + skip, nMore - skip);
	TrimScratch(sc);
	return e ? PF_Err_OUT_OF_MEMORY : PF_Err_NONE;
}

static PF_Err SmartRender(PF_InData* in_data, PF_OutData* out_data, PF_SmartRenderExtra* extra)
{
	PF_Err err = PF_Err_NONE;
	const Settings& s = *static_cast<const Settings*>(extra->input->pre_render_data);
	PF_EffectWorld* in = nullptr, * out = nullptr, * shape = nullptr, * back = nullptr;
	ERR(extra->cb->checkout_layer_pixels(in_data->effect_ref, CHECK_INPUT, &in));
	if (!s.ownLayer && !s.noGlass) {
		ERR(extra->cb->checkout_layer_pixels(in_data->effect_ref, CHECK_SHAPE, &shape));
		ERR(extra->cb->checkout_layer_pixels(in_data->effect_ref, CHECK_BACK, &back));
	}
	PF_EffectWorld* slots[kSlots] = {};
	for (int i = 1; i < kSlots && !err; i++)
		if (s.slotUsed & (1 << i)) ERR(extra->cb->checkout_layer_pixels(in_data->effect_ref, CHECK_SLOT + i, &slots[i]));
	ERR(extra->cb->checkout_output(in_data->effect_ref, &out));
	if (!err && out) {
		UnderFrame under(in_data);
		Settings renderSettings = s;
		if (s.ownLayer && !under.ok) renderSettings.noGlass = true;
		err = Draw(in_data, out_data, renderSettings, in, out, shape, back, true, under.ok ? &under.world : nullptr, slots);
	}
	return err;
}

// Premiere: the frame arrives whole; layer parameters are checked out like any other.
static PF_Err RenderPremiere(PF_InData* in_data, PF_OutData* out_data, PF_ParamDef* params[], PF_LayerDef* output)
{
	Settings s;
	PF_Err err = ReadSettings(in_data, params, s);
	if (err) return err;
	PixFmt fmt, inputFmt;
	if ((err = WorldFormat(in_data, out_data, output, fmt))) return err;
	auto crumb = CommandCrumb(PF_Cmd_RENDER, in_data);
	crumb.depth = fmt == FMT_BGRAF ? 32 : 8;
	glass_log::Record(crumb);
	if ((err = WorldFormat(in_data, out_data, &params[0]->u.ld, inputFmt))) return err;
	if (fmt != inputFmt) return PF_Err_BAD_CALLBACK_PARAM;
	struct Checkout {
		PF_InData* in;
		PF_ParamDef param = {};
		bool held = false;
		~Checkout() { if (held) PF_CHECKIN_PARAM(in, &param); }
	} shape{ in_data };
	shape.held = !PF_CHECKOUT_PARAM(in_data, IndexOf(P_SHAPE_LAYER), in_data->current_time,
		in_data->time_step, in_data->time_scale, &shape.param);
	World input = ToWorld(params[0]->u.ld, false), out = ToWorld(*output, false), mask, backdrop;
	const World* alpha = nullptr;
	const World* back = nullptr;
	if (shape.held && shape.param.u.ld.data) {
		PixFmt shapeFmt;
		if (!WorldFormat(in_data, out_data, &shape.param.u.ld, shapeFmt) && shapeFmt == fmt) {
			mask = ToWorld(shape.param.u.ld, false);
			alpha = &mask;
		} else s.noGlass = true; // never read an ARGB checkout as BGRA or float
	}
	PremiereBackground background(in_data);
	if (!alpha && background.frame && background.frame->data) {
		PixFmt backFmt;
		if (!WorldFormat(in_data, out_data, background.frame, backFmt) && backFmt == fmt) {
			backdrop = ToWorld(*background.frame, false);
			back = &backdrop;
		}
	}
	if (!shape.held) s.noGlass = true;
	const int letters = PremiereRowByLabel("Liquid letters");
	// shortcut: alpha carries no text/graphic type; keep fusion conservative until Premiere exposes source metadata.
	if (letters > 0 && kRows[letters - 1].kind == K_CHECK && !params[letters]->u.bd.value) s.core[20] = 0;
	if (s.noGlass || (s.clipAlpha && !alpha && !back))
		PF_SPRINTF(out_data->return_msg, "Liquid Glass: use an adjustment layer, hide the source track output and select it in Glass from. No backdrop picker is needed.");
	Scratch& scratch = ThreadScratch();
	int result = RenderPremiereFrame(fmt, s, input, out, alpha, back, s.clipAlpha, scratch);
	TrimScratch(scratch);
	return result ? PF_Err_OUT_OF_MEMORY : PF_Err_NONE;
}

static PF_Err Render(PF_InData* in_data, PF_OutData* out_data, PF_ParamDef* params[], PF_LayerDef* output)
{
	if (in_data->appl_id == kAppID_Premiere) return RenderPremiere(in_data, out_data, params, output);
	PF_Err err = PF_Err_NONE, err2 = PF_Err_NONE;
	Settings s;
	ERR(ReadSettings(in_data, params, s));
	if (err) return err;
	PF_ParamDef shape, back;
	AEFX_CLR_STRUCT(shape);
	AEFX_CLR_STRUCT(back);
	ERR(PF_CHECKOUT_PARAM(in_data, IndexOf(P_SHAPE_LAYER), in_data->current_time, in_data->time_step, in_data->time_scale, &shape));
	const bool shapeHeld = !err;
	ERR(PF_CHECKOUT_PARAM(in_data, IndexOf(P_BACK_LAYER), in_data->current_time, in_data->time_step, in_data->time_scale, &back));
	const bool backHeld = !err;
	PF_ParamDef extra[kSlots] = {};
	PF_EffectWorld* slots[kSlots] = {};
	int i = 1;
	while (i < s.layerLimit && !err) {
		ERR(PF_CHECKOUT_PARAM(in_data, IndexOf(SlotId(i)), in_data->current_time, in_data->time_step, in_data->time_scale, &extra[i]));
		if (!err) {
			if (extra[i].u.ld.data) {
				slots[i] = &extra[i].u.ld;
				s.slotUsed |= 1 << i;
			}
			i++;
		}
	}
	if (!err) err = Draw(in_data, out_data, s, &params[0]->u.ld, output, &shape.u.ld, &back.u.ld, false, nullptr, slots);
	while (--i > 0) ERR2(PF_CHECKIN_PARAM(in_data, &extra[i]));
	if (backHeld) ERR2(PF_CHECKIN_PARAM(in_data, &back));
	if (shapeHeld) ERR2(PF_CHECKIN_PARAM(in_data, &shape));
	return err;
}

extern "C" DllExport PF_Err PluginDataEntryFunction2(PF_PluginDataPtr inPtr, PF_PluginDataCB2 inPluginDataCallBackPtr, SPBasicSuite*, const char*, const char*)
try {
	PF_Err result = PF_Err_INVALID_CALLBACK;
	result = PF_REGISTER_EFFECT_EXT2(inPtr, inPluginDataCallBackPtr, LG_NAME, LG_MATCH, "CGSudo", AE_RESERVED_INFO, "EffectMain",
		"https://github.com/CGSudo/liquid-glass-for-adobe");
	if (result) glass_log::Write(Level::Error, "PluginDataEntryFunction2 returned PF_Err %ld", long(result));
	return result;
} catch (PF_Err& e) {
	glass_log::Write(Level::Error, "PluginDataEntryFunction2 threw PF_Err %ld", long(e));
	return e;
} catch (...) {
	glass_log::Write(Level::Error, "PluginDataEntryFunction2: unexpected C++ exception");
	return PF_Err_OUT_OF_MEMORY;
}

static PF_Err Dispatch(PF_Cmd cmd, PF_InData* in_data, PF_OutData* out_data, PF_ParamDef* params[], PF_LayerDef* output, void* extra)
{
	switch (cmd) {
	case PF_Cmd_ABOUT: return About(in_data, out_data);
	case PF_Cmd_GLOBAL_SETUP: return GlobalSetup(in_data, out_data);
	case PF_Cmd_SEQUENCE_SETUP: return SequenceSetup(in_data, out_data);
	case PF_Cmd_SEQUENCE_SETDOWN: studio_ui::PublishSample(in_data->effect_ref, -1); return PF_Err_NONE;
	case PF_Cmd_PARAMS_SETUP: return ParamsSetup(in_data, out_data);
	case PF_Cmd_USER_CHANGED_PARAM: return UserChangedParam(in_data, out_data, params, (const PF_UserChangedParamExtra*)extra);
	case PF_Cmd_UPDATE_PARAMS_UI: return studio_ui::UpdateNativeUI(in_data, out_data, params);
	case PF_Cmd_EVENT: return studio_ui::Event(in_data, out_data, params, (PF_EventExtra*)extra);
	case PF_Cmd_SMART_PRE_RENDER: return SmartPreRender(in_data, out_data, (PF_PreRenderExtra*)extra);
	case PF_Cmd_SMART_RENDER: return SmartRender(in_data, out_data, (PF_SmartRenderExtra*)extra);
	case PF_Cmd_RENDER: return Render(in_data, out_data, params, output);
	default: return PF_Err_NONE;
	}
}

extern "C" DllExport PF_Err EffectMain(PF_Cmd cmd, PF_InData* in_data, PF_OutData* out_data, PF_ParamDef* params[], PF_LayerDef* output, void* extra)
{
	glass_log::PrepareThread();
	auto crumb = CommandCrumb(cmd, in_data);
	if (cmd == PF_Cmd_SMART_PRE_RENDER && extra) {
		if (const auto* input = static_cast<PF_PreRenderExtra*>(extra)->input) crumb.depth = input->bitdepth;
	} else if (cmd == PF_Cmd_SMART_RENDER && extra) {
		if (const auto* input = static_cast<PF_SmartRenderExtra*>(extra)->input) crumb.depth = input->bitdepth;
	}
	glass_log::Record(crumb);
	PF_Err err = PF_Err_NONE;
	const char* reason = "returned";
	try {
		err = Dispatch(cmd, in_data, out_data, params, output, extra);
	} catch (PF_Err& e) {
		err = e;
		reason = "threw";
	} catch (...) {
		err = PF_Err_OUT_OF_MEMORY; // std::bad_alloc from the scratch buffers
		reason = "converted an unexpected C++ exception to";
	}
	if (err) glass_log::Write(err == PF_Interrupt_CANCEL ? Level::Info : Level::Error,
		"%s (%ld) %s PF_Err %ld", crumb.command, long(cmd), reason, long(err));
	if (cmd == PF_Cmd_GLOBAL_SETDOWN) glass_log::Write(Level::Debug, "PF_Cmd_GLOBAL_SETDOWN");
	if (cmd == PF_Cmd_GLOBAL_SETDOWN || (cmd == PF_Cmd_GLOBAL_SETUP && err)) glass_log::Remove();
	return err;
}
