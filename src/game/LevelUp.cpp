#include "game/LevelUp.h"
#include "common/Log.h"

#include <format>

#undef GetObject

namespace Raven
{
	namespace
	{
		/// @brief The Survival global's value before Open() set it to 0; negative when unchanged.
		float g_saved = -1.0f;

		RE::TESGlobal* SurvivalGlobal()
		{
			auto* defaults = RE::BGSDefaultObjectManager::GetSingleton();
			return defaults ? defaults->GetObject<RE::TESGlobal>(RE::BGSDefaultObjectManager::DefaultObject::kSurvivalModeEnabled) : nullptr;
		}
	}

	void LevelUp::Register()
	{
		static LevelUp sink;
		if (auto* ui = RE::UI::GetSingleton()) {
			ui->AddEventSink<RE::MenuOpenCloseEvent>(&sink);
		}
	}

	bool LevelUp::Available()
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		auto* skills = player ? player->GetInfoRuntimeData().skills : nullptr;
		return skills && skills->data && skills->CanLevelUp();
	}

	void LevelUp::Open()
	{
		if (auto* global = SurvivalGlobal(); global && global->value != 0.0f && g_saved < 0.0f) {
			g_saved = global->value;
			global->value = 0.0f;
			Log::Info(std::format("Level up at the fire: Survival global {:08X} off while the skills menu is open", global->GetFormID()));
		}
		if (auto* queue = RE::UIMessageQueue::GetSingleton()) {
			queue->AddMessage(RE::StatsMenu::MENU_NAME, RE::UI_MESSAGE_TYPE::kShow, nullptr);
		}
	}

	void LevelUp::Restore()
	{
		auto* global = SurvivalGlobal();
		if (global && g_saved >= 0.0f) {
			global->value = g_saved;
			Log::Info("Level up at the fire: Survival global restored");
		}
		g_saved = -1.0f;
	}

	RE::BSEventNotifyControl LevelUp::ProcessEvent(const RE::MenuOpenCloseEvent* a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*)
	{
		if (a_event && !a_event->opening && a_event->menuName == RE::StatsMenu::MENU_NAME && g_saved >= 0.0f) {
			Restore();
		}
		return RE::BSEventNotifyControl::kContinue;
	}
}
