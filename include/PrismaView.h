#pragma once

/// @brief Downed screen and toasts drawn by Prisma UI (views in Data/PrismaUI/views/Raven).
/// Kept apart from the rest of the plugin because it pulls in <Windows.h>.
namespace Raven::PrismaView
{
	using ChooseCallback = void (*)(const char* a_choice);

	/// @return False when Prisma UI is not installed.
	bool Init(ChooseCallback a_onChoose);
	bool Available();
	void Show(const std::string& a_json);
	/// @brief Replaces the options of the open screen without restarting its timer or animations.
	void Update(const std::string& a_json);
	void Hide();

	/// @brief Releases the cursor so the camera can move (true), or takes it back (false).
	void SetLooking(bool a_looking);

	/// @param a_json {title, text, seconds}.
	void Notify(const std::string& a_json);

	/// @return Windows virtual-key code for a DirectInput scan code, 0 when there is none.
	int ToVirtualKey(int a_dik);
}
