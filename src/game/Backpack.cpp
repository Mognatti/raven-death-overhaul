#include "game/Backpack.h"
#include "common/Log.h"
#include "common/Settings.h"
#include "core/Rules.h"
#include "game/Patches.h"

namespace Raven
{
	const char* Backpack::CategorySetting(const RE::TESBoundObject& a_object)
	{
		switch (a_object.GetFormType()) {
		case RE::FormType::Weapon:
			return Key::bBackpackWeapons;
		case RE::FormType::Armor:
			return Key::bBackpackArmor;
		case RE::FormType::Ammo:
			return Key::bBackpackAmmo;
		case RE::FormType::AlchemyItem:
			return Key::bBackpackPotions;
		case RE::FormType::Ingredient:
			return Key::bBackpackIngredients;
		case RE::FormType::Book:
		case RE::FormType::Scroll:
			return Key::bBackpackBooks;
		case RE::FormType::SoulGem:
			return Key::bBackpackSoulGems;
		case RE::FormType::KeyMaster:
			return Key::bBackpackKeys;
		default:
			return Key::bBackpackMisc;
		}
	}

	bool Backpack::IsRing(const RE::TESBoundObject& a_object)
	{
		const auto* armor = a_object.As<RE::TESObjectARMO>();
		if (!armor) {
			return false;
		}
		return armor->HasPartOf(RE::BGSBipedObjectForm::BipedObjectSlot::kRing) || armor->HasKeywordString("ClothingRing");
	}

	bool Backpack::Keep(const RE::TESBoundObject& a_object, const RE::InventoryEntryData& a_entry, bool a_takeWorn)
	{
		if (a_entry.IsQuestObject()) {
			return true;
		}
		const bool worn = a_entry.IsWorn() || (Patches::Has(Patches::kMyPrecious) && IsRing(a_object));
		if (worn && !a_takeWorn) {
			return true;
		}
		if (Settings::GetBool(Key::bBackpackKeepFavorites) && a_entry.IsFavorited()) {
			return true;
		}
		return !Settings::GetBool(CategorySetting(a_object));
	}

	float Backpack::Roll()
	{
		static std::mt19937                   engine{ std::random_device{}() };
		std::uniform_real_distribution<float> roll(0.0f, 1.0f);
		return roll(engine);
	}

	int Backpack::Fill(RE::TESObjectREFR* a_backpack)
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player || !a_backpack) {
			return 0;
		}
		const float itemPercent = Settings::GetFloat(Key::fBackpackItemPercent);
		const float goldPercent = Settings::GetFloat(Key::fBackpackGoldPercent);
		const bool  takeWorn = Settings::GetBool(Key::bBackpackEquipped);
		auto* gold = RE::TESForm::LookupByID<RE::TESBoundObject>(0xF);
		struct Move
		{
			RE::TESBoundObject* object;
			std::int32_t        count;
		};
		std::vector<Move> moves;
		for (const auto& [object, data] : player->GetInventory()) {
			const auto& [count, entry] = data;
			// Nameless items are hidden ones the player never sees (the Unarmed weapon, script tokens): they stay.
			const char* name = object ? object->GetName() : nullptr;
			if (!object || count <= 0 || !entry || object == gold || !object->GetPlayable() || !name || !*name) {
				continue;
			}
			if (Keep(*object, *entry, takeWorn)) {
				continue;
			}
			if (const int drop = Rules::ItemsToDrop(count, itemPercent, Roll()); drop > 0) {
				moves.push_back({ object, drop });
			}
		}
		int moved = 0;
		for (const auto& move : moves) {
			player->RemoveItem(move.object, move.count, RE::ITEM_REMOVE_REASON::kStoreInContainer, nullptr, a_backpack);
			++moved;
		}
		Log::Info(std::format("Backpack: {} kinds of items left behind ({:.0f}% of each, worn items {})", moved, itemPercent, takeWorn ? "included" : "kept"));
		if (gold) {
			const auto counts = player->GetInventoryCounts([gold](RE::TESBoundObject& a_item) { return &a_item == gold; });
			const auto it = counts.find(gold);
			const int  carried = it != counts.end() ? it->second : 0;
			const int  share = static_cast<int>(static_cast<float>(carried) * std::clamp(goldPercent, 0.0f, 100.0f) / 100.0f);
			if (share > 0) {
				player->RemoveItem(gold, share, RE::ITEM_REMOVE_REASON::kStoreInContainer, nullptr, a_backpack);
				++moved;
			}
			Log::Info("Backpack: " + std::to_string(share) + " of " + std::to_string(carried) + " gold left behind");
		}
		return moved;
	}

	int Backpack::CountItems(RE::TESObjectREFR* a_container)
	{
		if (!a_container) {
			return 0;
		}
		int total = 0;
		for (const auto& [object, data] : a_container->GetInventory()) {
			total += std::max(0, data.first);
		}
		return total;
	}

	void Backpack::SetCurrent(RE::TESObjectREFR* a_backpack)
	{
		std::lock_guard lock(s_lock);
		s_current = a_backpack ? a_backpack->CreateRefHandle() : RE::ObjectRefHandle{};
		s_contents.clear();
		s_refreshed = {};
	}

	bool Backpack::HasCurrent()
	{
		std::lock_guard lock(s_lock);
		return static_cast<bool>(s_current);
	}

	void Backpack::Refresh()
	{
		RE::ObjectRefHandle handle;
		{
			std::lock_guard lock(s_lock);
			handle = s_current;
		}
		std::vector<Item> items;
		if (const auto ref = handle.get()) {
			for (const auto& [object, data] : ref->GetInventory()) {
				if (object && data.first > 0) {
					const char* name = object->GetName();
					const auto* file = object->GetFile(0);
					items.push_back({ name && *name ? name : std::format("Unnamed item ({})", file ? file->GetFilename() : std::string_view("created in game")),
						data.first });
				}
			}
			std::ranges::sort(items, {}, &Item::name);
		}
		std::lock_guard lock(s_lock);
		s_contents = std::move(items);
		s_refreshed = std::chrono::steady_clock::now();
		s_refreshing = false;
	}

	std::vector<Backpack::Item> Backpack::Contents()
	{
		const auto now = std::chrono::steady_clock::now();
		std::lock_guard lock(s_lock);
		if (now - s_refreshed > std::chrono::seconds(1) && !s_refreshing.exchange(true)) {
			if (auto* tasks = SKSE::GetTaskInterface()) {
				tasks->AddTask([] { Refresh(); });
			} else {
				s_refreshing = false;
			}
		}
		return s_contents;
	}
}
