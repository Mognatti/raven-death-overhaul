#include "ui/DownedMenu.h"
#include "common/Json.h"
#include "common/Log.h"
#include "common/Settings.h"
#include "ui/Hud.h"
#include "ui/Keys.h"
#include "ui/PrismaView.h"
#include "vendor/SKSEMenuFramework.h"

namespace Raven
{
	namespace
	{
		using Clock = std::chrono::steady_clock;

		std::mutex          g_lock;
		bool                g_visible = false;
		DownedOffer         g_offer;
		bool                g_timerEnabled = true;
		Clock::time_point   g_deadline{};
		std::atomic<Choice> g_choice{ Choice::kNone };
		MENU_WINDOW       g_window = nullptr;
		bool              g_looking = false;  ///< Look key held.
		std::string       g_rescueText;       ///< "<name> is getting you up...", empty when nobody is.
		float             g_rescueProgress = 0.0f;

		void LogLook(bool a_looking);

		void SetLooking(bool a_looking)
		{
			{
				std::lock_guard lock(g_lock);
				if (a_looking == g_looking || (a_looking && !g_visible)) {
					return;
				}
				g_looking = a_looking;
			}
			PrismaView::SetLooking(a_looking);
			LogLook(a_looking);
		}

		bool IsLooking()
		{
			std::lock_guard lock(g_lock);
			return g_looking;
		}

		int  g_lookMouseEvents = 0;
		int  g_lookSteered = 0;

		int CurrentCameraStateIndex()
		{
			auto* camera = RE::PlayerCamera::GetSingleton();
			if (!camera) {
				return -1;
			}
			for (int i = 0; i < RE::CameraStates::kTotal; ++i) {
				if (camera->currentState == camera->GetRuntimeData().cameraStates[i]) {
					return i;
				}
			}
			return -2;
		}

		bool g_switched = false;  ///< Camera moved to third person by the look key. Game thread only.
		bool g_thirdFreeWas = false;

		RE::ThirdPersonState* ThirdPerson()
		{
			auto* camera = RE::PlayerCamera::GetSingleton();
			return camera ? static_cast<RE::ThirdPersonState*>(camera->GetRuntimeData().cameraStates[RE::CameraStates::kThirdPerson].get()) : nullptr;
		}

		/// @brief Switches from the bleedout camera to third person for free look.
		/// The bleedout camera follows the downed animation and ignores yaw and free rotation.
		/// @brief Stops the bleedout camera's looping sound (the heartbeat). The state starts a new one each time it is
		/// entered and keeps only the newest handle, so a sound left playing when the camera leaves that state loops
		/// on with nothing to stop it. Main thread only.
		bool StopBleedoutSound()
		{
			auto* camera = RE::PlayerCamera::GetSingleton();
			if (!camera) {
				return false;
			}
			auto* bleedout = static_cast<RE::BleedoutCameraState*>(camera->GetRuntimeData().cameraStates[RE::CameraStates::kBleedout].get());
			if (!bleedout || !bleedout->activeSound.IsPlaying()) {
				return false;
			}
			bleedout->activeSound.FadeOutAndRelease(300);
			return true;
		}

		void StartLookCamera()
		{
			auto* camera = RE::PlayerCamera::GetSingleton();
			auto* third = ThirdPerson();
			if (g_switched || !camera || !third || !camera->IsCurrentState(RE::CameraStates::kBleedout, RE::CameraStates::kBleedout)) {
				Log::Debug("Look camera not started (state " + std::to_string(CurrentCameraStateIndex()) + ")");
				return;
			}
			g_thirdFreeWas = third->freeRotationEnabled;
			const bool stopped = StopBleedoutSound();
			camera->SetState(third);
			third->freeRotationEnabled = true;
			third->freeRotation = { 0.0f, 0.0f };
			g_switched = true;
			Log::Debug("Look camera: third person (state now " + std::to_string(CurrentCameraStateIndex()) + ", heartbeat " + (stopped ? "stopped" : "not playing") + ")");
		}

