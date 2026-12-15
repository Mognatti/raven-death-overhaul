#pragma once

namespace Raven
{
	/// @brief The checkpoint key (iKeyCheckpoint). Pressing it in the open world sends the "Raven_Checkpoint" mod
	/// event; the player script decides whether a Raven Retreat is used up (or none, with bCheckpointFree) and saves
	/// the place as the Checkpoint respawn destination.
	class Checkpoint final : public RE::BSTEventSink<RE::InputEvent*>
	{
	public:
		/// @brief Starts listening to the keyboard.
		static void Register();

		RE::BSEventNotifyControl ProcessEvent(RE::InputEvent* const* a_events, RE::BSTEventSource<RE::InputEvent*>*) override;

	private:
		/// @brief False while a menu is open or the game is paused, so typing in the console or a text box does not
		/// set a checkpoint.
		static bool CanUseKey();

		/// @brief Sends the mod event on the game thread.
		static void Request();
	};
}
