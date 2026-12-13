#include "DownedMenu.h"
#include "Keys.h"
#include "Log.h"
#include "Settings.h"
#include "SKSEMenuFramework.h"

namespace Raven::DownedMenu
{
	namespace
	{
		using Clock = std::chrono::steady_clock;

		std::mutex        g_lock;
		bool              g_visible = false;
		int               g_forgottenDeaths = 0;
		bool              g_canUseFD = false;
		std::string       g_respawnLabel;
		bool              g_showPay = false;
		std::string       g_payLabel;
		bool              g_timerEnabled = true;
		Clock::time_point g_deadline{};
		std::atomic<int>  g_choice{ kNone };
		MENU_WINDOW       g_window = nullptr;

		void Choose(int a_choice, const char* a_why)
		{
			int expected = kNone;
			if (g_choice.compare_exchange_strong(expected, a_choice)) {
				Log::Info(std::string("Downed menu choice: ") + a_why);
			}
		}

		std::string KeyHint(const char* a_key)
		{
			if (!Settings::GetBool("bHotkeysEnabled") || Settings::GetInt(a_key) <= 0) {
				return "";
			}
			return "  [" + Keys::Name(Settings::GetInt(a_key)) + "]";
		}

		void __stdcall Render()
		{
			std::unique_lock lock(g_lock);
			if (!g_visible) {
				return;
			}

			int secondsLeft = -1;
			if (g_timerEnabled) {
				const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(g_deadline - Clock::now()).count();
				secondsLeft = static_cast<int>((std::max<long long>(left, 0) + 999) / 1000);
				if (left <= 0) {
					lock.unlock();
					Choose(kTimerExpired, "timer ran out");
					return;
				}
			}

			auto* viewport = ImGuiMCP::GetMainViewport();
			auto  center = ImGuiMCP::ImGuiViewportManager::GetCenter(viewport);
			center.y = viewport->Pos.y + viewport->Size.y * 0.62f;
			ImGuiMCP::SetNextWindowPos(center, ImGuiMCP::ImGuiCond_Always, ImGuiMCP::ImVec2{ 0.5f, 0.5f });
			ImGuiMCP::SetNextWindowBgAlpha(0.85f);
			ImGuiMCP::Begin("Raven##RavenDownedMenu", nullptr,
				ImGuiMCP::ImGuiWindowFlags_NoDecoration | ImGuiMCP::ImGuiWindowFlags_AlwaysAutoResize |
					ImGuiMCP::ImGuiWindowFlags_NoSavedSettings | ImGuiMCP::ImGuiWindowFlags_NoMove);

			ImGuiMCP::Text("You have fallen.");
			if (secondsLeft >= 0) {
				ImGuiMCP::SameLine();
				ImGuiMCP::TextDisabled("Respawn in %d s", secondsLeft);
			}
			ImGuiMCP::Spacing();

			const ImGuiMCP::ImVec2 size{ 320.0f, 64.0f };

			const std::string fdLabel = "Use Forgotten Death" + KeyHint("iKeyForgottenDeath") + "\n" + std::to_string(g_forgottenDeaths) + " left##RavenFD";
			ImGuiMCP::BeginDisabled(!g_canUseFD);
			const bool fdPressed = ImGuiMCP::Button(fdLabel.c_str(), size);
			ImGuiMCP::EndDisabled();

			const std::string respawnLabel = "Respawn" + KeyHint("iKeyRespawn") + "\n" + g_respawnLabel + "##RavenRespawn";
			const bool        respawnPressed = ImGuiMCP::Button(respawnLabel.c_str(), size);

			bool payPressed = false;
			if (g_showPay) {
				const std::string payLabel = "Respawn here and pay the price" + KeyHint("iKeyPayThePrice") + "\n" + g_payLabel + "##RavenPay";
				payPressed = ImGuiMCP::Button(payLabel.c_str(), size);
			}
			const bool canFD = g_canUseFD;
			ImGuiMCP::End();
			lock.unlock();

			if (fdPressed && canFD) {
				Choose(kForgottenDeath, "Use Forgotten Death (click)");
			} else if (respawnPressed) {
				Choose(kRespawn, "Respawn (click)");
			} else if (payPressed) {
				Choose(kPayThePrice, "Pay the price (click)");
			}
		}

		bool __stdcall OnInput(RE::InputEvent* a_event)
		{
			if (!a_event || a_event->GetDevice() != RE::INPUT_DEVICE::kKeyboard) {
				return false;
			}
			auto* button = a_event->AsButtonEvent();
			if (!button || !button->IsDown()) {
				return false;
			}
			if (!Settings::GetBool("bHotkeysEnabled")) {
				return false;
			}
			std::unique_lock lock(g_lock);
			if (!g_visible) {
				return false;
			}
			const auto key = static_cast<int>(button->GetIDCode());
			const bool canFD = g_canUseFD;
			const bool showPay = g_showPay;
			lock.unlock();

			if (key == Settings::GetInt("iKeyForgottenDeath") && canFD) {
				Choose(kForgottenDeath, "Use Forgotten Death (key)");
				return true;
			}
			if (key == Settings::GetInt("iKeyRespawn")) {
				Choose(kRespawn, "Respawn (key)");
				return true;
			}
			if (key == Settings::GetInt("iKeyPayThePrice") && showPay) {
				Choose(kPayThePrice, "Pay the price (key)");
				return true;
			}
			return false;
		}
	}

	void Register()
	{
		if (!SKSEMenuFramework::IsInstalled()) {
			Log::Error("SKSE Menu Framework not found: the downed menu cannot be shown");
			return;
		}
		g_window = SKSEMenuFramework::AddWindow(Render, false);
		SKSEMenuFramework::AddInputEvent(OnInput);
		Log::Info("Downed menu registered");
	}

	void Show(int a_forgottenDeaths, bool a_canUseForgottenDeath, std::string a_respawnLabel, bool a_showPay, std::string a_payLabel)
	{
		{
			std::lock_guard lock(g_lock);
			g_forgottenDeaths = a_forgottenDeaths;
			g_canUseFD = a_canUseForgottenDeath;
			g_respawnLabel = std::move(a_respawnLabel);
			g_showPay = a_showPay;
			g_payLabel = std::move(a_payLabel);
			g_timerEnabled = Settings::GetBool("bTimerEnabled");
			const auto seconds = std::max(1.0f, Settings::GetFloat("fTimerSeconds"));
			g_deadline = Clock::now() + std::chrono::milliseconds(static_cast<long long>(seconds * 1000.0f));
			g_choice = kNone;
			g_visible = true;
		}
		if (g_window) {
			g_window->IsOpen = true;
		}
		Log::Info("Downed menu shown (respawn: " + g_respawnLabel + ")");
	}

	void Hide()
	{
		{
			std::lock_guard lock(g_lock);
			g_visible = false;
		}
		if (g_window) {
			g_window->IsOpen = false;
		}
		Log::Debug("Downed menu hidden");
	}

	int Poll()
	{
		return g_choice.load();
	}

	bool IsVisible()
	{
		std::lock_guard lock(g_lock);
		return g_visible;
	}
}
