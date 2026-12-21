#include "game/Loot.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <format>
#include <string_view>

#include "common/Log.h"
#include "common/Settings.h"

namespace Raven
{
	namespace
	{
		constexpr auto kPlugin = "Raven.esp"sv;
		constexpr auto kSkyrim = "Skyrim.esm"sv;

		/// @brief The death item of necromancers and conjurers. It uses "Use All", so the Raven list rolls on its
		/// own and takes nothing away from it. Draugr death items are found by race instead (CorpseLists).
		constexpr RE::FormID kDeathItemWarlock = 0x8601A;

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

	const std::array<Loot::Item, 2>& Loot::Items()
	{
		static const std::array<Item, 2> items{
			Item{ "Forgotten Death", 0x80D, 0x80E, 0x80F, Key::iLootCorpseChance, Key::iLootBossChestChance,
				Key::iLootVendorChance },
			Item{ "Raven Retreat", 0x834, 0x835, 0x836, Key::iLootRetreatCorpseChance, Key::iLootRetreatBossChestChance,
				Key::iLootRetreatVendorChance },
		};
		return items;
	}

	std::string Loot::Describe(const RE::TESForm* a_form)
	{
		const auto* file = a_form->GetFile(0);
		return std::format("{:08X} ({})", a_form->GetFormID(), file ? file->GetFilename() : "?"sv);
	}

	RE::TESLevItem* Loot::OwnList(RE::FormID a_localID)
	{
		auto* data = RE::TESDataHandler::GetSingleton();
		return data ? data->LookupForm<RE::TESLevItem>(a_localID, kPlugin) : nullptr;
	}

	bool Loot::IsDraugr(const RE::TESNPC& a_npc)
	{
		const auto* race = a_npc.race;
		const char* id = race ? race->GetFormEditorID() : nullptr;
		if (!id) {
			return false;
		}
		std::string lower(id);
		std::ranges::transform(lower, lower.begin(), [](unsigned char a_c) { return static_cast<char>(std::tolower(a_c)); });
		return lower.find("draugr") != std::string::npos;
	}

	std::vector<RE::TESLevItem*> Loot::CorpseLists()
	{
		std::vector<RE::TESLevItem*> lists;
		auto* data = RE::TESDataHandler::GetSingleton();
		if (!data) {
			return lists;
		}
		const auto add = [&lists](RE::TESLevItem* a_list) {
			if (!a_list || std::ranges::find(lists, a_list) != lists.end()) {
				return;
			}
			const auto flags = static_cast<std::uint8_t>(a_list->llFlags);
			if (flags & static_cast<std::uint8_t>(RE::TESLeveledList::Flag::kUseAll)) {
				lists.push_back(a_list);
			} else {
				Log::Info("Loot: death item " + Describe(a_list) + " picks one item, left alone");
			}
		};
		for (auto* npc : data->GetFormArray<RE::TESNPC>()) {
			if (npc && IsDraugr(*npc)) {
				add(npc->deathItem);
			}
		}
		add(data->LookupForm<RE::TESLevItem>(kDeathItemWarlock, kSkyrim));
		return lists;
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
			Log::Error("Loot: " + Describe(a_target) + " is full, Raven list not added");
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
		if (!data) {
			return;
		}
		const auto corpseLists = CorpseLists();
		for (auto* list : corpseLists) {
			Log::Info("Loot: death item " + Describe(list));
		}
		auto* bossLoot = data->LookupForm<RE::TESLevItem>(kDraugrBossLoot, kSkyrim);

		for (const auto& item : Items()) {
			auto* corpse = OwnList(item.corpse);
			auto* bossChest = OwnList(item.bossChest);
			auto* vendor = OwnList(item.vendor);
			if (!corpse || !bossChest || !vendor) {
				Log::Error(std::string("Loot: Raven.esp lists not found, no ") + item.name + " in loot or shops");
				continue;
			}

			int added = 0;
			for (auto* list : corpseLists) {
				added += AddToList(list, corpse) ? 1 : 0;
			}
			Log::Info(std::string("Loot: ") + item.name + " in " + std::to_string(added) + " death item(s)");

			int chests = 0;
			if (bossLoot) {
				for (auto* container : data->GetFormArray<RE::TESObjectCONT>()) {
					if (container && Holds(*container, bossLoot) && AddToContainer(container, bossChest)) {
						++chests;
					}
				}
			}
			Log::Info(std::string("Loot: ") + item.name + " in " + std::to_string(chests) + " draugr boss chest(s)");

			for (const auto& [id, name] : kVendorChests) {
				auto* chest = data->LookupForm<RE::TESObjectCONT>(id, kSkyrim);
				if (AddToContainer(chest, vendor)) {
					Log::Info(std::string("Loot: ") + item.name + " sold by " + name);
				} else if (!chest) {
					Log::Info(std::string("Loot: merchant chest not found: ") + name);
				}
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
		for (const auto& item : Items()) {
			SetChance(item.corpse, item.corpseKey);
			SetChance(item.bossChest, item.bossChestKey);
			SetChance(item.vendor, item.vendorKey);
		}
	}
}
