#pragma once

#include <array>
#include <string>
#include <vector>

namespace Raven
{
	/// @brief Puts Forgotten Deaths and Raven Retreats where the dead and the shady keep things: draugr and warlock
	/// corpses, draugr boss chests and a few merchants who deal in poisons, curses and the dead.
	///
	/// Raven.esp has three leveled lists per item (corpse, boss chest, merchant), one item each. At data load they
	/// are added to the game's lists and chests below; only their chance changes afterwards, so the menu sliders
	/// work without a restart. Draugr death items are found by race, so draugr added by other mods count too.
	class Loot
	{
	public:
		/// @brief Adds the lists to the death items, boss chests and merchant chests, then sets their chances.
		static void Distribute();

		/// @brief Copies the loot chance settings into the lists.
		static void ApplyChances();

	private:
		/// @brief One item's three lists in Raven.esp (local FormIDs) and the settings that hold their chances.
		struct Item
		{
			const char* name;
			RE::FormID  corpse;
			RE::FormID  bossChest;
			RE::FormID  vendor;
			const char* corpseKey;
			const char* bossChestKey;
			const char* vendorKey;
		};

		static const std::array<Item, 2>& Items();

		/// @brief A form for the log: FormID and the plugin that adds it (leveled lists keep no EditorID in game).
		static std::string Describe(const RE::TESForm* a_form);

		/// @brief A Raven.esp leveled list, or null when the plugin is missing.
		static RE::TESLevItem* OwnList(RE::FormID a_localID);

		/// @brief Death item lists that roll every entry ("Use All"): those of every draugr, of any plugin, and
		/// DeathItemWarlock. A list that picks one entry is left alone, since a Raven entry would take its place.
		static std::vector<RE::TESLevItem*> CorpseLists();

		/// @brief Whether an NPC is a draugr: its race's EditorID holds "Draugr".
		static bool IsDraugr(const RE::TESNPC& a_npc);

		/// @brief Adds a_list at level 1 to a_target, keeping the entries sorted by level. Does nothing twice.
		static bool AddToList(RE::TESLevItem* a_target, RE::TESLevItem* a_list);

		/// @brief Adds a_list once to a_container, unless it already holds it.
		static bool AddToContainer(RE::TESObjectCONT* a_container, RE::TESLevItem* a_list);

		/// @brief Whether a_container holds a_object directly.
		static bool Holds(RE::TESContainer& a_container, RE::TESForm* a_object);

		static void SetChance(RE::FormID a_localID, const char* a_key);
	};
}
