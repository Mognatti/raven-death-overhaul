#include "Notify.h"
#include "Json.h"
#include "Log.h"
#include "PrismaView.h"
#include "Settings.h"

namespace Raven::Notify
{
	void Send(const std::string& a_title, const std::string& a_text)
	{
		Log::Info("Notification: " + a_title + (a_text.empty() ? "" : " - " + a_text));
		if (!Settings::GetBool("bNotifications")) {
			return;
		}
		if (PrismaView::Available()) {
			const auto seconds = std::clamp(Settings::GetFloat("fNotificationSeconds"), 1.0f, 30.0f);
			PrismaView::Notify("{\"title\":\"" + Json::Escape(a_title) + "\",\"text\":\"" + Json::Escape(a_text) +
							   "\",\"seconds\":" + std::to_string(seconds) + "}");
			return;
		}
		const std::string line = a_text.empty() ? a_title : (a_title.empty() ? a_text : a_title + ": " + a_text);
		RE::SendHUDMessage::ShowHUDMessage(line.c_str(), nullptr, false);
	}
}
