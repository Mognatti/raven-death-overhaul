#include "ui/PrismaView.h"
#include "common/Log.h"

#include "vendor/PrismaUI_API.h"

namespace Raven
{
	namespace
	{
		PRISMA_UI_API::IVPrismaUI1* g_api = nullptr;
		::PrismaView                g_view = 0;
		::PrismaView                g_notifyView = 0;
		::PrismaView                g_hudView = 0;
		void (*g_onHudReady)() = nullptr;
		PrismaView::ChooseCallback  g_onChoose = nullptr;

		void OnDomReady(::PrismaView a_view)
		{
			Log::Debug("Downed screen page loaded");
			g_api->Hide(a_view);
		}

		void OnHudReady(::PrismaView)
		{
			Log::Debug("HUD page loaded");
			if (g_onHudReady) {
				g_onHudReady();
			}
		}

		void OnChoose(const char* a_argument)
		{
			if (g_onChoose && a_argument) {
				g_onChoose(a_argument);
			}
		}
	}

	bool PrismaView::Init(ChooseCallback a_onChoose)
	{
		g_onChoose = a_onChoose;
		g_api = static_cast<PRISMA_UI_API::IVPrismaUI1*>(PRISMA_UI_API::RequestPluginAPI(PRISMA_UI_API::InterfaceVersion::V1));
		if (!g_api) {
			Log::Info("Prisma UI not found: using the simple downed window");
			return false;
		}
		g_view = g_api->CreateView("Raven/downed.html", OnDomReady);
		if (!g_api->IsValid(g_view)) {
			Log::Error("Prisma UI could not create the downed screen view");
			g_api = nullptr;
			return false;
		}
		g_api->Hide(g_view);
		g_api->RegisterJSListener(g_view, "ravenChoose", OnChoose);

		g_notifyView = g_api->CreateView("Raven/notify.html");
		if (!g_api->IsValid(g_notifyView)) {
			Log::Error("Prisma UI could not create the notification view");
			g_notifyView = 0;
		}
		g_hudView = g_api->CreateView("Raven/hud.html", OnHudReady);
		if (!g_api->IsValid(g_hudView)) {
			Log::Error("Prisma UI could not create the HUD view");
			g_hudView = 0;
		}
		Log::Info("Downed screen uses Prisma UI");
		return true;
	}

	bool PrismaView::Available()
	{
		return g_api != nullptr;
	}

	void PrismaView::Show(const std::string& a_json)
	{
		if (!g_api) {
			return;
		}
		g_api->Show(g_view);
		g_api->InteropCall(g_view, "ravenShow", a_json.c_str());
		g_api->Focus(g_view, false);
	}

	void PrismaView::Update(const std::string& a_json)
	{
		if (!g_api) {
			return;
		}
		g_api->InteropCall(g_view, "ravenUpdate", a_json.c_str());
	}

	void PrismaView::Rescue(const std::string& a_json)
	{
		if (!g_api) {
			return;
		}
		g_api->InteropCall(g_view, "ravenRescue", a_json.c_str());
	}

	void PrismaView::Hide()
	{
		if (!g_api) {
			return;
		}
		g_api->InteropCall(g_view, "ravenHide", "");
		g_api->Unfocus(g_view);
		g_api->Hide(g_view);
	}

	void PrismaView::SetLooking(bool a_looking)
	{
		if (!g_api) {
			return;
		}
		g_api->InteropCall(g_view, "ravenLook", a_looking ? "1" : "0");
		if (a_looking) {
			g_api->Unfocus(g_view);
		} else {
			g_api->Focus(g_view, false);
		}
	}

	void PrismaView::Notify(const std::string& a_json)
	{
		if (!g_api || !g_notifyView) {
			return;
		}
		g_api->InteropCall(g_notifyView, "ravenNotify", a_json.c_str());
	}

	void PrismaView::ShowNotifications(bool a_visible)
	{
		static bool shown = true;
		if (!g_api || !g_notifyView || shown == a_visible) {
			return;
		}
		shown = a_visible;
		if (a_visible) {
			g_api->Show(g_notifyView);
		} else {
			g_api->Hide(g_notifyView);
		}
	}

	void PrismaView::SetHudReady(void (*a_onReady)())
	{
		g_onHudReady = a_onReady;
	}

	void PrismaView::Hud(const std::string& a_json, bool a_visible)
	{
		if (!g_api || !g_hudView) {
			return;
		}
		if (!a_visible) {
			g_api->Hide(g_hudView);
		}
		g_api->InteropCall(g_hudView, "ravenHud", a_json.c_str());
		if (a_visible) {
			g_api->Show(g_hudView);
		}
	}

	int PrismaView::ToVirtualKey(int a_dik)
	{
		if (a_dik <= 0 || a_dik > 0xFF) {
			return 0;
		}
		UINT scan = static_cast<UINT>(a_dik & 0x7F);
		if (a_dik & 0x80) {
			scan |= 0xE000;
		}
		return static_cast<int>(::MapVirtualKeyW(scan, MAPVK_VSC_TO_VK_EX));
	}
}
