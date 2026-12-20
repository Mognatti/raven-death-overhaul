#pragma once

namespace Raven
{
	/// @brief The Forgotten Death item: how many the player carries and where it is crafted.
	class ForgottenDeath
	{
	public:
		/// @brief Lists the recipe's stations for the menu. The cooking pot recipe is on CraftingCookpot in Raven.esp
		/// itself, because Hearthcooking reads the cooking recipes at data load. The Campfire recipe comes with the
		/// FOMOD's Campfire patch (Raven - Campfire.esp).
		static void SetUpRecipes();

		/// @brief Forgotten Deaths in the player's inventory.
		static int Carried();

		/// @brief Station names the recipe was attached to, for the menu.
		static const std::vector<std::string>& Stations();

	private:
		static inline std::vector<std::string> s_stations;
	};
}
