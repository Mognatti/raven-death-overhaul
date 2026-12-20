#include "game/Crafting.h"
#include "common/Log.h"

namespace Raven
{
	namespace
	{
		constexpr auto kPlugin = "Raven.esp"sv;
	}

	void Crafting::FindStations()
	{
		s_stations = { "cooking pot" };
		constexpr auto kCampfirePatch = "Raven - Campfire.esp"sv;
		auto*          data = RE::TESDataHandler::GetSingleton();
		if (data && (data->LookupLoadedLightModByName(kCampfirePatch) || data->LookupLoadedModByName(kCampfirePatch))) {
			s_stations.emplace_back("Campfire Create Item menu");
		}
		Log::Info("Recipes at the " + s_stations.back());
	}

	int Crafting::Count(const RE::TESBoundObject* a_object)
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player || !a_object) {
			return 0;
		}
		const auto counts = player->GetInventoryCounts([a_object](RE::TESBoundObject& a_item) { return &a_item == a_object; });
		const auto it = counts.find(const_cast<RE::TESBoundObject*>(a_object));
		return it != counts.end() ? it->second : 0;
	}

	int Crafting::Carried(RE::FormID a_localID)
	{
		auto* data = RE::TESDataHandler::GetSingleton();
		return Count(data ? data->LookupForm<RE::TESBoundObject>(a_localID, kPlugin) : nullptr);
	}

	std::vector<Crafting::Ingredient> Crafting::Recipe(RE::FormID a_localID)
	{
		std::vector<Ingredient> out;
		auto* data = RE::TESDataHandler::GetSingleton();
		auto* recipe = data ? data->LookupForm<RE::BGSConstructibleObject>(a_localID, kPlugin) : nullptr;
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
}
