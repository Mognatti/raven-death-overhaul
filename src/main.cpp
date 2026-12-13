#include "ConfigMenu.h"
#include "DownedMenu.h"
#include "Log.h"
#include "Papyrus.h"
#include "Settings.h"
#include "Toll.h"

namespace
{
	void OnMessage(SKSE::MessagingInterface::Message* a_msg)
	{
		if (a_msg->type == SKSE::MessagingInterface::kDataLoaded) {
			Raven::ConfigMenu::Register();
			Raven::DownedMenu::Register();
			Raven::Log::Info("Data loaded");
		} else if (a_msg->type == SKSE::MessagingInterface::kPostLoadGame || a_msg->type == SKSE::MessagingInterface::kNewGame) {
			Raven::Toll::SyncLimit();
		}
	}
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	SKSE::Init(a_skse, { .log = false });
	Raven::Settings::Load();
	Raven::Log::Init();
	Raven::Log::Info("Raven - A Death Overhaul " + SKSE::GetPluginVersion().string() + " loading");

	SKSE::GetPapyrusInterface()->Register(Raven::Papyrus::Register);
	SKSE::GetMessagingInterface()->RegisterListener(OnMessage);
	return true;
}
