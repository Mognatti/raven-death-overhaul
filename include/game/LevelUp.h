#pragma once

namespace Raven
{
	/// @brief Level up at Raven's Fire without sleeping.
	///
	/// In Survival Mode the game levels you up only after sleeping. It reads that from the default object
	/// SurvivalModeEnabled (Update.esm's Survival_ModeEnabledShared), which Survival Mode Improved does not read
	/// for its needs (it reads Survival_ModeEnabled). Open() sets it to 0 while the skills menu is open and puts
	/// it back when the menu closes.
	class LevelUp : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
	{
	public:
		/// @brief Listens to the skills menu closing. Call at data load.
		static void Register();

		/// @brief Whether the player has enough experience for a new level.
		static bool Available();

		/// @brief Opens the skills menu, where the game offers the level up, with the sleep rule lifted. Game thread.
		static void Open();

		RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent* a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override;

	private:
		/// @brief Gives the Survival global its value back, if Open() changed it.
		static void Restore();
	};
}
