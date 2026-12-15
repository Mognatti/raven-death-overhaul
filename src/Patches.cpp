#include "Patches.h"
#include "Log.h"

namespace Raven
{
	bool Patches::PluginLoaded(std::string_view a_plugin)
	{
		auto* data = RE::TESDataHandler::GetSingleton();
		return data && (data->LookupLoadedModByName(a_plugin) || data->LookupLoadedLightModByName(a_plugin));
	}

	void Patches::Detect()
	{
		for (std::size_t i = 0; i < kPatches.size(); ++i) {
			const auto& patch = kPatches[i];
			std::error_code error;
			const bool script = patch.script.empty() || std::filesystem::exists(std::filesystem::path("Data/Scripts") / patch.script, error);
			const bool plugin = PluginLoaded(patch.plugin);
			s_found[i] = script && plugin;
			Log::Info(std::format("Patch {}: script {}, {} {}", patch.name, patch.script.empty() ? "not needed" : (script ? "found" : "missing"), patch.plugin,
				plugin ? "loaded" : "not loaded"));
		}
	}

	bool Patches::Has(std::string_view a_id)
	{
		for (std::size_t i = 0; i < kPatches.size(); ++i) {
			if (kPatches[i].id == a_id) {
				return s_found[i];
			}
		}
		return false;
	}

	std::string_view Patches::Name(std::string_view a_id)
	{
		for (const auto& patch : kPatches) {
			if (patch.id == a_id) {
				return patch.name;
			}
		}
		return a_id;
	}
}
