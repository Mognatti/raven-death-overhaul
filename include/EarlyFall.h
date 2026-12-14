#pragma once

namespace Raven
{
	/// @brief Opens the downed menu the moment the player falls, from the game's own bleedout event.
	///
	/// The alias script's OnEnterBleedout reaches the same point later, after Papyrus works through its queue,
	/// which takes seconds in a busy load order. The menu shown here uses the same rules as the script; when the
	/// script calls ShowDownedMenu it only refreshes it, and a choice made in between is kept.
	class EarlyFall final : public RE::BSTEventSink<RE::TESEnterBleedoutEvent>
	{
	public:
		static void Register();

		RE::BSEventNotifyControl ProcessEvent(const RE::TESEnterBleedoutEvent* a_event, RE::BSTEventSource<RE::TESEnterBleedoutEvent>*) override;

	private:
		/// @brief Index of the respawn destination the script will pick (see PickDestination in RavenPlayerAlias).
		static int PickDestination();

		/// @brief Label of that destination, or "Where you fell: <here>".
		static std::string RespawnLabel(RE::PlayerCharacter* a_player);
	};
}
