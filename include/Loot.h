#pragma once

namespace Raven
{
	/// @brief Puts Forgotten Deaths where the dead and the shady keep things: draugr and warlock corpses, draugr boss
	/// chests and a few merchants who deal in poisons, curses and the dead.
	///
	/// Raven.esp has three leveled lists with one Forgotten Death each. At data load they are added to the vanilla
	/// lists and chests below; only their chance changes afterwards, so the menu sliders work without a restart.
	class Loot
	{
	public:
		/// @brief Adds the lists to the vanilla death items, boss chests and merchant chests, then sets their chances.
		static void Distribute();

		/// @brief Copies iLootCorpseChance, iLootBossChestChance and iLootVendorChance into the lists.
		static void ApplyChances();

	private:
		/// @brief The three lists in Raven.esp, by local FormID.
		static constexpr RE::FormID kCorpseList = 0x80D;
		static constexpr RE::FormID kBossChestList = 0x80E;
		static constexpr RE::FormID kVendorList = 0x80F;

		/// @brief A Raven.esp leveled list, or null when the plugin is missing.
		static RE::TESLevItem* OwnList(RE::FormID a_localID);

		/// @brief Adds a_list at level 1 to a_target, keeping the entries sorted by level. Does nothing twice.
		static bool AddToList(RE::TESLevItem* a_target, RE::TESLevItem* a_list);

		/// @brief Adds a_list once to a_container, unless it already holds it.
		static bool AddToContainer(RE::TESObjectCONT* a_container, RE::TESLevItem* a_list);

		/// @brief Whether a_container holds a_object directly.
		static bool Holds(RE::TESContainer& a_container, RE::TESForm* a_object);

		static void SetChance(RE::FormID a_localID, const char* a_key);
	};
}
