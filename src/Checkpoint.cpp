#include "Checkpoint.h"
#include "Log.h"
#include "Settings.h"

namespace Raven
{
	void Checkpoint::Register()
	{
		static Checkpoint sink;
		if (auto* input = RE::BSInputDeviceManager::GetSingleton()) {
			input->AddEventSink(&sink);
			Log::Info("Checkpoint key registered");
		}
	}

	bool Checkpoint::CanUseKey()
	{
		auto* ui = RE::UI::GetSingleton();
		auto* controls = RE::ControlMap::GetSingleton();
		if (!ui || ui->GameIsPaused() || ui->IsMenuOpen(RE::Console::MENU_NAME) || ui->IsMenuOpen(RE::DialogueMenu::MENU_NAME)) {
			return false;
		}
		return !controls || controls->IsMovementControlsEnabled();
	}

	void Checkpoint::Request()
	{
		SKSE::GetTaskInterface()->AddTask([] {
			SKSE::ModCallbackEvent event{ "Raven_Checkpoint", "", 0.0f, nullptr };
			if (auto* source = SKSE::GetModCallbackEventSource()) {
				source->SendEvent(&event);
				Log::Info("Checkpoint key pressed");
			}
		});
	}

	RE::BSEventNotifyControl Checkpoint::ProcessEvent(RE::InputEvent* const* a_events, RE::BSTEventSource<RE::InputEvent*>*)
	{
		const int key = Settings::GetInt("iKeyCheckpoint");
		if (!a_events || key <= 0) {
			return RE::BSEventNotifyControl::kContinue;
		}
		for (auto* event = *a_events; event; event = event->next) {
			if (event->GetDevice() != RE::INPUT_DEVICE::kKeyboard) {
				continue;
			}
			auto* button = event->AsButtonEvent();
			if (button && button->IsDown() && static_cast<int>(button->GetIDCode()) == key && CanUseKey()) {
				Request();
			}
		}
		return RE::BSEventNotifyControl::kContinue;
	}
}
