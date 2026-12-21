#include "game/Crafting.h"

#include <algorithm>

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
		int total = 0;
		if (auto* changes = player->GetInventoryChanges(); changes && changes->entryList) {
			for (const auto* entry : *changes->entryList) {
				if (entry && entry->object == a_object) {
					total += entry->countDelta;
				}
			}
		}
		if (auto* container = player->GetContainer()) {
			container->ForEachContainerObject([&](RE::ContainerObject& a_entry) {
				if (a_entry.obj == a_object) {
					total += a_entry.count;
				}
				return RE::BSContainer::ForEachResult::kContinue;
			});
		}
		return std::max(total, 0);
	}

	int Crafting::Carried(RE::FormID a_localID)
	{
		auto* data = RE::TESDataHandler::GetSingleton();
		// LookupForm<T> compares T::FORMTYPE, which an abstract base like TESBoundObject does not have, so it
		// always gave null here and the count was 0. As<T>() checks the real form type.
		auto* form = data ? data->LookupForm(a_localID, kPlugin) : nullptr;
		return Count(form ? form->As<RE::TESBoundObject>() : nullptr);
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
