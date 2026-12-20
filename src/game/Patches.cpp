#include "game/Patches.h"
#include "common/Log.h"

namespace Raven
{
	bool Patches::PluginLoaded(std::string_view a_plugin)
	{
		auto* data = RE::TESDataHandler::GetSingleton();
		return data && (data->LookupLoadedModByName(a_plugin) || data->LookupLoadedLightModByName(a_plugin));
	}

	bool Patches::DllLoaded(std::string_view a_dll)
	{
		auto stem = a_dll;
		if (stem.ends_with(".dll")) {
			stem.remove_suffix(4);
		}
		const std::string name(stem);  // SKSE reads the name as a C string
		return SKSE::GetPluginInfo(name) != nullptr;
	}

	void Patches::Detect()
	{
		for (std::size_t i = 0; i < kPatches.size(); ++i) {
			const auto& patch = kPatches[i];
			std::error_code error;
			const bool file = patch.file.empty() || std::filesystem::exists(std::filesystem::path("Data") / patch.file, error);
			const bool plugin = patch.plugin.ends_with(".dll") ? DllLoaded(patch.plugin) : PluginLoaded(patch.plugin);
			s_found[i] = file && plugin;
			Log::Info(std::format("Patch {}: file {}, {} {}", patch.name, patch.file.empty() ? "not needed" : (file ? "found" : "missing"), patch.plugin,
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
