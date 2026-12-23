#include "ui/Notify.h"
#include "common/Json.h"
#include "common/Log.h"
#include "common/Settings.h"
#include "core/Types.h"
#include "ui/Hud.h"
#include "ui/PrismaView.h"

#include <algorithm>
#include <cctype>

namespace Raven
{
	namespace
	{
		constexpr std::array kBlockingMenus{ "Sleep/Wait Menu"sv, "StatsMenu"sv, "LevelUp Menu"sv, "Loading Menu"sv };
	}

	void Notify::Register()
	{
		static Notify sink;
		if (auto* ui = RE::UI::GetSingleton()) {
			ui->AddEventSink<RE::MenuOpenCloseEvent>(&sink);
		}
	}

	bool Notify::Allowed(const std::string& a_kind)
	{
		if (a_kind == "getup" || a_kind == "respawn") {
			return Settings::GetBool(Key::bNotifyGetUp);
		}
		if (a_kind == "toll") {
			return Settings::GetBool(Key::bNotifyToll);
		}
		if (a_kind.starts_with("saved")) {
			const int mode = Settings::GetInt(Key::iNotifySaved);
			const int index = a_kind.size() > 5 ? a_kind[5] - '0' : -1;
			const int preferred = Settings::GetInt(Key::iRespawnDestination);
			const bool rest = (preferred == kRespawnLatestRest || preferred == ToInt(Destination::kBed)) && (index == ToInt(Destination::kBed) || index == ToInt(Destination::kCheckpoint));
			return mode == 2 || (mode == 1 && (index == preferred || rest));
		}
		if (a_kind == "debt") {
			return Settings::GetBool(Key::bNotifyDebt);
		}
		if (a_kind == "vengeance") {
			return Settings::GetBool(Key::bNotifyVengeance);
		}
		if (a_kind == "effects") {
			return Settings::GetBool(Key::bNotifyEffects);
		}
		return true;
	}

	bool Notify::Blocked()
	{
		auto* ui = RE::UI::GetSingleton();
		return (PrismaView::Available() && Hud::OverlayOpen()) || (ui && std::ranges::any_of(kBlockingMenus, [ui](std::string_view a_menu) { return ui->IsMenuOpen(a_menu); }));
	}

	void Notify::Show(const Message& a_message)
	{
		if (PrismaView::Available()) {
			const auto seconds = std::clamp(Settings::GetFloat(Key::fNotificationSeconds), 1.0f, 30.0f);
			PrismaView::Notify("{\"title\":\"" + Json::Escape(a_message.title) + "\",\"text\":\"" + Json::Escape(a_message.text) +
							   "\",\"seconds\":" + std::to_string(seconds) + ",\"x\":" + std::to_string(Settings::GetFloat(Key::fNotifyX)) +
							   ",\"y\":" + std::to_string(Settings::GetFloat(Key::fNotifyY)) +
							   ",\"scale\":" + std::to_string(Settings::GetFloat(Key::fNotifyScale)) +
							   ",\"opacity\":" + std::to_string(Settings::GetFloat(Key::fNotifyOpacity)) + "}");
			return;
		}
		const auto& [title, text] = a_message;
		const std::string line = text.empty() ? title : (title.empty() ? text : title + ": " + text);
		RE::SendHUDMessage::ShowHUDMessage(line.c_str(), nullptr, false);
	}

	std::string Notify::NormalizeKind(std::string_view a_kind)
	{
		std::string kind{ a_kind };
		std::ranges::transform(kind, kind.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
		return kind;
	}

	void Notify::Send(const std::string& a_title, const std::string& a_text, const std::string& a_rawKind)
	{
		const std::string kind = NormalizeKind(a_rawKind);
		const bool shown = Settings::GetBool(Key::bNotifications) && Allowed(kind);
		std::string why;
		if (kind.starts_with("saved")) {
			why = std::format(" [kind {} (sent as {}), iNotifySaved {}, iRespawnDestination {}]", kind, a_rawKind, Settings::GetInt(Key::iNotifySaved), Settings::GetInt(Key::iRespawnDestination));
		} else {
			why = std::format(" [kind '{}']", a_rawKind);
		}
		Log::Info("Notification" + std::string(shown ? "" : " (turned off)") + ": " + a_title + (a_text.empty() ? "" : " - " + a_text) + why);
		if (!shown) {
			return;
		}
		Message message{ a_title, a_text };
		if (Blocked()) {
			std::lock_guard lock(s_lock);
			s_waiting.push_back(std::move(message));
			return;
		}
		Show(message);
	}

	RE::BSEventNotifyControl Notify::ProcessEvent(const RE::MenuOpenCloseEvent* a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*)
	{
		if (!a_event || a_event->opening) {
			return RE::BSEventNotifyControl::kContinue;
		}
		{
			std::lock_guard lock(s_lock);
			if (s_waiting.empty()) {
				return RE::BSEventNotifyControl::kContinue;
			}
		}
		SKSE::GetTaskInterface()->AddTask([] { Flush(); });
		return RE::BSEventNotifyControl::kContinue;
	}

	void Notify::Flush()
	{
		if (Blocked()) {
			return;
		}
		std::vector<Message> waiting;
		{
			std::lock_guard lock(s_lock);
			waiting.swap(s_waiting);
		}
		for (const auto& message : waiting) {
			Show(message);
		}
	}
}
