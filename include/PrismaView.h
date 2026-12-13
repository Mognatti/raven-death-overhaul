#pragma once

// The downed screen drawn by Prisma UI (HTML/CSS view in Data/PrismaUI/views/Raven).
// Kept apart from the rest of the plugin because it pulls in <Windows.h>.
namespace Raven::PrismaView
{
	using ChooseCallback = void (*)(const char* a_choice);

	// Asks Prisma UI for its API and creates the hidden view. False when Prisma UI is not installed.
	bool Init(ChooseCallback a_onChoose);
	bool Available();
	void Show(const std::string& a_json);
	void Hide();

	// Lets go of the cursor so the camera can be moved (true), or takes it back (false).
	void SetLooking(bool a_looking);

	// Shows a toast on the notification view (Raven/notify.html). Argument: JSON string.
	void Notify(const std::string& a_json);

	// Windows virtual-key code for a DirectInput scan code, 0 when there is none.
	int ToVirtualKey(int a_dik);
}
