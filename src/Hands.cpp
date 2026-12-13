#include "Hands.h"
#include "Log.h"

namespace Raven::Hands
{
	void Refresh()
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		auto* equip = RE::ActorEquipManager::GetSingleton();
		auto* defaults = RE::BGSDefaultObjectManager::GetSingleton();
		if (!player || !equip || !defaults) {
			return;
		}
		const std::array<std::pair<bool, RE::DefaultObjectID>, 2> hands{ { { false, RE::DefaultObjectID::kRightHandEquip },
			{ true, RE::DefaultObjectID::kLeftHandEquip } } };
		std::string done;
		for (const auto& [left, slotID] : hands) {
			auto* weapon = player->GetEquippedObject(left) ? player->GetEquippedObject(left)->As<RE::TESObjectWEAP>() : nullptr;
			if (!weapon) {
				continue;
			}
			auto* slot = weapon->IsTwoHandedSword() || weapon->IsTwoHandedAxe() || weapon->IsBow() || weapon->IsCrossbow() ?
			                 weapon->GetEquipSlot() :
			                 defaults->GetObject<RE::BGSEquipSlot>(slotID);
			equip->UnequipObject(player, weapon, nullptr, 1, slot, false, false, false, true);
			equip->EquipObject(player, weapon, nullptr, 1, slot, false, false, false, true);
			done += std::string(done.empty() ? "" : ", ") + weapon->GetName();
		}
		if (!done.empty()) {
			Log::Info("Re-equipped after getting up: " + done);
		}
	}
}
