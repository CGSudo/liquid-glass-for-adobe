#pragma once
#include "GlassHost.h"
#include "GlassHelpGen.h"

namespace studio {
// Offer the familiar stream label alongside the new display name when they differ.
inline std::string HelpLabel(const Row& row)
{
	const auto help = SettingHelp(row.id);
	return help.rename ? std::string(help.name) + " (" + row.label + ")" : row.label;
}
}
