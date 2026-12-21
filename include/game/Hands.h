#pragma once

namespace Raven
{
	/// @brief What the player held before they fell, given back when they get up.
	///
	/// The hands are noted on every equip change while the player stands, not at the fall: by the time the bleedout
	/// event arrives the game (or another mod) may already have emptied them.
	class Hands : public RE::BSTEventSink<RE::TESEquipEvent>
	{
	public:
		/// @brief Listens to the player's equip changes. Call at data load.
		static void Register();

		/// @brief Notes what is in each hand (weapon or spell) and the voice slot (shout or power), unless the player
		/// is down. Game thread.
		static void Note();

		/// @brief Freezes the last notes when the player falls, so changes while down do not replace them. Game thread.
		static void Remember();

		/// @brief Clears a stuck attack state and casting, then unequips and re-equips the weapons in the
		/// player's hands. After a scripted exit from bleedout the right hand could stop attacking and
		/// refuse equip changes. A spell or weapon noted before the fall that is no longer in its hand is
		/// equipped again, and so is the shout or power. Unfreezes the notes. Game thread.
		static void Refresh();

		RE::BSEventNotifyControl ProcessEvent(const RE::TESEquipEvent* a_event, RE::BSTEventSource<RE::TESEquipEvent>*) override;

	private:
		/// @brief Whether the player stands: not bleeding out, with health above 0, and not frozen by a fall.
		static bool Standing(RE::PlayerCharacter* a_player);
	};
}
