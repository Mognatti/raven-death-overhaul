#pragma once

namespace Raven
{
	/// @brief The satchel left where the player fell on a respawn (bBackpack), Minecraft style.
	class Backpack
	{
	public:
		/// @brief Moves into a_backpack every playable item the player is not wearing and that is not a quest item,
		/// plus a_goldPercent % of the gold. Items with any worn copy stay, so nothing equipped is touched.
		/// @return How many kinds of items were moved (gold counts as one).
		static int Fill(RE::TESObjectREFR* a_backpack, float a_goldPercent);

		/// @brief All items in a_container, kinds added up.
		static int CountItems(RE::TESObjectREFR* a_container);

	private:
		/// @brief Whether an inventory entry must stay with the player.
		static bool Keep(const RE::InventoryEntryData& a_entry);
	};
}
