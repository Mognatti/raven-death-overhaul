#pragma once

namespace Raven
{
	/// @brief What sets a checkpoint from the plugin's side, through the "Raven_Checkpoint" mod event:
	/// the checkpoint key (iKeyCheckpoint; the player script decides whether a Raven Retreat is used up, or none with
	/// bCheckpointFree), with the Campfire patch resting at a fire (free, bCampfireCheckpoint): sitting at a campfire
	/// you built, or sitting down or waiting next to any fire Campfire counts as one (world fires too), never in a bed
	/// (beds are the "Last bed" destination; "Checkpoint or last bed" takes the newer of the two).
	class Checkpoint final :
		public RE::BSTEventSink<RE::InputEvent*>,
		public RE::BSTEventSink<RE::TESFurnitureEvent>,
		public RE::BSTEventSink<RE::MenuOpenCloseEvent>
	{
	public:
		/// @brief Starts listening to the keyboard and to furniture use.
		static void Register();

		RE::BSEventNotifyControl ProcessEvent(RE::InputEvent* const* a_events, RE::BSTEventSource<RE::InputEvent*>*) override;

		/// @brief Sitting down at a campfire (Campfire's own sit marker, or any seat next to a fire, not a bed or a crafting station) sends "campfire".
		RE::BSEventNotifyControl ProcessEvent(const RE::TESFurnitureEvent* a_event, RE::BSTEventSource<RE::TESFurnitureEvent>*) override;

		/// @brief Opening the wait menu next to a fire, not in a bed, sends "campfire".
		RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent* a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override;

	private:
		/// @brief False while typing (text entry), with a menu open (also unpaused ones, as with Skyrim Souls RE), with the
		/// SKSE Menu Framework open or the game paused, so the key only works in the world.
		static bool CanUseKey();

		/// @brief Adds Raven's Fire to the heat source lists of the patched mods: Campfire's fire lists (a cooking pot
		/// works next to it, Frostfall warms you) and Survival Mode's Survival_WarmUpObjectsList (the SMI patch). Done at
		/// every data load, so nothing is kept in the save.
		static void AddFireToHeatSources();

		/// @brief Sends the mod event on the game thread. a_source is "key" or "campfire".
		static void Request(const char* a_source);

		/// @brief Whether a_base is one of Campfire's sit markers for the player (_Camp_CampfireSitMarkerPlayer and its VR twin).
		static bool IsCampfireSeat(const RE::TESForm* a_base);

		/// @brief Whether a_base is a crafting station (a bench type, or a Crafting* keyword: cooking pot, smelter, forge,
		/// tanning rack...): using one is not resting.
		static bool IsWorkstation(const RE::TESForm* a_base);

		/// @brief Whether a_base is furniture for a task, not a seat: lean-only markers, or an "is*" interaction keyword
		/// other than sitting or lying down (digging, chiseling, mining, writing, praying...), or a work keyword such as
		/// FurnitureWoodChoppingBlock. Using one is not resting.
		static bool IsTask(const RE::TESForm* a_base);

		/// @brief True when the Campfire patch and bCampfireCheckpoint are on, and the respawn is not "Last bed"
		/// (bed or Raven Retreat only).
		static bool CampfireCheckpointsOn();

		/// @brief Whether the player is getting into, or lying in, a bed (sit/sleep state 5 to 7).
		static bool InBed();

		/// @brief Whether an enabled fire from Campfire's _Camp_HeatSources_Fire list (world fires and built ones) is within
		/// kFireReach of the player.
		static bool NearFire();

		static constexpr float kFireReach = 400.0f;  ///< ~5.7 m; Campfire's cooking pot looks 300 units around for its fire.
	};
}
