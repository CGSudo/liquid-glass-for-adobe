#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>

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
