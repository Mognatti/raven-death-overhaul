#pragma once

namespace Raven
{
	/// @brief Raven.esp items the player carries and their recipes, for the settings menu.
	class Crafting
	{
	public:
		/// @brief One ingredient of a recipe and how many the player carries.
		struct Ingredient
		{
			std::string name;
			int         needed;
			int         carried;
		};

		static constexpr RE::FormID kForgottenDeath = 0x807;      ///< ALCH
		static constexpr RE::FormID kForgottenDeathRecipe = 0x808;  ///< COBJ at the cooking pot
		static constexpr RE::FormID kRavenRetreat = 0x831;        ///< ALCH
		static constexpr RE::FormID kRavenRetreatRecipe = 0x832;  ///< COBJ at the cooking pot

		/// @brief How many of the Raven.esp item a_localID the player carries.
		static int Carried(RE::FormID a_localID);

		/// @brief The ingredients of the Raven.esp recipe a_localID with the player's counts. Empty before the game data is loaded.
		static std::vector<Ingredient> Recipe(RE::FormID a_localID);

	private:
		static int Count(const RE::TESBoundObject* a_object);
	};
}
