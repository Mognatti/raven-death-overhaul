#include "papyrus/Papyrus.h"
#include "app/Fall.h"
#include "common/Log.h"
#include "common/Settings.h"
#include "core/Destinations.h"
#include "core/Requests.h"
#include "core/Rules.h"
#include "game/Backpack.h"
#include "game/Effects.h"
#include "game/Foes.h"
#include "game/FireCleanup.h"
#include "game/Followers.h"
#include "game/Hands.h"
#include "game/LevelUp.h"
#include "game/Patches.h"
#include "game/Toll.h"
#include "ui/DownedMenu.h"
#include "ui/Hud.h"
#include "ui/Notify.h"

namespace Raven
{
	namespace
	{
		constexpr auto kClass = "RavenNative"sv;

		void PapyrusLog(RE::StaticFunctionTag*, RE::BSFixedString a_message, std::int32_t a_level)
		{
			Log::Write(a_level, std::string("[Papyrus] ") + a_message.c_str());
		}

		bool GetBool(RE::StaticFunctionTag*, RE::BSFixedString a_key) { return Settings::GetBool(a_key.c_str()); }
		float GetFloat(RE::StaticFunctionTag*, RE::BSFixedString a_key) { return Settings::GetFloat(a_key.c_str()); }
		std::int32_t GetInt(RE::StaticFunctionTag*, RE::BSFixedString a_key) { return Settings::GetInt(a_key.c_str()); }

		void OpenDownedMenu(RE::StaticFunctionTag*) { Fall::OpenMenu(); }
		void HideDownedMenu(RE::StaticFunctionTag*) { DownedMenu::Hide(); }
		std::int32_t PollDownedChoice(RE::StaticFunctionTag*) { return ToInt(DownedMenu::Poll()); }

		std::int32_t PickDestination(RE::StaticFunctionTag*) { return Fall::PickDestination(); }
		std::int32_t PriceInGold(RE::StaticFunctionTag*) { return Fall::PriceInGold(); }
		bool CanBeHelped(RE::StaticFunctionTag*) { return Toll::CanBeHelped(); }

		void SetDestinationLabel(RE::StaticFunctionTag*, std::int32_t a_index, RE::BSFixedString a_label)
		{
			Destinations::SetLabel(static_cast<Destination>(a_index), a_label.c_str());
			Hud::Refresh();
		}

		void SetLatestRest(RE::StaticFunctionTag*, std::int32_t a_index)
		{
			Destinations::SetLatestRest(static_cast<Destination>(a_index));
			Hud::Refresh();
		}

		RE::BSFixedString DestinationName(RE::StaticFunctionTag*, std::int32_t a_index)
		{
			return a_index >= 0 && a_index < kDestinationCount ? Destinations::kNames[a_index] : "";
		}

		RE::BSFixedString PlaceName(RE::StaticFunctionTag*, RE::TESObjectREFR* a_ref)
		{
			const auto* location = a_ref ? a_ref->GetCurrentLocation() : nullptr;
			const auto* cell = a_ref ? a_ref->GetParentCell() : nullptr;
			return Rules::PlaceName(location ? location->GetName() : nullptr, cell ? cell->GetName() : nullptr).c_str();
		}

		void PapyrusNotify(RE::StaticFunctionTag*, RE::BSFixedString a_title, RE::BSFixedString a_text, RE::BSFixedString a_kind)
		{
			Notify::Send(a_title.c_str(), a_text.c_str(), a_kind.c_str());
		}

		std::vector<RE::Actor*> FindRescuers(RE::StaticFunctionTag*, float a_maxDistance, std::int32_t a_maxCount)
		{
			return Followers::FindRescuers(a_maxDistance, a_maxCount);
		}

		bool IsFightOver(RE::StaticFunctionTag*, float a_radius) { return Followers::IsFightOver(a_radius); }

		void WatchRescuers(RE::StaticFunctionTag*, std::vector<RE::Actor*> a_rescuers) { Followers::WatchRescuers(a_rescuers); }

		RE::Actor* TakeRescuerAttacker(RE::StaticFunctionTag*, RE::Actor* a_rescuer) { return Followers::TakeAttacker(a_rescuer); }

		void ShowRescueProgress(RE::StaticFunctionTag*, RE::BSFixedString a_name, float a_progress)
		{
			DownedMenu::SetRescue(a_name.c_str(), a_progress);
		}

		std::int32_t ConsumeDebugRequest(RE::StaticFunctionTag*) { return ToInt(Requests::Consume()); }
		void EndBleedoutCamera(RE::StaticFunctionTag*) { DownedMenu::EndBleedoutCamera(); }
		void RefreshHands(RE::StaticFunctionTag*) { Hands::Refresh(); }

		std::int32_t FillBackpack(RE::StaticFunctionTag*, RE::TESObjectREFR* a_backpack) { return Backpack::Fill(a_backpack); }

		std::int32_t CountItems(RE::StaticFunctionTag*, RE::TESObjectREFR* a_container) { return Backpack::CountItems(a_container); }

		std::int32_t HealFoes(RE::StaticFunctionTag*, float a_percent) { return Foes::Heal(a_percent); }

		void SheatheWeapon(RE::StaticFunctionTag*, RE::Actor* a_actor)
		{
			if (a_actor && a_actor->AsActorState()->IsWeaponDrawn()) {
				a_actor->DrawWeaponMagicHands(false);
			}
		}

		void CleanStrayFires(RE::StaticFunctionTag*, RE::TESObjectREFR* a_checkpoint) { FireCleanup::Run(a_checkpoint); }

