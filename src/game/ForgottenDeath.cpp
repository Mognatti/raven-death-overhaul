#include "game/ForgottenDeath.h"
#include "common/Log.h"
#include "game/Crafting.h"

namespace Raven
{
	void ForgottenDeath::SetUpRecipes()
	{
		s_stations.clear();
		s_stations.emplace_back("cooking pot");
		constexpr auto kCampfirePatch = "Raven - Campfire.esp"sv;
		auto*          data = RE::TESDataHandler::GetSingleton();
		if (data && (data->LookupLoadedLightModByName(kCampfirePatch) || data->LookupLoadedModByName(kCampfirePatch))) {
			s_stations.emplace_back("Campfire Create Item menu");
		}
		Log::Info("Forgotten Death: recipe at the " + s_stations.back());
	}

	int ForgottenDeath::Carried() { return Crafting::Carried(Crafting::kForgottenDeath); }

	const std::vector<std::string>& ForgottenDeath::Stations() { return s_stations; }
}
