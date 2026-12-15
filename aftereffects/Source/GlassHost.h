// Everything of the After Effects / Premiere Pro host that doesn't need the Adobe SDK: the parameter table, the looks,
// the built-in shapes and the frame compositor. Kept SDK-free so test/param_test.cpp can run it without either app.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

extern "C" {
int lg_render(const float* p, const unsigned char* backdrop, const unsigned char* masks, unsigned n_masks, unsigned w,
	unsigned h, unsigned char* out, unsigned char* under);
unsigned lg_param_count();
}

const int kCoreCount = 62; // glass_core::Params

// Order = glass_core::Params. Same numbers as photoshop/looks.js DEFAULTS (aftereffects/params.test.js checks it).
const float kDefaults[kCoreCount] = { -45, 0.75f, 60, 16, 20, 4, 40, 0.02f, 1.15f, 1, 1, 1, 0, 0, 24, 8, 0, 1.5f, 0, 40, 24, 0, 0.9f, 1.5f, 1, 0, 12, 1, 1, 1,
	0, 0, 1, 0.2f, 0, -45, 1, 1, 1, 1, 1, 1,
	0.85f, 0.35f, 24, 0.4f, 0, 0,
	0, 10, 1, 1, 1, 1, 1, 1, 0, 0, 24, 0, 0, 135 };
// Lengths: authored in full-resolution px, scaled by the host's downsample at render.
const int kLengths[] = { 3, 5, 14, 15, 17, 19, 20, 22, 26, 31, 44, 49, 58, 60 };
// Looks keep the size-dependent settings (looks.js KEEP): edge width and merge.
const int kKeep[] = { 3, 20 };

struct LookValue {
	int i;
	float v;
};
struct Look {
	const char* name;
	LookValue values[20]; // terminated by a zero-filled entry (index 0 is never overridden by a look)
};
const Look kLooks[] = {
	{ "Liquid Glass", {} },
	{ "Clear", { {1, 0.7f}, {2, 90}, {4, 25}, {5, 0}, {7, -0.08f}, {8, 1.05f}, {13, 0.15f} } },
	{ "Frosted", { {1, 0.5f}, {2, 30}, {4, 5}, {5, 24}, {7, 0.18f}, {8, 1.05f}, {25, 0.25f}, {26, 10} } },
	{ "Glassmorphism", { {1, 0.4f}, {2, 10}, {4, 0}, {5, 20}, {6, 60}, {7, 0.25f}, {8, 1.3f}, {13, 0.18f}, {14, 30}, {15, 12}, {21, 0.1f}, {22, 1},
		{31, 1}, {32, 0.7f}, {33, 0.1f}, {34, 1}, {35, -45} } },
	{ "Ice", { {4, 30}, {5, 16}, {7, 0.12f}, {9, 0.75f}, {10, 0.9f}, {11, 1}, {12, 0.35f}, {16, 0.12f}, {17, 1}, {25, 0.4f}, {26, 14}, {27, 0.8f}, {28, 0.95f}, {29, 1}, {30, 1} } },
	{ "Smoked", { {1, 0.7f}, {5, 18}, {7, -0.45f}, {8, 0.9f}, {9, 0.1f}, {10, 0.1f}, {11, 0.12f}, {12, 0.3f}, {13, 0.35f} } },
	{ "Crystal", { {1, 0.8f}, {2, 140}, {4, 60}, {5, 0}, {6, 15}, {21, 0.45f}, {22, 0.8f}, {23, 1.9f}, {24, 1.4f} } },
	{ "Bubble", { {1, 0.7f}, {2, 110}, {4, 80}, {5, 0}, {6, 100}, {7, 0.02f}, {21, 0.15f}, {24, 1.8f}, {25, 0.25f}, {26, 20}, {27, 0.85f}, {28, 0.9f}, {29, 1}, {30, 1} } },
	{ "Film frost", { {2, 40}, {5, 20}, {7, 0.1f}, {16, 0.3f}, {17, 1.2f} } },
	{ "Apple Clear", { {1, 1}, {2, 60}, {4, 25}, {5, 0}, {7, 0}, {8, 1.15f}, {21, 0}, {42, 0.9f}, {43, 0.35f}, {44, 30}, {45, 0.4f} } },
	{ "Apple Frost", { {1, 1}, {2, 50}, {4, 20}, {5, 18}, {7, 0.08f}, {8, 1.2f}, {21, 0}, {42, 0.8f}, {43, 0.3f}, {44, 24}, {45, 0.35f}, {46, 0.85f} } },
	{ "Apple Dome", { {1, 0.6f}, {2, 120}, {4, 40}, {5, 0}, {7, 0.02f}, {8, 1.1f}, {21, 0}, {24, 0.3f}, {42, 1}, {43, 0.6f}, {44, 20}, {45, 0.6f}, {47, 0.35f} } },
};
const int kLookCount = sizeof kLooks / sizeof kLooks[0];
// Popup value 1 = "Choose a look…": the popup is an action, it snaps back so the same look can be picked again.
const char kLookItems[] = "Choose a look...|Liquid Glass|Clear|Frosted|Glassmorphism|Ice|Smoked|Crystal|Bubble|Film frost|Apple Clear|Apple Frost|Apple Dome";

// Sets `core` to look `n`, leaving the size-dependent values as they are.
inline void ApplyLook(int n, float* core)
{
	float next[kCoreCount];
	std::copy(kDefaults, kDefaults + kCoreCount, next);
	for (const LookValue& o : kLooks[n].values)
		if (o.i) next[o.i] = o.v;
	for (int k : kKeep) next[k] = core[k];
	std::copy(next, next + kCoreCount, core);
}

// ---- Effect parameters. Param ids are written to saved projects: append new ones, never renumber. ----

enum ParamId {
	P_LOOK = 1,
	P_T_SHAPE, P_TYPE, P_CENTER, P_WIDTH, P_HEIGHT, P_RADIUS, P_ROTATION, P_SHAPE_LAYER, P_CLIP_ALPHA, P_BACK_LAYER, P_E_SHAPE,
	P_T_SHAPE2, P_SECOND, P_TYPE2, P_CENTER2, P_WIDTH2, P_HEIGHT2, P_RADIUS2, P_ROTATION2, P_E_SHAPE2,
	P_T_QUICK, P_FROST, P_LENS, P_EDGE, P_SHINE, P_E_QUICK,
	P_T_LENS, P_SOFT, P_DISP, P_MERGE, P_E_LENS,
	P_T_LIGHT, P_ANGLE, P_FOLLOW, P_E_LIGHT,
	P_T_COLOUR, P_BRIGHT, P_VIVID, P_TINT, P_TINT_AMT, P_E_COLOUR,
	P_T_SHADOW, P_SH_DARK, P_SH_SOFT, P_SH_DROP, P_E_SHADOW,
	P_T_DIM, P_DIM, P_DIM_SPREAD, P_E_DIM,
	P_T_GLOW, P_GLOW, P_GLOW_SIZE, P_GLOW_COLOR, P_GLOW_BLEND, P_E_GLOW,
	P_T_STROKE, P_ST_WIDTH, P_ST_FILL, P_ST_COLOR, P_ST_OPACITY, P_ST_COLOR2, P_ST_OPACITY2, P_ST_ANGLE, P_E_STROKE,
	P_T_GRAIN, P_GRAIN, P_GRAIN_SIZE, P_E_GRAIN,
	P_T_ADV, P_EMBOSS, P_RIM, P_IOR, P_SHEEN, P_E_ADV,
	P_T_ANIM, P_WOBBLE, P_WOBBLE_SPEED, P_E_ANIM,
	P_LIQUID_LETTERS,
	P_T_LUMA, P_THRESHOLD, P_MASK_SOFTNESS, P_INVERT, P_E_LUMA,
	P_T_LIQUID, P_LIQUID, P_LIQ_AMOUNT, P_VISCOSITY, P_TENSION, P_STRETCH, P_TAIL, P_RIPPLES, P_E_LIQUID,
	P_T_APPLE, P_GLARE, P_GLARE_FOCUS, P_GLARE_SIZE, P_FRESNEL, P_SHARP_RIM, P_DOME, P_E_APPLE,
	P_T_GROUP, P_SLOT2, P_SLOT3, P_SLOT4, P_SLOT5, P_SLOT6, P_SLOT7, P_SLOT8, P_E_GROUP,
	P_T_EXTRA, P_IRID, P_IRID_SIZE, P_LIGHT_COLOR, P_LIGHT2_COLOR, P_BACKLIGHT, P_FLUTES, P_FLUTE_WIDTH, P_FLUTE_ANGLE, P_THICKNESS, P_THICK_ANGLE, P_E_EXTRA,
	P_T_OV1, P_OV1_ON, P_OV1_BULGE, P_OV1_LENS, P_OV1_FROST, P_OV1_TINT, P_OV1_TINT_AMT, P_E_OV1,
	P_T_OV2, P_OV2_ON, P_OV2_BULGE, P_OV2_LENS, P_OV2_FROST, P_OV2_TINT, P_OV2_TINT_AMT, P_E_OV2,
	P_T_OV3, P_OV3_ON, P_OV3_BULGE, P_OV3_LENS, P_OV3_FROST, P_OV3_TINT, P_OV3_TINT_AMT, P_E_OV3,
	P_T_OV4, P_OV4_ON, P_OV4_BULGE, P_OV4_LENS, P_OV4_FROST, P_OV4_TINT, P_OV4_TINT_AMT, P_E_OV4,
	P_T_OV5, P_OV5_ON, P_OV5_BULGE, P_OV5_LENS, P_OV5_FROST, P_OV5_TINT, P_OV5_TINT_AMT, P_E_OV5,
	P_T_OV6, P_OV6_ON, P_OV6_BULGE, P_OV6_LENS, P_OV6_FROST, P_OV6_TINT, P_OV6_TINT_AMT, P_E_OV6,
	P_T_OV7, P_OV7_ON, P_OV7_BULGE, P_OV7_LENS, P_OV7_FROST, P_OV7_TINT, P_OV7_TINT_AMT, P_E_OV7,
	P_T_OV8, P_OV8_ON, P_OV8_BULGE, P_OV8_LENS, P_OV8_FROST, P_OV8_TINT, P_OV8_TINT_AMT, P_E_OV8,
	P_LAYER_COUNT,
};

