#pragma once

namespace Raven
{
	/// @brief The FOMOD patches for other mods: which are installed and usable.
	///
	/// A patch is a global Papyrus script that calls into the other mod. It counts as installed when its file is
	/// in Data (MO2's virtual folder included) and the mod it patches is loaded, so the core never calls a script
	/// that is not there. A patch with no file (Campfire) is a plugin of its own whose master is the other mod: it
	/// counts as installed when that plugin is loaded. A patch for a mod that is only an SKSE plugin (My Precious)
	/// ships a marker file and needs that DLL loaded.
	class Patches
	{
	public:
		/// @brief One patch: its short id, the name shown in the menu, its file (relative to Data) and the plugin or
		/// SKSE DLL it needs.
		struct Patch
		{
			std::string_view id;
			std::string_view name;
			std::string_view file;
			std::string_view plugin;
		};

		/// @brief Looks up every patch once. Called at data load.
		/// @brief Patch ids, also passed by the player script to RavenNative.HasPatch.
		static constexpr std::string_view kSmi = "smi";
		static constexpr std::string_view kBnb = "bnb";
		static constexpr std::string_view kCampfire = "campfire";
		static constexpr std::string_view kMyPrecious = "myprecious";
		static constexpr std::string_view kComap = "comap";

		static void Detect();

		/// @brief Whether the patch with this id (smi, bnb, campfire, myprecious, comap) is installed and its mod is loaded.
		static bool Has(std::string_view a_id);

		/// @brief The display name of a patch, for the menu.
		static std::string_view Name(std::string_view a_id);

		/// @brief Whether a_plugin is loaded, as a full or a light plugin.
		static bool PluginLoaded(std::string_view a_plugin);

		/// @brief Whether the SKSE plugin a_dll (file name, such as MyPreciouses.dll) is loaded, asked to SKSE by its
		/// plugin name (the file name without .dll).
		static bool DllLoaded(std::string_view a_dll);

	private:
		static constexpr std::array<Patch, 5> kPatches{ {
			{ kSmi, "Survival Mode Improved", "Scripts/RavenPatchSMI.pex", "SurvivalModeImproved.esp" },
			{ kBnb, "Blade and Blunt", "Scripts/RavenPatchBnB.pex", "BladeAndBlunt.esp" },
			{ kCampfire, "Campfire", "Scripts/RavenPatchCampfire.pex", "Raven - Campfire.esp" },
			{ kMyPrecious, "My Precious...es - Multiple Rings", "SKSE/Plugins/Raven/Patches/MyPreciouses.ini", "MyPreciouses.dll" },
			{ kComap, "CoMAP", "Scripts/RavenPatchCoMAP.pex", "Raven - CoMAP.esp" },
		} };

		static inline std::array<bool, kPatches.size()> s_found{};
	};
}