		bool CanLevelUp(RE::StaticFunctionTag*) { return LevelUp::Available(); }
		void OpenLevelUp(RE::StaticFunctionTag*) { LevelUp::Open(); }

		bool IsFirstPerson(RE::StaticFunctionTag*)
		{
			const auto* camera = RE::PlayerCamera::GetSingleton();
			return camera && camera->IsInFirstPerson();
		}

		float GetMaxHealth(RE::StaticFunctionTag*, RE::Actor* a_actor)
		{
			return a_actor ? a_actor->GetActorValueMax(RE::ActorValue::kHealth) : 0.0f;
		}

		void SetBackpack(RE::StaticFunctionTag*, RE::TESObjectREFR* a_backpack) { Backpack::SetCurrent(a_backpack); }

		bool HasPatch(RE::StaticFunctionTag*, RE::BSFixedString a_id) { return Patches::Has(a_id.c_str()); }

		bool IsPluginLoaded(RE::StaticFunctionTag*, RE::BSFixedString a_plugin) { return Patches::PluginLoaded(a_plugin.c_str()); }

		void TrackEffect(RE::StaticFunctionTag*, RE::BSFixedString a_name, float a_until) { Effects::Track(a_name.c_str(), a_until); }

		void TickEffects(RE::StaticFunctionTag*) { Effects::Tick(); }

		bool IsMenuOpen(RE::StaticFunctionTag*, RE::BSFixedString a_menu)
		{
			auto* ui = RE::UI::GetSingleton();
			return ui && ui->IsMenuOpen(a_menu.c_str());
		}
	}

	bool Papyrus::Register(RE::BSScript::IVirtualMachine* a_vm)
	{
		a_vm->RegisterFunction("Log"sv, kClass, PapyrusLog, true);
		a_vm->RegisterFunction("GetBool"sv, kClass, GetBool, true);
		a_vm->RegisterFunction("GetFloat"sv, kClass, GetFloat, true);
		a_vm->RegisterFunction("GetInt"sv, kClass, GetInt, true);
		a_vm->RegisterFunction("OpenDownedMenu"sv, kClass, OpenDownedMenu);
		a_vm->RegisterFunction("PickDestination"sv, kClass, PickDestination, true);
		a_vm->RegisterFunction("PriceInGold"sv, kClass, PriceInGold);
		a_vm->RegisterFunction("CanBeHelped"sv, kClass, CanBeHelped);
		a_vm->RegisterFunction("DestinationName"sv, kClass, DestinationName, true);
		a_vm->RegisterFunction("PlaceName"sv, kClass, PlaceName);
		a_vm->RegisterFunction("HideDownedMenu"sv, kClass, HideDownedMenu, true);
		a_vm->RegisterFunction("PollDownedChoice"sv, kClass, PollDownedChoice, true);
		a_vm->RegisterFunction("SetDestinationLabel"sv, kClass, SetDestinationLabel, true);
		a_vm->RegisterFunction("SetLatestRest"sv, kClass, SetLatestRest, true);
		a_vm->RegisterFunction("Notify"sv, kClass, PapyrusNotify, true);
		a_vm->RegisterFunction("FindRescuers"sv, kClass, FindRescuers);
		a_vm->RegisterFunction("IsFightOver"sv, kClass, IsFightOver);
		a_vm->RegisterFunction("WatchRescuers"sv, kClass, WatchRescuers, true);
		a_vm->RegisterFunction("TakeRescuerAttacker"sv, kClass, TakeRescuerAttacker, true);
		a_vm->RegisterFunction("ShowRescueProgress"sv, kClass, ShowRescueProgress, true);
		a_vm->RegisterFunction("ConsumeDebugRequest"sv, kClass, ConsumeDebugRequest, true);
		a_vm->RegisterFunction("EndBleedoutCamera"sv, kClass, EndBleedoutCamera);
		a_vm->RegisterFunction("RefreshHands"sv, kClass, RefreshHands);
		a_vm->RegisterFunction("FillBackpack"sv, kClass, FillBackpack);
		a_vm->RegisterFunction("CountItems"sv, kClass, CountItems);
		a_vm->RegisterFunction("IsMenuOpen"sv, kClass, IsMenuOpen, true);
		a_vm->RegisterFunction("GetMaxHealth"sv, kClass, GetMaxHealth);
		a_vm->RegisterFunction("HealFoes"sv, kClass, HealFoes);
		a_vm->RegisterFunction("IsFirstPerson"sv, kClass, IsFirstPerson);
		a_vm->RegisterFunction("SheatheWeapon"sv, kClass, SheatheWeapon);
		a_vm->RegisterFunction("CanLevelUp"sv, kClass, CanLevelUp);
		a_vm->RegisterFunction("CleanStrayFires"sv, kClass, CleanStrayFires);
		a_vm->RegisterFunction("OpenLevelUp"sv, kClass, OpenLevelUp);
		a_vm->RegisterFunction("SetBackpack"sv, kClass, SetBackpack, true);
		a_vm->RegisterFunction("HasPatch"sv, kClass, HasPatch, true);
		a_vm->RegisterFunction("IsPluginLoaded"sv, kClass, IsPluginLoaded, true);
		a_vm->RegisterFunction("TrackEffect"sv, kClass, TrackEffect, true);
		a_vm->RegisterFunction("TickEffects"sv, kClass, TickEffects);
		Log::Info("Papyrus functions registered");
		return true;
	}
}