enum Kind { K_TOPIC_CLOSED, K_END, K_FLOAT, K_ANGLE, K_COLOR, K_POPUP, K_CHECK, K_POINT, K_LAYER, K_LOOK };

struct Row {
	int id;
	Kind kind;
	int core; // glass_core::Params index (colours: the first of three), -1 = host only
	const char* label;
	float min, max, dflt; // K_POINT: dflt/max = default x/y in percent of the layer
	int prec;
	const char* items;
};

const char kShapeItems[] = "Rounded rectangle|Ellipse|Pill";

// Same labels and ranges as the Photoshop panel (photoshop/index.js SECTIONS); params.test.js compares them.
// Effect-control order. The index a host uses is the row's position + 1 (param 0 is the layer itself).
const Row kRows[] = {
	{ P_LOOK, K_LOOK, -1, "Look", 0, 0, 0, 0, kLookItems },

	{ P_T_SHAPE, K_TOPIC_CLOSED, -1, "Glass shape", 0, 0, 0, 0, nullptr },
	{ P_TYPE, K_POPUP, -1, "Shape", 0, 0, 1, 0, kShapeItems },
	{ P_CENTER, K_POINT, -1, "Center", 0, 50, 50, 0, nullptr },
	{ P_WIDTH, K_FLOAT, -1, "Width", 0, 8000, 800, 0, nullptr },
	{ P_HEIGHT, K_FLOAT, -1, "Height", 0, 8000, 400, 0, nullptr },
	{ P_RADIUS, K_FLOAT, -1, "Corner radius", 0, 2000, 80, 0, nullptr },
	{ P_ROTATION, K_ANGLE, -1, "Rotation", 0, 0, 0, 0, nullptr },
	{ P_SHAPE_LAYER, K_LAYER, -1, "Shape from layer", 0, 0, 0, 0, nullptr },
	{ P_CLIP_ALPHA, K_CHECK, -1, "Use clip alpha as shape", 0, 0, 0, 0, nullptr },
	{ P_BACK_LAYER, K_LAYER, -1, "Backdrop layer", 0, 0, 0, 0, nullptr },
	{ P_E_SHAPE, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },

	{ P_T_SHAPE2, K_TOPIC_CLOSED, -1, "Second shape (liquid merge)", 0, 0, 0, 0, nullptr },
	{ P_SECOND, K_CHECK, -1, "Add second shape", 0, 0, 0, 0, nullptr },
	{ P_TYPE2, K_POPUP, -1, "Shape", 0, 0, 2, 0, kShapeItems },
	{ P_CENTER2, K_POINT, -1, "Center", 0, 50, 75, 0, nullptr },
	{ P_WIDTH2, K_FLOAT, -1, "Width", 0, 8000, 300, 0, nullptr },
	{ P_HEIGHT2, K_FLOAT, -1, "Height", 0, 8000, 300, 0, nullptr },
	{ P_RADIUS2, K_FLOAT, -1, "Corner radius", 0, 2000, 80, 0, nullptr },
	{ P_ROTATION2, K_ANGLE, -1, "Rotation", 0, 0, 0, 0, nullptr },
	{ P_E_SHAPE2, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },

	{ P_T_QUICK, K_TOPIC_CLOSED, -1, "Quick adjust", 0, 0, 0, 0, nullptr },
	{ P_FROST, K_FLOAT, 5, "Frost", 0, 200, 4, 0, nullptr },
	{ P_LENS, K_FLOAT, 2, "Lens", 0, 200, 60, 0, nullptr },
	{ P_EDGE, K_FLOAT, 3, "Edge width", 1, 300, 30, 0, nullptr }, // starts stronger than the panel (params.test.js): on a video frame 16 barely shows
	{ P_SHINE, K_FLOAT, 1, "Shine", 0, 1, 0.75f, 2, nullptr },
	{ P_E_QUICK, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },

	{ P_T_LENS, K_TOPIC_CLOSED, -1, "Lens", 0, 0, 0, 0, nullptr },
	{ P_SOFT, K_FLOAT, 6, "Edge softness", 0, 100, 40, 0, nullptr },
	{ P_DISP, K_FLOAT, 4, "Dispersion", 0, 100, 20, 0, nullptr },
	{ P_MERGE, K_FLOAT, 20, "Merge", 0, 200, 24, 0, nullptr },
	{ P_LIQUID_LETTERS, K_CHECK, -1, "Liquid letters", 0, 1, 0, 0, nullptr },
	{ P_E_LENS, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },

	{ P_T_LIGHT, K_TOPIC_CLOSED, -1, "Light", 0, 0, 0, 0, nullptr },
	{ P_ANGLE, K_ANGLE, 0, "Direction", 0, 0, -45, 0, nullptr },
	{ P_FOLLOW, K_CHECK, -1, "Light follows motion", 0, 0, 0, 0, nullptr },
	{ P_E_LIGHT, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },

	{ P_T_COLOUR, K_TOPIC_CLOSED, -1, "Colour", 0, 0, 0, 0, nullptr },
	{ P_BRIGHT, K_FLOAT, 7, "Brightness", -1, 1, 0.02f, 2, nullptr },
	{ P_VIVID, K_FLOAT, 8, "Vividness", 0, 2, 1.15f, 2, nullptr },
	{ P_TINT, K_COLOR, 9, "Tint colour", 0, 0, 0, 0, nullptr },
	{ P_TINT_AMT, K_FLOAT, 12, "Tint amount", 0, 1, 0, 2, nullptr },
	{ P_E_COLOUR, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },

	{ P_T_SHADOW, K_TOPIC_CLOSED, -1, "Drop shadow", 0, 0, 0, 0, nullptr },
	{ P_SH_DARK, K_FLOAT, 13, "Darkness", 0, 1, 0.25f, 2, nullptr }, // likewise
	{ P_SH_SOFT, K_FLOAT, 14, "Softness", 0, 100, 24, 0, nullptr },
	{ P_SH_DROP, K_FLOAT, 15, "Drop", -50, 50, 8, 0, nullptr },
	{ P_E_SHADOW, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },

	{ P_T_DIM, K_TOPIC_CLOSED, -1, "Dim background", 0, 0, 0, 0, nullptr },
	{ P_DIM, K_FLOAT, 18, "Amount", 0, 1, 0, 2, nullptr },
	{ P_DIM_SPREAD, K_FLOAT, 19, "Spread", 0, 200, 40, 0, nullptr },
	{ P_E_DIM, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },

	{ P_T_GLOW, K_TOPIC_CLOSED, -1, "Inner glow", 0, 0, 0, 0, nullptr },
	{ P_GLOW, K_FLOAT, 25, "Amount", 0, 1, 0, 2, nullptr },
	{ P_GLOW_SIZE, K_FLOAT, 26, "Size", 1, 100, 12, 0, nullptr },
	{ P_GLOW_COLOR, K_COLOR, 27, "Glow colour", 0, 0, 0, 0, nullptr },
	{ P_GLOW_BLEND, K_POPUP, 30, "Blend mode", 0, 0, 1, 0, "Normal|Screen|Overlay|Soft light|Add|Multiply" },
	{ P_E_GLOW, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },

	{ P_T_STROKE, K_TOPIC_CLOSED, -1, "Stroke", 0, 0, 0, 0, nullptr },
	{ P_ST_WIDTH, K_FLOAT, 31, "Width", 0, 50, 0, 1, nullptr },
	{ P_ST_FILL, K_POPUP, 34, "Fill", 0, 0, 1, 0, "Solid colour|Gradient" },
	{ P_ST_COLOR, K_COLOR, 36, "Colour", 0, 0, 0, 0, nullptr },
	{ P_ST_OPACITY, K_FLOAT, 32, "Opacity", 0, 1, 1, 2, nullptr },
	{ P_ST_COLOR2, K_COLOR, 39, "End colour", 0, 0, 0, 0, nullptr },
	{ P_ST_OPACITY2, K_FLOAT, 33, "End opacity", 0, 1, 0.2f, 2, nullptr },
	{ P_ST_ANGLE, K_ANGLE, 35, "Angle", 0, 0, -45, 0, nullptr },
	{ P_E_STROKE, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },

	{ P_T_GRAIN, K_TOPIC_CLOSED, -1, "Film grain", 0, 0, 0, 0, nullptr },
	{ P_GRAIN, K_FLOAT, 16, "Amount", 0, 1, 0, 2, nullptr },
	{ P_GRAIN_SIZE, K_FLOAT, 17, "Size", 0.5f, 12, 1.5f, 1, nullptr },
	{ P_E_GRAIN, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },

	{ P_T_ADV, K_TOPIC_CLOSED, -1, "Advanced", 0, 0, 0, 0, nullptr },
	{ P_EMBOSS, K_FLOAT, 21, "Emboss", 0, 1, 0, 2, nullptr },
	{ P_RIM, K_FLOAT, 22, "Rim line", 0.2f, 8, 0.9f, 1, nullptr },
	{ P_IOR, K_FLOAT, 23, "Glass type", 1, 2.4f, 1.5f, 2, nullptr },
	{ P_SHEEN, K_FLOAT, 24, "Sheen", 0, 2, 1, 2, nullptr },
	{ P_E_ADV, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },

	{ P_T_ANIM, K_TOPIC_CLOSED, -1, "Animation", 0, 0, 0, 0, nullptr },
	{ P_WOBBLE, K_FLOAT, -1, "Wobble", 0, 100, 0, 1, nullptr },
	{ P_WOBBLE_SPEED, K_FLOAT, -1, "Wobble speed", 0, 10, 1, 2, nullptr },
	{ P_E_ANIM, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },
#ifdef LG_BRIGHTNESS
	{ P_T_LUMA, K_TOPIC_CLOSED, -1, "Brightness shape", 0, 0, 0, 0, nullptr },
	{ P_THRESHOLD, K_FLOAT, -1, "Threshold", 0, 1, 0.5f, 2, nullptr },
	{ P_MASK_SOFTNESS, K_FLOAT, -1, "Softness", 0, 1, 1, 2, nullptr },
	{ P_INVERT, K_CHECK, -1, "Invert", 0, 1, 0, 0, nullptr },
	{ P_E_LUMA, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },
#endif
	// Liquid motion: the glass moves like water when its shape moves. Last, so saved projects keep every earlier index.
	{ P_T_LIQUID, K_TOPIC_CLOSED, -1, "Liquid motion", 0, 0, 0, 0, nullptr },
	{ P_LIQUID, K_CHECK, -1, "Liquid", 0, 1, 0, 0, nullptr },
	{ P_LIQ_AMOUNT, K_FLOAT, -1, "Liquid amount", 0, 200, 100, 0, nullptr },
	{ P_VISCOSITY, K_FLOAT, -1, "Viscosity", 0, 100, 45, 0, nullptr },
	{ P_TENSION, K_FLOAT, -1, "Surface tension", 0, 100, 50, 0, nullptr },
	{ P_STRETCH, K_FLOAT, -1, "Stretch", 0, 100, 30, 0, nullptr },
	{ P_TAIL, K_FLOAT, -1, "Tail", 0, 100, 40, 0, nullptr },
	{ P_RIPPLES, K_FLOAT, -1, "Ripples", 0, 100, 25, 0, nullptr },
	{ P_E_LIQUID, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },
	// Apple glass (core 42..47): edge glare, Fresnel, sharp rim, dome. Appended, so saved projects keep their indices.
	{ P_T_APPLE, K_TOPIC_CLOSED, -1, "Apple glass", 0, 0, 0, 0, nullptr },
	{ P_GLARE, K_FLOAT, 42, "Edge glare", 0, 1, 0.85f, 2, nullptr },
	{ P_GLARE_FOCUS, K_FLOAT, 43, "Glare focus", 0, 1, 0.35f, 2, nullptr },
	{ P_GLARE_SIZE, K_FLOAT, 44, "Glare size", 1, 100, 24, 0, nullptr },
	{ P_FRESNEL, K_FLOAT, 45, "Fresnel", 0, 1, 0.4f, 2, nullptr },
	{ P_SHARP_RIM, K_FLOAT, 46, "Sharp rim", 0, 1, 0, 2, nullptr },
	{ P_DOME, K_FLOAT, 47, "Dome", 0, 1, 0, 2, nullptr },
	{ P_E_APPLE, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },
	// Liquid layers: with "Shape from layer" as the first, up to 8 layers become one liquid body that merges (Merge).
	{ P_T_GROUP, K_TOPIC_CLOSED, -1, "Liquid layers", 0, 0, 0, 0, nullptr },
	{ P_SLOT2, K_LAYER, -1, "Layer 2", 0, 0, 0, 0, nullptr },
	{ P_SLOT3, K_LAYER, -1, "Layer 3", 0, 0, 0, 0, nullptr },
	{ P_SLOT4, K_LAYER, -1, "Layer 4", 0, 0, 0, 0, nullptr },
	{ P_SLOT5, K_LAYER, -1, "Layer 5", 0, 0, 0, 0, nullptr },
	{ P_SLOT6, K_LAYER, -1, "Layer 6", 0, 0, 0, 0, nullptr },
	{ P_SLOT7, K_LAYER, -1, "Layer 7", 0, 0, 0, 0, nullptr },
	{ P_SLOT8, K_LAYER, -1, "Layer 8", 0, 0, 0, 0, nullptr },
	{ P_E_GROUP, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },
	{ P_T_EXTRA, K_TOPIC_CLOSED, -1, "Glass extras", 0, 0, 0, 0, nullptr },
	{ P_IRID, K_FLOAT, 48, "Iridescence", 0, 1, 0, 2, nullptr },
	{ P_IRID_SIZE, K_FLOAT, 49, "Iridescence size", 1, 100, 10, 0, nullptr },
	{ P_LIGHT_COLOR, K_COLOR, 50, "Main light colour", 0, 0, 0, 0, nullptr },
	{ P_LIGHT2_COLOR, K_COLOR, 53, "Opposite light colour", 0, 0, 0, 0, nullptr },
	{ P_BACKLIGHT, K_FLOAT, 56, "Backlight", 0, 1, 0, 2, nullptr },
	{ P_FLUTES, K_FLOAT, 57, "Flutes", 0, 1, 0, 2, nullptr },
	{ P_FLUTE_WIDTH, K_FLOAT, 58, "Flute width", 2, 100, 24, 0, nullptr },
	{ P_FLUTE_ANGLE, K_ANGLE, 59, "Flute angle", -180, 180, 0, 0, nullptr },
	{ P_THICKNESS, K_FLOAT, 60, "Thickness", 0, 100, 0, 0, nullptr },
	{ P_THICK_ANGLE, K_ANGLE, 61, "Thickness angle", -180, 180, 135, 0, nullptr },
	{ P_E_EXTRA, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },
	{ P_T_OV1, K_TOPIC_CLOSED, -1, "Override: Shape from layer", 0, 0, 0, 0, nullptr },
	{ P_OV1_ON, K_CHECK, -1, "Override", 0, 1, 0, 0, nullptr },
	{ P_OV1_BULGE, K_FLOAT, -1, "Bulge", 0, 1, 0, 2, nullptr },
	{ P_OV1_LENS, K_FLOAT, -1, "Lens", 0, 200, 80, 0, nullptr },
	{ P_OV1_FROST, K_FLOAT, -1, "Frost", 0, 200, 3, 0, nullptr },
	{ P_OV1_TINT, K_COLOR, -1, "Tint colour", 0, 0, 0, 0, nullptr },
	{ P_OV1_TINT_AMT, K_FLOAT, -1, "Tint amount", 0, 1, 0, 2, nullptr },
	{ P_E_OV1, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },

	{ P_T_OV2, K_TOPIC_CLOSED, -1, "Override: Layer 2", 0, 0, 0, 0, nullptr },
	{ P_OV2_ON, K_CHECK, -1, "Override", 0, 1, 0, 0, nullptr },
	{ P_OV2_BULGE, K_FLOAT, -1, "Bulge", 0, 1, 0, 2, nullptr },
	{ P_OV2_LENS, K_FLOAT, -1, "Lens", 0, 200, 80, 0, nullptr },
	{ P_OV2_FROST, K_FLOAT, -1, "Frost", 0, 200, 3, 0, nullptr },
	{ P_OV2_TINT, K_COLOR, -1, "Tint colour", 0, 0, 0, 0, nullptr },
	{ P_OV2_TINT_AMT, K_FLOAT, -1, "Tint amount", 0, 1, 0, 2, nullptr },
	{ P_E_OV2, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },

	{ P_T_OV3, K_TOPIC_CLOSED, -1, "Override: Layer 3", 0, 0, 0, 0, nullptr },
	{ P_OV3_ON, K_CHECK, -1, "Override", 0, 1, 0, 0, nullptr },
	{ P_OV3_BULGE, K_FLOAT, -1, "Bulge", 0, 1, 0, 2, nullptr },
	{ P_OV3_LENS, K_FLOAT, -1, "Lens", 0, 200, 80, 0, nullptr },
	{ P_OV3_FROST, K_FLOAT, -1, "Frost", 0, 200, 3, 0, nullptr },
	{ P_OV3_TINT, K_COLOR, -1, "Tint colour", 0, 0, 0, 0, nullptr },
	{ P_OV3_TINT_AMT, K_FLOAT, -1, "Tint amount", 0, 1, 0, 2, nullptr },
	{ P_E_OV3, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },

	{ P_T_OV4, K_TOPIC_CLOSED, -1, "Override: Layer 4", 0, 0, 0, 0, nullptr },
	{ P_OV4_ON, K_CHECK, -1, "Override", 0, 1, 0, 0, nullptr },
	{ P_OV4_BULGE, K_FLOAT, -1, "Bulge", 0, 1, 0, 2, nullptr },
	{ P_OV4_LENS, K_FLOAT, -1, "Lens", 0, 200, 80, 0, nullptr },
	{ P_OV4_FROST, K_FLOAT, -1, "Frost", 0, 200, 3, 0, nullptr },
	{ P_OV4_TINT, K_COLOR, -1, "Tint colour", 0, 0, 0, 0, nullptr },
	{ P_OV4_TINT_AMT, K_FLOAT, -1, "Tint amount", 0, 1, 0, 2, nullptr },
	{ P_E_OV4, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },

	{ P_T_OV5, K_TOPIC_CLOSED, -1, "Override: Layer 5", 0, 0, 0, 0, nullptr },
	{ P_OV5_ON, K_CHECK, -1, "Override", 0, 1, 0, 0, nullptr },
	{ P_OV5_BULGE, K_FLOAT, -1, "Bulge", 0, 1, 0, 2, nullptr },
	{ P_OV5_LENS, K_FLOAT, -1, "Lens", 0, 200, 80, 0, nullptr },
	{ P_OV5_FROST, K_FLOAT, -1, "Frost", 0, 200, 3, 0, nullptr },
	{ P_OV5_TINT, K_COLOR, -1, "Tint colour", 0, 0, 0, 0, nullptr },
	{ P_OV5_TINT_AMT, K_FLOAT, -1, "Tint amount", 0, 1, 0, 2, nullptr },
	{ P_E_OV5, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },

	{ P_T_OV6, K_TOPIC_CLOSED, -1, "Override: Layer 6", 0, 0, 0, 0, nullptr },
	{ P_OV6_ON, K_CHECK, -1, "Override", 0, 1, 0, 0, nullptr },
	{ P_OV6_BULGE, K_FLOAT, -1, "Bulge", 0, 1, 0, 2, nullptr },
	{ P_OV6_LENS, K_FLOAT, -1, "Lens", 0, 200, 80, 0, nullptr },
	{ P_OV6_FROST, K_FLOAT, -1, "Frost", 0, 200, 3, 0, nullptr },
	{ P_OV6_TINT, K_COLOR, -1, "Tint colour", 0, 0, 0, 0, nullptr },
	{ P_OV6_TINT_AMT, K_FLOAT, -1, "Tint amount", 0, 1, 0, 2, nullptr },
	{ P_E_OV6, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },

	{ P_T_OV7, K_TOPIC_CLOSED, -1, "Override: Layer 7", 0, 0, 0, 0, nullptr },
	{ P_OV7_ON, K_CHECK, -1, "Override", 0, 1, 0, 0, nullptr },
	{ P_OV7_BULGE, K_FLOAT, -1, "Bulge", 0, 1, 0, 2, nullptr },
	{ P_OV7_LENS, K_FLOAT, -1, "Lens", 0, 200, 80, 0, nullptr },
	{ P_OV7_FROST, K_FLOAT, -1, "Frost", 0, 200, 3, 0, nullptr },
	{ P_OV7_TINT, K_COLOR, -1, "Tint colour", 0, 0, 0, 0, nullptr },
	{ P_OV7_TINT_AMT, K_FLOAT, -1, "Tint amount", 0, 1, 0, 2, nullptr },
	{ P_E_OV7, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },

	{ P_T_OV8, K_TOPIC_CLOSED, -1, "Override: Layer 8", 0, 0, 0, 0, nullptr },
	{ P_OV8_ON, K_CHECK, -1, "Override", 0, 1, 0, 0, nullptr },
	{ P_OV8_BULGE, K_FLOAT, -1, "Bulge", 0, 1, 0, 2, nullptr },
	{ P_OV8_LENS, K_FLOAT, -1, "Lens", 0, 200, 80, 0, nullptr },
	{ P_OV8_FROST, K_FLOAT, -1, "Frost", 0, 200, 3, 0, nullptr },
	{ P_OV8_TINT, K_COLOR, -1, "Tint colour", 0, 0, 0, 0, nullptr },
	{ P_OV8_TINT_AMT, K_FLOAT, -1, "Tint amount", 0, 1, 0, 2, nullptr },
	{ P_E_OV8, K_END, -1, nullptr, 0, 0, 0, 0, nullptr },
	{ P_LAYER_COUNT, K_POPUP, -1, "Layers", 1, 9, 1, 0, "Auto|1|2|3|4|5|6|7|8" },
};
constexpr int kSlots = 8; // "Shape from layer" + Layer 2..8
constexpr int kOverrideRows = P_T_OV2 - P_T_OV1;
// Param id of slot i (0 = Shape from layer).
inline int SlotId(int i) { return i == 0 ? P_SHAPE_LAYER : P_SLOT2 + i - 1; }
inline int OverrideTopic(int i) { return P_T_OV1 + i * kOverrideRows; }
// Auto preserves projects and scripts that assign the original pickers directly.
inline int LayerLimit(int menu) { return menu <= 1 ? kSlots : std::min(menu - 1, kSlots); }
inline int VisibleLayers(int menu, unsigned assigned)
{
	if (menu > 1) return LayerLimit(menu);
	for (int i = kSlots - 1; i > 0; i--) if (assigned & (1u << i)) return i + 1;
	return 1;
}
const int kRowCount = sizeof kRows / sizeof kRows[0];

