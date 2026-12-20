#include "game/Loot.h"

#include <algorithm>
#include <array>

#include "common/Log.h"
#include "common/Settings.h"

namespace Raven
{
	namespace
	{
		constexpr auto kPlugin = "Raven.esp"sv;
		constexpr auto kSkyrim = "Skyrim.esm"sv;

		/// @brief Death items that every draugr and every necromancer or conjurer carries; both use "Use All", so
		/// the Raven list rolls on its own and takes nothing away from them.
		constexpr std::array kCorpseLists{
			std::pair{ RE::FormID{ 0x3AD7F }, "DeathItemDraugr" },
			std::pair{ RE::FormID{ 0x8601A }, "DeathItemWarlock" },
		};

		/// @brief The boss chests' loot list. It picks one item, so the Raven list goes into the chests holding it.
		constexpr RE::FormID kDraugrBossLoot = 0xB4209;

		/// @brief Merchant chests of apothecaries, the Dark Brotherhood, a necromancer and the Khajiit caravans.
		constexpr std::array kVendorChests{
			std::pair{ RE::FormID{ 0xABD9E }, "Babette (Dark Brotherhood Sanctuary)" },
			std::pair{ RE::FormID{ 0x6A876 }, "Grave Concoctions (Falkreath)" },
			std::pair{ RE::FormID{ 0x9E0D7 }, "The Hag's Cure (Markarth)" },
			std::pair{ RE::FormID{ 0x9DA56 }, "Falion (Morthal)" },
			std::pair{ RE::FormID{ 0xB3FE0 }, "Narzulbur wise woman" },
			std::pair{ RE::FormID{ 0x9E469 }, "Mor Khazgur wise woman" },
			std::pair{ RE::FormID{ 0x9E129 }, "Dushnikh Yal wise woman" },
			std::pair{ RE::FormID{ 0xACB6C }, "Atub (Largashbur)" },
			std::pair{ RE::FormID{ 0x7434B }, "Khajiit caravan A" },
			std::pair{ RE::FormID{ 0x7434D }, "Khajiit caravan B" },
			std::pair{ RE::FormID{ 0x7434E }, "Khajiit caravan C" },
		};
	}

	RE::TESLevItem* Loot::OwnList(RE::FormID a_localID)
	{
		auto* data = RE::TESDataHandler::GetSingleton();
		return data ? data->LookupForm<RE::TESLevItem>(a_localID, kPlugin) : nullptr;
	}

	bool Loot::AddToList(RE::TESLevItem* a_target, RE::TESLevItem* a_list)
	{
		if (!a_target || !a_list) {
			return false;
		}
		auto& entries = a_target->entries;
		const auto count = entries.size();
		if (std::ranges::any_of(entries, [a_list](const RE::LEVELED_OBJECT& a_entry) { return a_entry.form == a_list; })) {
			return false;
		}
		if (count >= 255) {
			Log::Error(std::string("Loot: ") + a_target->GetFormEditorID() + " is full, Forgotten Death not added");
			return false;
		}
		entries.resize(count + 1);
		entries[count] = RE::LEVELED_OBJECT{ a_list, 1, 1, 0, nullptr };
		std::stable_sort(entries.begin(), entries.end(),
			[](const RE::LEVELED_OBJECT& a_left, const RE::LEVELED_OBJECT& a_right) { return a_left.level < a_right.level; });
		a_target->numEntries = static_cast<std::uint8_t>(entries.size());
		return true;
	}

	bool Loot::Holds(RE::TESContainer& a_container, RE::TESForm* a_object)
	{
		bool found = false;
		a_container.ForEachContainerObject([&](RE::ContainerObject& a_entry) {
			found = a_entry.obj == a_object;
			return found ? RE::BSContainer::ForEachResult::kStop : RE::BSContainer::ForEachResult::kContinue;
		});
		return found;
	}

	bool Loot::AddToContainer(RE::TESObjectCONT* a_container, RE::TESLevItem* a_list)
	{
		if (!a_container || !a_list || Holds(*a_container, a_list)) {
			return false;
		}
		return a_container->AddObjectToContainer(a_list, 1, nullptr);
	}

	void Loot::Distribute()
	{
		auto* data = RE::TESDataHandler::GetSingleton();
		auto* corpse = OwnList(kCorpseList);
		auto* bossChest = OwnList(kBossChestList);
		auto* vendor = OwnList(kVendorList);
		if (!data || !corpse || !bossChest || !vendor) {
			Log::Error("Loot: Raven.esp leveled lists not found, no Forgotten Death in loot or shops");
			return;
		}

		for (const auto& [id, name] : kCorpseLists) {
			auto* list = data->LookupForm<RE::TESLevItem>(id, kSkyrim);
			if (AddToList(list, corpse)) {
				Log::Info(std::string("Loot: added to ") + name);
			}
		}

		auto* bossLoot = data->LookupForm<RE::TESLevItem>(kDraugrBossLoot, kSkyrim);
		int chests = 0;
		if (bossLoot) {
			for (auto* container : data->GetFormArray<RE::TESObjectCONT>()) {
				if (container && Holds(*container, bossLoot) && AddToContainer(container, bossChest)) {
					++chests;
				}
			}
		}
		Log::Info("Loot: added to " + std::to_string(chests) + " draugr boss chest(s)");

		for (const auto& [id, name] : kVendorChests) {
			auto* chest = data->LookupForm<RE::TESObjectCONT>(id, kSkyrim);
			if (AddToContainer(chest, vendor)) {
				Log::Info(std::string("Loot: sold by ") + name);
			} else if (!chest) {
				Log::Info(std::string("Loot: merchant chest not found: ") + name);
			}
		}

		ApplyChances();
	}

	void Loot::SetChance(RE::FormID a_localID, const char* a_key)
	{
		if (auto* list = OwnList(a_localID)) {
			const int chance = std::clamp(Settings::GetInt(a_key), 0, 100);
			list->chanceNone = static_cast<std::int8_t>(100 - chance);
		}
	}

	void Loot::ApplyChances()
	{
		SetChance(kCorpseList, Key::iLootCorpseChance);
		SetChance(kBossChestList, Key::iLootBossChestChance);
		SetChance(kVendorList, Key::iLootVendorChance);
	}
}