		void StopLookCamera()
		{
			if (!g_switched) {
				return;
			}
			g_switched = false;
			auto* camera = RE::PlayerCamera::GetSingleton();
			auto* third = ThirdPerson();
			if (third) {
				third->freeRotationEnabled = g_thirdFreeWas;
				third->freeRotation = { 0.0f, 0.0f };
			}
			auto* player = RE::PlayerCharacter::GetSingleton();
			if (camera && player && player->AsActorState()->IsBleedingOut()) {
				camera->SetState(camera->GetRuntimeData().cameraStates[RE::CameraStates::kBleedout].get());
			}
			Log::Debug("Look camera: back to state " + std::to_string(CurrentCameraStateIndex()));
		}

		void SteerBleedoutCamera(std::int32_t a_dx, std::int32_t a_dy)
		{
			++g_lookMouseEvents;
			SKSE::GetTaskInterface()->AddTask([a_dx, a_dy] {
				auto* camera = RE::PlayerCamera::GetSingleton();
				auto* third = ThirdPerson();
				if (!g_switched || !camera || !third || camera->currentState.get() != third) {
					return;
				}
				++g_lookSteered;
				third->freeRotationEnabled = true;
				const float k = 0.0025f * std::max(0.1f, Settings::GetFloat(Key::fLookSensitivity));
				const float sign = Settings::GetBool(Key::bLookInvertY) ? 1.0f : -1.0f;
				third->freeRotation.x += static_cast<float>(a_dx) * k;
				third->freeRotation.y = std::clamp(third->freeRotation.y + sign * static_cast<float>(a_dy) * k, -1.2f, 1.2f);
			});
		}

		std::string CameraFields()
		{
			auto* third = ThirdPerson();
			if (!third) {
				return "no third-person state";
			}
			return "state " + std::to_string(CurrentCameraStateIndex()) + ", freeRotation " + std::to_string(third->freeRotation.x) + "/" +
			       std::to_string(third->freeRotation.y) + " enabled " + (third->freeRotationEnabled ? "yes" : "no");
		}

		void LogLook(bool a_looking)
		{
			if (a_looking) {
				g_lookMouseEvents = 0;
				g_lookSteered = 0;
				Log::Debug("Looking around (camera state " + std::to_string(CurrentCameraStateIndex()) + ", " + CameraFields() + ")");
				SKSE::GetTaskInterface()->AddTask([] { StartLookCamera(); });
			} else {
				Log::Debug("Back to the downed screen (mouse events " + std::to_string(g_lookMouseEvents) + ", steered " +
						   std::to_string(g_lookSteered) + ", " + CameraFields() + ")");
				SKSE::GetTaskInterface()->AddTask([] { StopLookCamera(); });
			}
		}

		class LookKeySink final : public RE::BSTEventSink<RE::InputEvent*>
		{
		public:
			static LookKeySink* GetSingleton()
			{
				static LookKeySink singleton;
				return &singleton;
			}

			RE::BSEventNotifyControl ProcessEvent(RE::InputEvent* const* a_events, RE::BSTEventSource<RE::InputEvent*>*) override
			{
				const int lookKey = Settings::GetInt(Key::iKeyLook);
				if (!a_events || lookKey <= 0 || !PrismaView::Available()) {
					return RE::BSEventNotifyControl::kContinue;
				}
				for (auto* event = *a_events; event; event = event->next) {
					if (auto* move = event->AsMouseMoveEvent(); move && IsLooking()) {
						SteerBleedoutCamera(move->mouseInputX, move->mouseInputY);
						continue;
					}
					if (event->GetDevice() != RE::INPUT_DEVICE::kKeyboard) {
						continue;
					}
					auto* button = event->AsButtonEvent();
					if (!button || static_cast<int>(button->GetIDCode()) != lookKey) {
						continue;
					}
					if (button->IsDown()) {
						SetLooking(true);
					} else if (button->IsUp()) {
						SetLooking(false);
					}
				}
				return RE::BSEventNotifyControl::kContinue;
			}
		};

		void Choose(Choice a_choice, const char* a_why)
		{
			Choice expected = Choice::kNone;
			if (g_choice.compare_exchange_strong(expected, a_choice)) {
				Log::Info(std::string("Downed menu choice: ") + a_why);
			}
		}

