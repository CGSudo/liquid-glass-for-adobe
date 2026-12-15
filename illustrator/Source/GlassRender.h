#pragma once
#include "LiquidGlassDialog.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

constexpr int kMergeDistance = 20;

inline float EffectiveMerge(float distance, std::optional<bool> enabled)
{
	return enabled.value_or(true) ? distance : 0.f;
}

inline bool ApplyOverride(float* p, const ShapeOverride& shape, float scale)
{
	if (!shape.enabled) return false;
	bool changed = false;
	for (std::size_t i = 0; i < shape.optics.size(); ++i) {
		const int slot = kOverrideParams[i];
		const float v = shape.optics[i] * (slot == 5 ? scale : 1.f);
		changed |= p[slot] != v;
		p[slot] = v;
	}
	return changed;
}

// Unnormalized box filter. Kernel size cancels in the ratio of local to total coverage.
inline void BoxCoverage(const unsigned char* masks, std::size_t planes, int w, int h, int radius,
	std::vector<std::int64_t>& coverage)
{
	const auto size = std::size_t(w) * h;
	std::vector<std::int64_t> columns(w);
	const auto addRow = [&](int y, int sign) {
		for (std::size_t k = 0; k < planes; ++k) {
			const auto* row = masks + k * size + std::size_t(y) * w;
			for (int x = 0; x < w; ++x) columns[x] += sign * row[x];
		}
	};
	for (int y = 0; y < std::min(h, radius + 1); ++y) addRow(y, 1);
	for (int y = 0; y < h; ++y) {
		std::int64_t sum = 0;
		for (int x = 0; x < std::min(w, radius + 1); ++x) sum += columns[x];
		for (int x = 0; x < w; ++x) {
			coverage[std::size_t(y) * w + x] = sum;
			if (x + radius + 1 < w) sum += columns[x + radius + 1];
			if (x >= radius) sum -= columns[x - radius];
		}
		if (y + radius + 1 < h) addRow(y + radius + 1, 1);
		if (y >= radius) addRow(y - radius, -1);
	}
}

template<class Render>
int BlendOverrides(const float* p, float scale, const std::vector<unsigned char>& masks, int w, int h,
	const std::vector<ShapeOverride>& shapes, std::vector<unsigned char>& base, Render render)
{
	const auto size = std::size_t(w) * h;
	const int radius = int(std::clamp(std::round(p[kMergeDistance] / 2), 4.f, float(std::max({ 4, w, h }))));
	std::vector<std::int64_t> total, coverage;
	std::vector<unsigned char> local;
	std::vector<float> delta;
	for (std::size_t plane = 0; plane < shapes.size(); ++plane) {
		if (!shapes[plane].enabled) continue;
		float optics[kParamCount];
		std::copy_n(p, kParamCount, optics);
		if (!ApplyOverride(optics, shapes[plane], scale)) continue;
		if (total.empty()) {
			total.resize(size);
			coverage.resize(size);
			local.resize(size * 4);
			delta.resize(size * 3);
			BoxCoverage(masks.data(), shapes.size(), w, h, radius, total);
		}
		if (const int error = render(optics, local.data())) return error;
		BoxCoverage(masks.data() + plane * size, 1, w, h, radius, coverage);
		// The base owns alpha. Blend each RGB pass against that same base and round once.
		for (std::size_t i = 0; i < size; ++i) {
			if (!coverage[i] || !base[4 * i + 3]) continue;
			const float weight = float(coverage[i]) / float(total[i]);
			for (int c = 0; c < 3; ++c) delta[3 * i + c] += weight * (local[4 * i + c] - base[4 * i + c]);
		}
	}
	if (!delta.empty()) {
		for (std::size_t i = 0; i < size; ++i) {
			for (int c = 0; c < 3; ++c) {
				auto& channel = base[4 * i + c];
				channel = static_cast<unsigned char>(std::clamp(channel + delta[3 * i + c], 0.f, 255.f) + 0.5f);
			}
		}
	}
	return 0;
}

// Newest edit plus item count, which also catches removals from the backdrop.
struct Below {
	std::size_t stamp = 0, count = 0;
	bool operator!=(const Below& other) const { return stamp != other.stamp || count != other.count; }
};

using SourceBounds = std::optional<std::array<double, 4>>;

struct RenderState {
	SourceBounds source;
	Below below;

	bool NeedsRender(const RenderState& last) const
	{
		return (source && source != last.source) || below != last.below;
	}
};

struct PixelBounds {
	int left, top, right, bottom;
	bool Empty() const { return right <= left || bottom <= top; }
};

// Rasterize produces an axis-aligned image. Match its crop's top-left in y-up art points
// to the measured art bounds of the resized raster, regardless of the matrix's origin.
template <class Matrix, class Rect>
Matrix PlaceRasterCrop(Matrix matrix, const Rect& full, int w, int h, const PixelBounds& crop, const Rect& placed)
{
	const auto left = full.left + (full.right - full.left) * crop.left / w;
	const auto top = full.top - (full.top - full.bottom) * crop.top / h;
	matrix.tx += left - placed.left;
	matrix.ty += top - placed.top;
	return matrix;
}

inline PixelBounds AlphaBounds(const unsigned char* rgba, int w, int h)
{
	PixelBounds b{ w, h, 0, 0 };
	for (int y = 0; y < h; ++y) {
		for (int x = 0; x < w; ++x) {
			if (!rgba[(std::size_t(y) * w + x) * 4 + 3]) continue;
			b.left = std::min(b.left, x);
			b.top = std::min(b.top, y);
			b.right = std::max(b.right, x + 1);
			b.bottom = y + 1;
		}
	}
	return b;
}

// Work in render pixels so the padding follows the engine's lens and blur at any PPI.
inline float RenderPadding(const float* p, float scale, float shapeRadius, std::size_t parts)
{
	const auto blur = [scale](float size) { return 3 * std::max(1.f, std::round(size * scale / 2)); };
	const float merge = parts > 1 ? std::max(0.f, p[20]) * scale * (parts - 1) / 4 : 0;
	const float rim = std::max(1.f, p[3] * scale), dome = std::clamp(p[47], 0.f, 1.f);
	const float depth = rim + std::max(0.f, shapeRadius * scale + merge - rim) * dome;
	const float base = std::min(rim, 24.f) + std::max(0.f, rim - 24) * 0.25f;
	const float reach = base * (1 - dome) + depth * 0.5f * dome;
	// The engine caps surface slope at 3. Include the farthest (blue) refracted sample.
	const float incidence = std::atan(3.f);
	const float bend = incidence - std::asin(std::sin(incidence) / std::clamp(p[23], 1.f, 3.f));
	const float dispersion = 1 + std::clamp(p[4] / 100, 0.f, 1.f) * 0.25f;
	const float lens = reach * std::max(0.f, p[2]) / 100 * 4 * std::tan(bend) * dispersion;
	const float frost = p[5] * scale >= 1 ? blur(p[5]) : 0;
	const float flutes = 0.4f * std::clamp(p[57], 0.f, 1.f) * std::max(1.f, p[58] * scale);
	const float sampling = lens + frost + flutes + std::max(0.f, p[60] * scale);
	const float surface = 2 * std::max(1.f, std::round(depth / 6));
	const float shadow = p[13] > 0 ? blur(p[14]) + std::fabs(p[15]) * scale : 0;
	const float dim = p[18] > 0 ? blur(p[19]) : 0;
	return std::ceil(merge + std::max({ sampling, surface, shadow, dim })) + 2;
}
