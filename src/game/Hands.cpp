#include "game/Hands.h"
#include "common/Log.h"

#undef GetObject

namespace Raven
{
	namespace
	{
		/// @brief Form IDs of what was in the right [0] and left [1] hand at the fall; 0 for empty.
		std::array<RE::FormID, 2> g_held{};
		/// @brief Form ID of the shout or power in the voice slot at the fall; 0 for none.
		RE::FormID g_power = 0;

		/// @brief Puts the remembered shout or power back in the voice slot when the fall emptied or changed it.
		void GiveBackPower(RE::PlayerCharacter* a_player, RE::ActorEquipManager* a_equip, RE::BGSDefaultObjectManager* a_defaults, std::string& a_done)
		{
			auto* form = RE::TESForm::LookupByID(g_power);
			if (!form || a_player->GetActorRuntimeData().selectedPower == form) {
				return;
			}
			if (auto* shout = form->As<RE::TESShout>()) {
				a_equip->EquipShout(a_player, shout);
			} else if (auto* spell = form->As<RE::SpellItem>()) {
				a_equip->EquipSpell(a_player, spell, a_defaults->GetObject<RE::BGSEquipSlot>(RE::BGSDefaultObjectManager::DefaultObject::kVoiceEquip));
			} else {
				return;
			}
			a_done += std::string(a_done.empty() ? "" : ", ") + form->GetName() + " (power)";
		}

		std::string NameOf(const RE::TESForm* a_form)
		{
			return a_form ? std::string(a_form->GetName()) : std::string("nothing");
		}

		/// @brief Puts a remembered spell, weapon or scroll back in its hand when the hand no longer holds it. A spell was known at the fall, so it is equipped again as is; an item only while it is still carried.
		void GiveBack(RE::PlayerCharacter* a_player, RE::ActorEquipManager* a_equip, const RE::BGSEquipSlot* a_slot, bool a_left, std::string& a_done)
		{
			auto* form = RE::TESForm::LookupByID(g_held[a_left ? 1 : 0]);
			if (!form || a_player->GetEquippedObject(a_left) == form) {
				return;
			}
			if (form->Is(RE::FormType::Spell)) {
				auto* spell = form->As<RE::SpellItem>();
				if (!spell) {
					return;
				}
				a_equip->EquipSpell(a_player, spell, a_slot);
			} else if (auto* item = form->As<RE::TESBoundObject>()) {
				const auto counts = a_player->GetInventoryCounts([item](RE::TESBoundObject& a_item) { return &a_item == item; });
				if (counts.empty() || counts.begin()->second <= 0) {
					return;
				}
				a_equip->EquipObject(a_player, item, nullptr, 1, a_slot, false, false, false, true);
			} else {
				return;
			}
			a_done += std::string(a_done.empty() ? "" : ", ") + form->GetName() + (a_left ? " (left)" : " (right)");
		}
	}

	void Hands::Remember()
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			return;
		}
		auto* right = player->GetEquippedObject(false);
		auto* left = player->GetEquippedObject(true);
		auto* power = player->GetActorRuntimeData().selectedPower;
		g_held = { right ? right->GetFormID() : 0, left ? left->GetFormID() : 0 };
		g_power = power ? power->GetFormID() : 0;
		Log::Info("Hands at the fall: right " + NameOf(right) + ", left " + NameOf(left) + ", power " + NameOf(power));
	}

	void Hands::Refresh()
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		auto* equip = RE::ActorEquipManager::GetSingleton();
		auto* defaults = RE::BGSDefaultObjectManager::GetSingleton();
		if (!player || !equip || !defaults) {
			return;
		}
		auto*      state = player->AsActorState();
		const auto attack = static_cast<int>(state->GetAttackState());
		if (attack != 0) {
			state->actorState1.meleeAttackState = RE::ATTACK_STATE_ENUM::kNone;
		}
		player->InterruptCast(false);
		Log::Info("Getting up: attack state was " + std::to_string(attack) + (attack != 0 ? ", cleared" : ""));
		const std::array<std::pair<bool, RE::BGSDefaultObjectManager::DefaultObject>, 2> hands{ { { false, RE::BGSDefaultObjectManager::DefaultObject::kRightHandEquip },
			{ true, RE::BGSDefaultObjectManager::DefaultObject::kLeftHandEquip } } };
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
		std::string given;
		GiveBack(player, equip, defaults->GetObject<RE::BGSEquipSlot>(RE::BGSDefaultObjectManager::DefaultObject::kRightHandEquip), false, given);
		GiveBack(player, equip, defaults->GetObject<RE::BGSEquipSlot>(RE::BGSDefaultObjectManager::DefaultObject::kLeftHandEquip), true, given);
		GiveBackPower(player, equip, defaults, given);
		if (!given.empty()) {
			Log::Info("Given back after getting up: " + given);
		}
		g_held = {};
		g_power = 0;
	}
}