// Host param index of a ParamId (position in kRows + 1).
inline int IndexOf(int id)
{
	for (int i = 0; i < kRowCount; i++)
		if (kRows[i].id == id) return i + 1;
	return -1;
}

// ---- Settings: one frame's values, in pixels of the buffer being rendered ----

enum ShapeType { SHAPE_ROUNDED = 1, SHAPE_ELLIPSE, SHAPE_PILL };

struct Shape {
	int type = SHAPE_ROUNDED;
	float cx = 0, cy = 0, w = 0, h = 0, radius = 0, rotation = 0;
};

struct Settings {
	float core[kCoreCount];
	Shape shape[2];
	bool second = false, clipAlpha = false, follow = false;
	bool noGlass = false; // the input passes through untouched
	bool ownLayer = false; // the user's layer supplies the outline, not the backdrop
	bool textLayer = false, liquidLetters = false, brightnessMask = false, invertMask = false;
	float threshold = 0.5f, maskSoftness = 1;
	// Row-vector homography from render pixels to backdrop pixels; identity for already transformed inputs.
	double backdropMap[3][3] = { {1, 0, 0}, {0, 1, 0}, {0, 0, 1} };
	float wobble = 0, wobbleSpeed = 1, seconds = 0;
	// Liquid motion: the controls (0..1, amount 0..2), then what this frame works out from the recent motion (buffer px).
	bool liquid = false;
	float liqAmount = 1, viscosity = 0.45f, tension = 0.5f, stretch = 0.3f, tail = 0.4f, ripples = 0.25f;
	float lagX[8] = {}, lagY[8] = {}, velX[8] = {}, velY[8] = {}, liqExtent = 0; // per Liquid layers slot
	int slotUsed = 0; // bit i: Liquid layers slot i has a layer (1..7)
	int layerLimit = kSlots;
	signed char planeSlot[8] = {}; // mask plane k comes from Liquid layers slot planeSlot[k]
	bool overrideOn[kSlots] = {};
	float ovDome[kSlots] = {}, ovLens[kSlots] = {80, 80, 80, 80, 80, 80, 80, 80};
	float ovFrost[kSlots] = {3, 3, 3, 3, 3, 3, 3, 3};
	float ovTint[kSlots][3] = {{1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}};
	float ovTintAmt[kSlots] = {};
};

