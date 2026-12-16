#pragma once

namespace Raven
{
	/// @brief The satchel left where the player fell on a respawn (bBackpack), Minecraft style.
	class Backpack
	{
	public:
		/// @brief Moves into a_backpack the playable items the player is not wearing, that are not quest items and whose
		/// kind is turned on in the Death page (bBackpackWeapons, bBackpackPotions...), plus a_goldPercent % of the gold.
		/// Items with any worn copy stay, so nothing equipped is touched; favorites stay with bBackpackKeepFavorites.
		/// With the My Precious patch every ring stays too: that mod wears rings on nine extra fingers that the game
		/// does not see as worn, and offers no way to ask which rings those are.
		/// @return How many kinds of items were moved (gold counts as one).
		static int Fill(RE::TESObjectREFR* a_backpack, float a_goldPercent);

		/// @brief All items in a_container, kinds added up.
		static int CountItems(RE::TESObjectREFR* a_container);

		/// @brief One kind of item in the satchel, for the cheats menu.
		struct Item
		{
			std::string name;
			int         count;
		};

		/// @brief Remembers the satchel left on the last respawn; null when there is none.
		static void SetCurrent(RE::TESObjectREFR* a_backpack);

		/// @brief Whether a satchel is waiting where the player fell.
		static bool HasCurrent();

		/// @brief What the satchel holds. Read on the game thread about once a second and cached for the menu.
		static std::vector<Item> Contents();

	private:
		/// @brief Whether an inventory entry must stay with the player.
		static bool Keep(const RE::TESBoundObject& a_object, const RE::InventoryEntryData& a_entry);

		/// @brief Whether a_object is a ring the way My Precious counts them: an armor in body slot 36 (Ring) or with
		/// the ClothingRing keyword.
		static bool IsRing(const RE::TESBoundObject& a_object);

		/// @brief The bBackpack* setting that decides whether this kind of item goes into the satchel.
		static const char* CategorySetting(const RE::TESBoundObject& a_object);

		/// @brief Rebuilds the cached contents on the game thread.
		static void Refresh();

		static inline std::mutex             s_lock;
		static inline RE::ObjectRefHandle    s_current;
		static inline std::vector<Item>      s_contents;
		static inline std::chrono::steady_clock::time_point s_refreshed{};
		static inline std::atomic<bool>      s_refreshing{ false };
	};
}
