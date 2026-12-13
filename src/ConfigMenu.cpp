#include "ConfigMenu.h"
#include "DownedMenu.h"
#include "Keys.h"
#include "Log.h"
#include "Notify.h"
#include "Settings.h"
#include "SKSEMenuFramework.h"

namespace Raven::ConfigMenu
{
	namespace
	{
		std::mutex       g_lock;
		std::string      g_labels[4];
		std::atomic<int> g_debugRequest{ 0 };
		std::string      g_status;
		std::string      g_capturing;  // setting key waiting for a key press, empty when idle

		void KeySetting(const char* a_label, const char* a_key)
		{
			ImGuiMCP::PushID(a_key);
			const int  code = Settings::GetInt(a_key);
			const bool waiting = g_capturing == a_key;
			const std::string button = waiting ? std::string("Press a key... (Esc cancels)") : Keys::Name(code);
			if (ImGuiMCP::Button(button.c_str(), ImGuiMCP::ImVec2{ 220.0f, 0.0f })) {
				g_capturing = a_key;
			}
			ImGuiMCP::SameLine();
			if (ImGuiMCP::Button("Clear")) {
				Settings::Set(a_key, 0);
				if (waiting) {
					g_capturing.clear();
				}
			}
			ImGuiMCP::SameLine();
			ImGuiMCP::Text("%s", a_label);
			ImGuiMCP::PopID();
		}

		bool __stdcall OnInput(RE::InputEvent* a_event)
		{
			if (g_capturing.empty() || !a_event || a_event->GetDevice() != RE::INPUT_DEVICE::kKeyboard) {
				return false;
			}
			auto* button = a_event->AsButtonEvent();
			if (!button || !button->IsDown()) {
				return false;
			}
			const auto code = static_cast<int>(button->GetIDCode());
			if (code != 0x01) {
				Settings::Set(g_capturing, code);
				Log::Info("Key for " + g_capturing + " set to " + Keys::Name(code));
			}
			g_capturing.clear();
			return true;
		}

		void CheckboxSetting(const char* a_label, const char* a_key)
		{
			bool v = Settings::GetBool(a_key);
			if (ImGuiMCP::Checkbox(a_label, &v)) {
				Settings::Set(a_key, v ? 1.0 : 0.0);
			}
		}

		void SliderSetting(const char* a_label, const char* a_key, float a_min, float a_max, const char* a_fmt)
		{
			float v = Settings::GetFloat(a_key);
			if (ImGuiMCP::SliderFloat(a_label, &v, a_min, a_max, a_fmt)) {
				Settings::Set(a_key, v);
			}
		}

		void SaveButton()
		{
			ImGuiMCP::Spacing();
			if (ImGuiMCP::Button("Save settings")) {
				g_status = Settings::Save() ? "Saved." : "Could not write Data/SKSE/Plugins/Raven.ini";
				Log::Info("Settings saved from the menu");
			}
			if (!g_status.empty()) {
				ImGuiMCP::SameLine();
				ImGuiMCP::TextDisabled("%s", g_status.c_str());
			}
		}

		void __stdcall RenderGeneral()
		{
			ImGuiMCP::SeparatorText("General");
			CheckboxSetting("Enable Raven", "bEnabled");
			ImGuiMCP::SeparatorText("Downed menu");
			CheckboxSetting("Use a timer", "bTimerEnabled");
			if (Settings::GetBool("bTimerEnabled")) {
				SliderSetting("Seconds until respawn", "fTimerSeconds", 5.0f, 600.0f, "%.0f s");
			}
			ImGuiMCP::SeparatorText("Downed menu keys");
			ImGuiMCP::TextDisabled("The buttons on screen always work. Keys are an extra shortcut.");
			CheckboxSetting("Use keys in the downed menu", "bHotkeysEnabled");
			if (Settings::GetBool("bHotkeysEnabled")) {
				KeySetting("Use Forgotten Death", "iKeyForgottenDeath");
				KeySetting("Respawn", "iKeyRespawn");
				KeySetting("Respawn here and pay the price", "iKeyPayThePrice");
			}
			ImGuiMCP::Spacing();
			ImGuiMCP::TextDisabled("Hold this key while downed to free the camera and look around (Prisma UI screen only).");
			KeySetting("Hold to look around", "iKeyLook");

			ImGuiMCP::SeparatorText("Notifications");
			CheckboxSetting("Show notifications", "bNotifications");
			if (Settings::GetBool("bNotifications")) {
				SliderSetting("Notification time", "fNotificationSeconds", 2.0f, 15.0f, "%.0f s");
			}
			SaveButton();
		}

