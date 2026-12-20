#pragma once

namespace Raven
{
	/// @brief The player's teammates around a fall.
	class Followers
	{
	public:
		/// @brief Nearest teammates able to help: NPCs that are standing and not summoned.
		/// @return Up to a_maxCount actors within a_maxDistance, nearest first.
		static std::vector<RE::Actor*> FindRescuers(float a_maxDistance, int a_maxCount);

		/// @brief True when a teammate is standing and no hostile within a_radius is in combat.
		static bool IsFightOver(float a_radius);
	};
}
