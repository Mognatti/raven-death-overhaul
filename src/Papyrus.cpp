#include "Papyrus.h"
#include "Backpack.h"
#include "ConfigMenu.h"
#include "DownedMenu.h"
#include "Effects.h"
#include "Followers.h"
#include "Hands.h"
#include "Log.h"
#include "Notify.h"
#include "Patches.h"
#include "Settings.h"

namespace Raven::Papyrus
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

		void ShowDownedMenu(RE::StaticFunctionTag*, std::int32_t a_fd, bool a_canFD, RE::BSFixedString a_respawn, bool a_showPay, RE::BSFixedString a_pay)
		{
			DownedMenu::Show(a_fd, a_canFD, a_respawn.c_str(), a_showPay, a_pay.c_str());
		}

		void HideDownedMenu(RE::StaticFunctionTag*) { DownedMenu::Hide(); }
		std::int32_t PollDownedChoice(RE::StaticFunctionTag*) { return DownedMenu::Poll(); }

		void SetDestinationLabel(RE::StaticFunctionTag*, std::int32_t a_index, RE::BSFixedString a_label)
		{
			ConfigMenu::SetDestinationLabel(a_index, a_label.c_str());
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

		std::int32_t ConsumeDebugRequest(RE::StaticFunctionTag*) { return ConfigMenu::ConsumeDebugRequest(); }
		void EndBleedoutCamera(RE::StaticFunctionTag*) { DownedMenu::EndBleedoutCamera(); }
		void RefreshHands(RE::StaticFunctionTag*) { Hands::Refresh(); }

		std::int32_t FillBackpack(RE::StaticFunctionTag*, RE::TESObjectREFR* a_backpack, float a_goldPercent)
		{
			return Backpack::Fill(a_backpack, a_goldPercent);
		}

		std::int32_t CountItems(RE::StaticFunctionTag*, RE::TESObjectREFR* a_container) { return Backpack::CountItems(a_container); }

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

	bool Register(RE::BSScript::IVirtualMachine* a_vm)
	{
		a_vm->RegisterFunction("Log"sv, kClass, PapyrusLog, true);
		a_vm->RegisterFunction("GetBool"sv, kClass, GetBool, true);
		a_vm->RegisterFunction("GetFloat"sv, kClass, GetFloat, true);
		a_vm->RegisterFunction("GetInt"sv, kClass, GetInt, true);
		a_vm->RegisterFunction("ShowDownedMenu"sv, kClass, ShowDownedMenu, true);
		a_vm->RegisterFunction("HideDownedMenu"sv, kClass, HideDownedMenu, true);
		a_vm->RegisterFunction("PollDownedChoice"sv, kClass, PollDownedChoice, true);
		a_vm->RegisterFunction("SetDestinationLabel"sv, kClass, SetDestinationLabel, true);
		a_vm->RegisterFunction("Notify"sv, kClass, PapyrusNotify, true);
		a_vm->RegisterFunction("FindRescuers"sv, kClass, FindRescuers);
		a_vm->RegisterFunction("IsFightOver"sv, kClass, IsFightOver);
		a_vm->RegisterFunction("ConsumeDebugRequest"sv, kClass, ConsumeDebugRequest, true);
		a_vm->RegisterFunction("EndBleedoutCamera"sv, kClass, EndBleedoutCamera);
		a_vm->RegisterFunction("RefreshHands"sv, kClass, RefreshHands);
		a_vm->RegisterFunction("FillBackpack"sv, kClass, FillBackpack);
		a_vm->RegisterFunction("CountItems"sv, kClass, CountItems);
		a_vm->RegisterFunction("IsMenuOpen"sv, kClass, IsMenuOpen, true);
		a_vm->RegisterFunction("GetMaxHealth"sv, kClass, GetMaxHealth);
		a_vm->RegisterFunction("SetBackpack"sv, kClass, SetBackpack, true);
		a_vm->RegisterFunction("HasPatch"sv, kClass, HasPatch, true);
		a_vm->RegisterFunction("IsPluginLoaded"sv, kClass, IsPluginLoaded, true);
		a_vm->RegisterFunction("TrackEffect"sv, kClass, TrackEffect, true);
		a_vm->RegisterFunction("TickEffects"sv, kClass, TickEffects);
		Log::Info("Papyrus functions registered");
		return true;
	}
}
