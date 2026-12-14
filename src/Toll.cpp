#include "Toll.h"
#include "Settings.h"

namespace Raven::Toll
{
	namespace
	{
		constexpr auto kPlugin = "Raven.esp"sv;

		RE::TESGlobal* Global(RE::FormID a_localID)
		{
			auto* data = RE::TESDataHandler::GetSingleton();
			return data ? data->LookupForm<RE::TESGlobal>(a_localID, kPlugin) : nullptr;
		}

		RE::TESGlobal* TollGlobal() { return Global(0x803); }
		RE::TESGlobal* LimitGlobal() { return Global(0x804); }
	}

	bool Available() { return TollGlobal() != nullptr; }

	int Debt()
	{
		const auto* global = Global(0x810);
		return global ? static_cast<int>(global->value) : 0;
	}

	int PriestPrice()
	{
		const auto* global = Global(0x811);
		return global ? static_cast<int>(global->value) : 0;
	}

	int Current()
	{
		const auto* global = TollGlobal();
		return global ? static_cast<int>(global->value) : 0;
	}

	int Limit() { return std::max(1, Settings::GetInt("iTollLimit")); }

	void SyncLimit()
	{
		const auto limit = static_cast<float>(Limit());
		auto*      global = LimitGlobal();
		if (!global || global->value == limit) {
			return;
		}
		SKSE::GetTaskInterface()->AddTask([limit] {
			if (auto* g = LimitGlobal()) {
				g->value = limit;
			}
		});
	}
}
