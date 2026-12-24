#include "game/FireCleanup.h"
#include "common/Log.h"

#include <format>

namespace Raven
{
	namespace
	{
		/// @brief Whether a_base is a piece of Raven's Fire: RavenBonfire, RavenBonfireLight, FXDweGreenFlameCalm or
		/// FXDweGreenFlameSputter.
		bool IsPiece(const RE::TESForm* a_base)
		{
			static const std::array<RE::FormID, 4> pieces = [] {
				auto* data = RE::TESDataHandler::GetSingleton();
				const auto id = [data](RE::FormID a_local, std::string_view a_plugin) {
					auto* form = data ? data->LookupForm(a_local, a_plugin) : nullptr;
					return form ? form->GetFormID() : 0u;
				};
				return std::array<RE::FormID, 4>{ id(0x83B, "Raven.esp"), id(0x842, "Raven.esp"), id(0xE76A2, "Skyrim.esm"), id(0xE7AFB, "Skyrim.esm") };
			}();
			return a_base && a_base->GetFormID() != 0 && std::ranges::find(pieces, a_base->GetFormID()) != pieces.end();
		}
	}

	void FireCleanup::Run(RE::TESObjectREFR* a_checkpoint)
	{
		const RE::ObjectRefHandle handle = a_checkpoint ? a_checkpoint->CreateRefHandle() : RE::ObjectRefHandle{};
		const bool keepAny = a_checkpoint != nullptr;
		SKSE::GetTaskInterface()->AddTask([handle, keepAny] {
			auto* tes = RE::TES::GetSingleton();
			if (!tes) {
				return;
			}
			const auto checkpoint = handle.get();
			if (keepAny && !checkpoint) {
				return;
			}
			std::vector<RE::TESObjectREFR*> strays;
			tes->ForEachReference([&](RE::TESObjectREFR* a_ref) {
				if (a_ref && a_ref->IsDynamicForm() && !a_ref->IsDeleted() && IsPiece(a_ref->GetBaseObject())) {
					if (!checkpoint || checkpoint->GetPosition().GetDistance(a_ref->GetPosition()) > kKeepRadius) {
						strays.push_back(a_ref);
					}
				}
				return RE::BSContainer::ForEachResult::kContinue;
			});
			for (auto* ref : strays) {
				ref->Disable();
				ref->SetDelete(true);
			}
			if (!strays.empty()) {
				Log::Info(std::format("Removed {} stray piece(s) of an old Raven's Fire", strays.size()));
			}
		});
	}
}