		std::string KeyHint(const char* a_key)
		{
			if (!Settings::GetBool(Key::bHotkeysEnabled) || Settings::GetInt(a_key) <= 0) {
				return "";
			}
			return "  [" + Keys::Name(Settings::GetInt(a_key)) + "]";
		}

		std::string OptionJson(const char* a_id, const std::string& a_label, const std::string& a_sub, const char* a_keySetting, bool a_enabled)
		{
			const bool hotkeys = Settings::GetBool(Key::bHotkeysEnabled);
			const int  dik = hotkeys ? Settings::GetInt(a_keySetting) : 0;
			const std::string keyName = dik > 0 ? Keys::Name(dik) : "";
			return std::string("{\"id\":\"") + a_id + "\",\"label\":\"" + Json::Escape(a_label) + "\",\"sub\":\"" + Json::Escape(a_sub) +
			       "\",\"key\":\"" + Json::Escape(keyName) + "\",\"vk\":" + std::to_string(PrismaView::ToVirtualKey(dik)) +
			       ",\"enabled\":" + (a_enabled ? "true" : "false") + "}";
		}

		/// @brief JSON for ravenShow. Call with g_lock held.
		std::string ScreenJson()
		{
			std::string options = "[";
			options += OptionJson("fd", "Use Forgotten Death", std::to_string(g_offer.forgottenDeaths) + " left", Key::iKeyForgottenDeath, g_offer.canUseForgottenDeath);
			options += ",";
			options += OptionJson("respawn", "Respawn", g_offer.respawnLabel, Key::iKeyRespawn, true);
			if (g_offer.showPay) {
				options += ",";
				options += OptionJson("pay", "Respawn here and pay the price", g_offer.payLabel, Key::iKeyPayThePrice, true);
			}
			options += "]";
			const int         lookDik = Settings::GetInt(Key::iKeyLook);
			const std::string lookKey = lookDik > 0 ? Keys::Name(lookDik) : "";
			const int timer = g_timerEnabled ? static_cast<int>(std::max(1.0f, Settings::GetFloat(Key::fTimerSeconds))) : 0;
			return "{\"title\":\"You have fallen\",\"options\":" + options + ",\"timerSeconds\":" + std::to_string(timer) + ",\"revealDelayMs\":1500,\"lookKey\":\"" + Json::Escape(lookKey) + "\"}";
		}

		void __cdecl OnPrismaChoice(const char* a_choice)
		{
			const std::string_view choice(a_choice);
			bool canFD = false;
			{
				std::lock_guard lock(g_lock);
				if (!g_visible) {
					return;
				}
				canFD = g_offer.canUseForgottenDeath;
			}
			if (choice == "fd" && canFD) {
				Choose(Choice::kForgottenDeath, "Use Forgotten Death (screen)");
			} else if (choice == "respawn") {
				Choose(Choice::kRespawn, "Respawn (screen)");
			} else if (choice == "pay") {
				Choose(Choice::kPayThePrice, "Pay the price (screen)");
			}
		}

