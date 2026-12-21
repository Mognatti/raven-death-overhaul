#pragma once

namespace Raven
{
	/// @brief What sets a checkpoint from the plugin's side, through the "Raven_Checkpoint" mod event:
	/// the checkpoint key (iKeyCheckpoint; the player script decides whether a Raven Retreat is used up, or none with
	/// bCheckpointFree) and, with the Campfire patch, sitting at a campfire (free, bCampfireCheckpoint).
	class Checkpoint final :
		public RE::BSTEventSink<RE::InputEvent*>,
		public RE::BSTEventSink<RE::TESFurnitureEvent>
	{
	public:
		/// @brief Starts listening to the keyboard and to furniture use.
		static void Register();

		RE::BSEventNotifyControl ProcessEvent(RE::InputEvent* const* a_events, RE::BSTEventSource<RE::InputEvent*>*) override;

		/// @brief Sitting down at a campfire with Campfire's own sit marker sends the event with "campfire".
		RE::BSEventNotifyControl ProcessEvent(const RE::TESFurnitureEvent* a_event, RE::BSTEventSource<RE::TESFurnitureEvent>*) override;

	private:
		/// @brief False while typing (text entry), with a menu open (also unpaused ones, as with Skyrim Souls RE), with the
		/// SKSE Menu Framework open or the game paused, so the key only works in the world.
		static bool CanUseKey();

		/// @brief Sends the mod event on the game thread. a_source is "key" or "campfire".
		static void Request(const char* a_source);

		/// @brief Whether a_base is one of Campfire's sit markers for the player (_Camp_CampfireSitMarkerPlayer and its VR twin).
		static bool IsCampfireSeat(const RE::TESForm* a_base);
	};
}
