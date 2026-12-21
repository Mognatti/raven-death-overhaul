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

		/// @brief Lists the crafting stations for the menu. Both recipes are on CraftingCookpot in Raven.esp itself,
		/// because Hearthcooking reads the cooking recipes at data load. The FOMOD's Campfire patch
		/// (Raven - Campfire.esp) adds both to Campfire's "Create Item" menu.
		static void FindStations();

		/// @brief Station names the recipes are attached to.
		static const std::vector<std::string>& Stations() { return s_stations; }

		/// @brief How many of the Raven.esp item a_localID the player carries.
		static int Carried(RE::FormID a_localID);

		/// @brief The ingredients of the Raven.esp recipe a_localID with the player's counts. Empty before the game data is loaded.
		static std::vector<Ingredient> Recipe(RE::FormID a_localID);

	private:
		/// @brief How many the player carries: every inventory change entry of the object plus the base container.
		/// CommonLib's GetInventoryCounts keeps only the first entry per object, so a second entry was lost.
		static int Count(const RE::TESBoundObject* a_object);

		static inline std::vector<std::string> s_stations;
	};
}
