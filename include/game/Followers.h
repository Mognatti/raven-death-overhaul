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

		/// @brief Starts listening for hits, to know who attacks a rescuer.
		static void Register();

		/// @brief The followers whose attackers are recorded from now on; an empty list stops it.
		static void WatchRescuers(const std::vector<RE::Actor*>& a_rescuers);

		/// @brief Who last hit a_rescuer since the previous call, then forgets it.
		/// @return Nullptr when nobody did. Hits from the player or teammates do not count.
		static RE::Actor* TakeAttacker(RE::Actor* a_rescuer);
	};
}
