#pragma once

#include <string>

namespace Raven
{
	/// @brief Game rules with no engine access, shared by the plugin and the player script so both decide the same way.
	class Rules
	{
	public:
		/// @brief Followers and items can still get the player up: the Toll is under its limit, or there is no limit.
		static bool CanBeHelped(int a_toll, int a_limit, bool a_noLimit);

		/// @brief A Forgotten Death can be used while down: one is carried, the Toll allows help and no debt is owed.
		static bool CanUseForgottenDeath(int a_carried, bool a_canBeHelped, int a_debt);

		/// @brief Gold added to the debt by "Respawn here and pay the price": level x gold per level, rounded down.
		static int PriceInGold(int a_level, float a_goldPerLevel);

		/// @brief Second line of the "pay the price" option.
		static std::string PayLabel(int a_price, int a_healthPercent, int a_debt);

		/// @brief How many of a stack of a_count go into the satchel: a_percent of them, with the fraction left
		/// rounded up when a_roll (0 to 1) falls under it, so single items drop a_percent of the time.
		static int ItemsToDrop(int a_count, float a_percent, float a_roll);

		/// @brief A place name for labels: the location's name, else the cell's, else "the wilds".
		static std::string PlaceName(const char* a_location, const char* a_cell);
	};
}
