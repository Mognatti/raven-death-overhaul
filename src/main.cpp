#include "app/Fall.h"
#include "common/Log.h"
#include "common/Settings.h"
#include "game/Checkpoint.h"
#include "game/Crafting.h"
#include "game/Followers.h"
#include "game/Hands.h"
#include "game/Loot.h"
#include "game/Patches.h"
#include "game/Toll.h"
#include "papyrus/Papyrus.h"
#include "ui/ConfigMenu.h"
#include "ui/DownedMenu.h"
#include "ui/Hud.h"
#include "game/LevelUp.h"
#include "ui/Notify.h"

namespace
{
	void OnMessage(SKSE::MessagingInterface::Message* a_msg)
	{
		if (a_msg->type == SKSE::MessagingInterface::kDataLoaded) {
			Raven::ConfigMenu::Register();
			Raven::DownedMenu::Register();
			Raven::Hud::Register();
			Raven::Crafting::FindStations();
			Raven::Loot::Distribute();
			Raven::Patches::Detect();
			Raven::Fall::Register();
			Raven::Notify::Register();
			Raven::Checkpoint::Register();
			Raven::Followers::Register();
			Raven::Hands::Register();
			Raven::LevelUp::Register();
			Raven::Log::Info("Data loaded");
		} else if (a_msg->type == SKSE::MessagingInterface::kPostLoadGame || a_msg->type == SKSE::MessagingInterface::kNewGame) {
			Raven::Toll::SyncLimit();
			Raven::Hands::Note();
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