inline bool MergeParts(const Settings& s) { return s.ownLayer && (!s.textLayer || s.liquidLetters); }

// SDK matrices use row vectors; the translation is in the last row, and includes the parent chain.
inline void BackdropMap(const double layer[4][4], double dx, double dy, double map[3][3])
{
	const int axis[] = { 0, 1, 3 };
	const double scale[] = { dx, dy, 1 };
	for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++)
		map[i][j] = layer[axis[i]][axis[j]] * scale[j] / scale[i];
}

// Invert the camera pose before projecting the layer plane, including parented cameras.
inline bool CameraBackdropMap(const double layer[4][4], const double camera[4][4], double zoom, double width, double height,
	double dx, double dy, double map[3][3])
{
	double a[4][8] = {};
	for (int i = 0; i < 4; i++) {
		for (int j = 0; j < 4; j++) a[i][j] = camera[i][j];
		a[i][i + 4] = 1;
	}
	for (int c = 0; c < 4; c++) {
		int pivot = c;
		for (int r = c + 1; r < 4; r++) if (std::fabs(a[r][c]) > std::fabs(a[pivot][c])) pivot = r;
		if (!std::isfinite(a[pivot][c]) || std::fabs(a[pivot][c]) < 1e-12) return false;
		for (int j = 0; j < 8; j++) std::swap(a[c][j], a[pivot][j]);
		const double divisor = a[c][c];
		for (double& v : a[c]) v /= divisor;
		for (int r = 0; r < 4; r++) if (r != c) {
			const double factor = a[r][c];
			for (int j = 0; j < 8; j++) a[r][j] -= factor * a[c][j];
		}
	}
	double projected[4][4] = {};
	for (int i = 0; i < 4; i++) {
		double view[3] = {};
		for (int j = 0; j < 3; j++) for (int k = 0; k < 4; k++) view[j] += layer[i][k] * a[k][j + 4];
		projected[i][0] = view[0] * zoom + view[2] * width * 0.5;
		projected[i][1] = view[1] * zoom + view[2] * height * 0.5;
		projected[i][3] = view[2];
	}
	BackdropMap(projected, dx, dy, map);
	return true;
}

