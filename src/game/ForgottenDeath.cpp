#include "game/ForgottenDeath.h"
#include "common/Log.h"

namespace Raven
{
	namespace
	{
		constexpr auto kPlugin = "Raven.esp"sv;
		constexpr RE::FormID kItem = 0x807;
		constexpr RE::FormID kRecipeCookpot = 0x808;
		constexpr auto kCampfirePatch = "Raven - Campfire.esp"sv;

		std::vector<std::string> g_stations;

		RE::TESBoundObject* Item()
		{
			auto* data = RE::TESDataHandler::GetSingleton();
			return data ? data->LookupForm<RE::AlchemyItem>(kItem, kPlugin) : nullptr;
		}

		int Count(RE::TESBoundObject* a_object)
		{
			auto* player = RE::PlayerCharacter::GetSingleton();
			if (!player || !a_object) {
				return 0;
			}
			const auto counts = player->GetInventoryCounts([a_object](RE::TESBoundObject& a_item) { return &a_item == a_object; });
			const auto it = counts.find(a_object);
			return it != counts.end() ? it->second : 0;
		}
	}

	void ForgottenDeath::SetUpRecipes()
	{
		g_stations.clear();
		g_stations.emplace_back("cooking pot");
		auto* data = RE::TESDataHandler::GetSingleton();
		if (data && (data->LookupLoadedLightModByName(kCampfirePatch) || data->LookupLoadedModByName(kCampfirePatch))) {
			g_stations.emplace_back("Campfire Create Item menu");
		}
		Log::Info("Forgotten Death: recipe at the " + g_stations.back());
	}

	int ForgottenDeath::Carried() { return Count(Item()); }

	std::vector<ForgottenDeath::Ingredient> ForgottenDeath::Recipe()
	{
		std::vector<Ingredient> out;
		auto* data = RE::TESDataHandler::GetSingleton();
		auto* recipe = data ? data->LookupForm<RE::BGSConstructibleObject>(kRecipeCookpot, kPlugin) : nullptr;
		if (!recipe) {
			return out;
		}
		recipe->requiredItems.ForEachContainerObject([&](RE::ContainerObject& a_entry) {
			auto* object = a_entry.obj;
			const char* name = object ? object->GetName() : "";
			out.push_back({ name && *name ? name : "(unknown)", a_entry.count, Count(object) });
			return RE::BSContainer::ForEachResult::kContinue;
		});
		return out;
	}

	const std::vector<std::string>& ForgottenDeath::Stations() { return g_stations; }
}
