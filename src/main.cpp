#include "Checkpoint.h"
#include "ConfigMenu.h"
#include "DownedMenu.h"
#include "EarlyFall.h"
#include "ForgottenDeath.h"
#include "Log.h"
#include "Notify.h"
#include "Patches.h"
#include "Loot.h"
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
			Raven::ForgottenDeath::SetUpRecipes();
			Raven::Loot::Distribute();
			Raven::Patches::Detect();
			Raven::EarlyFall::Register();
			Raven::Notify::Register();
			Raven::Checkpoint::Register();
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
	Raven::Log::Info("Raven - A Death Overhaul " RAVEN_VERSION_STRING " loading");
	const auto settingsFile = Raven::Settings::LoadedFrom();
	Raven::Log::Info(settingsFile.empty() ? "Settings: no Raven.ini yet, using the defaults" : "Settings read from " + settingsFile);

	SKSE::GetPapyrusInterface()->Register(Raven::Papyrus::Register);
	SKSE::GetMessagingInterface()->RegisterListener(OnMessage);
	return true;
}
