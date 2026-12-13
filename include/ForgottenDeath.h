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

	/// @brief Points the two recipes at their stations: CraftingCookpot and, when Campfire is installed,
	/// _Camp_CraftingSurvival. A station that is not found keeps RavenNoBench, so its recipe stays hidden.
	void SetUpRecipes();

	/// @brief Forgotten Deaths in the player's inventory.
	int Carried();

	/// @brief The recipe with the player's counts. Empty before the game data is loaded.
	std::vector<Ingredient> Recipe();

	/// @brief Station names the recipe was attached to, for the menu.
	const std::vector<std::string>& Stations();
}
