#include "game/Hands.h"
#include "common/Log.h"

#include <format>

#undef GetObject

namespace Raven
{
	namespace
	{
		/// @brief Form IDs of what was in the right [0] and left [1] hand at the fall; 0 for empty.
		std::array<RE::FormID, 2> g_held{};
		/// @brief Form ID of the shout or power in the voice slot at the fall; 0 for none.
		RE::FormID g_power = 0;
		/// @brief Set by Remember() at the fall, cleared by Refresh() on getting up.
		bool g_frozen = false;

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
			if (!a_form) {
				return "nothing";
			}
			const std::string name = a_form->GetName();
			return name.empty() ? std::format("{:08X}", a_form->GetFormID()) : name;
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

	void Hands::Register()
	{
		static Hands sink;
		if (auto* events = RE::ScriptEventSourceHolder::GetSingleton()) {
			events->AddEventSink<RE::TESEquipEvent>(&sink);
		}
		Note();
	}

	bool Hands::Standing(RE::PlayerCharacter* a_player)
	{
		if (g_frozen || a_player->AsActorState()->IsBleedingOut()) {
			return false;
		}
		auto* values = a_player->AsActorValueOwner();
		return !values || values->GetActorValue(RE::ActorValue::kHealth) > 0.0f;
	}

	void Hands::Note()
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player || !Standing(player)) {
			return;
		}
		auto* right = player->GetEquippedObject(false);
		auto* left = player->GetEquippedObject(true);
		auto* power = player->GetActorRuntimeData().selectedPower;
		g_held = { right ? right->GetFormID() : 0, left ? left->GetFormID() : 0 };
		g_power = power ? power->GetFormID() : 0;
	}

	RE::BSEventNotifyControl Hands::ProcessEvent(const RE::TESEquipEvent* a_event, RE::BSTEventSource<RE::TESEquipEvent>*)
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (a_event && player && a_event->actor.get() == player) {
			// The equip change is applied after the event, so note the hands on the next frame.
			SKSE::GetTaskInterface()->AddTask([] { Note(); });
		}
		return RE::BSEventNotifyControl::kContinue;
	}

	void Hands::Remember()
	{
		g_frozen = true;
		const auto name = [](RE::FormID a_id) { return NameOf(a_id ? RE::TESForm::LookupByID(a_id) : nullptr); };
		Log::Info("Hands before the fall: right " + name(g_held[0]) + ", left " + name(g_held[1]) + ", power " + name(g_power));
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
		g_frozen = false;
		SKSE::GetTaskInterface()->AddTask([] { Note(); });
	}
}
