#include "game/Toll.h"
#include "common/Settings.h"
#include "core/Rules.h"

namespace Raven
{
	RE::TESGlobal* Toll::Global(RE::FormID a_localID)
	{
		auto* data = RE::TESDataHandler::GetSingleton();
		return data ? data->LookupForm<RE::TESGlobal>(a_localID, "Raven.esp"sv) : nullptr;
	}

	int Toll::Value(RE::FormID a_localID)
	{
		const auto* global = Global(a_localID);
		return global ? static_cast<int>(global->value) : 0;
	}

	bool Toll::Available() { return Global(kToll) != nullptr; }

	int Toll::Current() { return Value(kToll); }

	int Toll::Debt() { return Value(kDebt); }

	int Toll::PriestPrice() { return Value(kPriestPrice); }

	int Toll::Limit() { return std::max(1, Settings::GetInt(Key::iTollLimit)); }

	bool Toll::CanBeHelped() { return Rules::CanBeHelped(Current(), Limit(), Settings::GetBool(Key::bTollNoLimit)); }

	void Toll::SyncLimit()
	{
		const auto limit = static_cast<float>(Limit());
		auto*      global = Global(kLimit);
		if (!global || global->value == limit) {
			return;
		}
		SKSE::GetTaskInterface()->AddTask([limit] {
			if (auto* g = Global(kLimit)) {
				g->value = limit;
			}
		});
	}
}
