#pragma once

namespace Raven
{
	/// @brief Downed screen and toasts drawn by Prisma UI (views in Data/PrismaUI/views/Raven).
	/// Kept apart from the rest of the plugin because it pulls in <Windows.h>.
	class PrismaView
	{
	public:
		using ChooseCallback = void (*)(const char* a_choice);

		/// @return False when Prisma UI is not installed.
		static bool Init(ChooseCallback a_onChoose);
		static bool Available();
		static void Show(const std::string& a_json);
		/// @brief Replaces the options of the open screen without restarting its timer or animations.
		static void Update(const std::string& a_json);
		static void Hide();
		/// @param a_json {text, progress}; empty text hides the bar.
		static void Rescue(const std::string& a_json);

		/// @brief Releases the cursor so the camera can move (true), or takes it back (false).
		static void SetLooking(bool a_looking);

		/// @param a_json {title, text, seconds}.
		static void Notify(const std::string& a_json);
		/// @brief Shows or hides the toasts' whole view (hidden under overlays such as the SKSE Menu Framework, which
		/// Prisma UI would draw over). Does nothing when it is already so.
		static void ShowNotifications(bool a_visible);

		/// @brief Called when the HUD page has loaded (and may have missed earlier updates).
		static void SetHudReady(void (*a_onReady)());
		/// @param a_json {visible, right, title, place, x, y, scale, opacity}: see hud.html.
		/// @param a_visible Shows or hides the whole view (a hidden view draws nothing, also during loading screens).
		static void Hud(const std::string& a_json, bool a_visible);

		/// @return Windows virtual-key code for a DirectInput scan code, 0 when there is none.
		static int ToVirtualKey(int a_dik);
	};
}
