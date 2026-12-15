#include "EarlyFall.h"
#include "Hands.h"
#include "ConfigMenu.h"
#include "DownedMenu.h"
#include "ForgottenDeath.h"
#include "Log.h"
#include "Settings.h"
#include "Toll.h"

namespace Raven
{
	void EarlyFall::Register()
	{
		static EarlyFall sink;
		if (auto* holder = RE::ScriptEventSourceHolder::GetSingleton()) {
			holder->AddEventSink<RE::TESEnterBleedoutEvent>(&sink);
			Log::Info("Early fall detection registered");
		}
	}

	int EarlyFall::PickDestination()
	{
		int primary = Settings::GetInt("iRespawnDestination");
		if (primary == 3 && !Settings::GetBool("bAllowRespawnWhereFell")) {
			primary = 0;
		}
		const auto known = [](int a_index) { return !ConfigMenu::DestinationLabel(a_index).empty(); };
		if ((primary >= 0 && primary < 3 || primary == 4) && known(primary)) {
			return primary;
		}
		if (primary == 3) {
			return 3;
		}
		for (const int index : { 4, 0, 2, 1 }) {
			if (known(index)) {
				return index;
			}
		}
		return 3;
	}

	std::string EarlyFall::RespawnLabel(RE::PlayerCharacter* a_player)
	{
		const int dest = PickDestination();
		if (dest != 3) {
			return ConfigMenu::DestinationLabel(dest);
		}
		const auto* location = a_player->GetCurrentLocation();
		const char* name = location ? location->GetName() : "";
		return std::string("Where you fell: ") + (name && *name ? name : "the wilds");
	}

	RE::BSEventNotifyControl EarlyFall::ProcessEvent(const RE::TESEnterBleedoutEvent* a_event, RE::BSTEventSource<RE::TESEnterBleedoutEvent>*)
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!a_event || !player || a_event->actor.get() != player || !Settings::GetBool("bEnabled") || DownedMenu::IsVisible()) {
			return RE::BSEventNotifyControl::kContinue;
		}
		Hands::Remember();
		const int  carried = ForgottenDeath::Carried();
		const int  debt = Toll::Debt();
		const bool canBeHelped = Settings::GetBool("bTollNoLimit") || Toll::Current() < Toll::Limit();
		const bool canUseFD = carried > 0 && canBeHelped && debt == 0;
		const bool showPay = Settings::GetBool("bPayThePrice") && !canUseFD;
		const int  price = static_cast<int>(player->GetLevel() * Settings::GetFloat("fPriceGoldPerLevel"));
		std::string payLabel = std::to_string(price) + " gold and " + std::to_string(Settings::GetInt("fPriceHealthPercent")) + "% Health, until paid";
		if (debt > 0) {
			payLabel += " (you owe " + std::to_string(debt) + ")";
		}
		DownedMenu::Show(carried, canUseFD, RespawnLabel(player), showPay, std::move(payLabel));
		Log::Info("Fall seen by the plugin: menu opened before the script");
		return RE::BSEventNotifyControl::kContinue;
	}
}
