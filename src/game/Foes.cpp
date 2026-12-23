#include "game/Foes.h"
#include "common/Log.h"

namespace Raven
{
	int Foes::Heal(float a_percent)
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		auto* processes = RE::ProcessLists::GetSingleton();
		if (!player || !processes || a_percent <= 0.0f) {
			return 0;
		}
		const float share = std::min(a_percent, 100.0f) / 100.0f;
		int healed = 0;
		for (auto& handle : processes->highActorHandles) {
			auto ptr = handle.get();
			auto* actor = ptr.get();
			if (!actor || actor->IsPlayerRef() || actor->IsDead() || actor->IsDisabled() || !actor->IsInCombat() ||
				!actor->IsHostileToActor(player)) {
				continue;
			}
			const float most = actor->GetActorValueMax(RE::ActorValue::kHealth);
			const float missing = most - actor->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth);
			if (missing > 0.0f) {
				actor->AsActorValueOwner()->RestoreActorValue(RE::ActorValue::kHealth, std::min(missing, most * share));
				++healed;
			}
		}
		Log::Info(std::format("Getting up: {} enemies healed by {:.0f}%", healed, share * 100.0f));
		return healed;
	}
}
