#include "game/Followers.h"
#include "common/Log.h"

namespace Raven
{
	namespace
	{
		std::mutex                                       g_hitLock;
		std::unordered_map<RE::FormID, RE::ActorHandle> g_attackers;  ///< Rescuer -> last attacker (null = none yet).

		/// @brief Records who hits a watched rescuer.
		class HitSink final : public RE::BSTEventSink<RE::TESHitEvent>
		{
		public:
			RE::BSEventNotifyControl ProcessEvent(const RE::TESHitEvent* a_event, RE::BSTEventSource<RE::TESHitEvent>*) override
			{
				if (!a_event || !a_event->target || !a_event->cause) {
					return RE::BSEventNotifyControl::kContinue;
				}
				auto* attacker = a_event->cause->As<RE::Actor>();
				if (!attacker || attacker->IsPlayerRef() || attacker->IsPlayerTeammate()) {
					return RE::BSEventNotifyControl::kContinue;
				}
				std::lock_guard lock(g_hitLock);
				if (auto it = g_attackers.find(a_event->target->GetFormID()); it != g_attackers.end()) {
					it->second = attacker->GetHandle();
				}
				return RE::BSEventNotifyControl::kContinue;
			}
		};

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

	void Followers::Register()
	{
		static HitSink sink;
		if (auto* holder = RE::ScriptEventSourceHolder::GetSingleton()) {
			holder->AddEventSink<RE::TESHitEvent>(&sink);
			Log::Info("Rescuer hit tracking registered");
		}
	}

	void Followers::WatchRescuers(const std::vector<RE::Actor*>& a_rescuers)
	{
		std::lock_guard lock(g_hitLock);
		g_attackers.clear();
		for (auto* actor : a_rescuers) {
			if (actor) {
				g_attackers.emplace(actor->GetFormID(), RE::ActorHandle{});
			}
		}
	}

	RE::Actor* Followers::TakeAttacker(RE::Actor* a_rescuer)
	{
		if (!a_rescuer) {
			return nullptr;
		}
		std::lock_guard lock(g_hitLock);
		auto it = g_attackers.find(a_rescuer->GetFormID());
		if (it == g_attackers.end()) {
			return nullptr;
		}
		auto attacker = it->second.get();
		it->second = RE::ActorHandle{};
		return attacker.get();
	}
}
