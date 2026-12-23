#include "common/Settings.h"
#include "common/Log.h"

namespace Raven
{
	namespace
	{
		std::mutex                    g_lock;
		std::map<std::string, double> g_values;
		std::string                   g_lastSave;    ///< Result of the last Save, for the log and the menu.
		std::string                   g_loadedFrom;  ///< The file Load read, empty when none was found.

		/// @brief Defaults. iRespawnDestination: 0 last bed, 1 last location, 2 last inn, 3 where you fell, 4 checkpoint, 5 checkpoint or last bed (the newer).
		/// iDownedMusic: 0 none, 1 MUSSpecialDeath, 2 MUSDread. iTollDecayMode: 0 never, 1 while sleeping, 2 as time passes.
		/// iCheckpointStyle: 0 Raven's Fire, 1 skull and feather. iCheckpointQuest: 0 off, 1 in the journal, 2 tracked. iBonfireRest: 0 off, 1 free, 2 Raven Retreat, 3 gold,
		/// 4 dragon soul. iBonfireToll: 0 off, 1 gold (the priest's price), 2 dragon soul. iKey*: DirectInput codes.
		const std::vector<std::pair<std::string, double>> kDefaults = {
			{ Key::bEnabled, 1 },
			{ Key::bTimerEnabled, 1 },
			{ Key::fTimerSeconds, 60 },
			{ Key::iRespawnDestination, 0 },
			{ Key::bAllowRespawnWhereFell, 0 },
			{ Key::bRestoreNeeds, 1 },
			{ Key::bClearInjuries, 1 },
			{ Key::bNotifications, 1 },
			{ Key::iDownedMusic, 1 },
			{ Key::iTollLimit, 3 },
			{ Key::bTollNoLimit, 0 },
			{ Key::iTollWounds, 1 },
			{ Key::fWoundMinor, 10 },
			{ Key::fWoundMajor, 25 },
			{ Key::fWoundCritical, 50 },
			{ Key::iTollDecayMode, 1 },
			{ Key::bFdOnlyDown, 0 },
			{ Key::fTollDecayHours, 8 },
			{ Key::bFollowersWin, 1 },
			{ Key::fFightOverRadius, 4000 },
			{ Key::bFollowerRescue, 1 },
			{ Key::iRescueMax, 3 },
			{ Key::fRescueDistance, 6000 },
			{ Key::fReviveHealth, 40 },
			{ Key::fFoeHeal, 0 },
			{ Key::fReviveSeconds, 5 },
			{ Key::bShaken, 1 },
			{ Key::fShakenHours, 24 },
			{ Key::bPayThePrice, 1 },
			{ Key::fPriceGoldPerLevel, 50 },
			{ Key::fPriceHealthPercent, 10 },
			{ Key::fTollPriestGoldPerLevel, 25 },
			{ Key::bBackpack, 1 },
			{ Key::fBackpackGoldPercent, 50 },
			{ Key::fBackpackItemPercent, 20 },
			{ Key::bBackpackEquipped, 0 },
			{ Key::bBackpackWeapons, 1 },
			{ Key::bBackpackArmor, 1 },
			{ Key::bBackpackAmmo, 1 },
			{ Key::bBackpackPotions, 1 },
			{ Key::bBackpackIngredients, 1 },
			{ Key::bBackpackBooks, 1 },
			{ Key::bBackpackSoulGems, 1 },
			{ Key::bBackpackKeys, 1 },
			{ Key::bBackpackMisc, 1 },
			{ Key::bBackpackKeepFavorites, 1 },
			{ Key::bBackpackGlow, 1 },
			{ Key::fBlameSeconds, 3 },
			{ Key::fEffectNotifyEvery, 0 },
			{ Key::bNotifyEffects, 1 },
			{ Key::iKeyCheckpoint, 0 },
			{ Key::bCheckpointFree, 0 },
			{ Key::bCampfireCheckpoint, 1 },
			{ Key::bCheckpointMarker, 1 },
			{ Key::bCheckpointGlow, 0 },
			{ Key::iCheckpointParticles, 1 },
			{ Key::iCheckpointStyle, 0 },
			{ Key::iCheckpointQuest, 2 },
			{ Key::bCheckpointMapIcon, 1 },
			{ Key::iBonfireRest, 2 },
			{ Key::fBonfireRestGoldPerLevel, 10 },
			{ Key::iBonfireToll, 1 },
			{ Key::bHudRespawn, 1 },
			{ Key::fNotifyX, 50 },
			{ Key::fNotifyY, 14 },
			{ Key::fNotifyScale, 100 },
			{ Key::fNotifyOpacity, 100 },
			{ Key::iHudSide, 0 },
			{ Key::fHudX, 2 },
			{ Key::fHudY, 30 },
			{ Key::fHudScale, 100 },
			{ Key::fHudOpacity, 85 },
			{ Key::bVengeance, 1 },
			{ Key::bFollowerLines, 1 },
			{ Key::bNotifyGetUp, 1 },
			{ Key::bNotifyToll, 1 },
			{ Key::iNotifySaved, 1 },
			{ Key::bNotifyDebt, 1 },
			{ Key::bNotifyVengeance, 1 },
			{ Key::fVengeanceHours, 24 },
			{ Key::iVengeanceAfter, 0 },
			{ Key::fVengeanceGoldPerLevel, 10 },
			{ Key::iLootCorpseChance, 5 },
			{ Key::iLootBossChestChance, 25 },
			{ Key::iLootVendorChance, 50 },
			{ Key::iLootRetreatCorpseChance, 5 },
			{ Key::iLootRetreatBossChestChance, 25 },
			{ Key::iLootRetreatVendorChance, 50 },
			{ Key::fNotificationSeconds, 5 },
			{ Key::bHotkeysEnabled, 1 },
			{ Key::iKeyForgottenDeath, 0x02 },
			{ Key::iKeyRespawn, 0x03 },
			{ Key::iKeyPayThePrice, 0x04 },
			{ Key::iKeyLook, 0x2E },
			{ Key::fLookSensitivity, 1 },
			{ Key::bLookInvertY, 0 },
			{ Key::bClearSoundsOnGetUp, 1 },
			{ Key::bDebugLog, 1 },
			{ Key::iLogLevel, 1 },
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

	void Settings::Load()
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

	bool Settings::Save()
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

	std::string Settings::LastSave()
	{
		std::lock_guard lock(g_lock);
		return g_lastSave;
	}

	std::string Settings::LoadedFrom()
	{
		std::lock_guard lock(g_lock);
		return g_loadedFrom;
	}

	double Settings::Get(const std::string& a_key)
	{
		std::unique_lock lock(g_lock);
		const auto       it = g_values.find(a_key);
		if (it != g_values.end()) {
			return it->second;
		}
		lock.unlock();
		ReportUnknown(a_key);
		return 0.0;
	}

	void Settings::ReportUnknown(const std::string& a_key)
	{
		static std::mutex            reportedLock;
		static std::set<std::string> reported;
		{
			std::lock_guard lock(reportedLock);
			if (!reported.insert(a_key).second) {
				return;
			}
		}
		Log::Error("Unknown setting '" + a_key + "' read as 0");
	}

	void Settings::Set(const std::string& a_key, double a_value)
	{
		std::lock_guard lock(g_lock);
		g_values[a_key] = a_value;
	}

	bool Settings::Has(const std::string& a_key)
	{
		std::lock_guard lock(g_lock);
		return g_values.contains(a_key);
	}
}
