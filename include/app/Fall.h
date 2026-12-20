#pragma once

#include "core/DownedOffer.h"

namespace Raven
{
	/// @brief The fall itself: opens the downed menu with the current offer.
	///
	/// The game's bleedout event opens it at once. The alias script's OnEnterBleedout reaches the same point later,
	/// after Papyrus works through its queue, which takes seconds in a busy load order; it calls OpenMenu again,
	/// which only refreshes the menu, and a choice made in between is kept.
	class Fall final : public RE::BSTEventSink<RE::TESEnterBleedoutEvent>
	{
	public:
		static void Register();
		/// @brief Builds the offer from the current state and shows it.
		static void OpenMenu();
		/// @brief The destination a respawn goes to now (Destinations::Pick with the settings).
		static int PickDestination();
		/// @brief Gold the player would add to the debt by paying the price now.
		static int PriceInGold();

		RE::BSEventNotifyControl ProcessEvent(const RE::TESEnterBleedoutEvent* a_event, RE::BSTEventSource<RE::TESEnterBleedoutEvent>*) override;

	private:
		static DownedOffer Offer();
		/// @brief Label of the destination; for "where you fell", the place the player is in now.
		static std::string RespawnLabel(RE::PlayerCharacter* a_player, int a_destination);
		static bool PriceSpellLoaded();
	};
}