		void __stdcall Render()
		{
			std::unique_lock lock(g_lock);
			if (!g_visible || PrismaView::Available()) {
				return;
			}

			int secondsLeft = -1;
			if (g_timerEnabled) {
				const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(g_deadline - Clock::now()).count();
				secondsLeft = static_cast<int>((std::max<long long>(left, 0) + 999) / 1000);
				if (left <= 0) {
					lock.unlock();
					Choose(Choice::kTimerExpired, "timer ran out");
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
			if (!g_rescueText.empty()) {
				ImGuiMCP::TextUnformatted(g_rescueText.c_str());
				ImGuiMCP::ProgressBar(g_rescueProgress, ImGuiMCP::ImVec2{ size.x, 0.0f }, "");
				ImGuiMCP::Spacing();
			}

			const std::string fdLabel = "Use Forgotten Death" + KeyHint(Key::iKeyForgottenDeath) + "\n" + std::to_string(g_offer.forgottenDeaths) + " left##RavenFD";
			ImGuiMCP::BeginDisabled(!g_offer.canUseForgottenDeath);
			const bool fdPressed = ImGuiMCP::Button(fdLabel.c_str(), size);
			ImGuiMCP::EndDisabled();

			const std::string respawnLabel = "Respawn" + KeyHint(Key::iKeyRespawn) + "\n" + g_offer.respawnLabel + "##RavenRespawn";
			const bool        respawnPressed = ImGuiMCP::Button(respawnLabel.c_str(), size);

			bool payPressed = false;
			if (g_offer.showPay) {
				const std::string payLabel = "Respawn here and pay the price" + KeyHint(Key::iKeyPayThePrice) + "\n" + g_offer.payLabel + "##RavenPay";
				payPressed = ImGuiMCP::Button(payLabel.c_str(), size);
			}
			const bool canFD = g_offer.canUseForgottenDeath;
			ImGuiMCP::End();
			lock.unlock();

			if (fdPressed && canFD) {
				Choose(Choice::kForgottenDeath, "Use Forgotten Death (click)");
			} else if (respawnPressed) {
				Choose(Choice::kRespawn, "Respawn (click)");
			} else if (payPressed) {
				Choose(Choice::kPayThePrice, "Pay the price (click)");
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
			if (!Settings::GetBool(Key::bHotkeysEnabled) || PrismaView::Available()) {
				return false;
			}
			std::unique_lock lock(g_lock);
			if (!g_visible) {
				return false;
			}
			const auto key = static_cast<int>(button->GetIDCode());
			const bool canFD = g_offer.canUseForgottenDeath;
			const bool showPay = g_offer.showPay;
			lock.unlock();

			if (key == Settings::GetInt(Key::iKeyForgottenDeath) && canFD) {
				Choose(Choice::kForgottenDeath, "Use Forgotten Death (key)");
				return true;
			}
			if (key == Settings::GetInt(Key::iKeyRespawn)) {
				Choose(Choice::kRespawn, "Respawn (key)");
				return true;
			}
			if (key == Settings::GetInt(Key::iKeyPayThePrice) && showPay) {
				Choose(Choice::kPayThePrice, "Pay the price (key)");
				return true;
			}
			return false;
		}

		/// @brief Main thread only. Keeps the game (and idle camera mods such as Cinematic Idle Camera, which use the
		/// same vanilla switch) from entering the auto-vanity camera while the player is down.
		bool g_vanityHeld = false;
		bool g_vanityWas = true;

		void HoldIdleCamera()
		{
			auto* camera = RE::PlayerCamera::GetSingleton();
			if (!camera) {
				return;
			}
			auto& data = camera->GetRuntimeData2();
			if (!g_vanityHeld) {
				g_vanityHeld = true;
				g_vanityWas = data.allowAutoVanityMode;
				Log::Debug(std::string("Idle camera held off while down (auto-vanity was ") + (g_vanityWas ? "allowed" : "off") + ")");
			}
			data.idleTimer = 0.0f;
			data.allowAutoVanityMode = false;
		}

		void ReleaseIdleCamera()
		{
			auto* camera = RE::PlayerCamera::GetSingleton();
			if (!camera || !g_vanityHeld) {
				return;
			}
			g_vanityHeld = false;
			camera->GetRuntimeData2().idleTimer = 0.0f;
			camera->GetRuntimeData2().allowAutoVanityMode = g_vanityWas;
		}
	}

	void DownedMenu::Register()
	{
		if (!SKSEMenuFramework::IsInstalled()) {
			if (PrismaView::Init(OnPrismaChoice)) {
				return;
			}
			Log::Error("Neither Prisma UI nor SKSE Menu Framework found: the downed menu cannot be shown");
			return;
		}
		PrismaView::Init(OnPrismaChoice);
		if (auto* input = RE::BSInputDeviceManager::GetSingleton()) {
			input->AddEventSink(LookKeySink::GetSingleton());
		}
		g_window = SKSEMenuFramework::AddWindow(Render, false);
		SKSEMenuFramework::AddInputEvent(OnInput);
		Log::Info("Downed menu registered");
	}

	void DownedMenu::Show(DownedOffer a_offer)
	{
		{
			std::lock_guard lock(g_lock);
			if (g_visible) {
				if (!(g_offer == a_offer)) {
					g_offer = std::move(a_offer);
					if (PrismaView::Available()) {
						PrismaView::Update(ScreenJson());
					}
					Log::Info("Downed menu refreshed by the script");
				}
				return;
			}
			g_offer = std::move(a_offer);
			g_timerEnabled = Settings::GetBool(Key::bTimerEnabled);
			const auto seconds = std::max(1.0f, Settings::GetFloat(Key::fTimerSeconds));
			g_deadline = Clock::now() + std::chrono::milliseconds(static_cast<long long>(seconds * 1000.0f));
			g_choice = Choice::kNone;
			g_visible = true;
			g_looking = false;
			g_rescueText.clear();
			if (PrismaView::Available()) {
				PrismaView::Show(ScreenJson());
			}
		}
		if (g_window && !PrismaView::Available()) {
			g_window->IsOpen = true;
		}
		Hud::Refresh();
		Log::Info("Downed menu shown (respawn: " + g_offer.respawnLabel + ", Forgotten Deaths: " +
				  std::to_string(g_offer.forgottenDeaths) + (g_offer.canUseForgottenDeath ? "" : ", can't use one") + ")");
	}

	void DownedMenu::Hide()
	{
		{
			std::lock_guard lock(g_lock);
			g_visible = false;
			g_looking = false;
		}
		PrismaView::Hide();
		SKSE::GetTaskInterface()->AddTask([] {
			StopLookCamera();
			ReleaseIdleCamera();
		});
		if (g_window) {
			g_window->IsOpen = false;
		}
		Hud::Refresh();
		Log::Debug("Downed menu hidden");
	}

	void DownedMenu::EndBleedoutCamera()
	{
		auto* camera = RE::PlayerCamera::GetSingleton();
		if (!camera) {
			return;
		}
		const bool playing = StopBleedoutSound();
		if (Settings::GetBool(Key::bClearSoundsOnGetUp)) {
			SKSE::GetTaskInterface()->AddTask([] {
				if (auto* audio = RE::BSAudioManager::GetSingleton()) {
					audio->StopAllSounds();
					Log::Info("Got up: stopped all playing sounds (bClearSoundsOnGetUp)");
				}
			});
		}
		const int  state = CurrentCameraStateIndex();
		auto*      player = RE::PlayerCharacter::GetSingleton();
		const bool stuck = state == RE::CameraStates::kBleedout && player && !player->AsActorState()->IsBleedingOut();
		if (stuck) {
			camera->SetState(camera->GetRuntimeData().cameraStates[RE::CameraStates::kThirdPerson].get());
		}
		Log::Info("Got up: camera state " + std::to_string(state) + (stuck ? " (left the bleedout camera)" : "") +
				  ", bleedout sound " + (playing ? "was playing, stopped" : "not playing"));
	}

	Choice DownedMenu::Poll()
	{
		if (IsVisible()) {
			SKSE::GetTaskInterface()->AddTask([] { HoldIdleCamera(); });
		}
		bool expired = false;
		{
			std::lock_guard lock(g_lock);
			expired = g_visible && g_timerEnabled && Clock::now() >= g_deadline;
		}
		if (expired) {
			Choose(Choice::kTimerExpired, "timer ran out");
		}
		return g_choice.load();
	}

	void DownedMenu::SetRescue(const std::string& a_name, float a_progress)
	{
		std::string json;
		{
			std::lock_guard lock(g_lock);
			if (!g_visible) {
				return;
			}
			g_rescueText = a_progress < 0.0f ? std::string() : a_name + " is getting you up...";
			g_rescueProgress = std::clamp(a_progress, 0.0f, 1.0f);
			json = "{\"text\":\"" + Json::Escape(g_rescueText) + "\",\"progress\":" + std::to_string(g_rescueProgress) + "}";
		}
		if (PrismaView::Available()) {
			PrismaView::Rescue(json);
		}
	}

	bool DownedMenu::IsVisible()
	{
		std::lock_guard lock(g_lock);
		return g_visible;
	}
}