inline bool MapBackdrop(const double map[3][3], double x, double y, double& u, double& v)
{
	const double z = x * map[0][2] + y * map[1][2] + map[2][2];
	if (!std::isfinite(z) || z <= 1e-9) return false;
	u = (x * map[0][0] + y * map[1][0] + map[2][0]) / z;
	v = (x * map[0][1] + y * map[1][1] + map[2][1]) / z;
	return std::isfinite(u) && std::isfinite(v);
}

// Full-resolution lengths → this render's pixels. Centres arrive already scaled from the host.
inline void ScaleToBuffer(Settings& s, float ds)
{
	for (int k : kLengths) s.core[k] *= ds;
	for (float& frost : s.ovFrost) frost *= ds;
	for (Shape& sh : s.shape) {
		sh.w *= ds;
		sh.h *= ds;
		sh.radius *= ds;
	}
	s.wobble *= ds;
}

// Light angle turned toward the direction of travel; (dx, dy) = px moved this frame. Eases in with speed, so the
// light doesn't snap when the glass starts or stops.
inline float FollowLight(float angle, float dx, float dy, float ds)
{
	const float rad = 3.14159265f / 180;
	float speed = std::sqrt(dx * dx + dy * dy);
	if (speed < 1e-3f) return angle;
	float t = std::min(1.f, speed / (4 * std::max(ds, 0.01f)));
	float lx = std::sin(angle * rad) * (1 - t) + dx / speed * t, ly = -std::cos(angle * rad) * (1 - t) + dy / speed * t;
	return std::atan2(lx, -ly) / rad;
}

struct Rect {
	int l = 0, t = 0, r = 0, b = 0; // half-open
	bool empty() const { return r <= l || b <= t; }
	int w() const { return r - l; }
	int h() const { return b - t; }
};
inline Rect Grow(Rect a, int m) { return { a.l - m, a.t - m, a.r + m, a.b + m }; }
inline Rect Clip(Rect a, Rect b) { return { std::max(a.l, b.l), std::max(a.t, b.t), std::min(a.r, b.r), std::min(a.b, b.b) }; }
inline Rect Join(Rect a, Rect b)
{
	if (a.empty()) return b;
	if (b.empty()) return a;
	return { std::min(a.l, b.l), std::min(a.t, b.t), std::max(a.r, b.r), std::max(a.b, b.b) };
}

// How far outside the shape the engine reads or writes: lens reach (glass_core::lens_reach; ×2 as in Illustrator), shadow,
// dim halo and frost, in this render's pixels. Lens capped because the engine clamps samples anyway.
inline int Margin(const float* p, float ds, float shapeRadius = 0)
{
	float depth = std::max(p[3], 1.f), base = std::min(depth, 24 * ds) + std::max(0.f, depth - 24 * ds) * 0.25f;
	float lens = std::min(150 * ds, base * std::max(p[2], 0.f) / 100 * 2);
	if (shapeRadius > 0 && p[47] > 0) {
		const float dome = std::min(p[47], 1.f);
		const float bulgedDepth = depth + std::max(0.f, shapeRadius - depth) * dome;
		const float reach = base * (1 - dome) + bulgedDepth * 0.5f * dome;
		// Bound the dome's refracted offset at the engine's maximum slope, including the blue channel's dispersion.
		const float incidence = std::atan(3.f);
		const float bend = incidence - std::asin(std::sin(incidence) / std::clamp(p[23], 1.f, 3.f));
		const float dispersion = 1 + std::clamp(p[4] / 100, 0.f, 1.f) * 0.25f;
		lens = std::max(lens, std::max(base, reach) * std::max(p[2], 0.f) / 100 * 4 * std::tan(bend) * dispersion);
	}
	float shadow = p[13] > 0 ? p[14] * 1.5f + std::fabs(p[15]) : 0, dim = p[18] > 0 ? p[19] * 1.5f : 0;
	return (int)std::ceil(std::max({ depth, lens, shadow, dim }) + p[5] * 2) + 4;
}

// Settings already contain buffer-scaled lengths in both pre-render and render.
inline int RenderMargin(const Settings& s, float shapeRadius)
{
	const float merge = s.core[20] * 0.5f;
	int margin = Margin(s.core, 1);
	float lens = s.core[2], frost = s.core[5], dome = s.core[47];
	bool hasOverride = false;
	for (int i = 0; i < kSlots; i++) if (s.overrideOn[i]) {
		hasOverride = true;
		lens = std::max(lens, s.ovLens[i]);
		frost = std::max(frost, s.ovFrost[i]);
		dome = std::max(dome, s.ovDome[i]);
	}
	if (lens > s.core[2] || frost > s.core[5] || dome > s.core[47]) {
		float core[kCoreCount];
		std::copy_n(s.core, kCoreCount, core);
		core[2] = lens;
		core[5] = frost;
		core[47] = dome;
		margin = std::max(margin, Margin(core, 1, shapeRadius + std::max(0.f, merge) + s.liqExtent));
	}
	return margin + ((MergeParts(s) || hasOverride) ? (int)std::ceil(merge) : 0) + (int)std::ceil(s.liqExtent);
}

inline Rect ShapeBounds(const Shape& s, float grow)
{
	if (s.w <= 0 || s.h <= 0) return {};
	const float a = s.rotation * 3.14159265f / 180, c = std::fabs(std::cos(a)), sn = std::fabs(std::sin(a));
	float ex = s.w * 0.5f * c + s.h * 0.5f * sn + grow + 1, ey = s.w * 0.5f * sn + s.h * 0.5f * c + grow + 1;
	return { (int)std::floor(s.cx - ex), (int)std::floor(s.cy - ey), (int)std::ceil(s.cx + ex), (int)std::ceil(s.cy + ey) };
}

// Bounds of the built-in shape(s), including the bridge a smooth union can grow and the wobble.
inline Rect BuiltInBounds(const Settings& s)
{
	float merge = s.second ? std::max(s.core[20], 0.f) * 0.25f : 0;
	Rect b = ShapeBounds(s.shape[0], merge + s.wobble);
	return s.second ? Join(b, ShapeBounds(s.shape[1], merge + s.wobble)) : b;
}

// Signed distance to a shape (negative inside). `c`, `sn`: cos/sin of its rotation.
inline float ShapeDistance(const Shape& s, float c, float sn, float x, float y)
{
	const float dx = x - s.cx, dy = y - s.cy, px = dx * c + dy * sn, py = -dx * sn + dy * c, hw = s.w * 0.5f, hh = s.h * 0.5f;
	if (hw <= 0 || hh <= 0) return 1e9f;
	if (s.type == SHAPE_ELLIPSE) {
		float k0 = std::sqrt(px * px / (hw * hw) + py * py / (hh * hh));
		float k1 = std::sqrt(px * px / (hw * hw * hw * hw) + py * py / (hh * hh * hh * hh));
		return k1 < 1e-6f ? -std::min(hw, hh) : k0 * (k0 - 1) / k1;
	}
	const float r = s.type == SHAPE_PILL ? std::min(hw, hh) : std::min(std::max(s.radius, 0.f), std::min(hw, hh));
	const float qx = std::fabs(px) - hw + r, qy = std::fabs(py) - hh + r, ox = std::max(qx, 0.f), oy = std::max(qy, 0.f);
	return std::sqrt(ox * ox + oy * oy) + std::min(std::max(qx, qy), 0.f) - r;
}

// Scratch of one render thread; reused between frames so a sequence doesn't reallocate.
struct Scratch {
	std::vector<unsigned char> backdrop, mask, glass;
	std::vector<float> warpX, warpY, dist, edtZ, edtD;
	std::vector<int> edtV;
	std::vector<unsigned char> liquid;
};

// ---- Liquid motion, faked: no simulation, nothing carried between frames (AE renders frames in any order and in parallel).
// A mass follows the shape centre on a damped spring over the last second of motion; where it lags is the slosh.

constexpr int kLiquidSamples = 16;     // shape centre this many times over the window, oldest first
constexpr float kLiquidWindow = 1.0f;  // seconds of motion the liquid remembers

