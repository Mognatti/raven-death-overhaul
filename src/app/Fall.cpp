#include "app/Fall.h"
#include "common/Log.h"
#include "common/Settings.h"
#include "core/Destinations.h"
#include "core/Rules.h"
#include "game/Crafting.h"
#include "game/Hands.h"
#include "game/Toll.h"
#include "ui/DownedMenu.h"

namespace Raven
{
	void Fall::Register()
	{
		static Fall sink;
		if (auto* holder = RE::ScriptEventSourceHolder::GetSingleton()) {
			holder->AddEventSink<RE::TESEnterBleedoutEvent>(&sink);
			Log::Info("Early fall detection registered");
		}
	}

	int Fall::PickDestination()
	{
		return ToInt(Destinations::Pick(Settings::GetInt(Key::iRespawnDestination), Settings::GetBool(Key::bAllowRespawnWhereFell)));
	}

	int Fall::PriceInGold()
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		return player ? Rules::PriceInGold(player->GetLevel(), Settings::GetFloat(Key::fPriceGoldPerLevel)) : 0;
	}

	bool Fall::PriceSpellLoaded()
	{
		auto* data = RE::TESDataHandler::GetSingleton();
		return data && data->LookupForm<RE::SpellItem>(0x813, "Raven.esp"sv);
	}

	std::string Fall::RespawnLabel(RE::PlayerCharacter* a_player, int a_destination)
	{
		if (a_destination != ToInt(Destination::kWhereFell)) {
			return Destinations::Label(static_cast<Destination>(a_destination));
		}
		const auto* location = a_player->GetCurrentLocation();
		const auto* cell = a_player->GetParentCell();
		return std::string(Destinations::kNames[a_destination]) + ": " +
		       Rules::PlaceName(location ? location->GetName() : nullptr, cell ? cell->GetName() : nullptr);
	}

	DownedOffer Fall::Offer()
	{
		auto*       player = RE::PlayerCharacter::GetSingleton();
		DownedOffer offer;
		offer.forgottenDeaths = Crafting::Carried(Crafting::kForgottenDeath);
		const int debt = Toll::Debt();
		offer.canUseForgottenDeath = Rules::CanUseForgottenDeath(offer.forgottenDeaths, Toll::CanBeHelped(), debt);
		offer.respawnLabel = RespawnLabel(player, PickDestination());
		offer.showPay = Settings::GetBool(Key::bPayThePrice) && PriceSpellLoaded() && !offer.canUseForgottenDeath;
		offer.payLabel = Rules::PayLabel(PriceInGold(), Settings::GetInt(Key::fPriceHealthPercent), debt);
		return offer;
	}

	void Fall::OpenMenu()
	{
		if (RE::PlayerCharacter::GetSingleton()) {
			DownedMenu::Show(Offer());
		}
	}

	RE::BSEventNotifyControl Fall::ProcessEvent(const RE::TESEnterBleedoutEvent* a_event, RE::BSTEventSource<RE::TESEnterBleedoutEvent>*)
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!a_event || !player || a_event->actor.get() != player || !Settings::GetBool(Key::bEnabled) || DownedMenu::IsVisible()) {
			return RE::BSEventNotifyControl::kContinue;
		}
		Hands::Remember();
		OpenMenu();
		Log::Info("Fall seen by the plugin: menu opened before the script");
		return RE::BSEventNotifyControl::kContinue;
	}
}
