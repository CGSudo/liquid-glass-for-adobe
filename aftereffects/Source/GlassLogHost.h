#pragma once
#include "LiquidGlassNames.h"
#include "GlassLog.h"

namespace glass_log {
constexpr Host Config() noexcept { return { "AE", L"ae", LG_NAME, LG_VERSION }; }
}
