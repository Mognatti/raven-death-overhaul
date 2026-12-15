#pragma once

namespace Raven
{
	/// @brief The FOMOD patches for other mods: which are installed and usable.
	///
	/// A patch is a global Papyrus script that calls into the other mod. It counts as installed when its script is
	/// in Data/Scripts (MO2's virtual folder included) and the mod it patches is loaded, so the core never calls a
	/// script that is not there. A patch with no script (Campfire) is a plugin of its own whose master is the other
	/// mod: it counts as installed when that plugin is loaded.
	class Patches
	{
	public:
		/// @brief One patch: its short id, the name shown in the menu, its script and the plugin it needs.
		struct Patch
		{
			std::string_view id;
			std::string_view name;
			std::string_view script;
			std::string_view plugin;
		};

		/// @brief Looks up every patch once. Called at data load.
		static void Detect();

		/// @brief Whether the patch with this id (smi, bnb, campfire) is installed and its mod is loaded.
		static bool Has(std::string_view a_id);

		/// @brief The display name of a patch, for the menu.
		static std::string_view Name(std::string_view a_id);

		/// @brief Whether a_plugin is loaded, as a full or a light plugin.
		static bool PluginLoaded(std::string_view a_plugin);

	private:
		static constexpr std::array<Patch, 3> kPatches{ {
			{ "smi", "Survival Mode Improved", "RavenPatchSMI.pex", "SurvivalModeImproved.esp" },
			{ "bnb", "Blade and Blunt", "RavenPatchBnB.pex", "BladeAndBlunt.esp" },
			{ "campfire", "Campfire", "", "Raven - Campfire.esp" },
		} };

		static inline std::array<bool, kPatches.size()> s_found{};
	};
}
