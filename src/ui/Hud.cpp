#include "ui/Hud.h"
#include "common/Json.h"
#include "common/Log.h"
#include "common/Settings.h"
#include "core/Destinations.h"
#include "ui/DownedMenu.h"
#include "ui/Notify.h"
#include "ui/PrismaView.h"
#include "vendor/SKSEMenuFramework.h"

#include <thread>

namespace Raven
{
	namespace
	{
		std::mutex                         g_lock;
		std::string                        g_sent;      ///< The last state sent, to skip repeats.
		std::set<std::string, std::less<>> g_covering;  ///< Covering menus open now, from the open/close events.
		std::atomic_bool                   g_overlay{ false };   ///< An overlay was open at the last Update.
		std::atomic_bool                   g_watching{ false };  ///< The watch thread is running.
		std::atomic<std::uint64_t>         g_watchUntil{ 0 };    ///< Tick count the watch runs to, at least.

		/// @brief True while the watch thread should keep queueing updates.
		bool KeepWatching()
		{
			return g_overlay || GetTickCount64() < g_watchUntil;
		}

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
		if (auto* input = RE::BSInputDeviceManager::GetSingleton()) {
			input->AddEventSink<RE::InputEvent*>(&sink);
		}
		{
			std::lock_guard lock(g_lock);
			g_covering.emplace("Main Menu");  // the game starts there; its close event clears it
		}
		PrismaView::SetHudReady(Resend);
		Log::Info("Respawn HUD registered");
	}

	bool Hud::Covers(std::string_view a_menu)
	{
		static constexpr std::array kCovering{ "Loading Menu"sv, "Main Menu"sv, "Cursor Menu"sv, "InventoryMenu"sv, "MagicMenu"sv,
			"ContainerMenu"sv, "BarterMenu"sv, "GiftMenu"sv, "MapMenu"sv, "StatsMenu"sv, "Journal Menu"sv, "TweenMenu"sv,
			"FavoritesMenu"sv, "Console"sv, "Dialogue Menu"sv, "Sleep/Wait Menu"sv, "LevelUp Menu"sv, "Crafting Menu"sv,
			"Lockpicking Menu"sv, "Book Menu"sv, "MessageBoxMenu"sv, "RaceSex Menu"sv, "Training Menu"sv, "Tutorial Menu"sv,
			"Creation Club Menu"sv, "Mod Manager Menu"sv, "Credits Menu"sv, "Quantity Menu"sv, "CustomMenu"sv };
		return std::ranges::find(kCovering, a_menu) != kCovering.end();
	}

	bool Hud::WorldShowing()
	{
		auto* ui = RE::UI::GetSingleton();
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!ui || !player || !player->Is3DLoaded() || !ui->IsShowingMenus() || DownedMenu::IsVisible()) {
			return false;
		}
		if (OverlayOpen()) {
			return false;
		}
		std::lock_guard lock(g_lock);
		return g_covering.empty();
	}

	bool Hud::OverlayOpen()
	{
		if (SKSEMenuFramework::IsInstalled() && SKSEMenuFramework::IsAnyBlockingWindowOpened()) {
			return true;
		}
		const auto* main = RE::Main::GetSingleton();
		return main && main->freezeTime;
	}

	void Hud::Refresh()
	{
		if (PrismaView::Available()) {
			SKSE::GetTaskInterface()->AddTask([] { Update(); });
		}
	}

	void Hud::Update()
	{
		g_overlay = OverlayOpen();
		if (g_overlay) {
			Watch(0);
		}
		PrismaView::ShowNotifications(!g_overlay);  // toasts showing when the overlay opened would stay on top of it
		if (!g_overlay) {
			Notify::Flush();
		}
		const auto destination = Destinations::Pick(Settings::GetInt(Key::iRespawnDestination), Settings::GetBool(Key::bAllowRespawnWhereFell));
		const std::string name = Destinations::kNames[ToInt(destination)];
		std::string place = Destinations::Label(destination);
		if (place.starts_with(name + ": ")) {
			place = place.substr(name.size() + 2);
		}
		std::string title = name;
		if (destination == Destination::kWhereFell) {
			title = "Respawn";
			place = "Where you fall";
		}
		const bool visible = Settings::GetBool(Key::bHudRespawn) && WorldShowing();
		const std::string json = std::string("{\"visible\":") + (visible ? "true" : "false") +
		                         ",\"right\":" + (Settings::GetInt(Key::iHudSide) == 1 ? "true" : "false") +
		                         ",\"title\":\"" + Json::Escape(title) + "\",\"place\":\"" + Json::Escape(place) +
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
		PrismaView::Hud(json, visible);
	}

	void Hud::Resend()
	{
		{
			std::lock_guard lock(g_lock);
			g_sent.clear();
		}
		Refresh();
	}

	void Hud::Watch(std::uint64_t a_ms)
	{
		const auto until = GetTickCount64() + a_ms;
		for (auto old = g_watchUntil.load(); old < until && !g_watchUntil.compare_exchange_weak(old, until);) {}
		if (g_watching.exchange(true)) {
			return;
		}
		// A thread, not a task that queues itself again: SKSE runs the queue until it is empty, so that would never end.
		std::thread([] {
			do {
				while (KeepWatching()) {
					std::this_thread::sleep_for(100ms);
					SKSE::GetTaskInterface()->AddTask([] { Update(); });
				}
				g_watching = false;
			} while (KeepWatching() && !g_watching.exchange(true));
		}).detach();
	}

	RE::BSEventNotifyControl Hud::ProcessEvent(RE::InputEvent* const* a_events, RE::BSTEventSource<RE::InputEvent*>*)
	{
		if (!a_events || !PrismaView::Available()) {
			return RE::BSEventNotifyControl::kContinue;
		}
		for (auto* event = *a_events; event; event = event->next) {
			auto* button = event->AsButtonEvent();
			if (button && button->IsDown()) {
				Watch(1500);
				break;
			}
		}
		return RE::BSEventNotifyControl::kContinue;
	}

	RE::BSEventNotifyControl Hud::ProcessEvent(const RE::MenuOpenCloseEvent* a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*)
	{
		if (!a_event || !Covers(a_event->menuName.c_str())) {
			return RE::BSEventNotifyControl::kContinue;
		}
		{
			std::lock_guard lock(g_lock);
			if (a_event->opening) {
				g_covering.emplace(a_event->menuName.c_str());
			} else {
				g_covering.erase(std::string(a_event->menuName.c_str()));
			}
		}
		Update();  // at once: a loading screen stops the frames that would carry a queued update
		return RE::BSEventNotifyControl::kContinue;
	}
}