struct LiquidMotion { float lagX = 0, lagY = 0, velX = 0, velY = 0; };

// xs, ys: centre positions dt apart, oldest first, last = now. viscosity 0..1 = damping, tension 0..1 = spring speed.
inline LiquidMotion LiquidResponse(const float* xs, const float* ys, int n, float dt, float viscosity, float tension)
{
	LiquidMotion o;
	if (n < 2 || dt <= 0) return o;
	const float w = 2 * 3.14159265f * (0.8f + 4.2f * tension), zeta = 0.08f + 0.92f * viscosity;
	const int sub = 8;
	const float h = dt / sub;
	float x = xs[0], y = ys[0], vx = (xs[1] - xs[0]) / dt, vy = (ys[1] - ys[0]) / dt;
	for (int i = 0; i + 1 < n; i++)
		for (int k = 1; k <= sub; k++) {
			const float t = float(k) / sub, tx = xs[i] + (xs[i + 1] - xs[i]) * t, ty = ys[i] + (ys[i + 1] - ys[i]) * t;
			vx += (w * w * (tx - x) - 2 * zeta * w * vx) * h; // semi-implicit Euler: w*h < 0.3, stable
			vy += (w * w * (ty - y) - 2 * zeta * w * vy) * h;
			x += vx * h;
			y += vy * h;
		}
	o.lagX = x - xs[n - 1];
	o.lagY = y - ys[n - 1];
	o.velX = (xs[n - 1] - xs[n - 2]) / dt;
	o.velY = (ys[n - 1] - ys[n - 2]) / dt;
	return o;
}

// How far past its own bounds a liquid shape can reach: slosh, stretch and ripple.
inline float LiquidExtent(const Settings& s, int slot, float halfSize)
{
	if (!s.liquid) return 0;
	const float lag = std::min(std::hypot(s.lagX[slot], s.lagY[slot]) * s.liqAmount, 0.8f * halfSize);
	return lag + halfSize * std::min(s.stretch * s.liqAmount, 1.5f) + lag * s.ripples * 0.35f + 2;
}

// Bends the mask: stretched along the motion, the far side sloshing toward where the liquid lags (Tail = how much only the
// far side moves), and edge ripples while it settles. Inverse-mapped and bilinear, so the edge stays anti-aliased.
inline void WarpLiquid(const Settings& s, int slot, unsigned char* mask, const Rect& roi, Scratch& sc)
{
	const int w = roi.w(), h = roi.h();
	double sum = 0, mx = 0, my = 0;
	for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
		const float a = mask[size_t(y) * w + x];
		sum += a; mx += a * (x + 0.5); my += a * (y + 0.5);
	}
	if (sum < 255) return;
	const float cx = float(mx / sum), cy = float(my / sum), R = std::max(2.f, float(std::sqrt(sum / 255 / 3.14159265)));
	const float speed = std::hypot(s.velX[slot], s.velY[slot]), ux = speed > 1e-3f ? s.velX[slot] / speed : 1, uy = speed > 1e-3f ? s.velY[slot] / speed : 0;
	const float st = std::min(s.stretch * s.liqAmount * std::min(speed / (6 * R), 1.f), 1.5f);
	float Lx = s.lagX[slot] * s.liqAmount, Ly = s.lagY[slot] * s.liqAmount;
	const float L = std::hypot(Lx, Ly);
	if (L > 0.8f * R) { Lx *= 0.8f * R / L; Ly *= 0.8f * R / L; }
	const float Lc = std::min(L, 0.8f * R), ripple = s.ripples * Lc * 0.35f, phase = s.seconds * 2 * 3.14159265f * 1.5f;
	const float power = 1 + 3 * s.tail;
	if (st < 1e-3f && Lc < 0.05f) return;
	sc.liquid.assign(mask, mask + size_t(w) * h);
	const unsigned char* src = sc.liquid.data();
	for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
		float rx = x + 0.5f - cx, ry = y + 0.5f - cy;
		if (ripple > 0.01f) { // radial wave travelling round the edge: a soft three-lobe wobble plus a little fine detail
			const float th = std::atan2(ry, rx), wave = (std::sin(3 * th - phase) + 0.35f * std::sin(5 * th + 1.3f * phase)) / 1.35f;
			const float rr = std::hypot(rx, ry), k = 1 - ripple * wave * std::min(rr / R, 1.f) / std::max(rr, 1.f);
			rx *= k; ry *= k;
		}
		if (Lc > 0.05f) { // slosh: the side facing the lag moves with it, the other side stays
			const float side = std::clamp(0.5f + 0.5f * (rx * Lx + ry * Ly) / (Lc * R), 0.f, 1.f), m = std::pow(side, power);
			rx -= Lx * m; ry -= Ly * m;
		}
		if (st > 1e-3f) { // stretch along the motion, thinner across it (area kept)
			const float a = rx * ux + ry * uy, b = -rx * uy + ry * ux;
			const float a2 = a / (1 + st), b2 = b * (1 + st);
			rx = a2 * ux - b2 * uy; ry = a2 * uy + b2 * ux;
		}
		const float sx = cx + rx - 0.5f, sy = cy + ry - 0.5f;
		const int ix = int(std::floor(sx)), iy = int(std::floor(sy));
		const float fx = sx - ix, fy = sy - iy;
		float v = 0;
		for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) {
			const int px = ix + i, py = iy + j;
			if (px >= 0 && py >= 0 && px < w && py < h) v += src[size_t(py) * w + px] * (i ? fx : 1 - fx) * (j ? fy : 1 - fy);
		}
		mask[size_t(y) * w + x] = (unsigned char)(v + 0.5f);
	}
}

// Anti-aliased coverage of the built-in shape(s) over `roi`. Two shapes join with the same polynomial smooth minimum as
// glass_core::smooth_union, analytically: no distance transforms, so a merge costs almost nothing per frame.
inline void BuildMask(const Settings& s, const Rect& roi, Scratch& sc)
{
	const int w = roi.w(), h = roi.h();
	sc.mask.assign(size_t(w) * h, 0);
	const float rad = 3.14159265f / 180, k = std::max(s.core[20], 0.f);
	const float c0 = std::cos(s.shape[0].rotation * rad), s0 = std::sin(s.shape[0].rotation * rad);
	const float c1 = std::cos(s.shape[1].rotation * rad), s1 = std::sin(s.shape[1].rotation * rad);
	const Rect b = Clip(BuiltInBounds(s), roi);
	const bool wob = s.wobble > 0;
	if (wob) { // separable, so the sines come from two small tables instead of two calls per pixel
		const float f = 2 * 3.14159265f * 1.5f / std::max(1.f, std::max(s.shape[0].w, s.shape[0].h));
		const float ph = s.seconds * s.wobbleSpeed * 2 * 3.14159265f;
		sc.warpX.resize(w);
		sc.warpY.resize(h);
		for (int x = 0; x < w; x++) sc.warpX[x] = s.wobble * std::sin((x + roi.l) * f * 0.9f + ph * 1.3f + 1.7f);
		for (int y = 0; y < h; y++) sc.warpY[y] = s.wobble * std::sin((y + roi.t) * f + ph);
	}
	for (int y = b.t; y < b.b; y++) {
		unsigned char* row = sc.mask.data() + size_t(y - roi.t) * w - roi.l;
		for (int x = b.l; x < b.r; x++) {
			const float fx = x + 0.5f + (wob ? sc.warpY[y - roi.t] : 0), fy = y + 0.5f + (wob ? sc.warpX[x - roi.l] : 0);
			float d = ShapeDistance(s.shape[0], c0, s0, fx, fy);
			if (s.second) {
				const float d2 = ShapeDistance(s.shape[1], c1, s1, fx, fy);
				if (k > 0) {
					const float hh = std::max(k - std::fabs(d - d2), 0.f) / k;
					d = std::min(d, d2) - hh * hh * k * 0.25f;
				} else {
					d = std::min(d, d2);
				}
			}
			row[x] = (unsigned char)(std::min(std::max(0.5f - d, 0.f), 1.f) * 255 + 0.5f);
		}
	}
}

// ---- Pixels ----

struct World {
	unsigned char* data = nullptr;
	int rowbytes = 0, w = 0, h = 0, ox = 0, oy = 0; // ox, oy: buffer's top-left in layer coordinates
	Rect rect() const { return { ox, oy, ox + w, oy + h }; }
};

enum PixFmt { FMT_ARGB8, FMT_ARGB16, FMT_ARGBF, FMT_BGRA8, FMT_BGRAF };

// Channel order and white level: After Effects hands out ARGB (16-bit white = 32768), Premiere BGRA. Both straight alpha.
template <class T, int MAXV, int A_, int R_, int G_, int B_> struct Px {
	using Chan = T;
	static constexpr float Max = (float)MAXV;
	static constexpr int A = A_, R = R_, G = G_, B = B_;
};
using PxARGB8 = Px<uint8_t, 255, 0, 1, 2, 3>;
using PxARGB16 = Px<uint16_t, 32768, 0, 1, 2, 3>;
using PxARGBF = Px<float, 1, 0, 1, 2, 3>;
using PxBGRA8 = Px<uint8_t, 255, 3, 2, 1, 0>;
using PxBGRAF = Px<float, 1, 3, 2, 1, 0>;

