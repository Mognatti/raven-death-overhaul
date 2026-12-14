#include "Backpack.h"
#include "Log.h"

namespace Raven
{
	bool Backpack::Keep(const RE::InventoryEntryData& a_entry)
	{
		return a_entry.IsWorn() || a_entry.IsQuestObject();
	}

	int Backpack::Fill(RE::TESObjectREFR* a_backpack, float a_goldPercent)
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player || !a_backpack) {
			return 0;
		}
		auto* gold = RE::TESForm::LookupByID<RE::TESBoundObject>(0xF);
		struct Move
		{
			RE::TESBoundObject* object;
			std::int32_t        count;
		};
		std::vector<Move> moves;
		for (const auto& [object, data] : player->GetInventory()) {
			const auto& [count, entry] = data;
			if (!object || count <= 0 || !entry || object == gold || !object->GetPlayable()) {
				continue;
			}
			if (Keep(*entry)) {
				continue;
			}
			moves.push_back({ object, count });
		}
		int moved = 0;
		for (const auto& move : moves) {
			player->RemoveItem(move.object, move.count, RE::ITEM_REMOVE_REASON::kStoreInContainer, nullptr, a_backpack);
			++moved;
		}
		if (gold) {
			const auto counts = player->GetInventoryCounts([gold](RE::TESBoundObject& a_item) { return &a_item == gold; });
			const auto it = counts.find(gold);
			const int  carried = it != counts.end() ? it->second : 0;
			const int  share = static_cast<int>(static_cast<float>(carried) * std::clamp(a_goldPercent, 0.0f, 100.0f) / 100.0f);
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
}
