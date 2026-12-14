#pragma once

namespace Raven::ForgottenDeath
{
	/// @brief One ingredient of the recipe and how many the player carries.
	struct Ingredient
	{
		std::string name;
		int         needed;
		int         carried;
	};

	/// @brief Lists the recipe's stations for the menu. The cooking pot recipe is on CraftingCookpot in Raven.esp
	/// itself, because Hearthcooking reads the cooking recipes at data load. The Campfire recipe comes with the
	/// FOMOD's Campfire patch (Raven - Campfire.esp).
	void SetUpRecipes();

	/// @brief Forgotten Deaths in the player's inventory.
	int Carried();

	/// @brief The recipe with the player's counts. Empty before the game data is loaded.
	std::vector<Ingredient> Recipe();

	/// @brief Station names the recipe was attached to, for the menu.
	const std::vector<std::string>& Stations();
}