		void __stdcall RenderRespawn()
		{
			static const char* const kItems[] = { "Last bed", "Last location", "Last inn", "Where you fell" };
			ImGuiMCP::SeparatorText("Destination");
			CheckboxSetting("Allow respawning where you fell", "bAllowRespawnWhereFell");
			int dest = std::clamp(Settings::GetInt("iRespawnDestination"), 0, 3);
			if (ImGuiMCP::Combo("Respawn at", &dest, kItems, 4)) {
				Settings::Set("iRespawnDestination", dest);
			}
			ImGuiMCP::TextDisabled("If the chosen place is not known yet: last bed, then last inn, then last location.");
			SliderSetting("Save last location every", "fSafeSpotInterval", 2.0f, 60.0f, "%.0f s");

			ImGuiMCP::SeparatorText("On respawn");
			CheckboxSetting("Reset hunger, cold and fatigue (Survival Mode Improved)", "bRestoreNeeds");
			CheckboxSetting("Remove Blade and Blunt injuries", "bClearInjuries");

			ImGuiMCP::SeparatorText("Saved places");
			{
				std::lock_guard lock(g_lock);
				for (int i = 0; i < 4; ++i) {
					if (g_labels[i].empty()) {
						ImGuiMCP::TextDisabled("%s: not known yet", kItems[i]);
					} else {
						ImGuiMCP::Text("%s", g_labels[i].c_str());
					}
				}
			}
			SaveButton();
		}

		void __stdcall RenderDebug()
		{
			static const char* const kLevels[] = { "Debug", "Info", "Warning", "Error" };
			ImGuiMCP::SeparatorText("Logs");
			CheckboxSetting("Write debug logs", "bDebugLog");
			int level = std::clamp(Settings::GetInt("iLogLevel"), 0, 3);
			if (ImGuiMCP::Combo("Minimum level", &level, kLevels, 4)) {
				Settings::Set("iLogLevel", level);
			}
			ImGuiMCP::TextDisabled("File: Documents/My Games/Skyrim Special Edition/SKSE/Raven.log");

			ImGuiMCP::SeparatorText("Tools");
			if (ImGuiMCP::Button("Simulate a fall")) {
				g_debugRequest = 1;
				Log::Info("Debug: fall requested from the menu (runs within 2 s after closing the menu)");
			}
			ImGuiMCP::SameLine();
			if (ImGuiMCP::Button("Clear saved places")) {
				g_debugRequest = 2;
			}
			ImGuiMCP::SameLine();
			if (ImGuiMCP::Button("Test notification")) {
				Notify::Send("The Raven watches", "This is how Raven's notifications look.");
			}
			ImGuiMCP::Text("Downed menu open: %s", DownedMenu::IsVisible() ? "yes" : "no");

			ImGuiMCP::SeparatorText("Recent log lines");
			ImGuiMCP::BeginChild("RavenLog", ImGuiMCP::ImVec2{ 0.0f, 320.0f }, ImGuiMCP::ImGuiChildFlags_Border);
			for (const auto& line : Log::Recent()) {
				ImGuiMCP::TextUnformatted(line.c_str());
			}
			ImGuiMCP::SetScrollHereY(1.0f);
			ImGuiMCP::EndChild();
			SaveButton();
		}
	}

	void Register()
	{
		if (!SKSEMenuFramework::IsInstalled()) {
			Log::Error("SKSE Menu Framework not found: settings menu unavailable");
			return;
		}
		SKSEMenuFramework::SetSection("Raven");
		SKSEMenuFramework::AddSectionItem("General", RenderGeneral);
		SKSEMenuFramework::AddSectionItem("Respawn", RenderRespawn);
		SKSEMenuFramework::AddSectionItem("Debug", RenderDebug);
		SKSEMenuFramework::AddInputEvent(OnInput);
		Log::Info("Settings menu registered");
	}

	void SetDestinationLabel(int a_index, std::string a_label)
	{
		if (a_index < 0 || a_index > 3) {
			return;
		}
		std::lock_guard lock(g_lock);
		g_labels[a_index] = std::move(a_label);
	}

	int ConsumeDebugRequest()
	{
		return g_debugRequest.exchange(0);
	}
}
