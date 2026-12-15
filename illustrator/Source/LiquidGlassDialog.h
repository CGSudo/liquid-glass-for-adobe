// Settings window: the HTML panel (ui/panel.html) hosted in WebView2. Kept free of Illustrator SDK types so
// test/dialog_test.cpp can run it on its own.
#pragma once
#include <cwchar> // wchar_t: the SDK projects build with /Zc:wchar_t-
#include <array>
#include <optional>

constexpr int kParamCount = 62; // = glass_core::Params
extern const float kDefaults[kParamCount];
constexpr const char* kVersion = "0.9.0";
constexpr int kOverrideParams[] = { 47, 2, 5, 9, 10, 11, 12 };
constexpr float kOverrideLimits[] = { 1, 200, 200, 1, 1, 1, 1 };

struct ShapeOverride {
	bool enabled = false;
	std::array<float, 7> optics{};
	bool operator==(const ShapeOverride& other) const { return enabled == other.enabled && optics == other.optics; }
};

struct LiquidSettings {
	std::optional<bool> merge; // omitted keys retain the legacy merge distance
	std::optional<ShapeOverride> shape; // present while editing one direct child
};

struct PanelContext {
	bool text = false;
	int masks = 1;
	int rgb[3] = { -1, -1, -1 };
};

struct DialogHost {
	void* parent = nullptr;                           // owner window (HWND)
	float docWidthPt = 612;                           // stands in for the film frame width (grain sizes)
	bool allowPreview = true;
	void (*preview)(const float* p, const LiquidSettings&, void* ctx) = nullptr;
	void (*refresh)(const float* p, const LiquidSettings&, void* ctx) = nullptr;
	PanelContext (*panelContext)(void* ctx) = nullptr;
	void* ctx = nullptr;
	const wchar_t* selfTest = nullptr;                // test only: script run once the panel is ready
	const wchar_t* testDataDir = nullptr;             // test only: isolate presets and the browser profile
};

// Modal. Edits `p` in place and returns true on OK; on Cancel `p` is left as it came in.
bool RunDialog(float* p, LiquidSettings& liquid, const DialogHost& host);