template <class P> inline typename P::Chan* PixelAt(const World& w, int x, int y) // x, y in layer coordinates
{
	return reinterpret_cast<typename P::Chan*>(w.data + std::ptrdiff_t(y - w.oy) * w.rowbytes) + size_t(x - w.ox) * 4;
}

inline unsigned char ToByte(float v) { return (unsigned char)(std::min(std::max(v, 0.f), 1.f) * 255 + 0.5f); }

template <class P> inline unsigned char LayerMask(const typename P::Chan* px, const Settings& s)
{
	const float alpha = std::clamp(float(px[P::A]) / P::Max, 0.f, 1.f);
	if (!std::isfinite(alpha)) return 0;
	if (!s.brightnessMask) return ToByte(alpha);
	float luma = (0.2126f * px[P::R] + 0.7152f * px[P::G] + 0.0722f * px[P::B]) / P::Max;
	if (!std::isfinite(luma) || !std::isfinite(alpha)) return 0;
	luma = std::clamp(luma, 0.f, 1.f);
	const float coverage = s.maskSoftness > 0 ? std::clamp((luma - s.threshold) / s.maskSoftness + 0.5f, 0.f, 1.f) : (luma >= s.threshold ? 1.f : 0.f);
	return ToByte((s.invertMask ? 1.f - coverage : coverage) * alpha);
}

template <class P> inline typename P::Chan FromUnit(float v)
{
	if (P::Max == 1.f) return (typename P::Chan)v; // float keeps its range
	return (typename P::Chan)(std::min(std::max(v, 0.f), 1.f) * P::Max + 0.5f);
}

// Alpha plane of `src` over `roi` into the mask; returns the tight bounds of its non-zero pixels when asked.
template <class P> Rect AlphaBounds(const World& src)
{
	Rect b;
	b.l = src.ox + src.w;
	b.t = src.oy + src.h;
	b.r = src.ox;
	b.b = src.oy;
	for (int y = src.oy; y < src.oy + src.h; y++) {
		const typename P::Chan* row = PixelAt<P>(src, src.ox, y);
		for (int x = 0; x < src.w; x++)
			if (row[x * 4 + P::A] > 0) {
				b.l = std::min(b.l, src.ox + x);
				b.r = std::max(b.r, src.ox + x + 1);
				b.t = std::min(b.t, y);
				b.b = std::max(b.b, y + 1);
			}
	}
	return b;
}

// Backdrop as RGBA8 over `roi`, premultiplied so transparent areas read as black, edge-clamped past its bounds.
template <class P> void FillBackdrop(const World& back, const Rect& roi, Scratch& sc)
{
	using T = typename P::Chan;
	const int w = roi.w();
	const Rect br = back.rect();
	if (br.empty()) {
		std::fill(sc.backdrop.begin(), sc.backdrop.end(), (unsigned char)0);
		return;
	}
	for (int y = roi.t; y < roi.b; y++) {
		const T* row = PixelAt<P>(back, br.l, std::min(std::max(y, br.t), br.b - 1));
		unsigned char* d = sc.backdrop.data() + size_t(y - roi.t) * w * 4;
		for (int x = roi.l; x < roi.r; x++, d += 4) {
			const T* px = row + size_t(std::min(std::max(x, br.l), br.r - 1) - br.l) * 4;
			if (sizeof(T) == 1 && (float)px[P::A] == P::Max) {
				d[0] = (unsigned char)px[P::R];
				d[1] = (unsigned char)px[P::G];
				d[2] = (unsigned char)px[P::B];
			} else {
				const float k = (float)px[P::A] / (P::Max * P::Max);
				d[0] = ToByte(px[P::R] * k);
				d[1] = ToByte(px[P::G] * k);
				d[2] = ToByte(px[P::B] * k);
			}
			d[3] = 255;
		}
	}
}

// Pull comp pixels into layer space; AE applies the layer transform to our output after the effect.
inline void FillMappedBackdrop(const World& back, const Rect& roi, const Settings& s, Scratch& sc)
{
	const Rect br = back.rect();
	for (int y = roi.t; y < roi.b; y++) for (int x = roi.l; x < roi.r; x++) {
		unsigned char* d = sc.backdrop.data() + (size_t(y - roi.t) * roi.w() + x - roi.l) * 4;
		double u = 0, v = 0;
		if (!back.data || br.empty() || !MapBackdrop(s.backdropMap, x + 0.5, y + 0.5, u, v)) {
			d[0] = d[1] = d[2] = 0; d[3] = 255;
			continue;
		}
		u = std::clamp(u - 0.5, double(br.l), double(br.r - 1));
		v = std::clamp(v - 0.5, double(br.t), double(br.b - 1));
		const int ix = int(std::floor(u)), iy = int(std::floor(v));
		const float fx = float(u - ix), fy = float(v - iy);
		float rgb[3] = {};
		for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) {
			const auto* p = PixelAt<PxARGB8>(back, std::min(ix + i, br.r - 1), std::min(iy + j, br.b - 1));
			const float weight = (i ? fx : 1 - fx) * (j ? fy : 1 - fy) * p[0] / (255.f * 255.f);
			for (int c = 0; c < 3; c++) rgb[c] += p[c + 1] * weight;
		}
		for (int c = 0; c < 3; c++) d[c] = ToByte(rgb[c]);
		d[3] = 255;
	}
}

// Squared distance transform in place (Felzenszwalb and Huttenlocher), rows then columns.
inline void SquaredDistance(std::vector<float>& g, int w, int h, Scratch& sc)
{
	const int longest = std::max(w, h);
	sc.edtD.resize(longest);
	sc.edtV.resize(longest);
	sc.edtZ.resize(longest + 1);
	const auto line = [&](float* f, int n, int step) {
		int* v = sc.edtV.data();
		float* z = sc.edtZ.data(), * d = sc.edtD.data();
		int k = 0;
		v[0] = 0;
		z[0] = -1e20f;
		z[1] = 1e20f;
		for (int q = 1; q < n; q++) {
			const float fq = f[q * step] + float(q) * q;
			float s;
			for (;;) {
				const int p = v[k];
				s = (fq - f[p * step] - float(p) * p) / (2.f * (q - p));
				if (s > z[k] || k == 0) break;
				k--;
			}
			k++;
			v[k] = q;
			z[k] = s;
			z[k + 1] = 1e20f;
		}
		k = 0;
		for (int q = 0; q < n; q++) {
			while (z[k + 1] < q) k++;
			const int p = v[k];
			d[q] = f[p * step] + float(q - p) * (q - p);
		}
		for (int q = 0; q < n; q++) f[q * step] = d[q];
	};
	for (int y = 0; y < h; y++) line(g.data() + size_t(y) * w, w, 1);
	for (int x = 0; x < w; x++) line(g.data() + x, h, w);
}

// Separate parts of one layer fuse into one liquid body: closing by r px (grow, then shrink back), so parts within 2r grow a
// neck and inner corners round off, however many parts there are. Uses the edge pixels' coverage for sub-pixel distance.
inline void FuseParts(unsigned char* mask, int w, int h, float r, Scratch& sc)
{
	if (r < 0.5f) return;
	const size_t n = size_t(w) * h;
	const float far_ = 1e20f;
	sc.dist.resize(n);
	for (size_t i = 0; i < n; i++) { // distance to the shape
		const float a = mask[i] / 255.f, e = std::max(0.f, 0.5f - a);
		sc.dist[i] = mask[i] == 255 ? 0.f : mask[i] == 0 ? far_ : e * e;
	}
	SquaredDistance(sc.dist, w, h, sc);
	for (size_t i = 0; i < n; i++) { // grown coverage, then distance to outside it
		const float a = std::min(std::max(r - std::sqrt(sc.dist[i]) + 0.5f, 0.f), 1.f), e = std::max(0.f, a - 0.5f);
		sc.dist[i] = a >= 1.f ? far_ : a <= 0.f ? 0.f : e * e;
	}
	SquaredDistance(sc.dist, w, h, sc);
	for (size_t i = 0; i < n; i++) { // shrunk back; the original edge stays exactly as drawn
		const unsigned char c = ToByte(std::sqrt(sc.dist[i]) - r + 0.5f);
		if (c > mask[i]) mask[i] = c;
	}
}

// Unnormalized box blur of the sum of the supplied masks. The shared kernel area cancels in the ownership ratio.
inline void BoxCoverage(const unsigned char* masks, int planes, int w, int h, int radius, std::vector<int>& coverage)
{
	const size_t n = size_t(w) * h;
	std::vector<int> columns(w, 0);
	const auto addRow = [&](int y, int sign) {
		for (int k = 0; k < planes; k++) {
			const unsigned char* row = masks + n * k + size_t(y) * w;
			for (int x = 0; x < w; x++) columns[x] += sign * row[x];
		}
	};
	for (int y = 0; y < std::min(h, radius + 1); y++) addRow(y, 1);
	for (int y = 0; y < h; y++) {
		int sum = 0;
		for (int x = 0; x < std::min(w, radius + 1); x++) sum += columns[x];
		int* row = coverage.data() + size_t(y) * w;
		for (int x = 0; x < w; x++) {
			row[x] = sum;
			if (x + radius + 1 < w) sum += columns[x + radius + 1];
			if (x >= radius) sum -= columns[x - radius];
		}
		if (y + radius + 1 < h) addRow(y + radius + 1, 1);
		if (y >= radius) addRow(y - radius, -1);
	}
}

