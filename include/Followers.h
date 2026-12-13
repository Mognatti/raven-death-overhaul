#pragma once

namespace Raven::Followers
{
	/// @brief Nearest teammates able to help: NPCs that are standing and not summoned.
	/// @return Up to a_maxCount actors within a_maxDistance, nearest first.
	std::vector<RE::Actor*> FindRescuers(float a_maxDistance, int a_maxCount);

	/// @brief True when a teammate is standing and no hostile within a_radius is in combat.
	bool IsFightOver(float a_radius);
}
