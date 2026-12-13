#include "ForgottenDeath.h"
#include "Log.h"

namespace Raven::ForgottenDeath
{
	namespace
	{
		constexpr auto kPlugin = "Raven.esp"sv;
		constexpr RE::FormID kItem = 0x807;
		constexpr RE::FormID kRecipeCookpot = 0x808;
		constexpr RE::FormID kRecipeCampfire = 0x809;

		std::vector<std::string> g_stations;

		RE::BGSKeyword* FindKeyword(std::string_view a_editorID)
		{
			auto* data = RE::TESDataHandler::GetSingleton();
			if (!data) {
				return nullptr;
			}
			for (auto* keyword : data->GetFormArray<RE::BGSKeyword>()) {
				if (keyword && a_editorID == keyword->GetFormEditorID()) {
					return keyword;
				}
			}
			return nullptr;
		}

		void Attach(RE::FormID a_recipe, std::string_view a_keyword, std::string a_station)
		{
			auto* data = RE::TESDataHandler::GetSingleton();
			auto* recipe = data ? data->LookupForm<RE::BGSConstructibleObject>(a_recipe, kPlugin) : nullptr;
			auto* keyword = FindKeyword(a_keyword);
			if (!recipe) {
				Log::Error("Forgotten Death recipe " + std::to_string(a_recipe) + " not found in Raven.esp");
				return;
			}
			if (!keyword) {
				Log::Info("Forgotten Death: no " + std::string(a_keyword) + " keyword, so no recipe at the " + a_station);
				return;
			}
			recipe->benchKeyword = keyword;
			g_stations.push_back(std::move(a_station));
			Log::Info("Forgotten Death: recipe added to the " + g_stations.back());
		}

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

	void SetUpRecipes()
	{
		g_stations.clear();
		Attach(kRecipeCookpot, "CraftingCookpot", "cooking pot");
		Attach(kRecipeCampfire, "_Camp_CraftingSurvival", "Campfire survival crafting");
	}

	int Carried() { return Count(Item()); }

	std::vector<Ingredient> Recipe()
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

	const std::vector<std::string>& Stations() { return g_stations; }
}