inline int BlendOverrides(const Settings& s, int w, int h, int planes, unsigned overrides, Scratch& sc)
{
	const size_t n = size_t(w) * h;
	const int radius = std::max(4, (int)std::round(s.core[20] * 0.5f));
	std::vector<int> total(n), coverage(n);
	BoxCoverage(sc.mask.data(), planes, w, h, radius, total);
	std::vector<unsigned char> glass(n * 4);
	std::vector<float> delta(n * 3, 0);
	for (int k = 0; k < planes; k++) {
		if (!(overrides & (1u << k))) continue;
		const int slot = s.planeSlot[k];
		float core[kCoreCount];
		std::copy_n(s.core, kCoreCount, core);
		core[47] = s.ovDome[slot];
		core[2] = s.ovLens[slot];
		core[5] = s.ovFrost[slot];
		std::copy_n(s.ovTint[slot], 3, core + 9);
		core[12] = s.ovTintAmt[slot];
		const int err = lg_render(core, sc.backdrop.data(), sc.mask.data(), planes, w, h, glass.data(), nullptr);
		if (err) return err;
		BoxCoverage(sc.mask.data() + n * k, 1, w, h, radius, coverage);
		// Each pass has the same alpha. Weight its RGB difference from the global pass, then round once.
		for (size_t i = 0; i < n; i++) {
			if (!coverage[i] || !sc.glass[4 * i + 3]) continue;
			const float weight = float(coverage[i]) / total[i];
			for (int c = 0; c < 3; c++) delta[3 * i + c] += weight * (glass[4 * i + c] - sc.glass[4 * i + c]);
		}
	}
	for (size_t i = 0; i < n; i++)
		for (int c = 0; c < 3; c++) {
			unsigned char& channel = sc.glass[4 * i + c];
			channel = (unsigned char)(std::clamp(channel + delta[3 * i + c], 0.f, 255.f) + 0.5f);
		}
	return 0;
}

// The whole frame. `in` passes through untouched outside the glass at its full bit depth; only the shape's bounds plus
// `Margin` go through the 8-bit engine. shapeLayer: alpha source instead of the built-in shape. backLayer: backdrop instead of `in`.
// shortcut: the engine is 8-bit, so inside the glass 16/32-bit footage is quantized and HDR clipped; add an f32 path to glass_core when banding shows up.
// under8: what's under the layer, 8-bit ARGB whatever the project depth; wins over `in` and backLayer as the backdrop.
// shapes[1..nShapes-1]: the other Liquid layers; all shapes fuse into one body (engine smooth union, Merge px).
template <class P> int RenderFrameT(const Settings& s, const World& in, const World& out, const World* shapeLayer, const World* backLayer, const World* under8, Scratch& sc, const World* const* more, int nMore)
{
	using T = typename P::Chan;
	const Rect outR = out.rect();
	const size_t pxBytes = 4 * sizeof(T);

	// Pass-through. Clip-alpha mode outputs the glass alone: the layer below shows around it.
	const Rect both = Clip(outR, s.clipAlpha && !s.noGlass ? Rect{} : in.rect());
	for (int y = outR.t; y < outR.b; y++) {
		T* o = PixelAt<P>(out, outR.l, y);
		if (y < both.t || y >= both.b || both.empty()) {
			memset(o, 0, size_t(out.w) * pxBytes);
			continue;
		}
		if (both.l > outR.l) memset(o, 0, size_t(both.l - outR.l) * pxBytes);
		memcpy(PixelAt<P>(out, both.l, y), PixelAt<P>(in, both.l, y), size_t(both.w()) * pxBytes);
		if (both.r < outR.r) memset(PixelAt<P>(out, both.r, y), 0, size_t(outR.r - both.r) * pxBytes);
	}

	if (s.noGlass) return 0;
	const World* alpha = shapeLayer ? shapeLayer : (s.ownLayer || s.clipAlpha) ? &in : nullptr;
	Rect bounds = alpha ? AlphaBounds<P>(*alpha) : BuiltInBounds(s);
	for (int k = 0; k < nMore; k++) bounds = Join(bounds, AlphaBounds<P>(*more[k]));
	if (bounds.empty()) return 0;
	const int margin = RenderMargin(s, std::min(bounds.w(), bounds.h()) * 0.5f);
	// Buffer reaches `margin` past the frame so a shape cut by the frame edge has no false edge there.
	const Rect roi = Clip(Grow(bounds, margin), Grow(outR, margin));
	if (roi.empty() || Clip(roi, outR).empty()) return 0;
	const int w = roi.w(), h = roi.h();
	const size_t n = size_t(w) * h;

	const int planes = 1 + (alpha ? nMore : 0);
	if (alpha) {
		sc.mask.assign(n * planes, 0);
		for (int k = 0; k < planes; k++) {
			const World& src = k == 0 ? *alpha : *more[k - 1];
			unsigned char* plane = sc.mask.data() + n * k;
			const Rect a = Clip(src.rect(), roi);
			for (int y = a.t; y < a.b; y++) {
				const T* row = PixelAt<P>(src, a.l, y);
				unsigned char* m = plane + size_t(y - roi.t) * w + (a.l - roi.l);
				for (int x = 0; x < a.w(); x++) m[x] = LayerMask<P>(row + x * 4, s);
			}
		}
	} else {
		BuildMask(s, roi, sc);
	}
	if (s.liquid) for (int k = 0; k < planes; k++) WarpLiquid(s, s.planeSlot[k], sc.mask.data() + n * k, roi, sc);
	if (planes == 1 && MergeParts(s)) FuseParts(sc.mask.data(), w, h, s.core[20] * 0.5f, sc);

	// Backdrop to RGBA8.
	sc.backdrop.resize(n * 4);
	if (under8) FillMappedBackdrop(*under8, roi, s, sc);
	else FillBackdrop<P>(backLayer ? *backLayer : in, roi, sc);

	sc.glass.resize(n * 4);
	int e = lg_render(s.core, sc.backdrop.data(), sc.mask.data(), (unsigned)planes, (unsigned)w, (unsigned)h, sc.glass.data(), nullptr);
	if (e) return e;
	unsigned overrides = 0;
	if (shapeLayer) for (int k = 0; k < planes; k++)
		if (s.overrideOn[s.planeSlot[k]]) overrides |= 1u << k;
	if (overrides && (e = BlendOverrides(s, w, h, planes, overrides, sc))) return e;

	// Straight-alpha "over": glass and shadow on what the output already holds.
	const Rect draw = Clip(roi, outR);
	for (int y = draw.t; y < draw.b; y++) {
		const unsigned char* g = sc.glass.data() + (size_t(y - roi.t) * w + (draw.l - roi.l)) * 4;
		T* o = PixelAt<P>(out, draw.l, y);
		for (int x = 0; x < draw.w(); x++, g += 4, o += 4) {
			if (!g[3]) continue;
			if (g[3] == 255) {
				o[P::R] = FromUnit<P>(g[0] / 255.f);
				o[P::G] = FromUnit<P>(g[1] / 255.f);
				o[P::B] = FromUnit<P>(g[2] / 255.f);
				o[P::A] = (T)P::Max;
				continue;
			}
			const float ga = g[3] / 255.f, ba = (float)o[P::A] / P::Max, under = ba * (1 - ga), a = ga + under;
			const float kg = ga / a / 255.f, kb = under / a;
			o[P::R] = FromUnit<P>(g[0] * kg + o[P::R] / P::Max * kb);
			o[P::G] = FromUnit<P>(g[1] * kg + o[P::G] / P::Max * kb);
			o[P::B] = FromUnit<P>(g[2] * kg + o[P::B] / P::Max * kb);
			o[P::A] = FromUnit<P>(a);
		}
	}
	return 0;
}

inline int RenderFrame(PixFmt f, const Settings& s, const World& in, const World& out, const World* shapeLayer, const World* backLayer, Scratch& sc, const World* under8 = nullptr,
	const World* const* more = nullptr, int nMore = 0)
{
	switch (f) {
	case FMT_ARGB8: return RenderFrameT<PxARGB8>(s, in, out, shapeLayer, backLayer, under8, sc, more, nMore);
	case FMT_ARGB16: return RenderFrameT<PxARGB16>(s, in, out, shapeLayer, backLayer, under8, sc, more, nMore);
	case FMT_ARGBF: return RenderFrameT<PxARGBF>(s, in, out, shapeLayer, backLayer, under8, sc, more, nMore);
	case FMT_BGRA8: return RenderFrameT<PxBGRA8>(s, in, out, shapeLayer, backLayer, under8, sc, more, nMore);
	case FMT_BGRAF: return RenderFrameT<PxBGRAF>(s, in, out, shapeLayer, backLayer, under8, sc, more, nMore);
	}
	return -1;
}
