#include "Settings.h"

namespace Raven::Settings
{
	namespace
	{
		std::mutex                    g_lock;
		std::map<std::string, double> g_values;

		/// @brief Defaults. iRespawnDestination: 0 last bed, 1 last location, 2 last inn, 3 where you fell.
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
			{ "fSafeSpotInterval", 10 },
			{ "bNotifications", 1 },
			{ "iDownedMusic", 1 },
			{ "iTollLimit", 3 },
			{ "bTollNoLimit", 0 },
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
			{ "bVengeance", 1 },
			{ "bFollowerLines", 1 },
			{ "bNotifyGetUp", 1 },
			{ "bNotifyToll", 1 },
			{ "iNotifySaved", 1 },
			{ "bNotifyDebt", 1 },
			{ "bNotifyVengeance", 1 },
			{ "fVengeanceHours", 24 },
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

		std::filesystem::path Path() { return std::filesystem::path("Data/SKSE/Plugins/Raven.ini"); }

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
		std::ofstream out(Path(), std::ios::trunc);
		if (!out) {
			return false;
		}
		out << "; Raven - A Death Overhaul. Edit in game: SKSE Menu Framework > Raven.\n[Raven]\n";
		for (auto& [k, v] : g_values) {
			out << k << " = " << v << "\n";
		}
		return static_cast<bool>(out);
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
