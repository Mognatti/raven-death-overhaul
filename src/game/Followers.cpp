#include "game/Followers.h"

namespace Raven
{
	namespace
	{
		template <class F>
		void ForEachNearbyActor(F&& a_fn)
		{
			auto* processes = RE::ProcessLists::GetSingleton();
			if (!processes) {
				return;
			}
			for (auto& handle : processes->highActorHandles) {
				auto ptr = handle.get();
				auto* actor = ptr.get();
				if (actor && !actor->IsPlayerRef() && !actor->IsDead() && !actor->IsDisabled()) {
					a_fn(actor);
				}
			}
		}
	}

	std::vector<RE::Actor*> Followers::FindRescuers(float a_maxDistance, int a_maxCount)
	{
		std::vector<std::pair<float, RE::Actor*>> found;
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player || a_maxCount <= 0) {
			return {};
		}
		const auto origin = player->GetPosition();
		ForEachNearbyActor([&](RE::Actor* a_actor) {
			if (!a_actor->IsPlayerTeammate() || a_actor->AsActorState()->IsBleedingOut() || a_actor->IsCommandedActor() ||
				!a_actor->HasKeywordByEditorID("ActorTypeNPC")) {
				return;
			}
			const float distance = a_actor->GetPosition().GetDistance(origin);
			if (distance <= a_maxDistance) {
				found.emplace_back(distance, a_actor);
			}
		});
		std::ranges::sort(found, {}, &std::pair<float, RE::Actor*>::first);
		std::vector<RE::Actor*> out;
		for (const auto& [distance, actor] : found) {
			if (static_cast<int>(out.size()) >= a_maxCount) {
				break;
			}
			out.push_back(actor);
		}
		return out;
	}

	bool Followers::IsFightOver(float a_radius)
	{
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			return false;
		}
		const auto origin = player->GetPosition();
		bool followerStanding = false;
		bool enemyFighting = false;
		ForEachNearbyActor([&](RE::Actor* a_actor) {
			if (enemyFighting || a_actor->GetPosition().GetDistance(origin) > a_radius) {
				return;
			}
			if (a_actor->IsPlayerTeammate()) {
				followerStanding = followerStanding || !a_actor->AsActorState()->IsBleedingOut();
			} else if (a_actor->IsInCombat() && a_actor->IsHostileToActor(player)) {
				enemyFighting = true;
			}
		});
		return followerStanding && !enemyFighting;
	}
}
