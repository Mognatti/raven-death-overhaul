#include "Settings.h"

namespace Raven::Settings
{
	namespace
	{
		std::mutex                    g_lock;
		std::map<std::string, double> g_values;

		const std::vector<std::pair<std::string, double>> kDefaults = {
			{ "bEnabled", 1 },
			{ "bTimerEnabled", 1 },
			{ "fTimerSeconds", 60 },
			{ "iRespawnDestination", 0 },  // 0 last bed, 1 last location, 2 last inn, 3 where you fell
			{ "bAllowRespawnWhereFell", 0 },
			{ "bRestoreNeeds", 1 },
			{ "bClearInjuries", 1 },
			{ "fSafeSpotInterval", 10 },
			{ "bNotifications", 1 },
			{ "iDownedMusic", 1 },          // 0 none, 1 MUSSpecialDeath, 2 MUSDread
			{ "iTollLimit", 3 },
			{ "bFollowersWin", 1 },
			{ "fFightOverRadius", 4000 },
			{ "bFollowerRescue", 1 },
			{ "iRescueMax", 3 },
			{ "fRescueDistance", 6000 },
			{ "fReviveHealth", 40 },
			{ "fNotificationSeconds", 5 },
			{ "bHotkeysEnabled", 1 },
			{ "iKeyForgottenDeath", 0x02 },  // DirectInput codes: 1
			{ "iKeyRespawn", 0x03 },         // 2
			{ "iKeyPayThePrice", 0x04 },     // 3
			{ "iKeyLook", 0x2E },            // C: hold to look around while downed
			{ "fLookSensitivity", 1 },
			{ "bLookInvertY", 0 },
			{ "bDebugLog", 1 },
			{ "iLogLevel", 1 },  // 0 debug, 1 info, 2 warning, 3 error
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
