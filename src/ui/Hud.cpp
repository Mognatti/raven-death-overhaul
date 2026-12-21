#include "ui/Hud.h"
#include "common/Json.h"
#include "common/Log.h"
#include "common/Settings.h"
#include "core/Destinations.h"
#include "ui/DownedMenu.h"
#include "ui/PrismaView.h"

namespace Raven
{
	namespace
	{
		std::mutex  g_lock;
		std::string g_sent;  ///< The last state sent, to skip repeats.

		std::string Number(float a_value)
		{
			return std::to_string(static_cast<int>(std::lround(a_value * 10.0f)) / 10.0f);
		}
	}

	void Hud::Register()
	{
		if (!PrismaView::Available()) {
			return;
		}
		static Hud sink;
		if (auto* ui = RE::UI::GetSingleton()) {
			ui->AddEventSink<RE::MenuOpenCloseEvent>(&sink);
		}
		PrismaView::SetHudReady(Resend);
		Log::Info("Checkpoint HUD registered");
	}

	bool Hud::WorldShowing()
	{
		auto* ui = RE::UI::GetSingleton();
		auto* player = RE::PlayerCharacter::GetSingleton();
		return ui && player && player->Is3DLoaded() && ui->IsShowingMenus() && !ui->IsMenuOpen(RE::CursorMenu::MENU_NAME) &&
		       !ui->IsMenuOpen(RE::LoadingMenu::MENU_NAME) && !ui->IsMenuOpen(RE::MainMenu::MENU_NAME) && !DownedMenu::IsVisible();
	}

	std::string Hud::Place()
	{
		std::string label = Destinations::Label(Destination::kCheckpoint);
		const std::string prefix = std::string(Destinations::kNames[ToInt(Destination::kCheckpoint)]) + ": ";
		return label.starts_with(prefix) ? label.substr(prefix.size()) : label;
	}

	void Hud::Refresh()
	{
		if (PrismaView::Available()) {
			SKSE::GetTaskInterface()->AddTask([] { Update(); });
		}
	}

	void Hud::Update()
	{
		const std::string place = Place();
		const bool visible = Settings::GetBool(Key::bHudCheckpoint) && !place.empty() && WorldShowing();
		const std::string json = std::string("{\"visible\":") + (visible ? "true" : "false") +
		                         ",\"title\":\"Checkpoint\",\"place\":\"" + Json::Escape(place) +
		                         "\",\"x\":" + Number(Settings::GetFloat(Key::fHudX)) +
		                         ",\"y\":" + Number(Settings::GetFloat(Key::fHudY)) +
		                         ",\"scale\":" + Number(Settings::GetFloat(Key::fHudScale)) +
		                         ",\"opacity\":" + Number(Settings::GetFloat(Key::fHudOpacity)) + "}";
		{
			std::lock_guard lock(g_lock);
			if (json == g_sent) {
				return;
			}
			g_sent = json;
		}
		PrismaView::Hud(json);
	}

	void Hud::Resend()
	{
		{
			std::lock_guard lock(g_lock);
			g_sent.clear();
		}
		Update();
	}

	RE::BSEventNotifyControl Hud::ProcessEvent(const RE::MenuOpenCloseEvent*, RE::BSTEventSource<RE::MenuOpenCloseEvent>*)
	{
		Refresh();  // queued: by then the UI has the menu in (or out of) its open list
		return RE::BSEventNotifyControl::kContinue;
	}
}
