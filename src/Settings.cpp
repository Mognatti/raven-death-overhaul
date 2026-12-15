#include "Settings.h"

namespace Raven::Settings
{
	namespace
	{
		std::mutex                    g_lock;
		std::map<std::string, double> g_values;
		std::string                   g_lastSave;    ///< Result of the last Save, for the log and the menu.
		std::string                   g_loadedFrom;  ///< The file Load read, empty when none was found.

		/// @brief Defaults. iRespawnDestination: 0 last bed, 1 last location, 2 last inn, 3 where you fell, 4 checkpoint.
		/// iDownedMusic: 0 none, 1 MUSSpecialDeath, 2 MUSDread. iTollDecayMode: 0 never, 1 while sleeping, 2 as time passes.
		/// iKey*: DirectInput codes.
		const std::vector<std::pair<std::string, double>> kDefaults = {
			{ "bEnabled", 1 },
			{ "bTimerEnabled", 1 },
			{ "fTimerSeconds", 60 },
			{ "iRespawnDestination", 0 },
			{ "bAllowRespawnWhereFell", 0 },
			{ "bRestoreNeeds", 1 },
			{ "bClearInjuries", 1 },
			{ "bNotifications", 1 },
			{ "iDownedMusic", 1 },
			{ "iTollLimit", 3 },
			{ "bTollNoLimit", 0 },
			{ "iTollWounds", 1 },
			{ "fWoundMinor", 10 },
			{ "fWoundMajor", 25 },
			{ "fWoundCritical", 50 },
			{ "iTollDecayMode", 1 },
			{ "fTollDecayHours", 8 },
			{ "bFollowersWin", 1 },
			{ "fFightOverRadius", 4000 },
			{ "bFollowerRescue", 1 },
			{ "iRescueMax", 3 },
			{ "fRescueDistance", 6000 },
			{ "fReviveHealth", 40 },
			{ "bShaken", 1 },
			{ "fShakenHours", 24 },
			{ "bPayThePrice", 1 },
			{ "fPriceGoldPerLevel", 50 },
			{ "fPriceHealthPercent", 10 },
			{ "fTollPriestGoldPerLevel", 25 },
			{ "bBackpack", 1 },
			{ "fBackpackGoldPercent", 50 },
			{ "bBackpackWeapons", 1 },
			{ "bBackpackArmor", 1 },
			{ "bBackpackAmmo", 1 },
			{ "bBackpackPotions", 1 },
			{ "bBackpackIngredients", 1 },
			{ "bBackpackBooks", 1 },
			{ "bBackpackSoulGems", 1 },
			{ "bBackpackKeys", 1 },
			{ "bBackpackMisc", 1 },
			{ "bBackpackKeepFavorites", 1 },
			{ "bBackpackGlow", 1 },
			{ "fBlameSeconds", 3 },
			{ "fEffectNotifyEvery", 0 },
			{ "bNotifyEffects", 1 },
			{ "iKeyCheckpoint", 0 },
			{ "bCheckpointFree", 0 },
			{ "bCampfireCheckpoint", 1 },
			{ "bVengeance", 1 },
			{ "bFollowerLines", 1 },
			{ "bNotifyGetUp", 1 },
			{ "bNotifyToll", 1 },
			{ "iNotifySaved", 1 },
			{ "bNotifyDebt", 1 },
			{ "bNotifyVengeance", 1 },
			{ "fVengeanceHours", 24 },
			{ "iVengeanceAfter", 0 },
			{ "fVengeanceGoldPerLevel", 10 },
			{ "iLootCorpseChance", 5 },
			{ "iLootBossChestChance", 25 },
			{ "iLootVendorChance", 50 },
			{ "fNotificationSeconds", 5 },
			{ "bHotkeysEnabled", 1 },
			{ "iKeyForgottenDeath", 0x02 },
			{ "iKeyRespawn", 0x03 },
			{ "iKeyPayThePrice", 0x04 },
			{ "iKeyLook", 0x2E },
			{ "fLookSensitivity", 1 },
			{ "bLookInvertY", 0 },
			{ "bClearSoundsOnGetUp", 1 },
			{ "bDebugLog", 1 },
			{ "iLogLevel", 1 },
		};

		/// @brief Data/SKSE/Plugins/Raven.ini next to the running SkyrimSE.exe, so the working folder does not matter.
		/// Under MO2 a new file there lands in overwrite.
		std::filesystem::path Path()
		{
			std::wstring exe(32768, L'\0');
			const auto length = REX::W32::GetModuleFileNameW(nullptr, exe.data(), static_cast<std::uint32_t>(exe.size()));
			if (length == 0 || length >= exe.size()) {
				return std::filesystem::path("Data/SKSE/Plugins/Raven.ini");
			}
			exe.resize(length);
			return std::filesystem::path(exe).parent_path() / "Data" / "SKSE" / "Plugins" / "Raven.ini";
		}

		std::string Trim(std::string s)
		{
			const auto ws = " \t\r\n";
			s.erase(0, s.find_first_not_of(ws));
			const auto end = s.find_last_not_of(ws);
			s.erase(end == std::string::npos ? 0 : end + 1);
			return s;
		}
	}

	void Load()
	{
		std::lock_guard lock(g_lock);
		g_values.clear();
		for (auto& [k, v] : kDefaults) {
			g_values[k] = v;
		}
		std::ifstream in(Path());
		g_loadedFrom = in ? Path().string() : "";
		std::string   line;
		while (std::getline(in, line)) {
			line = Trim(line);
			if (line.empty() || line[0] == ';' || line[0] == '#' || line[0] == '[') {
				continue;
			}
			const auto eq = line.find('=');
			if (eq == std::string::npos) {
				continue;
			}
			const auto key = Trim(line.substr(0, eq));
			const auto value = Trim(line.substr(eq + 1));
			try {
				g_values[key] = std::stod(value, nullptr);
			} catch (...) {
			}
		}
	}

	bool Save()
	{
		std::lock_guard lock(g_lock);
		const auto      path = Path();
		std::error_code error;
		std::filesystem::create_directories(path.parent_path(), error);
		std::ofstream out(path, std::ios::trunc);
		if (!out) {
			g_lastSave = "could not open " + path.string();
			return false;
		}
		out << "; Raven - A Death Overhaul. Edit in game: SKSE Menu Framework > Raven.\n[Raven]\n";
		for (auto& [k, v] : g_values) {
			out << k << " = " << v << "\n";
		}
		out.close();
		const bool ok = !out.fail() && std::filesystem::exists(path, error);
		g_lastSave = (ok ? "wrote " : "could not write ") + path.string();
		return ok;
	}

	std::string LastSave()
	{
		std::lock_guard lock(g_lock);
		return g_lastSave;
	}

	std::string LoadedFrom()
	{
		std::lock_guard lock(g_lock);
		return g_loadedFrom;
	}

	double Get(const std::string& a_key)
	{
		std::lock_guard lock(g_lock);
		const auto it = g_values.find(a_key);
		return it != g_values.end() ? it->second : 0.0;
	}

	void Set(const std::string& a_key, double a_value)
	{
		std::lock_guard lock(g_lock);
		g_values[a_key] = a_value;
	}

	bool Has(const std::string& a_key)
	{
		std::lock_guard lock(g_lock);
		return g_values.contains(a_key);
	}
}
